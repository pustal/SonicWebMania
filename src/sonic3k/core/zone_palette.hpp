// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_zone_palette {

struct PaletteCopy {
    std::uint8_t source_bank = 0, source_index = 0, count = 0;   // to bank 0 from index 0
};

inline bool player_palette(std::int32_t stage_kind, PaletteCopy& copy) {
    switch (static_cast<std::uint32_t>(stage_kind)) {
    case 0: case 1: copy = {7, 0x00, 0x40}; return true;
    case 2: copy = {7, 0x40, 0x40}; return true;
    case 3: copy = {6, 0x00, 0x80}; return true;
    case 4: case 5: copy = {7, 0x80, 0x60}; return true;
    default: return false;
    }
}

}  // namespace s3k_zone_palette
