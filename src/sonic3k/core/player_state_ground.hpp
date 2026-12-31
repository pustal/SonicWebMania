// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateCrouch = 0x1e74e0;   // State_Crouch
constexpr std::uint64_t kStateLookUp = 0x1eb2f0;   // State_LookUp

struct GroundStatePlayer {
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t field_1ac = 0, field_1b0 = 0;
    std::int32_t push = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t jumping = 0;
    std::int32_t field_36c = 0, field_370 = 0;
    std::int32_t input_up = 0;
    std::int32_t input_down = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_press = 0;
};

inline std::int32_t ground_abs(std::int32_t v) {
    return v<0 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(v)) : v;
}

// Is the surface flat enough to look up or crouch? Angle window per floor mode.
inline bool ground_level_for_floor(std::int32_t angle, std::uint8_t floor_mode) {
    const std::uint32_t a = static_cast<std::uint32_t>(angle);
    switch (floor_mode) {
    case 0: return a-0x20u>0xc0u;   // within 0x20 of 0 (0..0x1f, 0xe1..0xff)
    case 1: return a-0x21u<=0x3eu;
    case 2: return a-0x61u<=0x3eu;
    case 3: return a-0xa1u<=0x3eu;
    default: return false;
    }
}

template <class P, class Engine>
inline void state_ground(P& p, std::uint8_t floor_mode, std::uint16_t sfx_roll, Engine& engine) {
    if (p.on_ground==0) {   // left the ground: airborne state and gravity
        state_set(p.state, kStateAir);
        state_set(p.gravity_state, kGravityTrue);
        return;
    }
    // Push counter: grows while holding toward a wall at a standstill.
    const std::int32_t gs = p.ground_speed;
    if (gs==0) {
        if (p.input_left==1) --p.push;
        else if (p.input_right==1) ++p.push;
        else p.push = 0;
    } else if ((p.input_left==0&&p.input_right==0)||ground_abs(gs)>0x10000) {
        p.push = 0;
    }
    if (p.collision_mode!=floor_mode) p.push = 0;
    engine.smooth_rotation(p);
    engine.ground_movement(p);
    state_set(p.gravity_state, kGravityFalse);
    if (p.field_370==0&&p.field_36c==0) engine.ground_animation(p);

    if (p.jump_press==1) {
        if (p.state.callback!=kStateGround) return;
        engine.jump_start(p);
        if (p.jumping==0) {p.field_1ac = 0;p.field_1b0 = 0;}
        return;
    }
    const std::int32_t speed = p.ground_speed;   // after the movement
    const std::uint64_t st = p.state.callback;
    if (ground_abs(speed)>=(st==kStateCrouch ? 0x20000 : 0x10000)) {
        // Moving: holding down alone starts a roll.
        if (p.input_left==0&&p.input_right==0&&p.input_down==1&&st==kStateGround) {
            engine.roll_start(p);
            engine.play_sfx(sfx_roll);
        }
        return;
    }
    if (st!=kStateGround) return;
    if (!(p.swap_inputs!=0&&p.angle==0x80)) {
        if (p.collision_mode!=floor_mode||!ground_level_for_floor(p.angle, floor_mode)) return;
    }
    std::uint64_t next;
    if (p.input_up!=0&&speed==0) {
        engine.set_animation(p, p.ani_frames, kAnimLookUp, true, 1);
        next = kStateLookUp;
    } else if (p.input_down!=0&&ground_abs(speed)<0x10000) {
        engine.set_animation(p, p.ani_frames, kAnimCrouch, true, 1);
        next = kStateCrouch;
    } else {
        return;
    }
    p.field_1ac = 0;p.field_1b0 = 0;
    state_set(p.state, next);
}

struct RollPlayer {
    std::int32_t x = 0, y = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    bool has_linked = false;
    std::int32_t linked_c4 = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t push = 0;
    std::int32_t jump_offset = 0;
};

// roll start. The ball is lower than the standing sprite: the position moves by the
// jump offset toward the surface (collision mode 0 floor, 1 right wall, 2 ceiling, 3 left wall).
template <class Engine>
inline void roll_start(RollPlayer& p, Engine& engine) {
    engine.set_animation(p, p.ani_frames, kAnimJump, false, 0);
    const auto add = [](std::int32_t a, std::int32_t b) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
    };
    const std::int32_t off = p.jump_offset;
    switch (p.collision_mode) {
    case 0: p.y = add(p.y, off);if (p.has_linked) p.linked_c4 = off;break;
    case 1: p.x = add(p.x, off);break;
    case 2:
        p.y = add(p.y, static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(off)));
        if (p.has_linked) p.linked_c4 = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(off));
        break;
    case 3: p.x = add(p.x, static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(off)));break;
    default: break;
    }
    p.push = 0;
    state_set(p.state, kStateRoll);
}

}  // namespace s3k_player
