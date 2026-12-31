// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_air_logic.hpp"
namespace s3k_player {

enum : std::uint64_t {
    kStateGround = 0x1ea160,    // State_Ground
    kStateSpindash = 0x1ebb40,  // State_Spindash
    kGravityTrue = 0x1e31e0,    // Gravitytrue: airborne update (air_update)
    kGravityFalse = 0x1e31a0,   // Gravityfalse: grounded update
    kStateAir = 0x1e63a0,       // State_Air
    kStateRoll = 0x1eba50,      // State_Roll
};

struct StateSlot {
    std::uint64_t callback = 0;
    std::int32_t timer = 0;
    std::uint8_t priority = 0;
};

// replaces the callback unless the slot holds a higher priority or is locked (0xff).
inline bool state_set(StateSlot& s, std::uint64_t callback, std::uint8_t priority = 0) {
    if (priority<s.priority||s.priority==0xff) return false;
    s.callback = callback;
    s.timer = 0;
    s.priority = priority;
    return true;
}

// decrements a running timer, then runs the callback if there is one.
template <class Engine, class Ctx>
inline void state_run(StateSlot& s, Ctx& ctx, Engine& engine) {
    if (s.timer!=0) --s.timer;
    if (s.callback!=0) engine.run_state(ctx, s.callback);
}

struct AirStatePlayer {
    AirPlayer air;
    std::int32_t scene_value = 0;
    std::int32_t on_ground = 0;
    StateSlot state;
    StateSlot next_ground_state;
    StateSlot gravity_state;
    StateSlot ability;
    std::int32_t frame_id = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t stored_animation = 0;
    std::int32_t skid_timer = 0;
};

enum : std::uint16_t {
    kAnimIdle = 0, kAnimLookUp = 3, kAnimCrouch = 4, kAnimWalk = 5, kAnimFall = 7, kAnimJog = 9,
    kAnimJump = 15, kAnimSpringTwirl = 16, kAnimSpringDiagonal = 17, kAnimSkid = 18,
    kAnimSkidTurn = 19, kAnimSpindash = 20, kAnimSpringCS = 28, kAnimSpringCSRev = 56,
};

template <class Engine>
inline void state_air(AirStatePlayer& p, std::int32_t scene_value, std::uint8_t floor_mode, Engine& engine) {
    p.scene_value = scene_value;
    air_control(p.air, floor_mode);
    if (p.on_ground!=0) {   // landed: back to the ground state
        state_set(p.state, kStateGround);
        state_set(p.gravity_state, kGravityFalse);
        return;
    }
    state_set(p.gravity_state, kGravityTrue);
    if (p.air.animation!=kAnimSpindash) state_set(p.next_ground_state, kStateGround);

    // Moving away from the floor (down in floor mode 0, up in floor mode 2): spring animations end.
    const std::int32_t vy = p.air.vy;
    if ((vy>0&&floor_mode==0)||(vy<0&&floor_mode==2)) {
        const std::uint16_t a = p.air.animation;
        if (a==kAnimSpringTwirl||a==kAnimSpringDiagonal) {
            engine.set_animation(p, p.ani_frames, p.stored_animation, false, 0);
        } else if ((a==kAnimSpringCS||a==kAnimSpringCSRev)&&p.frame_id==0&&p.stored_animation!=kAnimSpringCS) {
            engine.set_animation(p, p.ani_frames, kAnimFall, false, 0);
        }
    }

    switch (p.air.animation) {   // re-read: the call above may have changed it
    case kAnimIdle:
    case kAnimWalk: {   // fall, keeping the frame and at least speed 0x40
        const std::uint16_t speed = p.anim_speed<0x40 ? std::uint16_t(0x40) : p.anim_speed;
        engine.set_animation(p, p.ani_frames, kAnimFall, false, p.frame_id);
        p.anim_speed = speed;
        break;
    }
    case kAnimJog: {    // fall from frame 0, keeping the speed
        const std::uint16_t speed = p.anim_speed;
        engine.set_animation(p, p.ani_frames, kAnimFall, false, 0);
        p.anim_speed = speed;
        break;
    }
    case kAnimLookUp:
    case kAnimCrouch:
    case kAnimSkidTurn:
        engine.set_animation(p, p.ani_frames, kAnimFall, false, p.frame_id);
        break;
    case kAnimSkid:     // keep skidding until the timer runs out
        if (p.skid_timer>=1) --p.skid_timer;
        else engine.set_animation(p, p.ani_frames, kAnimFall, false, p.frame_id);
        break;
    case kAnimSpindash:   // landing continues the spindash unless already headed for the ground state
        if (p.next_ground_state.callback!=kStateGround) state_set(p.next_ground_state, kStateSpindash);
        break;
    case kAnimJump:     // jump ability once vy has reached the jump cap (mirrored in floor mode 2)
        if (p.ability.callback==0) break;
        if (floor_mode==0) {
            if (p.air.vy>=p.air.jump_cap) state_run(p.ability, p, engine);
        } else if (floor_mode==2) {
            if (p.air.vy<=air_wrap(-static_cast<std::int64_t>(p.air.jump_cap))) state_run(p.ability, p, engine);
        }
        break;
    default:
        break;
    }
}

}  // namespace s3k_player
