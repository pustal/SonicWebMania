// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "plane_switch.hpp"
#include "player_state_air.hpp"

namespace s3k_aiz_path {

using s3k_player::StateSlot;
using s3k_player::state_set;
using s3k_plane_switch::detail::abs_range;
using s3k_plane_switch::detail::add32;
using s3k_plane_switch::detail::distance32;
using s3k_plane_switch::detail::mul32;
using s3k_plane_switch::detail::rotate;
using s3k_plane_switch::detail::sub32;

constexpr std::uint64_t kLogInit = 0x26e670, kLogMain = 0x26e370, kDebrisHandle = 0x278940;
// The player's states and gravity slots.
constexpr std::uint64_t kCarried = 0x15fa20, kAir = 0x1e63a0, kGroundNext = 0x1ea160, kGround = 0x1eba50, kTubeRoll = 0x1ec680,
                        kTubeAir = 0x1ec590, kGravityTrue = 0x1e31e0, kGravityNull = 0x1e31d0;

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct PathPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    StateSlot next_air;
    StateSlot next_ground;
    StateSlot gravity;
    std::int32_t frame_id = 0;
    std::uint16_t anim_id = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t frame_count = 0;
    std::uint16_t player_id = 0;
    std::int32_t field_1d8 = 0;
    std::int32_t ball_offset = 0;
    std::int32_t left = 0;
    std::int32_t right = 0;
    std::int32_t jump_press = 0;
    std::int32_t field_2c0 = 0;
    std::int32_t field_2c4 = 0;
};

struct PathContext {
    bool in_editor = false;
    bool debug = false;
    std::int32_t zone_timer = 0;
    std::uint8_t group_low = 0;
    std::uint8_t group_top = 0;
    std::uint16_t sfx_jump = 0;
    std::uint16_t sfx_roll = 0;
    std::uint16_t sfx_grab = 0;
};

// ---------------------------------------------------------------------------------------------------------------
// SwingRope.

struct SwingEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::int32_t rotation = 0;
    std::int32_t handle_slot = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t segments = 0;
    std::int32_t cooldown[4] = {};
    std::int32_t swing = 0;
    std::int32_t step = 0;
    std::int32_t draw_groups[4] = {};
    std::int32_t angle_offset = 0;
    std::int32_t drawn_x = 0, drawn_y = 0;
    std::int32_t end_x = 0, end_y = 0;
    std::int32_t segment_frame = 0;
    std::int32_t held[4] = {};
};

enum Part : int { SEGMENT = 0, HANDLE = 1, ANCHOR = 2 };

constexpr Box kGrabBox{-10, -8, 10, 24}, kHoldBox{-8, -4, 8, 20};

namespace detail {
/** 16 px along @p angle from straight down. */
template <class Engine>
inline void along(std::int32_t& x, std::int32_t& y, std::int32_t angle, Engine& engine) {
    x = sub32(x, mul32(engine.sin512(angle), 0x800));
    y = add32(y, mul32(engine.cos512(angle), 0x800));
}
/** @p v halved towards zero. */
inline std::int32_t half(std::int32_t v) { return v/2; }
inline std::int32_t head(std::int16_t top) { return (top<0 ? -top : top)*0x10000; }
}  // namespace detail

/** Engine: set_animation(e, part) (forced, frame 0; the animation is the part's number). */
template <class Engine>
inline void swing_create(SwingEntity& e, const PathContext& c, Engine& engine) {
    if (c.in_editor) return;
    e.visible = 1;
    e.active = 4;
    e.draw_group = static_cast<std::uint8_t>(c.group_low+1);
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    engine.set_animation(e, SEGMENT);
    engine.set_animation(e, HANDLE);
    engine.set_animation(e, ANCHOR);
    e.handle_slot = 0;
}

