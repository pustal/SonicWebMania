// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "collapsing_platform.hpp"

namespace s3k_breakable_wall {

using s3k_collapsing_platform::Hitbox;
using s3k_collapsing_platform::PieceEntity;
using s3k_player::StateSlot;
using s3k_player::state_run;
using s3k_player::state_set;

constexpr std::uint64_t kStateWall = 0x18ce70, kDrawWall = 0x18c8e0, kStateFloor = 0x18cb80, kDrawFloor = 0x18c5f0,
                        kStateBurrow = 0x18c110, kStateBurrowUp = 0x18c140, kStateCeiling = 0x18c2f0,
                        kStateCork = 0x18c320, kDrawCork = 0x18c350;
constexpr std::uint64_t kHammerDrop = 0x1e7c10;   // Player_State_MightyHammerDrop
constexpr std::uint64_t kGlideDrop = 0x1e8fc0;    // Player_State_GlideDrop
constexpr std::uint64_t kTubeRoll = 0x1ec680, kTubeAirRoll = 0x1ec590;   // Player_State_TubeRoll, TubeAirRoll
constexpr std::uint64_t kStateCorkPass = 0x1eba50;   // State_Roll, the player's state through a cork floor from below

struct WallEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t layers_broken = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw_state;
    std::uint8_t type = 0;
    std::int32_t only_knux = 0;
    std::int32_t only_mighty = 0;
    std::int32_t size_x = 0, size_y = 0;
    std::int32_t no_hammer = 0;
    std::uint16_t layer = 0;
    std::int32_t gravity = 0;
    Hitbox hitbox;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t wrap_flag = 0;
    std::uint8_t layer_group = 0;
    std::int32_t reverse_x = 0, reverse_y = 0;
    std::uint8_t repeat = 0;
    std::int8_t top_offset = 0;
};

/** The fields of a player the floor reads and writes. */
struct WallPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t collision_mode = 0;
    std::int8_t shield = 0;
    StateSlot state;
    StateSlot state_100;
    StateSlot state_110;
    std::uint16_t animation = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t player_id = 0;
    std::int32_t character = 0;
    std::int32_t field_1d8 = 0;
    std::int32_t field_1e0 = 0;
    std::int32_t super_state = 0;
    std::int32_t sidekick = 0;
    std::int32_t pushing = 0;
    std::int32_t jump_offset = 0;
    std::int32_t standing = 0;
    std::int32_t ability_speed = 0;
};

struct WallStatic {
    std::uint16_t class_id = 0;
    std::uint16_t frames = 0;
    std::uint16_t sfx = 0;
    std::uint16_t far_plane = 0;
    std::uint16_t scratch = 0;
    std::int32_t no_score = 0;
    std::int32_t floors = 0;
    std::int32_t kind = 0;
    std::int32_t zone_set = 0;
};

struct WallContext {
    std::uint8_t zone_25e = 0, zone_25f = 0, zone_261 = 0;          // the Zone's draw groups
    std::uint16_t zone_242 = 0, zone_244 = 0, zone_248 = 0;         // its FG Low, FG High and Platform layers
    std::int32_t zone_timer = 0;
    std::int32_t scene_4c3404 = 0;
    std::uint8_t debug_flag = 0;
    std::uint16_t shield_slot_base = 0;
    std::uint16_t sfx_roll = 0;
    bool has_wrap = false;                                           // a ScreenWrap static with an entity
    std::int32_t wrap_78 = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t v, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) << n);
}
// A 16-bit add to the whole-pixel half of a 16.16 value, as the original's word writes.
inline std::int32_t add_hi(std::int32_t v, int d) {
    const std::uint32_t u = static_cast<std::uint32_t>(v);
    return static_cast<std::int32_t>((u & 0xffff) | static_cast<std::uint32_t>(static_cast<std::uint16_t>((u >> 16)+d)) << 16);
}
// |a - b| as the original takes it: a - b, or b - a when that is negative.
inline std::int32_t dist(std::int32_t a, std::int32_t b) {
    const std::int32_t d = sub(a, b);
    return d<0 ? sub(b, a) : d;
}
}  // namespace detail

