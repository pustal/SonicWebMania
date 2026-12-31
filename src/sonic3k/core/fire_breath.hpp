// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "object_collision.hpp"
#include "player_state_air.hpp"

namespace s3k_fire_breath {

using s3k_object_collision::Hitbox;
using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x270b90, kStateDecend = 0x2705a0, kStateFiring = 0x270a80,
                        kStateRetreat = 0x270b00, kStateWaitToLaunch = 0x271120, kStateWaitToFire = 0x270fc0,
                        kStateWaitToAscend = 0x270ee0, kStateAscend = 0x270530, kStateWaitToMove = 0x271210,
                        kStateMove = 0x270e30, kStateWaitToDecend = 0x270f60, kStateExploding = 0x2706b0;
constexpr std::uint64_t kHatchDelay = 0x26fc90, kHatchOpening = 0x26ffc0, kHatchOpen = 0x26fd10,
                        kHatchClosing = 0x26fc20;
constexpr std::uint64_t kBombFlyUp = 0x26f460, kBombWait = 0x26f6e0, kBombFallDown = 0x26f0c0,
                        kBombExplosionWait = 0x26f070, kBombExplosion = 0x26ef60, kBombFlash = 0x26f3b0,
                        kFireMain = 0x26fab0;
constexpr std::uint64_t kDebrisMove = 0x1c6460;   // the Debris' State_Move
constexpr std::uint64_t kZoneStateActEnd = 0x275bd0;
constexpr float kMusicSpeed = 0.0175f;
constexpr std::int32_t kPartSpeeds[3] = {-0x10000, 0, 0x10000};   // the hatches' x speeds

struct FireBreath {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t field_5b = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t defeated = 0;
    std::int32_t left = 0;
    std::int32_t top = 0;
    std::int32_t right = 0;
    std::int32_t target_y = 0;
    std::int32_t speed = 0;
    std::uint8_t health = 0;
    std::int32_t hit_timer = 0;
    std::uint8_t bob_down = 0;
    std::int32_t bob_max = 0;
    std::int32_t bob_accel = 0;
    std::uint8_t bobs = 0;
    std::int32_t mode = 0;
    std::int32_t h0_x = 0;
    std::int32_t h0_y = 0;
    std::uint8_t h0_frame = 0;
    std::int32_t h0_timer = 0;
    StateSlot h0_state;
    std::int32_t h1_x = 0;
    std::int32_t h1_y = 0;
    std::uint8_t h1_frame = 0;
    std::int32_t h1_timer = 0;
    StateSlot h1_state;
    std::int32_t h2_x = 0;
    std::int32_t h2_y = 0;
    std::uint8_t h2_frame = 0;
    std::int32_t h2_timer = 0;
    StateSlot h2_state;
    std::uint8_t hatch = 0;
};

/** One hatch's fields. */
struct Hatch {
    std::int32_t& x;
    std::int32_t& y;
    std::uint8_t& frame;
    std::int32_t& timer;
    StateSlot& state;
};
inline Hatch hatch(FireBreath& e, int i) {
    if (i==0) return {e.h0_x, e.h0_y, e.h0_frame, e.h0_timer, e.h0_state};
    if (i==1) return {e.h1_x, e.h1_y, e.h1_frame, e.h1_timer, e.h1_state};
    return {e.h2_x, e.h2_y, e.h2_frame, e.h2_timer, e.h2_state};
}

/** A bomb, a flash, a flame or a piece (Debris entities). */
struct Piece {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t mode = 0;
    std::int32_t owner = 0;
    std::int32_t field_44 = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t frame = 0;
    std::uint16_t frame_count = 0;
    std::int32_t gravity = 0;
    std::int32_t blink = 0;
    std::int32_t field_fc = 0;
    std::int32_t delay = 0;
    std::uint8_t kind = 0;
    std::int32_t off_x = 0;
    std::int32_t off_y = 0;
    std::uint64_t parent = 0;
};

/** An Explosion of type 7: explosions around a point for a while. */
struct Spawner {
    std::int32_t field_44 = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t spawn_type = 0;
    std::uint64_t parent = 0;
    std::int16_t range_x = 0;
    std::int16_t range_y = 0;
    std::int16_t interval = 0;
    std::int16_t frames = 0;
};

/** A BoundsMarker: its parameter. */
struct Marker {
    std::int32_t parameter = 0;
};

/** The static (0xf0 bytes). */
struct FireBreathStatic {
    std::uint16_t class_id = 0;
    std::uint8_t loaded = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t sfx_boss_hit = 0;
    std::uint16_t sfx_shot = 0;
    std::uint16_t sfx_small_flame = 0;
    std::uint16_t sfx_drop = 0;
    std::uint16_t sfx_explosion = 0;
    std::uint8_t bomb = 0;
    std::uint8_t bombs = 0;
    std::uint8_t column_l[12] = {};
    std::uint8_t column_r[12] = {};
    std::uint8_t kinds[12] = {};
    std::int32_t x_l[5] = {};
    std::int32_t x_r[5] = {};
    std::int32_t burst[7][2] = {};
    std::uint8_t delays[7] = {};
    std::int32_t field_b4 = 0;
    std::int32_t field_c0 = 0;
    std::int32_t field_d4 = 0;
};

/** The player: its x. The engine does the rest by reference. */
struct Player {
    std::int32_t x = 0;
};

struct Screen {
    std::int32_t x = 0, y = 0;
    std::int32_t width = 0, height = 0;
    std::int32_t center_x = 0, center_y = 0;
};

struct Context {
    FireBreathStatic* st = nullptr;
    Screen screen;
    std::uint8_t zone_draw_group = 0;
    std::uint8_t zone_layers = 0;
    std::int32_t camera_l = 0;
    std::int32_t camera_r = 0;
    std::int32_t zone_timer = 0;
    std::int32_t* zone_18 = nullptr;
    StateSlot* zone_state = nullptr;
    std::uint8_t players = 0;
    std::int32_t mode_34f8 = 0;
    std::uint8_t* flag_3505 = nullptr;
    std::int32_t* flag_b2cb0 = nullptr;
    std::int32_t* time_enabled = nullptr;
    std::uint16_t* list_pos = nullptr;
    std::int32_t draw_group = 0;
    std::int32_t in_editor = 0;
    std::int32_t* act_clear = nullptr;
    bool has_aiz_setup = false;           // the S3K_AIZSetup static exists
    const std::int32_t (*debris_speeds)[2] = nullptr;
    std::uint16_t home_low = 0;           // BombState_FlyUp: the low word of its stack's home slot (below)
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t px(std::int32_t v) { return static_cast<std::int16_t>(static_cast<std::uint32_t>(v)>>16); }
inline std::int32_t fixed(std::int32_t p) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(p)<<16); }
}  // namespace detail

