// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_three_path {

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct ThreePathEntity {
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int16_t left = 0;
    std::int16_t top = 0;
    std::int16_t right = 0;
    std::int16_t bottom = 0;
};

struct ThreePathPlayer {
    std::int32_t on_ground = 0;
    std::int32_t field_cc = 0;
};

/** Create. */
inline void create(ThreePathEntity& e) {
    e.active = 2;
    e.visible = 1;
    e.update_range_x = e.update_range_y = 0x800000;
    e.draw_group = 1;
    e.left = -16, e.top = -96, e.right = 16, e.bottom = 96;
}

/** Update. Engine: for_each_player(f) (the active players), touch(p, box). */
template <class Engine>
inline void update(ThreePathEntity& e, std::uint8_t stage_value, Engine& engine) {
    engine.for_each_player([&](ThreePathPlayer& p) {
        if (!engine.touch(p, Box{e.left, e.top, e.right, e.bottom})||p.on_ground==0) {
            p.field_cc = stage_value;
            return;
        }
        if (engine.touch(p, Box{e.left, static_cast<std::int16_t>(e.bottom-16), e.right, e.bottom})) p.field_cc = 0;
    });
}

}  // namespace s3k_three_path