template <class Engine>
inline void create(WallEntity& e, const WallContext& c, Engine& eng) {
    using namespace detail;
    e.start_x = e.x;
    e.start_y = e.y;
    e.gravity = 0x3800;
    e.visible = 0;
    e.draw_fx |= 1;
    if (c.has_wrap&&e.y<=add(c.wrap_78/2, c.wrap_78)) e.wrap_flag = 1;
    e.active = 4;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    std::uint8_t group;
    if (e.layer==0) {
        e.layer = c.zone_242;
        group = c.zone_25e;
    } else if (e.layer==2) {
        e.layer = c.zone_248;
        group = static_cast<std::uint8_t>(c.zone_25f+1);
    } else {
        e.layer = c.zone_244;
        group = c.zone_25f;
    }
    e.layer_group = group;
    e.draw_group = e.wrap_flag!=0 ? eng.layer_draw_group(e.layer) : group;
    e.size_x = static_cast<std::int16_t>(static_cast<std::uint32_t>(e.size_x) >> 16);
    e.size_y = static_cast<std::int16_t>(static_cast<std::uint32_t>(e.size_y) >> 16);
    auto states = [&](std::uint64_t st, std::uint64_t draw) {
        state_set(e.state, st);
        state_set(e.draw_state, draw);
    };
    auto size = [&](std::int32_t w, std::int32_t h) {
        if (e.size_x!=0) return;
        e.size_x = w;
        if (h) e.size_y = h;
    };
    switch (e.type) {
        case 0: states(kStateWall, kDrawWall); size(2, 4); break;
        case 1: size(2, 2); states(kStateFloor, kDrawFloor); break;
        case 2:
        case 3: size(2, 0); states(kStateBurrow, kDrawFloor); break;
        case 4: size(2, 0); states(kStateBurrowUp, kDrawFloor); break;
        case 5: size(2, 2); states(kStateCeiling, kDrawFloor); break;
        case 6: size(2, 8); states(kStateCork, kDrawCork); break;
        default: break;
    }
    const std::uint16_t w = static_cast<std::uint16_t>(static_cast<std::uint16_t>(e.size_x) << 3);
    const std::uint16_t h = static_cast<std::uint16_t>(static_cast<std::uint16_t>(e.size_y) << 3);
    e.hitbox.right = static_cast<std::int16_t>(w);
    e.hitbox.left = static_cast<std::int16_t>(-w);
    e.hitbox.bottom = static_cast<std::int16_t>(h);
    e.hitbox.top = static_cast<std::int16_t>(static_cast<std::uint16_t>(e.top_offset)-h);
}

