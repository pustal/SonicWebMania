// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_cyclone {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x27d020, kStateMove = 0x27d0d0, kStateHuff = 0x27d2a0,
                        kStateCharge = 0x27ce60, kStateFall = 0x27cf00;
constexpr std::uint64_t kTurnSkid = 0x27cb70, kTurnTurn = 0x27d380, kTurnCharge = 0x27ccc0;   // the second slot's

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct CycloneEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    StateSlot turn;
    std::int32_t field_80 = 0;
    std::int32_t timer = 0;
    std::int32_t facing = 0;
    std::int32_t moving = 0;
    std::int32_t dust = 0;
    std::int32_t accel = 0;
    std::int32_t top_speed = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::uint8_t start_dir = 0;
};

struct CycloneStatic {
    std::uint16_t class_id = 0;
    Hitbox hitbox;
    std::uint16_t frames = 0;
    std::uint16_t sfx_huff = 0;
};

struct CycloneContext {
    std::uint8_t collision_layers = 0;
    std::uint16_t fg_low = 0, fg_high = 0;
    std::uint8_t zone_25e = 0;
    std::int32_t zone_190 = 0;
    std::int32_t mode_3510 = 0;
};

constexpr int kBody = 0, kDust = 1;

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t neg(std::int32_t a) { return static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(a)); }
inline std::int32_t dist(std::int32_t a, std::int32_t b) {
    const std::int32_t d = add(a, neg(b));
    return d>=0 ? d : add(b, neg(a));
}
}  // namespace detail

/** Create. Engine: set_animation(e, frames, which, anim, force, frame). */
template <class Engine>
inline void create(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    e.visible = 1;
    e.draw_group = c.zone_25e;
    e.active = 4;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.start_x = e.x;
    e.start_y = e.y;
    e.start_dir = e.direction;
    e.draw_fx |= 1;
    engine.set_animation(e, s.frames, kBody, 0, true, 0);
    engine.set_animation(e, s.frames, kDust, 2, true, 0);
    state_set(e.state, kStateInit);
}

/** the skid: animation 1, faces back, its acceleration and top speed turned. */
template <class Engine>
inline void skid(CycloneEntity& e, const CycloneStatic& s, Engine& engine) {
    engine.set_animation(e, s.frames, kBody, 1, true, 0);
    e.facing ^= 1;
    state_set(e.turn, kTurnTurn);
    e.accel = detail::neg(e.accel);
    e.top_speed = detail::neg(e.top_speed);
}

/** the turn: moves and looks the other way, no dust, animation 0. */
template <class Engine>
inline void turn(CycloneEntity& e, const CycloneStatic& s, Engine& engine) {
    e.moving ^= 1;
    e.direction ^= 1;
    e.dust = 0;
    engine.set_animation(e, s.frames, kBody, 0, true, 0);
    state_set(e.turn, kTurnSkid);
}

/** the charge's start: 4 px a frame its way. */
inline void charge_start(CycloneEntity& e) {
    e.vel_x = e.moving!=0 ? 0x40000 : -0x40000;
    e.dust = 0;
    state_set(e.state, kStateCharge);
    state_set(e.turn, kTurnSkid);
}

/** The second state slot's runner. */
template <class Engine>
inline void run_turn(CycloneEntity& e, const CycloneStatic& s, Engine& engine) {
    if (e.turn.timer!=0) --e.turn.timer;
    switch (e.turn.callback) {
        case 0: break;
        case kTurnSkid: skid(e, s, engine); break;
        case kTurnTurn: turn(e, s, engine); break;
        case kTurnCharge: charge_start(e); break;
        default: engine.run_state(e.turn.callback); break;
    }
}

/** A slope's angle under the front: over 0x10 (or under 0xf1) against the way it moves turns it (0). */
inline bool slope(CycloneEntity& e, std::uint8_t angle) {
    e.angle = angle;
    if (angle<0x80) {
        if (angle<0x10||e.vel_x>=0) return true;
    } else {
        if (angle>0xf0||e.vel_x<=0) return true;
    }
    e.top_speed = detail::neg(e.top_speed);
    e.accel = detail::neg(e.accel);
    return false;
}

/** whether it may go on (0: turn back). Engine: tile_grip(e, layers, mode, plane, xo, yo, tolerance),
 * tile_collision(e, layers, mode, plane, xo, yo, set_pos), get_tile(layer, tx, ty), tile_angle(tile, plane, mode). */
