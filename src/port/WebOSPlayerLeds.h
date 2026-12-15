#ifndef SWM_WEBOS_PLAYER_LEDS_H
#define SWM_WEBOS_PLAYER_LEDS_H

#include <string>
#include <vector>

namespace swm::WebOSPlayerLeds
{
struct Pad {
    int instance;       // SDL instance ID, not a transient device index
    std::string path;   // /dev/input/jsN or /dev/input/eventN
    unsigned player;    // RSDK player 1..4; 0 means unassigned
};

// Called on the engine thread at a low rate. Never waits for a Luna reply.
void Update(const std::vector<Pad> &pads);
void Stop();

namespace Detail
{
// Only match the exact input handler of a Bluetooth 057e:2017 device.
std::string FindAddress(const std::string &devices, const std::string &path);
std::string BuildPayload(const std::string &address, unsigned player, unsigned sequence);
}
}
#endif