// a piece per tile, flung from the break point by mode (0 right, 1 left, 2 bottom, 3 top).
template <class Engine>
inline void make_pieces(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng, int mode) {
    using namespace detail;
    (void)c;
    const std::int32_t hw = shl(e.size_x, 19), hh = shl(e.size_y, 19);
    const std::int32_t sx0 = add(sub(e.start_x, hw), 0x80000), sy0 = add(sub(e.start_y, hh), 0x80000);
    const std::int32_t px0 = add(sub(e.x, hw), 0x80000), py0 = add(sub(e.y, hh), 0x80000);
    std::int32_t rx = e.x, ry = e.y;
    switch (mode) {
        case 0: rx = add(hw, e.x); break;
        case 1: rx = sub(e.x, hw); break;
        case 2: ry = add(hh, e.y); break;
        case 3: ry = sub(e.y, hh); break;
        default: break;
    }
    std::int32_t py = py0, sy = sy0;
    for (std::int32_t j = 0; j<e.size_y; ++j) {
        std::int32_t px = px0, sx = sx0;
        for (std::int32_t i = 0; i<e.size_x; ++i) {
            std::int32_t tx = sx >> 20, ty = sy >> 20, cx = px, cy = py;
            if (e.reverse_x!=0) {
                tx = sub(add(add(shl(e.size_x, 20), -0x100000), sx0) >> 20, i);
                cx = add(add(shl(e.size_x, 20), shl(sub(0xfff, i), 20)), px0);
            }
            if (e.reverse_y!=0) {
                ty = sub(add(add(shl(e.size_y, 20), -0x100000), sy0) >> 20, j);
                cy = add(add(py0, -0x100000), sub(shl(e.size_y, 20), shl(j, 20)));
            }
            PieceEntity& p = eng.create_piece(e, cx, cy);
            p.tile = eng.get_tile(e.layer, tx, ty);
            p.draw_group = c.zone_261;
            const std::int32_t dx = sub(px, rx), dy = sub(py, ry);
            if (mode==2) {
                const std::int32_t a = eng.atan2(add(dx, dx), dy);
                std::int32_t ym = 3, xm = 0x28, ym2 = 0x28, rm = 3;
                switch (s.kind) {
                    case 1:
                    case 3:
                    case 4:
                        rm = 0x10; ym = 2; xm = 4; ym2 = 0xd;
                        if (s.kind==3) {
                            rm = 3; xm = 0x14; ym2 = 0x14;
                            p.vel_y = add(p.vel_y, shl(static_cast<std::uint16_t>(-2*e.size_y), 16));
                            p.gravity = 0x2000;
                        } else if (s.kind==4) {
                            p.vel_y = add(p.vel_y, shl(static_cast<std::uint16_t>(1-e.size_y), 16));
                            p.gravity = 0x1c00;
                        } else {
                            p.gravity = 0x2000;
                        }
                        break;
                    case 2:
                        rm = 0xa; ym2 = 0xa; ym = 1; xm = 0xa;
                        ry = add(ry, shl(static_cast<std::uint16_t>(e.size_y/2-1), 16));
                        p.gravity = 0x2000;
                        p.vel_y = add(p.vel_y, shl(static_cast<std::uint16_t>(1-e.size_y), 16));
                        p.vel_y = add(p.vel_y, -0x8000);
                        p.update_range_x = shl(p.update_range_x, 2);
                        p.update_range_y = shl(p.update_range_y, 2);
                        break;
                    default: break;
                }
                const std::int32_t ady = dist(py, ry), adx = dist(px, rx);
                p.vel_x = add(p.vel_x, mul(mul(eng.cos256(a), add(mul(ady, rm), mul(adx, 4)) >> 18), xm));
                p.vel_y = add(p.vel_y, mul(mul(eng.sin256(a), add(mul(ady, ym), adx) >> 18), ym2));
                if (e.reverse_x!=0) p.vel_x = sub(0, p.vel_x);
                if (e.reverse_y!=0) p.vel_y = sub(0, p.vel_y);
            } else if (mode==0||mode==1) {
                const std::int32_t a = eng.atan2(add(dx, dx), dy);
                const std::int32_t adx = dist(px, rx);
                const std::int32_t b = adx<=0x80000 ? eng.atan2(dx, dy) : eng.atan2(px<rx ? -0x80000 : 0x80000, dy);
                p.vel_x = mode==0 ? -0x40000 : 0x10000;
                const std::int32_t ady = dist(py, ry);
                p.vel_x = add(p.vel_x, mul(mul(eng.cos256(a), add(sub(hh, ady), mul(adx, 3)) >> 18), 40));
                if (mode==0) {
                    p.vel_y = -0x20000;
                    p.vel_y = add(p.vel_y, mul(mul(eng.sin256(b), add(mul(ady, 3), adx) >> 18), 40));
                } else {
                    p.vel_y = 0x10000;
                    p.vel_y = add(p.vel_y, shl(mul(eng.sin256(b), add(mul(ady, 3), adx) >> 18), 5));
                }
                if (e.reverse_x!=0) p.vel_x = sub(0, p.vel_x);
                if (e.reverse_y!=0) p.vel_y = sub(0, p.vel_y);
                if (mode==0) p.gravity = 0x7000;
            }
            eng.piece_done(p);
            eng.set_tile(e.layer, tx, ty, 0xffff);
            px = add(px, 0x100000);
            sx = add(sx, 0x100000);
        }
        sy = add(sy, 0x100000);
        py = add(py, 0x100000);
    }
}

template <class Engine, class P>
inline void break_wall(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng, P& p) {
    make_pieces(e, s, c, eng, 2);
    eng.play_sfx(s.sfx);
    if (s.no_score==0&&s.kind==0) eng.combo_score(p, e.x, e.y);
    eng.destroy(e);   // leaves a blank entity
}

