// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_abilities.hpp"
#include "player_climb.hpp"

namespace s3k_player {

constexpr std::uint64_t kDustPuff = 0x1c74b0;   // Dust State_DustPuff

struct DropDashDust {
    std::int32_t x = 0, y = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
};

struct DropDashPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0;
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    StateSlot gravity_state;
    bool has_camera = false;
    std::int32_t camera_screen = 0;
    StateSlot camera_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t camera_lag = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t super_state = 0;
    std::int32_t ability_flag = 0;
    std::int32_t input_left = 0, input_right = 0;
    std::int32_t jump_hold = 0;
};

struct DropDashScene {
    std::uint8_t floor_mode = 0;
    std::int32_t zone_220 = 0;
    std::uint16_t dust_class = 0;      // Dust static +0
    std::uint16_t dust_frames = 0;     // Dust static +4
    std::uint16_t sfx_charge = 0;
    std::uint16_t sfx_release = 0;
    std::uint16_t sfx_release_super = 0;
};

// State_DropDash.
template <class Engine>
inline void state_drop_dash(DropDashPlayer& p, const DropDashScene& s, Engine& e) {
    if (p.on_ground!=1) {
        if (p.jump_hold==1) {   // still charging
            e.air_control(p);
            state_set(p.gravity_state, kGravityTrue);
            p.anim_speed = static_cast<std::uint16_t>(p.anim_speed+8);
            if (p.anim_speed>0x100) p.anim_speed = 0x100;
        } else if (p.state.callback==kStateDropDash) {   // released in the air
            p.ability_flag = 0;
            e.set_animation(p, p.ani_frames, kAnimJump, false, 0);
            state_set(p.state, kStateAir);
        }
        return;
    }

    // Landed: dash off in the held direction.
    state_set(p.gravity_state, kGravityFalse);
    const bool swapped = p.swap_inputs==1||s.floor_mode==2;
    const std::int32_t left = swapped ? p.input_right : p.input_left;
    const std::int32_t right = swapped ? p.input_left : p.input_right;
    if (right==1) p.flags &= 0xfe;
    if (left==1) p.flags |= 1;
    std::int32_t speed = 0x80000, cap = 0xc0000;
    if (p.super_state==2) {
        speed = 0xc0000;
        cap = 0xd0000;
        if (p.has_camera) e.camera_shake(p.camera_screen, 6, 6, 1, 1);
    }
    if ((p.flags&1)==0) {
        if (p.vx>=0) {
            p.ground_speed = rs_add(p.ground_speed>>2, speed);
            if (p.ground_speed>cap) p.ground_speed = cap;
        } else {
            p.ground_speed = p.angle!=0 ? rs_add(p.ground_speed>>1, speed) : speed;
        }
    } else {
        if (p.vx<=0) {
            p.ground_speed = rs_sub(p.ground_speed>>2, speed);
            if (p.ground_speed<-cap) p.ground_speed = -cap;
        } else {
            p.ground_speed = p.angle!=0 ? rs_sub(p.ground_speed>>1, speed) : -speed;
        }
    }
    if (p.has_camera&&s.zone_220==0) {
        p.camera_lag = 8;
        state_set(p.camera_state, kCameraFollowY);
    }
    const Hitbox* hb = e.hitbox(p, 0);
    DropDashDust& dust = e.spawn_dust(p, s.dust_class, p.x, p.y);
    e.set_dust_animation(dust, s.dust_frames, 2, true, 0);
    state_set(dust.state, kDustPuff);
    if (s.floor_mode==0) {
        dust.y = rs_add(dust.y, static_cast<std::int32_t>(static_cast<std::uint32_t>(hb->bottom)<<16));
        dust.flags = p.flags;
    } else if (s.floor_mode==2) {
        dust.y = rs_add(dust.y, static_cast<std::int32_t>(~(static_cast<std::uint32_t>(hb->bottom)<<16)));
        dust.flags = static_cast<std::uint8_t>(p.flags^1);
    }
    dust.draw_group = p.draw_group;
    e.stop_sfx(s.sfx_charge);
    e.play_sfx(p.super_state==2 ? s.sfx_release_super : s.sfx_release);
    e.roll_start(p);
}

}  // namespace s3k_player