/** the handle's place, 16 px a segment and 16 more along the last one's angle. */
template <class Engine>
inline void swing_end(SwingEntity& e, std::int32_t& x, std::int32_t& y, Engine& engine) {
    x = e.x;
    y = e.y;
    std::int32_t s = e.swing;
    for (int i = 0; i<e.segments; ++i) {
        e.angle = (s>>6)&0x1ff;
        detail::along(x, y, e.angle, engine);
        s = add32(s, e.step);
    }
    detail::along(x, y, e.angle, engine);
}

template <class Engine>
inline void swing_grab(SwingEntity& e, PathPlayer& p, const PathContext& c, std::int32_t x, std::int32_t y, Engine& engine) {
    const unsigned id = p.player_id&3;
    if (e.cooldown[id]!=0||p.on_ground!=0) return;
    const Box h = engine.player_hitbox(p);
    if (engine.touch_box(e, kGrabBox, p, Box{h.left, 0, h.right, 0})!=1) return;
    e.draw_groups[id] = p.draw_group;
    p.draw_group = c.group_low;
    state_set(p.state, kCarried, 0);
    state_set(p.next_air, 0, 0);
    state_set(p.next_ground, 0, 0);
    state_set(p.gravity, kGravityNull, 0);
    engine.set_player_animation(p, 0x21, false);
    p.vel_x = 0;
    p.vel_y = 0;
    p.ground_vel = 0;
    e.x = x;
    e.y = y;
    std::int32_t at_x, at_y;
    swing_end(e, at_x, at_y, engine);
    p.x = at_x;
    p.y = add32(at_y, detail::head(engine.player_hitbox(p).top));
    e.x = e.end_x;
    e.y = e.end_y;
    engine.play_sfx(c.sfx_grab);
}

template <class Engine>
inline void swing_hold(SwingEntity& e, PathPlayer& p, const PathContext& c, std::int32_t last, Engine& engine) {
    const unsigned id = p.player_id&3;
    if (engine.touch(p, e, kHoldBox)!=1) return;
    if (p.jump_press!=1) {
        // The body turns with the vine: the frame by the last segment's swing.
        const std::int32_t n = p.frame_count;
        std::int32_t frame = detail::half(add32(last/(n+1)/0x400, n));
        if (frame<0) frame = -frame;
        p.frame_id = p.anim_id==0x21 ? n-frame-1 : frame;
        e.held[id] = 1;
        return;
    }
    p.field_2c4 = 1;
    state_set(p.state, kAir, 0);
    state_set(p.next_air, kAir, 0);
    state_set(p.next_ground, kGroundNext, 0);
    state_set(p.gravity, kGravityTrue, 0);
    p.draw_group = static_cast<std::uint8_t>(e.draw_groups[id]);
    engine.set_player_animation(p, 0xf, false);
    p.anim_speed = static_cast<std::uint16_t>(p.anim_speed>>1);
    p.vel_x = e.vel_x>>1;
    engine.play_sfx(c.sfx_jump);
    if (p.left==1) p.vel_x = -0x20000;
    else if (p.right==1) p.vel_x = 0x20000;
    p.on_ground = 0;
    p.vel_y = sub32(e.vel_y>>1, 0x38000);
    p.field_2c0 = 0;
    e.cooldown[id] = 0x20;
}

template <class Engine>
inline void swing_update(SwingEntity& e, const PathContext& c, Engine& engine) {
    std::int32_t s = mul32(engine.sin512(add32(mul32(c.zone_timer, 3), e.angle_offset)), 11);
    e.swing = s;
    e.step = s>>3;
    e.end_x = e.x;
    e.end_y = e.y;
    for (int i = 0; i<e.segments; ++i) {
        e.angle = (s>>6)&0x1ff;
        detail::along(e.end_x, e.end_y, e.angle, engine);
        s = add32(s, e.step);
    }
    e.angle = (s>>6)&0x1ff;
    detail::along(e.end_x, e.end_y, e.angle, engine);
    const std::int32_t x = e.x, y = e.y;
    e.x = e.end_x;
    e.y = e.end_y;
    e.vel_x = sub32(e.end_x, e.drawn_x);
    e.vel_y = sub32(e.end_y, e.drawn_y);
    engine.for_each_player([&](PathPlayer& p) {
        const unsigned id = p.player_id&3;
        e.held[id] = 0;
        if (e.cooldown[id]>0) --e.cooldown[id];
        if (p.state.callback==kCarried) swing_hold(e, p, c, s, engine);
        else swing_grab(e, p, c, x, y, engine);
    });
    e.x = x;
    e.y = y;
}