template <class Engine>
inline void floor(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    bool hammered = false;
    if (e.no_hammer==0&&e.only_knux==0) {
        int thrower = 0;
        std::int32_t hx = 0;
        if (eng.hammer_check(e, thrower, hx)) {
            auto p = eng.entity(thrower);
            break_wall(e, s, c, eng, p);
            hammered = true;
        }
    }
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        const std::int32_t vy = q.vel_y;
        const std::uint8_t mode = q.collision_mode;
        if (eng.box(p, e, &e.hitbox)==4) return true;
        if (hammered||s.floors==0) return true;
        if (eng.box(p, e, &e.hitbox)!=1) return true;
        bool may;
        if (e.only_mighty==1&&!(q.character==0x10&&q.animation==0x46))
            may = (e.only_knux==1&&q.character==4)||q.shield>=5;
        else
            may = e.only_knux!=1||q.character==4||(e.only_mighty==1&&q.character==0x10);
        if (!may) {
            eng.box(p, e, &e.hitbox);
            return true;
        }
        int hit = q.animation==0xf;
        if (q.character==1&&q.animation==0x46) hit = 1;
        if (q.character==0x10&&q.state.callback==kHammerDrop) hit = 1;
        if (q.character==8&&q.animation==0x46) hit = 1;
        if (s.no_score!=0) {
            hit &= q.vel_y>=0;
        } else {
            hit |= q.character==4;
            if (q.field_1e0!=0&&mode!=1&&mode!=3) hit = 0;
        }
        const int breaks = q.sidekick==0 ? ((q.shield>=5)|hit) : 0;
        if (breaks!=1) return true;
        q.on_ground = 0;
        break_wall(e, s, c, eng, p);
        q.vel_y = q.character==0x10&&q.state.callback==kHammerDrop ? sub(vy, 0x10000) : -0x30000;
        return true;
    });
}

template <class Engine>
inline void state_burrow(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    e.visible = c.debug_flag==1 ? 1 : 0;
    burrow_floor(e, s, c, eng);
}
template <class Engine>
inline void state_ceiling(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    e.visible = c.debug_flag==1 ? 1 : 0;
    ceiling(e, s, c, eng);
}
template <class Engine>
inline void state_cork(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    e.visible = c.debug_flag==1 ? 1 : 0;
    cork(e, s, c, eng);
}

template <class Engine>
inline void state_floor(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    e.visible = c.debug_flag==1 ? 1 : 0;
    floor(e, s, c, eng);
}

