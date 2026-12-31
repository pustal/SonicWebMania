// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_player_sprites {

/** The Player static offsets the sets are stored at. */
enum : std::uint16_t {
    kSonic = 0x123c, kSuperSonic = 0x123e, kTails = 0x1240, kTailSprite = 0x1242, kKnuckles = 0x1244, kAmy = 0x1246
};

struct SpriteLoad {
    const char* path = nullptr;    // for LoadSpriteAnimation, scope 2
    std::uint16_t static_offset = 0;
};

struct SpriteLoads {
    SpriteLoad loads[3];
    int count = 0;
    bool set_36c = false;
    std::int32_t value_36c = 0;
    void add(const char* path, std::uint16_t offset) { loads[count++] = {path, offset}; }
};

inline SpriteLoads player_sprites(std::int32_t stage_kind, std::int32_t character) {
    SpriteLoads s;
    const std::uint32_t kind = static_cast<std::uint32_t>(stage_kind);
    if (kind>6) return s;
    s.set_36c = true;
    if (kind==3) {
        s.value_36c = 1;
        if (character==2) {
            s.add("SM_Players/Tails.bin", kTails);
            s.add("SM_Players/TailSprite.bin", kTailSprite);
        } else if (character==4) {
            s.add("SM_Players/Knux.bin", kKnuckles);
        } else {
            if (character==8) s.add("SM_Players/Amy.bin", kAmy);
            s.add("SM_Players/Sonic.bin", kSonic);
            s.add("SM_Players/SuperSonic.bin", kSuperSonic);
        }
        return s;
    }
    if (character==4) {
        s.add("3K_Players/Knux.bin", kKnuckles);
    } else if (character==8) {
        s.add("3K_Players/Amy.bin", kAmy);
    } else if (character==2) {
        if (kind>=4) {
            s.add("3K_Players/Tails.bin", kTails);
            s.add("3K_Players/TailSprite.bin", kTailSprite);
        } else {
            s.add("S2_Players/Tails.bin", kTails);
            s.add("S2_Players/TailSprite.bin", kTailSprite);
        }
    } else if (kind>=4) {
        s.add("3K_Players/Sonic.bin", kSonic);
        s.add("3K_Players/SuperSonic.bin", kSuperSonic);
    } else if (kind==2) {
        s.add("S2_Players/Sonic.bin", kSonic);
        s.add("S2_Players/SuperSonic.bin", kSuperSonic);
    } else {
        s.add("S1_Players/Sonic.bin", kSonic);
        s.add("S1_Players/SuperSonic.bin", kSuperSonic);
    }
    return s;
}

}  // namespace s3k_player_sprites
