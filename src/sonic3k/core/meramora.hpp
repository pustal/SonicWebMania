// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_meramora {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateBegin = 0x281190, kStateNormal = 0x2812c0;
constexpr int kParts = 7;

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};
constexpr Box kHitbox{-8, -8, 8, 8};

struct Point {
    std::int32_t x = 0, y = 0;
};

struct MeramoraEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t start_x = 0, start_y = 0;
    Point part[kParts];
    Point vel[kParts];
    std::int32_t part_direction[kParts] = {};
    std::int32_t angle[kParts] = {};
    std::int32_t left = 0, right = 0;
};

struct MeramoraContext {
    bool in_editor = false;
    std::uint8_t draw_group = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t a, int n) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<n); }
}  // namespace detail

template <class Engine>
inline void start(MeramoraEntity& e, Engine& engine) {
    for (int i = 0; i<kParts; ++i) {
        e.part[i] = {e.x, e.y};
        e.vel[i] = {0, 0};
        e.part_direction[i] = e.direction;
        e.angle[i] = 0;
    }
    const bool right = e.direction!=0;
    e.left = detail::add(e.x, right ? -0x3c0000 : -0xbc0000);
    e.right = detail::add(e.x, right ? 0xbc0000 : 0x3c0000);
    e.timer = 0;
    for (int i = 0; i<3; ++i) engine.extra_animator(e, i, 8, 14-4*i);
    e.vel[0].x = right ? 0x10000 : -0x10000;
    e.active = 4;
    state_set(e.state, kStateBegin, 0);
}

template <class Engine>
inline void create(MeramoraEntity& e, const MeramoraContext& c, Engine& engine) {
    if (c.in_editor) return;
    e.visible = 1;
    e.draw_group = c.draw_group;
    e.draw_fx = 1;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.start_x = e.x;
    e.start_y = e.y;
    constexpr int animation[10] = {0, 1, 1, 1, 2, 3, 3, 4, 4, 4};
    for (int i = 0; i<10; ++i) engine.set_animation(e, i, animation[i], i<4 ? 6 : 0);
    start(e, engine);
}

template <class Engine>
inline void move_part(MeramoraEntity& e, int i, Engine& engine) {
    engine.process_animation(e, i);
    Point& at = e.part[i];
    std::int32_t& vel = e.vel[i].x;
    std::int32_t& direction = e.part_direction[i];
    std::int32_t& angle = e.angle[i];
    at.x = detail::add(at.x, vel);
    if (direction==0 ? at.x<=detail::add(e.left, 0x80000) : at.x>=detail::add(e.right, -0x80000)) {
        direction ^= 1;
        engine.restart_animation(e, i);
    }
    if (vel>0 ? at.x>=e.right : at.x<=e.left) {
        vel = detail::add(0, -vel);
        angle = 0xa00;
    }
    if (vel==0) return;
    int shift = 8;
    if (angle<0x800) {
        angle += 0x11;
    } else {
        angle = detail::add(angle, 8);
        shift = 10;
    }
    at.y = detail::add(detail::shl(engine.sin1024(angle), shift), e.start_y);
    angle %= 0xc00;
}

/** State_Normal. Engine as for move_part, and: for_each_player(f) with f(player) false to stop,
 * badnik_touch(p, e, box), badnik_break(p, e), touch(p, e, box),
 * hit(p, e); create_piece(e, part, x, y, direction) (the part's Debris); reset(e) (ResetEntity, then active
 * 0xff). Returns false once it is broken. */
template <class Engine>
inline bool state_normal(MeramoraEntity& e, Engine& engine) {
    for (int i = 0; i<kParts; ++i) move_part(e, i, engine);
    for (int i = 0; i<3; ++i) engine.process_animation(e, kParts+i);
    bool broken = false;
    engine.for_each_player([&](auto& p) {
        e.x = e.part[0].x;
        e.y = e.part[0].y;
        if (engine.badnik_touch(p, e, kHitbox)&&engine.badnik_break(p, e)) {
            for (int i = 1; i<kParts; ++i)
                engine.create_piece(e, i, e.part[i].x, e.part[i].y, static_cast<std::uint8_t>(e.part_direction[0]));
            engine.reset(e);
            broken = true;
            return false;
        }
        for (int i = 1; i<kParts; ++i) {
            e.x = e.part[i].x;
            e.y = e.part[i].y;
            if (engine.touch(p, e, kHitbox)) engine.hit(p, e);
        }
        return true;
    });
    if (broken) return false;
    e.x = e.part[0].x;
    e.y = e.part[0].y;
    return true;
}

/** State_Begin. */
template <class Engine>
inline bool state_begin(MeramoraEntity& e, Engine& engine) {
    constexpr int when[kParts] = {0, 12, 24, 36, 48, 56, 64};
    e.timer = detail::add(e.timer, 1);
    for (int i = 1; i<kParts; ++i) {
        if (e.timer!=when[i]) continue;
        e.vel[i].x = e.direction!=0 ? 0x10000 : -0x10000;
        if (i==kParts-1) {
            e.timer = 0;
            state_set(e.state, kStateNormal, 0);
        }
        break;
    }
    return state_normal(e, engine);
}

template <class Engine>
inline void update(MeramoraEntity& e, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    bool alive = true;
    if (e.state.callback==kStateBegin) alive = state_begin(e, engine);
    else if (e.state.callback==kStateNormal) alive = state_normal(e, engine);
    if (!alive||engine.on_screen(e)||engine.start_on_screen(e)) return;
    e.x = e.start_x;
    e.y = e.start_y;
    start(e, engine);
}

/** Draw. Engine: draw(e, animator, x, y) with the entity's direction. */
template <class Engine>
inline void draw(MeramoraEntity& e, Engine& engine) {
    const std::uint8_t direction = e.direction;
    auto part = [&](int animator, int i) {
        e.direction = static_cast<std::uint8_t>(e.part_direction[i]);
        engine.draw(e, animator, e.part[i].x, e.part[i].y);
    };
    for (int i = kParts-1; i>=0; --i) part(i, i);
    for (int i = 3; i>0; --i) part(kParts+i-1, i);
    e.direction = direction;
}

}  // namespace s3k_meramora