// the wall. A thrown hammer breaks it from its side; a player that may (as the floor's, without the
// animations) and touches it breaks it from its side when rolling on the ground at 4.5 px or faster, with a shield
// value of 5 or more or a dashing fire shield, as super Sonic, as Knuckles or as Amy with her hammer, never a sidekick;
// gliding Knuckles slows down (and drops below 3 px). Any other player is boxed and marks the side it pushes on.
template <class Engine>
inline void wall(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    bool hammered = false;
    if (e.no_hammer==0&&e.only_knux==0) {
        int thrower = 0;
        std::int32_t hx = 0;
        if (eng.hammer_check(e, thrower, hx)) {
            make_pieces(e, s, c, eng, hx>e.x ? 1 : 0);
            eng.play_sfx(s.sfx);
            eng.destroy(e);
            hammered = true;
        }
    }
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        bool may;
        if (e.only_mighty==1&&q.character!=0x10)
            may = e.only_knux==1&&q.character==4;
        else
            may = e.only_knux!=1||q.character==4||(e.only_mighty==1&&q.character==0x10);
        if (!may) {
            eng.box(p, e, &e.hitbox);
            return true;
        }
        const int rolling = q.on_ground==1&&q.animation==0xf;
        const std::int32_t speed = q.ground_vel<0 ? sub(0, q.ground_vel) : q.ground_vel;
        int strong = speed>=0x48000 ? rolling : 0;
        strong |= q.shield>=5;
        if (q.shield==3) {
            const std::uint16_t slot = static_cast<std::uint16_t>(c.shield_slot_base+eng.slot(p));
            if (eng.shield_animation(slot)==2) strong = 1;
        }
        int hit = q.character==1&&q.super_state==2;
        if (q.character==4) hit = 1;
        hit |= strong;
        if (q.character==8) {
            if (q.animation==0x46) hit = 1;
            hit |= q.animation==0x47;
        }
        if (!hammered&&(q.sidekick==0 ? hit : 0)==1) {
            if (!eng.touch(p, e, &e.hitbox)) return true;
            make_pieces(e, s, c, eng, q.x>e.x ? 1 : 0);
            eng.play_sfx(s.sfx);
            eng.destroy(e);
            if (q.character!=4) return true;
            if (q.animation==0x47) {
                q.ability_speed = sub(q.ability_speed, q.ability_speed >> 2);
                q.vel_x = sub(q.vel_x, q.vel_x >> 2);
                const std::int32_t v = q.vel_x<0 ? sub(0, q.vel_x) : q.vel_x;
                if (v>0x30000) return true;
                eng.set_animation(p, q.ani_frames, 0x48);
                state_set(q.state, kGlideDrop);
            } else if (q.animation==0x4a) {
                q.ability_speed = sub(q.ability_speed, q.ability_speed >> 2);
                q.vel_x = sub(q.vel_x, q.vel_x >> 2);
            }
            return true;
        }
        switch (eng.box(p, e, &e.hitbox)) {
            case 1: q.standing |= 1; break;
            case 2: q.pushing |= 1; break;
            case 3: q.pushing |= 2; break;
            case 4: q.standing |= 2; break;
            default: break;
        }
        return true;
    });
}

// State_Wall, visible in debug mode or with the wrap flag.
template <class Engine>
inline void state_wall(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    e.visible = c.debug_flag==1||e.wrap_flag!=0 ? 1 : 0;
    wall(e, s, c, eng);
}

namespace detail {
inline std::int16_t add16(std::int16_t v, int d) {
    return static_cast<std::int16_t>(static_cast<std::uint16_t>(static_cast<std::uint16_t>(v)+d));
}
// The floor's eligibility: onlyMighty lets Mighty (or hammer-dropping) through, onlyKnux Knuckles.
inline bool may_floor(const WallEntity& e, const WallPlayer& q) {
    if (e.only_mighty==1&&!(q.character==0x10&&q.animation==0x46)) return e.only_knux==1&&q.character==4;
    return e.only_knux!=1||q.character==4||(e.only_mighty==1&&q.character==0x10);
}
// From below: anyone, onlyKnux Knuckles, onlyMighty Mighty.
inline bool may_below(const WallEntity& e, const WallPlayer& q) {
    bool ok = e.only_knux==0 ? e.only_mighty==0 : e.only_knux==1&&q.character==4;
    if (e.only_mighty==1&&q.character==0x10) ok = true;
    return ok;
}
}  // namespace detail

// a burrowing floor's row: the pieces of its top row (BurrowFloorUp: its two rows), the sound.
template <class Engine>
inline void burrow_row(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    const std::int32_t x = e.x, y = e.y;
    if (e.state.callback==kStateBurrowUp) {
        if (e.size_y>2) e.size_y = 2;
    } else {
        e.size_y = 1;
    }
    make_pieces(e, s, c, eng, 2);
    e.y = y;
    e.x = x;
    eng.play_sfx(s.sfx);
}

// a row broken from above: the row, a combo score, the wall a row shorter and lower; gone at 0.
template <class Engine, class P>
inline bool burrow_down(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng, P& p) {
    using namespace detail;
    burrow_row(e, s, c, eng);
    eng.combo_score(p, e.x, e.y);
    e.hitbox.top = add16(e.hitbox.top, 8);
    e.hitbox.bottom = add16(e.hitbox.bottom, -8);
    --e.size_y;
    e.y = add(e.y, 0x80000);
    if (e.size_y>0) return false;
    eng.destroy(e);
    return true;
}