/** the hover. The speed moves by `accel` towards ±`max`; at the turn the way flips: gives true. */
inline bool hover(std::int32_t& vel, std::uint8_t& down, std::int32_t max, std::int32_t accel) {
    if (down==0) {
        vel = detail::sub(vel, accel);
        if (vel<=static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(max))) {
            down = 1;
            vel = detail::add(vel, accel);
            return true;
        }
    } else {
        vel = detail::add(vel, accel);
        if (vel>=max) {
            down = 0;
            vel = detail::sub(vel, accel);
            return true;
        }
    }
    return false;
}

constexpr std::int32_t kDebrisSpeeds[38][2] = {
    {-0x10000, -0x10000}, {0x10000, -0x10000}, {-0x20000, -0x20000}, {0x20000, -0x20000}, {-0x30000, -0x20000},
    {0x30000, -0x20000}, {-0x20000, -0x20000}, {0, -0x20000}, {-0x40000, -0x30000}, {0x40000, -0x30000},
    {0x30000, -0x30000}, {-0x40000, -0x30000}, {0x40000, -0x30000}, {-0x20000, -0x20000}, {0x20000, -0x20000},
    {0, -0x10000}, {-0x4000, -0x7000}, {-0x8000, -0x7000}, {-0x18000, -0x7000}, {-0x10000, -0x7000},
    {-0x20000, -0x7000}, {-0x28000, -0x7000}, {-0x30000, -0x7000}, {0, -0x10000}, {-0x10000, -0x10000},
    {0x10000, -0x10000}, {-0x20000, -0x10000}, {0x20000, -0x10000}, {-0x20000, -0x20000}, {0x20000, -0x20000},
    {-0x30000, -0x20000}, {0x30000, -0x20000}, {-0x30000, -0x30000}, {0x30000, -0x30000}, {-0x40000, -0x30000},
    {0x40000, -0x30000}, {-0x20000, -0x30000}, {0x20000, -0x30000}};

/** a Debris' speed by index (above 37 taken modulo 38), x mirrored when it faces left. */
inline void debris_speed(Piece& p, std::uint8_t index, const std::int32_t (*speeds)[2]) {
    std::uint8_t i = index;
    if (i>0x25) i = static_cast<std::uint8_t>(i%38);
    p.vel_x = speeds[i][0];
    p.vel_y = speeds[i][1];
    if (p.direction&1) p.vel_x = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.vel_x));
}