template <class Engine>
inline void swing_late_update(SwingEntity& e, Engine& engine) {
    std::int32_t x, y;
    swing_end(e, x, y, engine);
    bool any = false;
    engine.for_each_player([&](PathPlayer& p) {
        if (e.held[p.player_id&3]==0) return;
        any = true;
        p.x = x;
        p.y = add32(y, detail::head(engine.player_hitbox(p).top));
        p.draw_group = static_cast<std::uint8_t>(e.draw_group+(e.swing<0 ? 1 : 0));
        engine.camera_late_update(p);
    });
    if (any) {
        if (e.handle_slot==0) e.handle_slot = engine.make_handle(e);
        if (e.handle_slot!=0) engine.move_handle(e.handle_slot, x, y, e.swing<=0x100);
    } else if (e.handle_slot!=0) {
        engine.reset_handle(e.handle_slot);
        e.handle_slot = 0;
    }
    e.drawn_x = e.x;
    e.drawn_y = e.y;
}

template <class Engine>
inline void swing_draw(SwingEntity& e, Engine& engine) {
    if (e.swing>0) {
        swing_end(e, e.drawn_x, e.drawn_y, engine);
        engine.draw(e, HANDLE, true);
    }
    std::int32_t s = e.swing;
    e.draw_fx = 2;
    e.segment_frame = (s>>10)&0x1f;
    e.rotation = (s>>6)&0xf;
    engine.draw(e, SEGMENT, false);
    e.drawn_x = e.x;
    e.drawn_y = e.y;
    for (int i = 0; i<e.segments; ++i) {
        e.angle = (s>>6)&0x1ff;
        detail::along(e.drawn_x, e.drawn_y, e.angle, engine);
        s = add32(s, e.step);
        e.segment_frame = (s>>10)&0x1f;
        e.rotation = (s>>6)&0xf;
        engine.draw(e, SEGMENT, true);
    }
    e.draw_fx = 0;
    detail::along(e.drawn_x, e.drawn_y, e.angle, engine);
    if (e.swing<=0) engine.draw(e, HANDLE, true);
    engine.draw(e, ANCHOR, false);
}

struct HandleEntity {
    std::uint8_t draw_group = 0;
    std::int32_t animating = 0;
};

/** the handle's Debris, each frame. False once it is gone. Engine: handle_animation(h) (the vine's sprites,
 * animation 1, forced), on_screen(e) (with its range), end_handle(h) (no longer permanent, ResetEntity). */
template <class Engine>
inline bool handle_state(HandleEntity& h, SwingEntity& e, Engine& engine) {
    h.animating = 0;
    engine.handle_animation(h);
    h.draw_group = static_cast<std::uint8_t>(e.draw_group+2);
    if (engine.on_screen(e)) return true;
    e.handle_slot = 0;
    engine.end_handle(h);
    return false;
}

// ---------------------------------------------------------------------------------------------------------------
// BobbingLog.

struct LogEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t phase = 0;
    std::int32_t frame_id = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t frame_timer = 0;
    std::int32_t stood_on = 0;
    std::int32_t move_y = 0;
    std::int32_t sink = 0;
    std::int32_t rock = 0;
};

struct LogStatic {
    Box boxes[3];
};
constexpr std::int32_t kLogRock[6] = {0, 1, 2, 3, 2, 1};
/** Where the spikes are at each frame: hitbox 1 (above), 2 (below) or none. */
constexpr std::int32_t kLogSpikes[16] = {2, 2, 2, 2, 2, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 2};