// rows broken from below: two (or the last one) off its bottom, the wall higher; gone at 0.
template <class Engine>
inline bool burrow_up(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    burrow_row(e, s, c, eng);
    if (e.size_y>=2) {
        e.hitbox.top = add16(e.hitbox.top, 0x10);
        e.hitbox.bottom = add16(e.hitbox.bottom, -0x10);
        e.size_y -= 2;
        e.y = add(e.y, -0x100000);
    } else {
        e.hitbox.top = add16(e.hitbox.top, 8);
        e.hitbox.bottom = add16(e.hitbox.bottom, -8);
        --e.size_y;
        e.y = add(e.y, -0x80000);
    }
    if (e.size_y>0) return false;
    eng.destroy(e);
    return true;
}

template <class Engine>
inline void burrow_floor(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    if (e.only_knux==0&&e.no_hammer==0) {
        int thrower = 0;
        std::int32_t hx = 0;
        if (eng.hammer_check(e, thrower, hx)) {
            auto p = eng.entity(thrower);
            if (burrow_down(e, s, c, eng, p)) return;
        }
    }
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        const std::int32_t vy = q.vel_y;
        const std::int32_t ground = q.on_ground;
        const std::uint8_t mode = q.collision_mode;
        if (eng.box(p, e, &e.hitbox)!=1) return true;
        if (q.sidekick!=0) return true;
        if (q.collision_plane!=1&&e.type!=2) return true;
        if (!may_floor(e, q)) {
            eng.box(p, e, &e.hitbox);
            return true;
        }
        int hit = q.animation==0xf;
        if ((q.character==1&&q.animation==0x46)||(q.character==0x10&&q.state.callback==kHammerDrop)) hit = 1;
        const int loose = ground==0||mode==1||mode==3;
        if ((loose&hit)!=1) return true;
        q.on_ground = 0;
        const bool gone = burrow_down(e, s, c, eng, p);
        q.vel_y = q.character==0x10&&q.state.callback==kHammerDrop ? add(vy, -0x10000) : 0;
        if (gone) {
            eng.break_loop();
            return false;
        }
        return true;
    });
}

// State_BurrowFloorUp (type 4): a thrown hammer breaks it from below; so does a player hitting it from below
// that may (onlyKnux Knuckles, onlyMighty Mighty), no sidekick, keeping its speed.
template <class Engine>
inline void burrow_floor_up(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    e.visible = c.debug_flag==1 ? 1 : 0;
    if (e.no_hammer==0&&e.only_knux==0) {
        int thrower = 0;
        std::int32_t hx = 0;
        if (eng.hammer_check(e, thrower, hx)) {
            auto p = eng.entity(thrower);
            (void)p;
            if (burrow_up(e, s, c, eng)) return;
        }
    }
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        const std::int32_t vy = q.vel_y;
        if (eng.box(p, e, &e.hitbox)!=4||q.sidekick!=0) return true;
        if (!may_below(e, q)) return true;
        q.vel_y = vy;
        if (!burrow_up(e, s, c, eng)) return true;
        eng.break_loop();
        return false;
    });
}

template <class Engine>
inline void ceiling(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    if (e.only_knux==0&&e.no_hammer==0) {
        if (eng.hammer_check(e)) {   // without asking for the thrower
            make_pieces(e, s, c, eng, 2);
            eng.play_sfx(s.sfx);
            eng.destroy(e);
            return;
        }
    }
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        const std::int32_t vy = q.vel_y;
        if (eng.box(p, e, &e.hitbox)!=4) return true;
        const bool ok = may_below(e, q);
        const std::uint16_t a = static_cast<std::uint16_t>(q.animation-0xf);
        const bool up = a<=0x37&&(0x80020000002007ull >> a & 1);
        if (!(ok&&up)||vy>=0) return true;
        make_pieces(e, s, c, eng, 2);
        eng.play_sfx(s.sfx);
        eng.destroy(e);
        q.vel_y = vy;
        eng.break_loop();
        return false;
    });
}