inline void static_load(FireBreathStatic& s) {
    s = FireBreathStatic();
    s.ani_frames = s.sfx_boss_hit = s.sfx_shot = s.sfx_small_flame = s.sfx_drop = s.sfx_explosion = 0xffff;
    const std::uint8_t l[12] = {2, 3, 4, 0, 2, 4, 1, 3, 4, 0, 1, 4};
    const std::uint8_t r[12] = {3, 2, 0, 4, 3, 1, 4, 2, 0, 3, 2, 1};
    const std::uint8_t k[12] = {1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1};
    const std::int32_t xl[5] = {-0xec, -0xc4, -0x9c, -0x74, -0x4c};
    const std::int32_t xr[5] = {0x52, 0x7a, 0xa2, 0xca, 0xf2};
    const std::int32_t b[7][2] = {{0, -0x24}, {8, -0x1c}, {-8, -0x1c}, {4, -0x14}, {-4, -0x14}, {4, -4}, {-4, -4}};
    const std::uint8_t d[7] = {0x18, 0x16, 0x10, 0xe, 8, 6, 0};
    for (int i = 0; i<12; ++i) {
        s.column_l[i] = l[i];
        s.column_r[i] = r[i];
        s.kinds[i] = k[i];
    }
    for (int i = 0; i<5; ++i) {
        s.x_l[i] = detail::fixed(xl[i]);
        s.x_r[i] = detail::fixed(xr[i]);
    }
    for (int i = 0; i<7; ++i) {
        s.burst[i][0] = detail::fixed(b[i][0]);
        s.burst[i][1] = detail::fixed(b[i][1]);
        s.delays[i] = d[i];
    }
    s.field_b4 = 0x100000;
    s.field_c0 = 0x80000;
    s.field_d4 = 0x80000;
}

template <class Engine>
inline void stage_load(FireBreathStatic& s, Engine& eng) {
    s.ani_frames = eng.zone_sprite("FireBreath");
    s.sfx_boss_hit = eng.sfx("Stage/BossHit.wav");
    s.sfx_shot = eng.sfx("Stage/Shot.wav");
    s.sfx_small_flame = eng.sfx("Stage/SmallFlame.wav");
    s.sfx_drop = eng.sfx("Stage/Drop.wav");
    s.sfx_explosion = eng.sfx("Stage/Explosion3.wav");
    s.loaded = 1;
    eng.badnik_class(s.class_id, 0, 0, 1);
}

template <class Engine>
inline void create(FireBreath& e, const Context& c, Engine& eng) {
    e.active = 4;
    e.visible = 0;
    e.range_x = e.range_y = 0x800000;
    e.field_5b = 1;
    e.draw_group = static_cast<std::uint8_t>(c.zone_draw_group+1);
    eng.set_animation(e, c.st->ani_frames, 0, false, 0);
    if (c.in_editor!=0) return;
    e.h0_x = 0;
    e.h0_y = -0x200000;
    e.h1_x = 0x90000;
    e.h1_y = -0x1c0000;
    e.h2_x = 0x120000;
    e.h2_y = -0x180000;
    state_set(e.state, kStateInit);
}

template <class Engine>
inline void draw(FireBreath& e, const Context& c, Engine& eng) {
    const std::uint16_t frames = c.st->ani_frames;
    if (c.draw_group==e.draw_group) {
        eng.draw_body(e);
        eng.local_animation(frames, 3);
        eng.draw_local(0, e.x, e.y);
        if (e.defeated==0) {
            eng.local_animation(frames, 1);
            eng.draw_local((c.zone_timer>>1)&1, e.x, e.y);
        }
        return;
    }
    if (e.defeated!=0&&e.timer>=0x28) return;
    eng.local_animation(frames, 2);
    for (int i = 0; i<3; ++i) {
        Hatch h = hatch(e, i);
        const std::int32_t x = e.direction==0 ? detail::add(h.x, e.x) : detail::sub(e.x, h.x);
        eng.draw_local(h.frame, x, detail::add(e.y, h.y));
    }
}

template <class Engine>
inline void static_update(Engine& eng) {
    eng.for_each_fire_breath([&](FireBreath& e) {
        const std::uint8_t g = static_cast<std::uint8_t>(e.draw_group-1);
        eng.add_draw_list(g, eng.entity_slot(e));
    });
}

template <class Engine>
inline void explosion_spawner(std::uint64_t parent, std::int32_t x, std::int32_t y, std::uint8_t draw_group,
                              std::int16_t range_x, std::int16_t range_y, std::int16_t frames, std::int16_t interval,
                              std::uint8_t type, Engine& eng) {
    Spawner& s = eng.create_explosion(7, x, y);
    s.range_y = range_y;
    s.frames = frames;
    s.interval = interval;
    s.parent = parent;
    s.draw_group = draw_group;
    s.spawn_type = type;
    s.range_x = range_x;
    s.field_44 = 1;
}