template <class Engine>
inline bool ground(CycloneEntity& e, const CycloneContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t x = e.x, y = e.y;
    const std::int32_t ahead = e.moving==0 ? -0x40000 : 0x40000;
    int found = engine.tile_grip(e, c.collision_layers, 0, 0, ahead, 0xf0000, 8);
    if (found==0) {
        if (engine.tile_collision(e, c.collision_layers, e.moving==0 ? 3 : 1, 0, ahead, 0xe0000, true)==1) return false;
    }
    e.y = y;
    e.x = x;
    if (found!=0) {
        engine.tile_grip(e, c.collision_layers, 0, 0, 0, 0xf0000, 8);
    } else {
        if (engine.tile_grip(e, c.collision_layers, 0, 0, 0, 0xf0000, 8)==1) return false;
        state_set(e.state, kStateFall);
    }
    const std::int32_t tx = add(ahead, e.x)>>20, ty = add(e.y, 0x130000)>>20;
    std::uint16_t tile = engine.get_tile(c.fg_high, tx, ty);
    if ((tile&0xfff)!=0xfff) return slope(e, engine.tile_angle(tile, 0, 0));
    tile = engine.get_tile(c.fg_low, tx, ty);
    if ((tile&0xfff)==0xfff) return true;
    return slope(e, engine.tile_angle(tile, 0, 0));
}

/** each player touching it (Player_CheckBadnikTouch) breaks it (Player_CheckBadnikBreak, destroy 1).
 * Engine: for_each_player(f), badnik_touch(p, e, hitbox), badnik_break(p, e, destroy). */
template <class Engine>
inline void check_players(CycloneEntity& e, const CycloneStatic& s, Engine& engine) {
    engine.for_each_player([&](auto& p) {
        if (engine.badnik_touch(p, e, s.hitbox)==1) engine.badnik_break(p, e, 1);
    });
}

template <class Engine>
inline void check_off_screen(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    if (engine.on_screen(e)) return;
    if (engine.pos_on_screen(e.start_x, e.start_y, e.update_range_x, e.update_range_y)) return;
    e.x = e.start_x;
    e.y = e.start_y;
    e.direction = e.start_dir;
    create(e, s, c, engine);
}

/** The end of the states: both animations, the players, off screen. */
template <class Engine>
inline void finish(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    engine.process_animation(e, kBody);
    engine.process_animation(e, kDust);
    check_players(e, s, engine);
    check_off_screen(e, s, c, engine);
}

/** The dust with the huff's sound, once (only heard on screen). */
template <class Engine>
inline void huff(CycloneEntity& e, const CycloneStatic& s, Engine& engine) {
    e.dust = 1;
    if (e.on_screen) engine.play_sfx(s.sfx_huff);
}

template <class Engine>
inline auto nearest_player(const CycloneEntity& e, Engine& engine) {
    using namespace detail;
    auto best = engine.player_position(0);
    std::int32_t least = 0x7fffffff;
    engine.for_each_player([&](const auto& p) {
        const std::int32_t d = add(dist(p.x, e.x), dist(p.y, e.y));
        if (d<least) {
            best.x = p.x;
            best.y = p.y;
            least = d;
        }
    });
    return best;
}

/** State_Move. */
template <class Engine>
inline void state_move(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    using namespace detail;
    const auto p = nearest_player(e, engine);
    if (!ground(e, c, engine)) {
        e.facing = e.moving^1;
        e.vel_x = 0;
        turn(e, s, engine);
        finish(e, s, c, engine);
        return;
    }
    if (dist(p.y, e.y)<=0x200000&&dist(p.x, e.x)<=0x600000&&e.facing==e.moving&&
        (p.x>e.x ? 1 : 0)==e.facing&&e.dust==0) {
        state_set(e.state, kStateHuff);
        e.vel_x = 0;
        e.timer = 0x20;
        state_set(e.turn, kTurnCharge);
        huff(e, s, engine);
        finish(e, s, c, engine);
        return;
    }
    if (e.state.callback==kStateMove) {
        e.vel_x = add(e.vel_x, e.accel);
        e.x = add(e.x, e.vel_x);
        if (e.vel_x==0||(e.facing==0 ? e.vel_x<=e.top_speed : e.vel_x>=e.top_speed)) run_turn(e, s, engine);
    }
    if (e.moving==0) {
        if (e.facing==1&&e.vel_x>-0x28000&&e.dust==0) huff(e, s, engine);
    } else {
        if (e.facing==0&&e.vel_x<0x28000&&e.dust==0) huff(e, s, engine);
    }
    finish(e, s, c, engine);
}