// a player put into a tube roll (by the cork floor): rolling (with the roll sound, lifted back by its jump
// offset on a flat floor), its other two state slots cleared, TubeRoll or TubeAirRoll, at least 4 px along the wall's
// facing.
template <class Engine, class P>
inline void tube_roll(const WallEntity& e, const WallContext& c, Engine& eng, P& p) {
    using namespace detail;
    WallPlayer& q = eng.fields(p);
    if (q.state.callback==kTubeRoll||q.state.callback==kTubeAirRoll) return;
    if (q.animation!=0xf) {
        eng.play_sfx(c.sfx_roll);
        eng.set_animation(p, q.ani_frames, 0xf);
        if (q.collision_mode==0&&q.on_ground==1) q.y = add(q.y, q.jump_offset);
        q.field_1d8 = 0;
    }
    state_set(q.state_100, 0);
    state_set(q.state_110, 0);
    state_set(q.state, q.on_ground==1 ? kTubeRoll : kTubeAirRoll);
    if (static_cast<std::uint32_t>(q.ground_vel)+0xffffu<=0x1fffeu) q.ground_vel = e.direction & 1 ? -0x40000 : 0x40000;
}

template <class Engine>
inline void cork(WallEntity& e, const WallStatic& s, const WallContext& c, Engine& eng) {
    using namespace detail;
    std::int32_t cx = 0, cy = 0, cw = 0, ch = 0;
    eng.for_each_player([&](auto& p) {
        WallPlayer& q = eng.fields(p);
        if ((q.collision_plane & 5)==0) return true;
        const std::uint8_t mode = q.collision_mode;
        Hitbox hb = e.hitbox;
        hb.top = add16(hb.top, -1);
        if (e.layers_broken!=0&&q.animation!=0xf&&q.animation!=0x46)
            hb.top = add16(hb.bottom, -(static_cast<std::uint16_t>(e.size_y) << 4)-1);
        if (!eng.touch(p, e, &hb)) return true;
        if (q.vel_y<=0) {
            const Hitbox saved = e.hitbox;
            e.hitbox = hb;
            e.hitbox.top = add16(e.hitbox.top, 1);
            e.hitbox.bottom = add16(e.hitbox.bottom, 4);
            if (eng.box(p, e, &e.hitbox)==4) {
                q.ground_vel = 0;
                q.vel_x = 0;
                q.y = add_hi(q.y, 8);
                q.vel_y = static_cast<std::int32_t>((static_cast<std::uint32_t>(q.vel_y) & 0xffff) | 0x20000);
                q.on_ground = 0;
                tube_roll(e, c, eng, p);
                state_set(q.state, kStateCorkPass);
                return true;   // the wall keeps the lowered box
            }
            e.hitbox = saved;
        }
        if (!may_floor(e, q)) {
            eng.box(p, e, &e.hitbox);
            return true;
        }
        int hit = q.animation==0xf;
        if ((q.character==1&&q.animation==0x46)||(q.character==0x10&&q.state.callback==kHammerDrop)) hit = 1;
        if (s.no_score==0) {
            if (q.character==4) hit = 1;
            if (q.field_1e0!=0&&mode!=1&&mode!=3) hit = 0;
        } else {
            hit &= q.vel_y>=0;
        }
        if (!hit) {
            hb.top = add16(hb.top, 1);
            eng.box(p, e, &hb);
            return true;
        }
        if (q.on_ground!=0) {
            std::int32_t v = q.ground_vel;
            if (v>0) v = -0x30000;
            else if (v<0) v = 0x30000;
            q.ground_vel = v;
            if (q.player_id==0) {
                v /= 64;
                q.ground_vel = v;
            }
            q.vel_y = v;
        } else {
            std::int32_t v = q.vel_y;
            if (v>0) v = -0x30000;
            else if (v<0) v = 0x30000;
            q.vel_y = v;
            if (q.player_id==0) q.vel_y = v/64;
        }
        const std::int32_t x = e.x, y = e.y;
        if (e.repeat!=0&&s.scratch!=0) {
            cx = add(sub(x, shl(e.size_x, 19)), 0x80000) >> 20;
            cy = (add(sub(y, shl(e.size_y, 19)), 0x80000) >> 20)+1;
            cw = shl(e.size_x, 20)/16;
            ch = shl(e.size_y, 20)/16;
            eng.copy_tile_layer(s.scratch, 4, 4, c.zone_248, cx, cy, cw, ch);
            e.hitbox.top = add16(e.hitbox.top, -e.top_offset);
            q.y = add_hi(q.y, -(e.top_offset/2));
            const std::int32_t h = q.vel_y/2;
            q.y = sub(q.y, h<0 ? sub(0, h) : h);
            e.top_offset = static_cast<std::int8_t>(e.top_offset/2);
            ++e.layers_broken;
        }
        e.x = e.start_x;
        e.y = e.start_y;
        make_pieces(e, s, c, eng, 2);
        e.y = y;
        e.x = x;
        eng.play_sfx(s.sfx);
        if (e.repeat!=0) {
            if (s.scratch!=0) eng.copy_tile_layer(c.zone_248, cx, cy, s.scratch, 4, 4, cw, ch);
            --e.repeat;
            e.y = add_hi(e.y, 0x10);
        } else {
            eng.destroy(e);
        }
        return true;
    });
}