template <class Engine>
inline void check_hits(FireBreath& e, Context& c, Engine& eng) {
    if (e.health!=0&&e.hit_timer>0) {
        --e.hit_timer;
        if (e.hit_timer&1) {
            eng.palette(0, 0xc0, 0xe0e0e0);
            eng.palette(0, 0xd0, 0xc0c0c0);
        } else {
            eng.palette(0, 0xc0, 0x2000);
            eng.palette(0, 0xd0, 0x4020);
        }
    }
    eng.for_each_active_player([&](Player& p) {
        if (e.hit_timer!=0) return;
        if (eng.badnik_touch(p, e, Hitbox{-24, -24, 24, 24})) {
            if (!eng.boss_hit(p, e)) return;
            if (--e.health==0) {
                eng.give_score(eng.leader(), 1000);
                e.defeated = 1;
                explosion_spawner(0, e.x, e.y, static_cast<std::uint8_t>(e.draw_group+1), 0x18, 0x18, 0x60, 3, 2, eng);
                state_set(e.state, kStateExploding);
                if (c.mode_34f8==0) *c.time_enabled = 0;
                else *c.flag_3505 = 1;
            } else {
                e.hit_timer = 0x20;
                eng.play_sfx(c.st->sfx_boss_hit);
            }
        } else if (eng.touch(p, e, Hitbox{-24, 0x1c, 24, 0x24})) {
            eng.fire_hurt(p, e);
        }
    });
}

template <class Engine>
inline void state_init(FireBreath& e, Context& c, Engine& eng) {
    eng.set_animation(e, c.st->ani_frames, 0, false, 0);
    if (e.timer!=0) {
        ++e.timer;
        if (e.timer==0x3c) return;
        if (e.timer>=0x78) {
            e.timer = 0;
            state_set(e.state, kStateDecend);
        }
        return;
    }
    Player& p1 = eng.leader();
    if (!eng.badnik_touch(p1, e, Hitbox{-0x400, -0x100, 0x100, 0x40})||p1.x<=e.x) return;
    e.target_y = e.y;
    e.top = detail::sub(e.y, 0x600000);
    e.left = detail::fixed(c.camera_r-c.screen.width+0x2a);
    e.right = detail::fixed(c.camera_r-0x2a);
    e.speed = detail::fixed(c.screen.center_x)/160;
    e.x = e.right;
    e.y = detail::fixed(c.screen.y-0x50);
    e.visible = 1;
    eng.palette(0, 0xc0, 0x2000);
    eng.palette(0, 0xd0, 0x4020);
    c.st->bomb = 3;
    c.st->bombs = 0;
    e.bob_down = 0;
    e.bob_accel = 0x1000;
    e.bob_max = 0xc000;
    e.vel_y = 0xc000;
    e.health = 6;
    e.timer = 1;
    e.active = 2;
    eng.music(c.mode_34f8!=0 ? 4 : 3, kMusicSpeed);
    eng.for_each_active_fire_breath([&](FireBreath& o) {
        if (&o!=&e) eng.reset(o);
    });
}

/** The hatches' start: their timers 0x20, 0x10 and 0 and HatchState_Delay. */
inline void start_hatches(FireBreath& e) {
    e.h2_timer = 0;
    state_set(e.h2_state, kHatchDelay);
    e.h1_timer = 0x10;
    state_set(e.h1_state, kHatchDelay);
    e.h0_timer = 0x20;
    state_set(e.h0_state, kHatchDelay);
}

/** State_Decend. */
template <class Engine>
inline void state_decend(FireBreath& e, Context& c, Engine& eng) {
    e.y = detail::add(e.y, 0x10000);
    if (e.y>=e.target_y) {
        if (e.mode!=0) {
            start_hatches(e);
            e.bob_down = 0;
            e.bob_accel = 0x1000;
            e.bob_max = 0xc000;
            e.vel_y = 0xc000;
            e.bobs = 6;
            state_set(e.state, kStateFiring);
        } else {
            e.bobs = 5;
            state_set(e.state, kStateWaitToLaunch);
        }
    }
    check_hits(e, c, eng);
}

inline void hover_turns(FireBreath& e) {
    if (hover(e.vel_y, e.bob_down, e.bob_max, e.bob_accel)) --e.bobs;
    e.y = detail::add(e.y, e.vel_y);
}

