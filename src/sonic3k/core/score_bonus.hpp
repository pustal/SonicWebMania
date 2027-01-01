// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_score_bonus {

struct ScoreBonusEntity {
    std::int32_t y = 0;
    std::int32_t vel_y = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int32_t timer = 0;
};

struct ScoreBonusContext {
    std::int32_t in_editor = 0;
    std::uint8_t zone_25e = 0;
    std::int32_t mode_3510 = 0;
    std::int32_t ring_style = 4;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
}  // namespace detail

/** Engine: set_animation(e, anim, force, frame). */
template <class Engine>
inline void create(ScoreBonusEntity& e, const ScoreBonusContext& c, Engine& engine) {
    engine.set_animation(e, 0, true, 0);
    if (c.in_editor==1) return;
    e.active = 2;
    e.visible = 1;
    e.draw_group = c.zone_25e;
    if (c.mode_3510==3) {
        e.draw_fx |= 1;
        e.direction = 1;
    }
    e.vel_y = -0x30000;
    e.timer = 0x18;
}

template <class Engine>
inline void update(ScoreBonusEntity& e, const ScoreBonusContext& c, Engine& engine) {
    if (c.ring_style==3) {
        e.y = detail::add(e.y, -0x20000);
        e.timer = detail::add(e.timer, -1);
        if (e.timer==0) engine.reset(e);
        return;
    }
    if (static_cast<std::uint32_t>(c.ring_style)-4u>2u) return;
    if (e.vel_y>0) {
        engine.reset(e);
        return;
    }
    e.y = detail::add(e.y, e.vel_y);
    e.vel_y = detail::add(e.vel_y, 0x1800);
}

/** the sprites by ring style (stage scope), or none. */
inline const char* sprites(std::int32_t ring_style) {
    switch (ring_style) {
        case 0: case 1: return "S1_Global/ScoreBonus.bin";
        case 2: return "S2_Global/ScoreBonus.bin";
        case 3: return "Global/ScoreBonus.bin";
        case 4: case 5: return "3K_Global/ScoreBonus.bin";
        default: return nullptr;
    }
}

}  // namespace s3k_score_bonus