template <class Engine>
inline void draw_floor(WallEntity& e, const WallContext& c, Engine& eng) {
    using namespace detail;
    if (e.wrap_flag!=0&&c.debug_flag==0) return;
    const std::int32_t x0 = sub(e.x, shl(e.size_x, 19)), y0 = sub(e.y, shl(e.size_y, 19));
    const std::int32_t w = shl(e.size_x, 20), h = shl(e.size_y, 20);
    const std::int32_t xl = sub(x0, 0x10000), yt = sub(y0, 0x10000);
    eng.draw_line(xl, yt, add(x0, w), yt, 0xe0e0e0, 0, 0, false);
    eng.draw_line(xl, add(y0, h), add(x0, w), add(y0, h), 0xe0e0e0, 0, 0, false);
    eng.draw_line(xl, yt, xl, add(y0, h), 0xe0e0e0, 0, 0, false);
    eng.draw_line(add(x0, w), yt, add(x0, w), add(y0, h), 0xe0e0e0, 0, 0, false);
    const std::uint8_t dir = e.direction;
    std::int32_t x = x0, y = y0;
    e.direction = 0;
    eng.draw_tic(e, x, y);
    x = add(x, w);
    e.direction = 1;
    eng.draw_tic(e, x, y);
    y = add(y, h);
    e.direction = 3;
    eng.draw_tic(e, x, y);
    x = sub(x, w);
    e.direction = 2;
    eng.draw_tic(e, x, y);
    e.direction = dir;
}

template <class Engine>
inline void static_update(WallStatic& s, const WallContext& c, Engine& eng) {
    if (s.zone_set!=0||c.zone_timer<2) return;
    s.no_score = eng.in_folder("3K_CNZ")||eng.in_folder("3K_AIZ1")||eng.in_folder("3K_AIZ2") ? 1 : 0;
    s.floors = eng.in_folder("3K_LBZ1")||eng.in_folder("3K_LBZ2") ? 0 : 1;
    if (eng.in_folder("3K_CNZ")||eng.in_folder("3K_LBZ1")||eng.in_folder("3K_LBZ2")) s.kind = 2;
    else if (eng.in_folder("3K_AIZ1")||eng.in_folder("3K_AIZ2")) s.kind = 1;
    else if (eng.in_folder("3K_MGZ")) s.kind = 3;
    else if (eng.in_folder("3K_ICZ1")||eng.in_folder("3K_ICZ2")) s.kind = 4;
    else s.kind = 0;
    s.zone_set = 1;
}

template <class Engine>
inline void stage_load(WallStatic& s, const WallContext& c, Engine& eng) {
    s.frames = eng.load_frames("Global/TicMark.bin");
    eng.set_tic_animation(s.frames);
    s.sfx = eng.get_sfx(c.scene_4c3404>=4 ? "Stage/LedgeBreak3.wav" : "Stage/LedgeBreak.wav");
    s.far_plane = eng.layer_id("Far Plane");
    s.scratch = eng.layer_id("Scratch");
    s.zone_set = 0;
}

inline void static_load(WallStatic& s) {
    s = WallStatic{};
    s.frames = 0xffff;
    s.sfx = 0xffff;
}

}  // namespace s3k_breakable_wall
