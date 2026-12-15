#include "WebOSPlayerLeds.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cctype>
#include <csignal>
#include <cstddef>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <map>
#include <spawn.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace swm::WebOSPlayerLeds
{
namespace
{
constexpr char kLuna[] = "/usr/bin/luna-send-pub";
constexpr char kUri[] = "luna://com.webos.service.bluetooth2/hid/internal/sendData";
using Clock = std::chrono::steady_clock;

struct Request {
    std::string address;
    unsigned player;
};
std::map<int, Request> requested;
pid_t child = -1;
Clock::time_point deadline;
unsigned sequence = 0;

std::string Lower(std::string value)
{
    for (char &c : value)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
}

bool IsAddress(const std::string &address)
{
    if (address.size() != 17)
        return false;
    for (std::size_t i = 0; i < address.size(); ++i) {
        if (i % 3 == 2 ? address[i] != ':' : !std::isxdigit(static_cast<unsigned char>(address[i])))
            return false;
    }
    return true;
}

bool IsInputHandler(const std::string &handler)
{
    const std::size_t start = handler.compare(0, 2, "js") == 0 ? 2 :
                              handler.compare(0, 5, "event") == 0 ? 5 : handler.size();
    return start < handler.size() &&
           std::all_of(handler.begin() + static_cast<std::ptrdiff_t>(start), handler.end(),
                       [](char c) { return c >= '0' && c <= '9'; });
}

// Reap without blocking the game loop, including on an unresponsive Luna service.
bool Busy()
{
    if (child < 0)
        return false;
    int status = 0;
    const pid_t result = waitpid(child, &status, WNOHANG);
    if (result == child || (result < 0 && errno == ECHILD)) {
        child = -1;
        return false;
    }
    if (Clock::now() >= deadline)
        kill(child, SIGKILL);
    return true;
}

bool Send(const std::string &payload)
{
    // Use the public-bus executable: the root-only luna-send is not suitable
    // for native applications. No shell, no elevation, no firmware changes.
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0)
        return false;
    int rc = posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    if (!rc)
        rc = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    if (!rc)
        rc = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    char *args[] = { const_cast<char *>(kLuna), const_cast<char *>("-n"), const_cast<char *>("1"),
                     const_cast<char *>("-w"), const_cast<char *>("800"),
                     const_cast<char *>(kUri), const_cast<char *>(payload.c_str()), nullptr };
    pid_t pid = -1;
    if (!rc)
        rc = posix_spawn(&pid, kLuna, &actions, nullptr, args, environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc)
        return false;
    child = pid;
    deadline = Clock::now() + std::chrono::milliseconds(1500);
    return true;
}
}

std::string Detail::FindAddress(const std::string &devices, const std::string &path)
{
    if (path.compare(0, 11, "/dev/input/") != 0)
        return {};
    const std::string handler = path.substr(11);
    if (!IsInputHandler(handler))
        return {};

    std::istringstream input(devices);
    std::string line, address, match;
    bool correctId = false, correctHandler = false;
    // Records are separated by an empty line. Match individual handler tokens,
    // not substrings (js1 must not match js10).
    auto finish = [&] {
        if (correctId && correctHandler && IsAddress(address)) {
            if (!match.empty() && match != address)
                return false;
            match = address;
        }
        correctId = correctHandler = false;
        address.clear();
        return true;
    };
    while (std::getline(input, line)) {
        if (line.empty()) {
            if (!finish())
                return {};
        }
        else if (line.compare(0, 3, "I: ") == 0) {
            std::istringstream fields(Lower(line.substr(3)));
            std::string field;
            bool bus = false, vendor = false, product = false;
            while (fields >> field) {
                bus |= field == "bus=0005";
                vendor |= field == "vendor=057e";
                product |= field == "product=2017";
            }
            correctId = bus && vendor && product;
        }
        else if (line.compare(0, 8, "P: Phys=") == 0) {
            // LG MediaTek reports the remote MAC in Phys. Uniq can contain
            // reversed bytes and must not be used as the Luna address.
            address = Lower(line.substr(8));
        }
        else if (line.compare(0, 12, "H: Handlers=") == 0) {
            std::istringstream fields(line.substr(12));
            std::string field;
            while (fields >> field)
                correctHandler |= field == handler;
        }
    }
    if (!finish())
        return {};
    return match;
}

std::string Detail::BuildPayload(const std::string &address, unsigned player, unsigned seq)
{
    if (!IsAddress(address) || player > 4)
        return {};
    // 49-byte Nintendo output report 0x01 with neutral rumble, subcommand
    // 0x30 (set player LEDs). The low four bits select individual LEDs.
    std::array<unsigned, 49> report{};
    report[0] = 0x01;
    report[1] = seq & 0x0f;
    report[3] = report[7] = 0x01;
    report[4] = report[5] = report[8] = report[9] = 0x40;
    report[10] = 0x30;
    report[11] = player ? 1u << (player - 1) : 0;
    std::string payload = "{\"address\":\"" + address + "\",\"reportData\":[";
    for (std::size_t i = 0; i < report.size(); ++i) {
        if (i)
            payload += ',';
        payload += std::to_string(report[i]);
    }
    return payload + "]}";
}

void Update(const std::vector<Pad> &pads)
{
    // Forget disconnected instances; a reconnection has a new SDL instance ID.
    for (auto it = requested.begin(); it != requested.end();) {
        const auto connected = std::find_if(pads.begin(), pads.end(), [&](const Pad &pad) {
            return pad.instance == it->first;
        });
        if (connected == pads.end())
            it = requested.erase(it);
        else
            ++it;
    }
    if (Busy() || access(kLuna, X_OK) != 0)
        return;

    std::string devices;
    bool read = false;
    for (const Pad &pad : pads) {
        const auto previous = requested.find(pad.instance);
        if (pad.player > 4 || (previous == requested.end() && pad.player == 0) ||
            (previous != requested.end() && previous->second.player == pad.player))
            continue;

        if (!read) {
            std::ifstream in("/proc/bus/input/devices");
            devices.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            read = true;
        }
        const std::string address = Detail::FindAddress(devices, pad.path);
        if (address.empty())
            continue;
        const std::string payload = Detail::BuildPayload(address, pad.player, sequence++);
        if (payload.empty())
            continue;

        // Best effort: a missing/denied service or unpatched firmware must
        // never affect game input. Do not retry the same state every frame.
        requested[pad.instance] = { address, pad.player };
        if (Send(payload))
            return; // one child at a time; the next update sees remaining changes
    }
}

void Stop()
{
    if (child >= 0) {
        kill(child, SIGKILL);
        int status = 0;
        while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
        child = -1;
    }
    requested.clear();
}
}
