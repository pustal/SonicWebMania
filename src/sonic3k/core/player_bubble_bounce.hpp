// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_abilities.hpp"

namespace s3k_player {

constexpr std::uint64_t kShieldBubbleBounce = 0x1f36f0;   // Shield State_BubbleBounce

struct BubbleCamera {
    std::int32_t field_b8 = 0;
    std::int32_t field_bc = 0;
};

struct BubblePlayer {
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    BubbleCamera* camera = nullptr;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t invincibility = 0;
    std::int32_t underwater = 0;
    std::int32_t super_state = 0;
    std::int32_t field_2a4 = 0;
    std::int32_t apply_jump_cap = 0;
    std::int32_t ability_flag = 0;
};

struct BubbleScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_4c34dc = 0;
    std::uint16_t shield_slot_base = 0;
    std::uint16_t shield_frames = 0;   // Shield static +4
    std::uint16_t sfx_bounce = 0;
};

// State_BubbleBounce.
template <class Engine>
inline void state_bubble_bounce(BubblePlayer& p, const BubbleScene& s, Engine& e) {
    if (p.shield!=2||p.invincibility!=0||p.super_state==2) {   // the bubble is gone: plain State_Air
        state_set(p.state, kStateAir);
        return;
    }
    if (p.on_ground==0) {   // diving
        e.air_control(p);
        if (p.vy<0) p.field_2a4 = 0;
        return;
    }
    // Landed: bounce off along the surface normal, 7.5px (4px underwater) plus the ground speed.
    p.field_2a4 = 0;
    p.on_ground = 0;
    const std::int32_t bounce = p.underwater!=1 ? 0x78000 : 0x40000;
    p.vx = rs_mul(e.sin256(p.angle), bounce);
    p.vx = rs_add(rs_mul(e.cos256(p.angle), p.ground_speed), p.vx)>>8;
    p.vy = rs_mul(e.sin256(p.angle), p.ground_speed);
    p.vy = rs_sub(p.vy, rs_mul(e.cos256(p.angle), bounce))>>8;
    if (p.camera) {
        p.camera->field_bc = 1;
        p.camera->field_b8 = 0x200000;
    }
    e.set_animation(p, p.ani_frames, kAnimJump, false, 0);
    const std::int32_t gs = p.ground_speed<0 ? rs_sub(0, p.ground_speed) : p.ground_speed;
    p.anim_speed = static_cast<std::uint16_t>(rs_mul(gs, 0xf0)/0x60000+0x30);
    ShieldEntity& shield = e.shield_at(static_cast<std::uint16_t>(s.shield_slot_base+e.entity_slot(p)));
    AbilityAnimator& shown = s.scene_4c34dc!=0 ? shield.anim2 : shield.anim;
    AbilityAnimator& cleared = s.scene_4c34dc!=0 ? shield.anim : shield.anim2;
    e.set_animation(shown, s.shield_frames, 10, true, 0);
    e.set_animation(cleared, 0xffff, 0, true, 0);
    state_set(shield.state, kShieldBubbleBounce);
    if (p.anim_speed>0xf0) p.anim_speed = 0xf0;
    p.angle = s.floor_mode<<6;
    p.collision_mode = s.floor_mode;
    p.apply_jump_cap = 1;
    p.ability_flag = 1;
    e.play_sfx(s.sfx_bounce);
    state_set(p.state, kStateAir);
}

}  // namespace s3k_player