/** State_FireEvent_Firing. */
template <class Engine>
inline void state_firing(FireBreath& e, Context& c, Engine& eng) {
    hover_turns(e);
    if (e.bobs==0) state_set(e.state, kStateRetreat);
    check_hits(e, c, eng);
}

template <class Engine>
inline void state_retreat(FireBreath& e, Context& c, Engine& eng) {
    hover(e.vel_y, e.bob_down, e.bob_max, e.bob_accel);
    e.x = detail::add(e.x, e.vel_x);
    e.y = detail::add(e.y, e.vel_y);
    e.vel_x = detail::add(e.vel_x, 0x3800);
    check_hits(e, c, eng);
    if (!eng.on_screen(e)) eng.reset(e);
}

/** State_WaitToLaunch. With Knuckles the hatches start too. */
template <class Engine>
inline void state_wait_to_launch(FireBreath& e, Context& c, Engine& eng) {
    hover_turns(e);
    if (e.bobs==0) {
        if (c.players==4) start_hatches(e);
        e.bobs = 0;
        state_set(e.state, kStateWaitToFire);
    }
    check_hits(e, c, eng);
}

template <class Engine>
inline void flame(FireBreath& e, std::int32_t ox, std::int32_t oy, std::int32_t delay, bool small, Context& c,
                  Engine& eng) {
    Piece& f = eng.create_debris(3, e.x, e.y);
    if (e.direction==0) {
        f.x = detail::add(f.x, ox);
        f.y = detail::add(f.y, oy);
    } else {
        f.x = detail::sub(f.x, ox);
        f.y = detail::sub(f.y, oy);
    }
    f.off_x = ox;
    f.off_y = oy;
    eng.set_animation(f, c.st->ani_frames, small ? 7 : 8, true, 0);
    state_set(f.state, kFireMain);
    f.draw_group = e.draw_group;
    f.visible = 0;
    f.parent = eng.raw(e);
    f.delay = delay;
    f.direction = e.direction;
    f.field_44 = 1;
}

/** State_WaitToFire: then the five flames. */
template <class Engine>
inline void state_wait_to_fire(FireBreath& e, Context& c, Engine& eng) {
    hover_turns(e);
    if (e.bobs==0) {
        eng.play_sfx(c.st->sfx_small_flame);
        flame(e, -0x2c0000, 0x30000, 1, false, c, eng);
        flame(e, -0x600000, 0, 2, true, c, eng);
        flame(e, -0x440000, 0x40000, 4, false, c, eng);
        flame(e, -0x540000, 0x40000, 8, false, c, eng);
        flame(e, -0x640000, 0x40000, 0xc, false, c, eng);
        e.bobs = 8;
        state_set(e.state, kStateWaitToAscend);
    }
    check_hits(e, c, eng);
}

/** State_WaitToAscend. */
template <class Engine>
inline void state_wait_to_ascend(FireBreath& e, Context& c, Engine& eng) {
    hover_turns(e);
    if (e.bobs==0) state_set(e.state, kStateAscend);
    check_hits(e, c, eng);
}

/** State_Ascend. */
template <class Engine>
inline void state_ascend(FireBreath& e, Context& c, Engine& eng) {
    e.y = detail::add(e.y, -0x10000);
    if (e.y<=e.top) {
        e.vel_x = e.direction!=0 ? e.speed : static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(e.speed));
        e.timer = 0x10;
        state_set(e.state, kStateWaitToMove);
    }
    check_hits(e, c, eng);
}

template <class Engine>
inline void state_wait(FireBreath& e, Context& c, Engine& eng, std::uint64_t next) {
    if (e.timer>0) --e.timer;
    else state_set(e.state, next);
    check_hits(e, c, eng);
}

/** State_Move. */
template <class Engine>
inline void state_move(FireBreath& e, Context& c, Engine& eng) {
    e.x = detail::add(e.x, e.vel_x);
    e.direction = e.x<detail::fixed(c.screen.center_x+c.screen.x) ? 1 : 0;
    if (e.vel_x>0 ? e.x>=e.right : e.x<=e.left) {
        e.timer = 0x10;
        state_set(e.state, kStateWaitToDecend);
    }
    hover(e.vel_y, e.bob_down, e.bob_max, e.bob_accel);
    e.y = detail::add(e.y, e.vel_y);
    check_hits(e, c, eng);
}

