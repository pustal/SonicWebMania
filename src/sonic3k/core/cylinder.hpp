// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_cylinder {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint8_t kTypeTree = 8;
constexpr std::uint64_t kStateTree = 0x19d160;
constexpr std::uint64_t kPlayerFixed = 0x19b100;                // PState_CylinderVFixed, a player state
constexpr std::uint64_t kPlayerStatic = 0x15fa20;               // the player state the tree leaves alone
constexpr std::uint64_t kPlayerGround = s3k_player::kStateGround;
constexpr std::int32_t kMinSpeed = 0x30000;
constexpr int kPlayers = 4;

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct CylinderEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::uint8_t type = 0;
    std::int32_t length = 0;
    std::int32_t radius = 0;
    std::int32_t open_timer = 0;
    std::int32_t step[kPlayers] = {};
    std::int32_t angle[kPlayers] = {};
    Box box, entry, exit;
    std::int32_t bounds_l[kPlayers] = {};
    std::int32_t bounds_r[kPlayers] = {};
};

struct CylinderPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t speed_y = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_speed = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    StateSlot state;
    std::int32_t frame_id = 0;
    std::uint16_t frame_count = 0;
    std::uint8_t rotation_style = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t index = 0;
};

struct CylinderContext {
    bool in_editor = false;
    std::uint8_t draw_group = 0;
    std::int32_t timer = 0;
    std::int32_t center_x = 0;
    std::int32_t tile_mode = 0;
    std::int32_t* bounds_l = nullptr;
    std::int32_t* bounds_r = nullptr;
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
inline std::int32_t shl(std::int32_t a, int n) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<n); }
inline std::int16_t s16(std::int32_t v) { return static_cast<std::int16_t>(static_cast<std::uint16_t>(v)); }
}  // namespace detail

/**
 * Create of the tree. Engine: layer_id() (GetTileLayerID "FG High"), copy_tiles(layer, dst x, dst y,
 * src x, src y, width, height) (CopyTileLayer within the layer). Returns false for a type this core has not: only
 * the fields common to all types are set then.
 */
template <class Engine>
inline bool create(CylinderEntity& e, const CylinderContext& c, Engine& engine) {
    using namespace detail;
    if (c.in_editor) return true;
    e.active = 4;
    e.visible = 0;
    e.draw_group = c.draw_group;
    if (e.type!=kTypeTree) return e.type>11;   // an unknown type does nothing in the original either
    e.update_range_x = shl(add(e.radius, 0x70), 16);
    e.update_range_y = shl(e.length, 16);
    const std::int32_t r = s16(e.radius), l = s16(e.length);
    e.box = Box{s16(-0x40-r), s16(-l), s16(r+0x40), s16(l)};
    e.entry = Box{s16(-0x70-r), s16(l-0x40), s16(-r), s16(l)};
    e.exit = Box{s16(r), s16(-l), s16(r+0x70), s16(0x40-l)};
    state_set(e.state, kStateTree, 0);
    engine.copy_tiles(engine.layer_id(), (e.x>>20)-8, (e.y>>20)-0x13, 0, 0, 0x10, 0x1f);
    return true;
}