/** Engine: set_animation(e) (animation 0, forced). */
template <class Engine>
inline void log_create(LogEntity& e, const PathContext& c, Engine& engine) {
    if (c.in_editor) return;
    e.active = 4;
    e.visible = 1;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.draw_group = c.group_low;
    e.start_x = e.x;
    e.start_y = e.y;
    state_set(e.state, kLogInit, 0);
    engine.set_animation(e);
}

inline void log_init(LogEntity& e) {
    e.visible = 1;
    e.active = 2;
    state_set(e.state, kLogMain, 0);
}

/** Engine: strong_water() (an active Water of type 6), sin512, for_each_player, box(p, e, hitbox), touch(p, e, hitbox), check_hit(p, e). */
template <class Engine>
inline void log_main(LogEntity& e, const LogStatic& st, Engine& engine) {
    switch (e.phase) {
    case 0:
        if (++e.frame_timer==0x18) {
            e.frame_timer = 0;
            e.rock = (e.rock+1)%6;
            e.frame_id = kLogRock[e.rock];
        }
        if (engine.strong_water()) e.phase = 2;
        break;
    case 1:
        if (++e.frame_timer<4) break;
        e.frame_timer = 0;
        e.frame_id = (e.frame_id+1)&0xf;
        if (e.frame_id==3&&e.stood_on==0) {
            e.rock = 3;
            e.phase = 0;
        }
        break;
    case 2:
        e.stood_on = 1;
        if (++e.frame_timer>=4) {
            e.frame_timer = 0;
            e.frame_id = (e.frame_id+1)&0xf;
        }
        if (e.sink==0x40) e.phase = 1;
        break;
    default: break;
    }
    if (e.stood_on==1) {
        if (e.sink<0x40) e.sink += 4;
    } else if (e.sink>0) {
        e.sink -= 4;
    }
    const std::int32_t whole = static_cast<std::int32_t>(0xffff0000), y = add32(e.start_y, mul32(engine.sin512(e.sink*2), 0x400));
    e.stood_on = 0;
    e.y &= whole;
    e.move_y = sub32(y&whole, e.y);
    engine.for_each_player([&](PathPlayer& p) {
        if (engine.box(p, e, st.boxes[0])==1) {
            e.stood_on = 1;
            p.y = add32(p.y, e.move_y);
            e.phase = 1;
        }
        const std::int32_t spikes = kLogSpikes[e.frame_id&0xf];
        if (spikes!=0&&engine.touch(p, e, st.boxes[spikes])!=0) engine.check_hit(p, e);
    });
    e.y = y;
}

/** Engine also: on_screen(e) (with its range), start_on_screen(e) (its start with the same). */
template <class Engine>
inline void log_update(LogEntity& e, const LogStatic& st, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    if (e.state.callback==kLogInit) log_init(e);
    else if (e.state.callback==kLogMain) log_main(e, st, engine);
    if (e.active!=2||engine.on_screen(e)||engine.start_on_screen(e)) return;
    e.x = e.start_x;
    e.y = e.start_y;
    e.visible = 0;
    e.active = 4;
    state_set(e.state, kLogInit, 0);
}

// ---------------------------------------------------------------------------------------------------------------
// ForceSpin.

struct SpinEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int32_t size = 0;
    std::int32_t neg_angle = 0;
    std::int32_t frame_id = 0;
};

/** Engine: set_animation(e) (animation 0, forced), sin256, cos256. */
template <class Engine>
inline void spin_create(SpinEntity& e, const PathContext& c, Engine& engine) {
    engine.set_animation(e);
    e.frame_id = 4;
    e.draw_fx |= 1;
    if (c.in_editor) return;
    e.active = 4;
    e.update_range_x = add32(abs_range(e.size, engine.sin256(e.angle)), 0x200000);
    e.update_range_y = add32(abs_range(e.size, engine.cos256(e.angle)), 0x200000);
    e.visible = 0;
    e.draw_group = c.group_low;
    e.neg_angle = static_cast<std::uint8_t>(-static_cast<std::uint32_t>(e.angle));
}

