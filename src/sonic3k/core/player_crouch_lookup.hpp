// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_roll_spindash.hpp"
#include "player_state_ground.hpp"   // kStateCrouch, kStateLookUp
namespace s3k_player {

struct CrouchPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_speed = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    StateSlot air_state;
    StateSlot gravity_state;
    bool has_linked = false;
    std::int32_t camera_offset = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t look_timer = 0;
    std::int32_t charge = 0;
    std::int32_t charge_count = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t input_up = 0;
    std::int32_t input_down = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_press = 0;
    StateSlot up_jump;
    std::int32_t field_36c = 0;
};

struct CrouchScene {
    std::uint8_t floor_mode = 0;
    std::int16_t look_delay = 0;
    std::int16_t look_limit = 0;
    std::uint16_t sfx_charge = 0;
    std::uint16_t dust_class = 0;      // Dust static +0
    std::uint16_t dust_frames = 0;     // Dust static +4
};

inline void crouch_lookup_common(CrouchPlayer& p) {
    if (p.swap_inputs==1) p.rotation = 0x80;
}

// Camera pan: +2 per update toward +limit (down) or -limit (up); swapped inputs or floor mode 2 reverse it.
inline void crouch_lookup_pan(CrouchPlayer& p, std::uint8_t floor_mode, std::int32_t limit, bool look_down) {
    if (!p.has_linked) return;
    const bool normal = p.swap_inputs==0&&floor_mode!=2;
    if (normal==look_down) {
        if (p.camera_offset<limit) p.camera_offset = rs_add(p.camera_offset, 2);
    } else {
        if (p.camera_offset>-limit) p.camera_offset = rs_sub(p.camera_offset, 2);
    }
}

// Standing up when the button is released.
template <class Engine>
inline void crouch_lookup_release(CrouchPlayer& p, std::uint16_t anim_speed, bool any_input, Engine& engine) {
    if (p.field_36c!=0) {   // the crouch / look animation runs back, State_Ground once it is done or on input
        p.anim_speed = anim_speed;
        if (p.frame_id==0||any_input) state_set(p.state, kStateGround);
        return;
    }
    state_set(p.state, kStateGround);
    engine.set_animation(p, p.ani_frames, kAnimIdle, true, 0);
    engine.state_ground(p);
}

// State_Crouch.
template <class Engine>
inline void state_crouch(CrouchPlayer& p, const CrouchScene& scene, Engine& engine) {
    crouch_lookup_common(p);
    p.input_left = 0;
    p.input_right = 0;
    engine.ground_movement(p);
    state_set(p.gravity_state, kGravityFalse);
    state_set(p.air_state, kStateAir);
    if (p.input_down!=1) {
        if (p.field_36c!=0) {
            crouch_lookup_release(p, 0x80, p.input_left!=0||p.input_right!=0, engine);
            if (p.jump_press==1) engine.jump_start(p);
            return;
        }
        crouch_lookup_release(p, 0x80, false, engine);
        return;
    }
    engine.set_animation(p, p.ani_frames, kAnimCrouch, false, 1);
    if (p.frame_id==4) p.anim_speed = 0;   // hold the last crouch frame
    if (p.look_timer<0x3c) ++p.look_timer;
    else crouch_lookup_pan(p, scene.floor_mode, 0x60, true);
    if (p.jump_press!=1) return;
    // Spindash start: dust cloud, Spindash animation, charge cleared, charge sound, speed 0.
    SpindashDust& d = engine.spawn_spindash_dust(p, scene.dust_class, p.x, p.y);
    engine.set_animation(d, scene.dust_frames, 1, true, 0);
    state_set(d.state, kDustSpinDash);
    d.draw_group = p.draw_group;
    engine.set_animation(p, p.ani_frames, kAnimSpindash, true, 0);
    state_set(p.state, kStateSpindash);
    p.charge = 0;
    p.charge_count = 0;
    engine.play_sfx(scene.sfx_charge);
    p.ground_speed = 0;
}

// State_LookUp.
template <class Engine>
inline void state_lookup(CrouchPlayer& p, const CrouchScene& scene, Engine& engine) {
    crouch_lookup_common(p);
    state_set(p.gravity_state, kGravityFalse);
    state_set(p.air_state, kStateAir);
    if (p.input_up!=1) {
        if (p.field_36c!=0) {
            engine.ground_movement(p);
            p.anim_speed = 0x40;
            if (p.jump_press==1) {engine.jump_start(p);return;}
            crouch_lookup_release(p, 0x40, p.input_left==1||p.input_right==1, engine);
            return;
        }
        crouch_lookup_release(p, 0x40, false, engine);
        return;
    }
    engine.set_animation(p, p.ani_frames, kAnimLookUp, false, 1);
    p.input_left = 0;
    p.input_right = 0;
    engine.ground_movement(p);
    if (p.frame_id==5) p.anim_speed = 0;   // hold the last look-up frame
    if (p.look_timer<scene.look_delay) ++p.look_timer;
    else crouch_lookup_pan(p, scene.floor_mode, scene.look_limit, false);
    if (p.jump_press!=1) return;
    if (p.up_jump.callback!=0) state_run(p.up_jump, p, engine);   // e.g. a character's up + jump move
    else engine.jump_start(p);
}

}  // namespace s3k_player
