// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_climb.hpp"

namespace s3k_invincible_stars {

using s3k_player::Hitbox;

struct StarsEntity {
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    std::int32_t player_slot = 0;
    std::int32_t x0 = 0, y0 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0, x3 = 0, y3 = 0, x4 = 0, y4 = 0, x5 = 0, y5 = 0, x6 = 0, y6 = 0, x7 = 0, y7 = 0;
    std::int32_t lead_angle = 0;
    std::int32_t angle = 0;
    std::int32_t counter12 = 0;
    std::int32_t counter10 = 0;
    std::int32_t shift = 0;
    std::int32_t frame0 = 0;
    std::int32_t frame1 = 0;
    std::int32_t frame2 = 0;
    std::int32_t frame3 = 0;
};

/** What the stars read of their player. */
struct StarsPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int32_t invincibility = 0;
    std::int32_t field_1e4 = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t super_state = 0;
};

struct StarsContext {
    bool in_editor = false;
    bool competition = false;
    bool reload = false;
    std::int32_t ring_style = 4;
    std::uint16_t frames = 0xffff;             // static +4
    Hitbox no_hitbox{};                        // scene +8: the hitbox without the player's
};

namespace detail {
inline std::int32_t shl(std::int32_t v, std::int32_t s) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<(s&31));
}
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
}  // namespace detail

template <class Engine>
inline void create(StarsEntity& e, const StarsPlayer* player, const StarsContext& c, Engine& engine) {
    if (c.in_editor) return;
    if (player==nullptr) {
        engine.reset_self();
        return;
    }
    e.active = 2;
    e.visible = 1;
    e.player_slot = engine.slot_of(*player);
    e.x0 = e.x1 = e.x2 = e.x3 = e.x4 = e.x5 = e.x6 = e.x7 = player->x;
    e.y0 = e.y1 = e.y2 = e.y3 = e.y4 = e.y5 = e.y6 = e.y7 = player->y;
    e.draw_fx = 1;
    e.lead_angle = 0xb4;
    e.angle = 0;
    e.ink = c.competition ? 3 : 2;
    e.alpha = 0xff;
    for (int i = 0; i<4; ++i) engine.set_animation(e, i, c.frames, static_cast<std::uint16_t>(i), true, 0);
}

template <class Engine>
inline void update(StarsEntity& e, const StarsContext& c, Engine& engine) {
    using detail::add;
    if (c.reload) {
        e.visible = 1;
        e.ink = c.competition ? 3 : 2;
        e.alpha = 0xff;
        engine.set_animation(e, 0, c.frames, 0, true, e.frame0);
        engine.set_animation(e, 1, c.frames, 1, true, e.frame1);
        engine.set_animation(e, 2, c.frames, 2, true, e.frame2);
        engine.set_animation(e, 3, c.frames, 3, true, e.frame3);
    }
    for (int i = 0; i<4; ++i) engine.process_animation(e, i);
    const StarsPlayer& p = engine.player(static_cast<std::uint16_t>(e.player_slot));
    e.counter12 = (e.counter12+1)%12;
    e.counter10 = (e.counter10+1)%10;
    e.x7 = e.x6, e.y7 = e.y6;
    e.x6 = e.x5, e.y6 = e.y5;
    e.x5 = e.x4, e.y5 = e.y4;
    e.x4 = e.x3, e.y4 = e.y3;
    e.x3 = e.x2, e.y3 = e.y2;
    e.x2 = e.x1, e.y2 = e.y1;
    e.x1 = e.x0, e.y1 = e.y0;
    e.x0 = p.x, e.y0 = p.y;
    const Hitbox* h = engine.hitbox(p);
    if (h==nullptr) h = &c.no_hitbox;
    const std::int32_t w = h->left+h->right, t = h->top+h->bottom;
    e.x0 = add(e.x0, detail::shl((p.direction&1) ? -w : w, 15));
    e.y0 = add(e.y0, detail::shl(((p.direction&2)&&p.field_1e4!=1) ? -t : t, 15));
    if (p.direction&0xfd) {
        e.lead_angle = add(e.lead_angle, -0x90);
        e.angle = add(e.angle, -0x10);
    } else {
        e.lead_angle = add(e.lead_angle, 0x90);
        e.angle = add(e.angle, 0x10);
    }
    e.angle &= 0x1ff;
    e.lead_angle &= 0x1ff;
    if (p.invincibility<0x20) {
        e.alpha = detail::shl(p.invincibility, 3);
        if (p.invincibility==0) e.active = 0;
    }
    e.draw_group = p.draw_group;
    e.visible = p.visible;
    e.shift = 11;
    if (p.super_state==2) e.active = 0;
}

template <class Engine>
inline void draw(StarsEntity& e, Engine& engine) {
    const StarsPlayer& p = engine.player(static_cast<std::uint16_t>(e.player_slot));
    if (p.field_1e8==0) {
        e.draw_fx = static_cast<std::uint8_t>((e.draw_fx&~4)|(p.draw_fx&4));
        e.scale_x = p.scale_x;
        e.scale_y = p.scale_y;
    } else {
        e.draw_fx |= 4;
        e.scale_x = 0x100;
        e.scale_y = 0x100;
    }
    auto star = [&](int which, std::int32_t x, std::int32_t y, std::int32_t angle) {
        const std::int32_t sx = detail::add(detail::shl(engine.cos512(angle), e.shift), x);
        const std::int32_t sy = detail::add(detail::shl(engine.sin512(angle), e.shift), y);
        engine.draw_sprite(e, which, sx, sy);
    };
    star(3, e.x7, e.y7, detail::add(e.angle, 0x74));
    star(3, e.x7, e.y7, detail::add(e.angle, 0x174));
    star(2, e.x5, e.y5, e.angle);
    star(2, e.x5, e.y5, detail::add(e.angle, 0x100));
    star(1, e.x3, e.y3, detail::add(e.angle, 0xa8));
    star(1, e.x3, e.y3, detail::add(e.angle, 0x1a8));
    star(0, e.x0, e.y0, e.lead_angle);
    star(0, e.x0, e.y0, detail::add(e.lead_angle, 0x100));
}

/** StageLoad. Engine: load_frames(path) (scope 2). Ring styles over 5 keep the sprites. */
template <class Engine>
inline std::uint16_t stage_load(std::int32_t ring_style, std::uint16_t frames, Engine& engine) {
    switch (ring_style) {
    case 0: case 1: return engine.load_frames("S1_Global/Invincible.bin");
    case 2: return engine.load_frames("S2_Global/Invincible.bin");
    case 3: return engine.load_frames("Global/Invincible.bin");
    case 4: case 5: return engine.load_frames("3K_Global/Invincible.bin");
    default: return frames;
    }
}

}  // namespace s3k_invincible_stars