template <class Engine>
inline void state_exploding(FireBreath& e, Context& c, Engine& eng) {
    const std::int32_t t = ++e.timer;
    if (t==0x28) {
        for (int i = 0; i<3; ++i) {
            Hatch h = hatch(e, i);
            Piece& p = eng.create_debris(2, e.x, e.y);
            eng.set_animation(p, c.st->ani_frames, 2, true, h.frame);
            p.gravity = 0x3800;
            p.blink = 1;
            if (e.direction==0) {
                p.x = detail::add(p.x, h.x);
                p.vel_x = kPartSpeeds[i];
            } else {
                p.x = detail::sub(p.x, h.x);
                p.vel_x = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(kPartSpeeds[i]));
            }
            p.y = detail::add(p.y, h.y);
            p.vel_y = -0x20000;
        }
    } else if (t==0x50) {
        for (int k = 2; k<6; ++k) {
            Piece& p = eng.create_debris(2, e.x, e.y);
            eng.set_animation(p, c.st->ani_frames, 0, true, k-1);
            p.gravity = 0x3800;
            p.blink = 1;
            p.direction = e.direction;
            debris_speed(p, static_cast<std::uint8_t>(k), c.debris_speeds);
        }
        e.visible = 0;
    } else if (t==0x5a) {
        e.defeated = 0;
        const std::uint16_t slot = eng.entity_slot(e);
        int n = 0;
        eng.for_each_debris([&](Piece& p) {
            if (p.owner!=slot) return;
            p.blink = 1;
            p.gravity = 0x3800;
            p.field_fc = 0;
            p.frame = 0;
            debris_speed(p, static_cast<std::uint8_t>(n), c.debris_speeds);
            state_set(p.state, kDebrisMove);
            ++n;
        });
        if (c.mode_34f8==0) {
            eng.music(0, kMusicSpeed);
        } else {
            *c.flag_b2cb0 = 1;
            eng.for_each_marker([&](Marker& m) {
                if (m.parameter==1) eng.release_lock(m, 1);
            });
        }
    } else if (t>=0xb4) {
        if (c.mode_34f8==0) {
            eng.signpost_drop(e.x);
            *c.act_clear = 1;
            *c.zone_18 = 1;
            state_set(*c.zone_state, kZoneStateActEnd);
            if (c.has_aiz_setup) {
                eng.set_scene("Regular Stages", "Angel Island Zone 1");
                ++*c.list_pos;
            }
        }
        state_set(e.state, 0);
    }
}

/** HatchState_Delay. */
inline void hatch_delay(FireBreath& e) {
    Hatch h = hatch(e, e.hatch);
    if (h.timer>0) {
        --h.timer;
        return;
    }
    h.frame = 1;
    h.timer = 6;
    state_set(h.state, kHatchOpening);
}

/** HatchState_Opening. */
inline void hatch_opening(FireBreath& e) {
    Hatch h = hatch(e, e.hatch);
    if (--h.timer>0) return;
    h.frame = 2;
    state_set(h.state, kHatchOpen);
}

/** HatchState_Open: at 25 frames, on screen, a bomb flies up and the hatch flashes; the fly-over's hatch
 * opens again three frames later; at 50 HatchState_Closing. */
template <class Engine>
inline void hatch_open(FireBreath& e, Context& c, Engine& eng) {
    const int i = e.hatch;
    Hatch h = hatch(e, i);
    ++h.timer;
    if (h.timer==0x19) {
        if (e.on_screen==0) return;
        eng.play_sfx(c.st->sfx_shot);
        const std::int32_t x = e.direction!=0 ? detail::sub(e.x, h.x) : detail::add(e.x, h.x);
        const std::int32_t y = detail::add(detail::add(h.y, e.y), 0x80000);
        Piece& b = eng.create_debris(3, x, y);
        eng.set_animation(b, c.st->ani_frames, 6, true, 0);
        state_set(b.state, kBombFlyUp);
        b.draw_group = static_cast<std::uint8_t>(e.draw_group-1);
        b.kind = static_cast<std::uint8_t>(e.hatch);
        b.parent = eng.raw(e);
        b.direction = e.direction;
        b.field_44 = 1;
        b.owner = eng.entity_slot(e);
        b.mode = e.mode;
        Piece& f = eng.create_debris(3, x, detail::sub(y, 0x80000));
        eng.set_animation(f, c.st->ani_frames, 5, true, 0);
        state_set(f.state, kBombFlash);
        f.draw_group = static_cast<std::uint8_t>(e.draw_group-1);
        f.kind = static_cast<std::uint8_t>(e.hatch);
        f.parent = eng.raw(e);
        f.direction = e.direction;
        f.field_44 = 1;
        if (e.mode!=0) hatch(e, e.hatch).timer = -3;
    } else if (h.timer>=0x32) {
        h.frame = 1;
        h.timer = 6;
        state_set(h.state, kHatchClosing);
    }
}