inline bool in_tube(const PathPlayer& p) { return p.state.callback==kTubeRoll||p.state.callback==kTubeAir; }

/** into a ball that cannot be left, at 4 px a frame at least on standing still. */
template <class Engine>
inline void spin_on(const SpinEntity& e, PathPlayer& p, const PathContext& c, Engine& engine) {
    if (in_tube(p)) return;
    if (p.anim_id!=0xf) {
        engine.play_sfx(c.sfx_roll);
        engine.set_player_animation(p, 0xf, false);
        if (p.collision_mode==0&&p.on_ground==1) p.y = add32(p.y, p.ball_offset);
        p.field_1d8 = 0;
    }
    state_set(p.next_air, 0, 0);
    state_set(p.next_ground, 0, 0);
    state_set(p.state, p.on_ground==1 ? kTubeRoll : kTubeAir, 0);
    if (p.ground_vel>-0x10000&&p.ground_vel<0x10000) p.ground_vel = e.direction&1 ? -0x40000 : 0x40000;
}

/** free again. */
inline void spin_off(PathPlayer& p) {
    if (!in_tube(p)) return;
    state_set(p.next_air, 0, 0);
    state_set(p.next_ground, 0, 0);
    state_set(p.state, p.on_ground==1 ? kGround : kAir, 0);
}

/** Engine also: for_each_player_until(f(p)) (active ones until f gives false; gives whether it got through),
 * valid(p). */
template <class Engine>
inline void spin_update(SpinEntity& e, const PathContext& c, Engine& engine) {
    const bool through = engine.for_each_player_until([&](PathPlayer& p) {
        if (!engine.valid(p)) return false;   // the original leaves here altogether
        std::int32_t x = p.x, y = p.y;
        rotate(x, y, e.x, e.y, e.neg_angle, engine);
        if (distance32(x, e.x)>=0x180000||distance32(y, e.y)>=mul32(e.size, 0x80000)) return true;
        if ((x<e.x)==(e.direction!=0)) spin_on(e, p, c, engine);
        else spin_off(p);
        return true;
    });
    if (through) e.visible = c.debug;
}

// ---------------------------------------------------------------------------------------------------------------
// FlingRamp.

struct RampEntity {
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
};

constexpr Box kRampBox{-16, -16, 16, 16};

inline void ramp_create(RampEntity& e, const PathContext& c) {
    if (c.in_editor) return;
    e.active = 4;
    e.visible = 0;
    e.draw_group = c.group_top;
}

/** Whether @p p comes at the ramp at 4 px a frame or more: @p either way it looks in the scene 3K_SPZ1. */
inline bool ramp_run(const RampEntity& e, const PathPlayer& p, bool either) {
    const bool right = p.vel_x>=0x40000, left = p.vel_x<=-0x40000;
    switch (e.direction) {
    case 0: return ((p.direction==0||either)&&right)||(p.direction==1&&left);
    case 1: return (p.direction==0||either)&&right;
    case 2: return (p.direction==1||either)&&left;
    default: return false;
    }
}

/** Engine: folder(name) (CheckSceneFolder), for_each_player, touch, set_player_animation. */
template <class Engine>
inline void ramp_update(RampEntity& e, const PathContext& c, Engine& engine) {
    const bool either = engine.folder("3K_SPZ1");
    engine.for_each_player([&](PathPlayer& p) {
        if (p.on_ground!=1||!ramp_run(e, p, either)||engine.touch(p, e, kRampBox)!=1) return;
        bool right = p.direction==0;
        if (either&&e.direction!=0) right = e.direction==1;
        p.vel_x = add32(p.vel_x, right ? 0x40000 : -0x40000);
        if (either&&p.state.callback==kGround) p.y = sub32(p.y, p.ball_offset);
        p.vel_y = -0x70000;
        p.on_ground = 0;
        engine.set_player_animation(p, 0x1c, true);
        p.rotation = 0;
    });
    e.visible = c.debug;
}

}  // namespace s3k_aiz_path