/** State_Init. */
template <class Engine>
inline void state_init(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    e.active = 2;
    state_set(e.turn, kTurnSkid);
    e.moving = e.start_dir;
    e.facing = e.start_dir;
    e.accel = e.direction!=0 ? 0x1000 : -0x1000;
    e.top_speed = e.direction!=0 ? 0x30000 : -0x30000;
    e.field_80 = 0;
    e.timer = 0;
    e.dust = 0;
    e.vel_x = 0;
    state_set(e.state, kStateMove);
    state_move(e, s, c, engine);
}

/** State_Huff: the dust; after the timer the second slot (the charge). */
template <class Engine>
inline void state_huff(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    engine.process_animation(e, kDust);
    e.timer = detail::add(e.timer, -1);
    if (e.timer<=0) run_turn(e, s, engine);
    check_players(e, s, engine);
    check_off_screen(e, s, c, engine);
}

/** State_Charge: until an edge or a wall, then it turns and runs on. */
template <class Engine>
inline void state_charge(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    e.x = detail::add(e.x, e.vel_x);
    if (!ground(e, c, engine)) {
        e.facing = e.moving^1;
        e.vel_x = 0;
        turn(e, s, engine);
        state_set(e.state, kStateMove);
    }
    finish(e, s, c, engine);
}

/** State_Fall: by 0x3800 until it grips the floor 16 px down; it lands with a huff and runs on. */
template <class Engine>
inline void state_fall(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    using namespace detail;
    engine.process_animation(e, kDust);
    e.x = add(e.x, e.vel_x);
    e.y = add(e.y, e.vel_y);
    e.vel_y = add(e.vel_y, 0x3800);
    if (engine.tile_grip(e, c.collision_layers, 0, 0, 0, 0x100000, 8)==1) {
        e.vel_y = 0;
        engine.set_animation(e, s.frames, kBody, 0, true, 0);
        huff(e, s, engine);
        state_set(e.state, kStateMove);
        state_move(e, s, c, engine);
        return;
    }
    check_players(e, s, engine);
    check_off_screen(e, s, c, engine);
}

template <class Engine>
inline void update(CycloneEntity& e, const CycloneStatic& s, const CycloneContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateInit: state_init(e, s, c, engine); break;
        case kStateMove: state_move(e, s, c, engine); break;
        case kStateHuff: state_huff(e, s, c, engine); break;
        case kStateCharge: state_charge(e, s, c, engine); break;
        case kStateFall: state_fall(e, s, c, engine); break;
        default: engine.run_state(e.state.callback); break;
    }
    if (c.mode_3510==4&&e.x<c.zone_190) engine.reset(e);
}

/** Draw. Engine: draw_sprite(e, which, has_pos, x, y). */
template <class Engine>
inline void draw(const CycloneEntity& e, Engine& engine) {
    if (e.dust==1) {
        std::int32_t x = e.x;
        if (e.state.callback==kStateMove) x = detail::add(x, e.moving==0 ? -0xd0000 : 0xd0000);
        engine.draw_sprite(e, kDust, true, x, e.y);
    }
    engine.draw_sprite(e, kBody, false, 0, 0);
}

/** the static's initial values: cleared, no frames and no sound (0xffff). */
inline void static_init(CycloneStatic& s) {
    s = CycloneStatic{};
    s.frames = 0xffff;
    s.sfx_huff = 0xffff;
}

/** StageLoad. Engine: load_zone_frames(name) (the zone's folder, stage scope), get_sfx(path),
 * debug_add(class), badnik_class(class, hyper2, hyper3, trackable). */
template <class Engine>
inline void stage_load(CycloneStatic& s, Engine& engine) {
    s.frames = engine.load_zone_frames("Cyclone");
    s.hitbox = Hitbox{-14, -9, 23, 15};
    s.sfx_huff = engine.get_sfx("Stage/Huff.wav");
    engine.debug_add(s.class_id);
    engine.badnik_class(s.class_id, 1, 1, 1);
}

}  // namespace s3k_cyclone