/** HatchState_Closing. */
inline void hatch_closing(FireBreath& e) {
    Hatch h = hatch(e, e.hatch);
    if (--h.timer>0) return;
    h.frame = 0;
    state_set(h.state, 0);
}

/** Update: the state, then each hatch's. Engine: run_state(e, callback) (the craft's states),
 * run_hatch(e, callback) (the hatches'); a running timer counts down first. */
template <class Engine>
inline void update(FireBreath& e, Engine& eng) {
    if (e.state.timer!=0) --e.state.timer;
    if (e.state.callback!=0) eng.run_state(e, e.state.callback);
    for (e.hatch = 0; e.hatch<3; ++e.hatch) {
        StateSlot& s = hatch(e, e.hatch).state;
        if (s.timer!=0) --s.timer;
        if (s.callback!=0) eng.run_hatch(e, s.callback);
    }
}

/** The craft's state by its address. */
template <class Engine>
inline bool run(FireBreath& e, std::uint64_t state, Context& c, Engine& eng) {
    switch (state) {
    case kStateInit: state_init(e, c, eng); return true;
    case kStateDecend: state_decend(e, c, eng); return true;
    case kStateFiring: state_firing(e, c, eng); return true;
    case kStateRetreat: state_retreat(e, c, eng); return true;
    case kStateWaitToLaunch: state_wait_to_launch(e, c, eng); return true;
    case kStateWaitToFire: state_wait_to_fire(e, c, eng); return true;
    case kStateWaitToAscend: state_wait_to_ascend(e, c, eng); return true;
    case kStateAscend: state_ascend(e, c, eng); return true;
    case kStateWaitToMove: state_wait(e, c, eng, kStateMove); return true;
    case kStateMove: state_move(e, c, eng); return true;
    case kStateWaitToDecend: state_wait(e, c, eng, kStateDecend); return true;
    case kStateExploding: state_exploding(e, c, eng); return true;
    default: return false;
    }
}

/** A hatch's state by its address. */
template <class Engine>
inline bool run_hatch(FireBreath& e, std::uint64_t state, Context& c, Engine& eng) {
    switch (state) {
    case kHatchDelay: hatch_delay(e); return true;
    case kHatchOpening: hatch_opening(e); return true;
    case kHatchOpen: hatch_open(e, c, eng); return true;
    case kHatchClosing: hatch_closing(e); return true;
    default: return false;
    }
}

template <class Engine>
inline void bomb_fly_up(Piece& p, Context& c, Engine& eng) {
    eng.process_animation(p);
    FireBreath* craft = eng.parent(p);
    std::uint16_t home = c.home_low;
    if (craft->mode==0) {
        eng.for_each_player([&](Player& pl) {
            home = 0xfffc;
            if (eng.touch(pl, p, Hitbox{-4, -4, 4, 4})) eng.check_hit(pl, p);
        });
    }
    p.y = detail::add(p.y, -0x40000);
    if (detail::px(p.y)>=c.screen.y-0x20) return;
    FireBreathStatic& s = *c.st;
    if (s.bombs>=0xc) {
        eng.reset(p);
        return;
    }
    std::int32_t offset;
    std::uint16_t bound;
    if (p.direction==0) {
        offset = s.x_l[s.column_l[s.bomb]];
        bound = static_cast<std::uint16_t>(static_cast<std::uint16_t>(c.camera_r)-0x30);
    } else {
        offset = s.x_r[s.column_r[s.bomb]];
        bound = static_cast<std::uint16_t>(static_cast<std::uint16_t>(c.camera_l)+0x2a);
    }
    const std::int32_t scaled = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(c.screen.center_x)*static_cast<std::uint32_t>(detail::px(offset)))/160;
    p.x = static_cast<std::int32_t>((static_cast<std::uint32_t>(offset)&0xffffu)|
                                    (static_cast<std::uint32_t>(static_cast<std::uint16_t>(scaled))<<16));
    p.x = detail::add(p.x, static_cast<std::int32_t>((static_cast<std::uint32_t>(bound)<<16)|home));
    if (craft->mode==1) {
        p.kind = s.kinds[s.bomb];
        p.delay = p.kind==1 ? 0x3c : (s.bomb%3)*32+0x3c;
        ++s.bombs;
    } else {
        p.kind = 0;
        p.delay = (s.bomb%3)*32;
    }
    if (++s.bomb>=0xc) s.bomb = 0;
    p.direction |= 2;
    state_set(p.state, kBombWait);
}