namespace detail {

/** The camera held at the tree's middle: the bound on the side the player goes to. */
inline void hold_camera(const CylinderEntity& e, const CylinderPlayer& p, const CylinderContext& c) {
    const std::int32_t middle = e.x>>16;
    if (p.x<e.x) c.bounds_r[p.index] = add(middle, c.center_x);
    else c.bounds_l[p.index] = sub(middle, c.center_x);
}

inline void release_camera(const CylinderEntity& e, const CylinderPlayer& p, const CylinderContext& c) {
    c.bounds_l[p.index] = e.bounds_l[p.index];
    c.bounds_r[p.index] = e.bounds_r[p.index];
}

/** Step 2: up (or down) the spiral. */
template <class Engine>
inline void climb(CylinderEntity& e, CylinderPlayer& p, const CylinderContext& c, std::int32_t foot,
                  std::int32_t radius, Engine& engine) {
    hold_camera(e, p, c);
    std::int32_t& angle = e.angle[p.index];
    angle = add(p.ground_speed>>15, angle)&0x3ff;
    p.x = add(mul(engine.cos1024(angle), radius), e.x);
    const std::int32_t rise = (p.ground_speed>>2)&~0x1fff;
    const bool down = e.entry.top<e.exit.top;
    p.y = down ? add(p.y, rise) : sub(p.y, rise);
    engine.set_animation(p, 28);
    p.rotation_style = 1;
    p.direction = 1;
    p.rotation = 0x80;
    const std::uint32_t n = p.frame_count;
    p.frame_id = n==0 ? 0 : static_cast<std::int32_t>((((n*static_cast<std::uint32_t>(angle))>>10)+(n>>3)+(n>>1))%n);
    if (p.speed_y>=-0x40000) {
        p.on_ground = 1;
        p.speed_y = 0;
    }
    if (p.speed_y<-0x40000||p.ground_speed<=kMinSpeed) {   // jumped off or too slow
        e.step[p.index] = 0;
        p.tile_collisions = c.tile_mode;
        release_camera(e, p, c);
        return;
    }
    const std::int32_t base = sub(e.y, shl(foot, 16));
    std::int32_t end;
    if (down) {
        end = add(base, e.update_range_y);
        if (p.y<end) return;
    } else {
        end = add(sub(base, e.update_range_y), 0x400000);
        if (p.y>end) return;
    }
    p.y = end;
    e.step[p.index] = 3;
    engine.set_animation(p, 11);
    p.direction = 0;
    p.rotation = 0;
    p.tile_collisions = c.tile_mode;
}

template <class Engine>
inline void tree_player(CylinderEntity& e, CylinderPlayer& p, const CylinderContext& c, Engine& engine) {
    if (p.state.callback==kPlayerStatic) return;
    const std::int32_t foot = engine.foot(p);
    const std::int32_t radius = shl(sub(sub(e.radius, foot), 12), 6);
    std::int32_t& step = e.step[p.index];
    switch (step) {
    case 0:
        if (p.on_ground!=1||!engine.touch(p, e.entry)||p.ground_speed<=kMinSpeed) return;
        step = 1;
        state_set(p.state, kPlayerFixed, 0);
        e.bounds_l[p.index] = c.bounds_l[p.index];
        e.bounds_r[p.index] = c.bounds_r[p.index];
        hold_camera(e, p, c);
        return;
    case 1:
        if (p.ground_speed<=kMinSpeed) {
            p.on_ground = 0;
            step = 0;
            release_camera(e, p, c);
            return;
        }
        if (p.x>=e.x) {
            e.angle[p.index] = 0x300;
            p.tile_collisions = 0;
            step = 2;
            if (e.open_timer==0) e.open_timer = 0x3e;
        }
        p.on_ground = 1;
        p.speed_y = 0;
        return;
    case 2: climb(e, p, c, foot, radius, engine); return;
    case 3:
        step = 0;
        state_set(p.state, kPlayerGround, 0);
        if (p.ground_speed>0) p.direction = 0;
        else if (p.ground_speed<0) p.direction = 1;
        release_camera(e, p, c);
        return;
    default: return;
    }
}

}  // namespace detail

/** The tree's front opening: at a time above @c above, the row (time + @c plus) / 2 of a strip @c width tiles wide at
 * @c dx from the middle, from the template's columns (@c src, 16 further on even times, or on odd ones with @c odd). */
struct OpenStrip {
    std::int32_t above, plus, dx, src, width;
    bool odd;
};
constexpr OpenStrip kOpenStrips[] = {
    {6, 0, -3, 0x15, 6, false}, {4, 1, -5, 0x13, 2, true}, {4, 1, 3, 0x1b, 2, true}, {2, 2, -6, 0x12, 1, false},
    {2, 2, 5, 0x1d, 1, false},  {0, 3, -7, 0x11, 1, true}, {0, 3, 6, 0x1e, 1, true},
};

template <class Engine>
inline void state_tree(CylinderEntity& e, const CylinderContext& c, Engine& engine) {
    engine.for_each_player([&](CylinderPlayer& p) { detail::tree_player(e, p, c, engine); });
    const std::int32_t t = e.open_timer;
    if (t<=1) return;
    const auto layer = engine.layer_id();
    for (const OpenStrip& s : kOpenStrips) {
        if (t<=s.above) continue;
        const std::int32_t row = (t+s.plus)>>1;
        const std::int32_t src = s.src+(((t&1)!=0)==s.odd ? 0x10 : 0);
        engine.copy_tiles(layer, (e.x>>20)+s.dx, (e.y>>20)-0x13+row, src, row, s.width, 1);
    }
    if (t>0x36||(c.timer&1)!=0) e.open_timer = t-1;
}

/** Update. Engine: run_state(e, callback) (another state) besides those of state_tree. */
template <class Engine>
inline void update(CylinderEntity& e, const CylinderContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    if (e.state.callback==kStateTree) state_tree(e, c, engine);
    else if (e.state.callback!=0) engine.run_state(e, e.state.callback);
}

inline void player_fixed(std::int32_t& input_down) { input_down = 0; }

}  // namespace s3k_cylinder
