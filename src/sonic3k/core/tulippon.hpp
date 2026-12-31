// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_tulippon {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x289000, kStateIdle = 0x288f50, kStateShoot = 0x288dc0,
                        kStateBall = 0x2892d0;

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct TulipponEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t interaction = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    std::int32_t timer = 0;
};

struct TulipponStatic {
    std::uint16_t class_id = 0;
    Hitbox hitbox;
    Hitbox hitbox_ball;
    std::uint16_t frames = 0;
    std::uint16_t sfx_shot = 0;
};

struct TulipponContext {
    std::uint8_t zone_25e = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
}  // namespace detail

/** Create; a ball with data. Engine: set_animation(e, frames, anim, force, frame). */
template <class Engine>
inline void create(TulipponEntity& e, bool ball, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    e.visible = 1;
    e.draw_group = static_cast<std::uint8_t>(c.zone_25e+1);
    e.active = 4;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.draw_fx |= 1;
    if (!ball) {
        engine.set_animation(e, s.frames, 0, true, 0);
        state_set(e.state, kStateInit);
    } else {
        --e.draw_group;
        engine.set_animation(e, s.frames, 2, true, 0);
        state_set(e.state, kStateBall);
    }
}

/** each player touching the flower (Player_CheckBadnikTouch) breaks it (Player_CheckBadnikBreak,
 * destroy 1). Engine: for_each_player(f), badnik_touch(p, e, hitbox), badnik_break(p, e, destroy). */
template <class Engine>
inline void check_players(TulipponEntity& e, const TulipponStatic& s, Engine& engine) {
    engine.for_each_player([&](auto& p) {
        if (engine.badnik_touch(p, e, s.hitbox)==1) engine.badnik_break(p, e, 1);
    });
}

template <class Engine>
inline void finish(TulipponEntity& e, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    engine.process_animation(e);
    check_players(e, s, engine);
    if (engine.on_screen(e)==0) create(e, false, s, c, engine);
}

/** A ball, 1 px left of and 22 px above the flower. Engine: create_ball(cls, x, y) (CreateEntity with data 1, which
 * runs Create), play_sfx(sfx). */
template <class Engine>
inline void shoot(TulipponEntity& e, const TulipponStatic& s, std::int32_t vel_x, Engine& engine) {
    TulipponEntity& b = engine.create_ball(s.class_id, detail::add(e.x, -0x10000), detail::add(e.y, -0x160000));
    b.vel_x = vel_x;
    b.vel_y = -0x50000;
    engine.play_sfx(s.sfx_shot);
}

/** State_Idle. */
template <class Engine>
inline void state_idle(TulipponEntity& e, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    if (e.on_screen!=0) {
        e.timer = detail::add(e.timer, 1);
        if (e.timer>=0x3c) {
            e.timer = 0;
            engine.set_animation(e, s.frames, 1, true, 0);
            state_set(e.state, kStateShoot);
        }
    }
    finish(e, s, c, engine);
}

/** State_Init. */
template <class Engine>
inline void state_init(TulipponEntity& e, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    e.active = 2;
    e.timer = 0;
    state_set(e.state, kStateIdle);
    state_idle(e, s, c, engine);
}

/** State_Shoot. */
template <class Engine>
inline void state_shoot(TulipponEntity& e, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    const std::int32_t t = e.timer;
    e.timer = detail::add(t, 1);
    if (t==0xe) {
        shoot(e, s, -0x10000, engine);
    } else if (t==0x1d) {
        engine.set_animation(e, s.frames, 1, true, 0);
    } else if (t==0x2c) {
        shoot(e, s, 0x10000, engine);
    } else if (t==0x31) {
        e.timer = -0x3c;
        state_set(e.state, kStateIdle);
    }
    finish(e, s, c, engine);
}

template <class Engine>
inline void state_ball(TulipponEntity& e, const TulipponStatic& s, Engine& engine) {
    if (engine.on_screen(e)!=1) {
        engine.reset(e);
        return;
    }
    e.x = detail::add(e.x, e.vel_x);
    e.y = detail::add(e.y, e.vel_y);
    e.vel_y = detail::add(e.vel_y, 0x3800);
    engine.process_animation(e);
    engine.for_each_player([&](auto& p) {
        if (engine.player_touch(p, e, s.hitbox_ball)==1) engine.projectile_hurt(p, e);
    });
}

/** Update. */
template <class Engine>
inline void update(TulipponEntity& e, const TulipponStatic& s, const TulipponContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateInit: state_init(e, s, c, engine); break;
        case kStateIdle: state_idle(e, s, c, engine); break;
        case kStateShoot: state_shoot(e, s, c, engine); break;
        case kStateBall: state_ball(e, s, engine); break;
        default: engine.run_state(e.state.callback); break;
    }
}

/** Draw. Engine: draw_sprite(e). */
template <class Engine>
inline void draw(const TulipponEntity& e, Engine& engine) {
    engine.draw_sprite(e);
}

/** the static's initial values. */
inline void static_init(TulipponStatic& s) {
    s = TulipponStatic{};
    s.frames = 0xffff;
    s.sfx_shot = 0xffff;
}

/** StageLoad. Engine: load_zone_frames(name), get_sfx(path), debug_add(cls),
 * badnik_class(cls, a, b, c). */
template <class Engine>
inline void stage_load(TulipponStatic& s, Engine& engine) {
    s.frames = engine.load_zone_frames("Tulippon");
    s.hitbox = Hitbox{-12, -20, 12, 20};
    s.hitbox_ball = Hitbox{-4, -4, 4, 4};
    s.sfx_shot = engine.get_sfx("Stage/Shot.wav");
    engine.debug_add(s.class_id);
    engine.badnik_class(s.class_id, 1, 1, 1);
}

}  // namespace s3k_tulippon
