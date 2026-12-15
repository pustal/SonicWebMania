#include "WebOSPlayerLeds.h"
#include <cassert>
#include <string>

using namespace swm::WebOSPlayerLeds::Detail;
int main()
{
    const std::string devices =
        "I: Bus=0005 Vendor=057e Product=2017 Version=0001\n"
        "P: Phys=02:00:00:00:00:01\n"
        "U: Uniq=01:00:00:00:00:02\n"
        "H: Handlers=js5 event12\n\n"
        "I: Bus=0005 Vendor=057e Product=2017 Version=0001\n"
        "P: Phys=01:23:45:67:89:AB\n"
        "H: Handlers=js50 event13\n\n"
        "I: Bus=0003 Vendor=057e Product=2017 Version=0001\n"
        "P: Phys=11:22:33:44:55:66\n"
        "H: Handlers=js6 event14\n";
    assert(FindAddress(devices, "/dev/input/js5") == "02:00:00:00:00:01");
    assert(FindAddress(devices, "/dev/input/event13") == "01:23:45:67:89:ab");
    assert(FindAddress(devices, "/dev/input/js50") == "01:23:45:67:89:ab");
    assert(FindAddress(devices, "/dev/input/js6").empty());
    assert(FindAddress(devices, "/dev/input/js1").empty());
    assert(FindAddress(devices, "/dev/hidraw1").empty());
    const std::string address = "02:00:00:00:00:01";
    for (unsigned player = 0; player <= 4; ++player) {
        const std::string prefix = "{\"address\":\"" + address + "\",\"reportData\":[1,9,0,1,64,64,0,1,64,64,48,"
                                   + std::to_string(player ? 1u << (player - 1) : 0);
        std::string expected = prefix;
        for (int i = 0; i < 37; ++i)
            expected += ",0";
        assert(BuildPayload(address, player, 25) == expected + "]}");
    }
    assert(BuildPayload(address, 5, 0).empty());
    assert(BuildPayload("not a MAC", 1, 0).empty());
}