/** BombState_Wait: its delay, then it falls (a bursting one with the drop sound). */
template <class Engine>
inline void bomb_wait(Piece& p, Context& c, Engine& eng) {
    if (p.delay>0) {
        --p.delay;
        return;
    }
    if (p.kind==2) eng.play_sfx(c.st->sfx_drop);
    state_set(p.state, kBombFallDown);
}

template <class Engine>
inline void bomb_fall_down(Piece& p, Context& c, Engine& eng) {
    eng.process_animation(p);
    p.y = detail::add(p.y, 0x40000);
    if (p.kind==1) {
        if (detail::px(p.y)>=c.screen.height+0x20+c.screen.y) eng.reset(p);
        return;
    }
    if (p.kind==0&&p.mode==0) {
        eng.for_each_player([&](Player& pl) {
            if (eng.touch(pl, p, Hitbox{-4, -4, 4, 4})) eng.check_hit(pl, p);
        });
    }
    if (detail::px(p.y)<c.screen.center_y+c.screen.y) return;
    if (!eng.tile_collision(p, c.zone_layers, 0, 0, 0, 0x80000, false)) return;
    for (int i = 0; i<7; ++i) {
        Piece& x = eng.create_debris(3, detail::add(p.x, c.st->burst[i][0]), detail::add(c.st->burst[i][1], p.y));
        eng.set_animation(x, c.st->ani_frames, 9, true, 0);
        state_set(x.state, kBombExplosionWait);
        x.delay = c.st->delays[i];
        x.kind = p.kind;
        x.field_44 = 1;
        x.draw_group = static_cast<std::uint8_t>(p.draw_group+1);
        x.visible = 0;
    }
    eng.play_sfx(c.st->sfx_explosion);
    eng.reset(p);
}

/** BombState_ExplosionWait. */
inline void bomb_explosion_wait(Piece& p) {
    if (p.delay>0) {
        --p.delay;
        return;
    }
    state_set(p.state, kBombExplosion);
    p.visible = 1;
}

/** BombState_Explosion: animates and goes at its last frame; a kind 0's burns the players. */
template <class Engine>
inline void bomb_explosion(Piece& p, Engine& eng) {
    eng.process_animation(p);
    if (p.frame==p.frame_count-1) {
        eng.reset(p);
        return;
    }
    if (p.kind!=0) return;
    eng.for_each_player([&](Player& pl) {
        if (eng.touch(pl, p, Hitbox{-8, -8, 8, 8})) eng.fire_hurt(pl, p);
    });
}

template <class Engine>
inline void bomb_flash(Piece& p, Engine& eng) {
    FireBreath* craft = eng.parent(p);
    Hatch h = hatch(*craft, static_cast<std::int8_t>(p.kind));
    p.direction = craft->direction;
    if (p.direction==0) {
        p.x = detail::add(craft->x, h.x);
        p.y = detail::add(craft->y, h.y);
    } else {
        p.x = detail::sub(craft->x, h.x);
        p.y = detail::sub(craft->y, h.y);
    }
    p.y = detail::add(p.y, 0x40000);
    eng.process_animation(p);
    if (p.frame==p.frame_count-1) eng.reset(p);
}

/** FireState_Main: shown after its delay, then on the craft at its offset, burning the players, until its
 * last frame. */
template <class Engine>
inline void fire_main(Piece& p, Engine& eng) {
    if (p.delay>0) {
        if (--p.delay==0) p.visible = 1;
        return;
    }
    if (FireBreath* craft = eng.parent(p)) {
        p.direction = craft->direction;
        p.x = p.direction==0 ? detail::add(p.off_x, craft->x) : detail::sub(craft->x, p.off_x);
        p.y = detail::add(p.off_y, craft->y);
    }
    eng.for_each_player([&](Player& pl) {
        if (eng.touch(pl, p, Hitbox{-8, -8, 8, 8})) eng.fire_hurt(pl, p);
    });
    eng.process_animation(p);
    if (p.frame==p.frame_count-1) eng.reset(p);
}

/** A piece's state by its address: whether it is one of FireBreath's. */
template <class Engine>
inline bool run_piece(Piece& p, std::uint64_t state, Context& c, Engine& eng) {
    switch (state) {
    case kBombFlyUp: bomb_fly_up(p, c, eng); return true;
    case kBombWait: bomb_wait(p, c, eng); return true;
    case kBombFallDown: bomb_fall_down(p, c, eng); return true;
    case kBombExplosionWait: bomb_explosion_wait(p); return true;
    case kBombExplosion: bomb_explosion(p, eng); return true;
    case kBombFlash: bomb_flash(p, eng); return true;
    case kFireMain: fire_main(p, eng); return true;
    default: return false;
    }
}

}  // namespace s3k_fire_breath
