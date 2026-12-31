// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_abilities.hpp"

namespace s3k_player {

constexpr std::uint64_t kStateHammerRush = 0x1ea4a0;   // after a charged hammer landing (no debug name)
constexpr std::int32_t kHammerCharge = 20;             // updates of held jump to charge
constexpr std::int32_t kHammerRushTime = 60;           // longest rush

struct HammerPlayer {
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t input_left = 0, input_right = 0;
    std::int32_t jump_hold = 0;
    std::int32_t hammer_timer = 0;
    std::uint8_t hammer_flag = 0;
};

struct HammerScene {
    std::uint8_t floor_mode = 0;
    std::uint32_t flags_c2cb4 = 0;
    std::uint16_t sfx_charge = 0;
    std::uint16_t sfx_slam = 0;
};

// Facing left exactly (flags 1 or 3, i.e. bit 0 set and nothing above bit 1): 6px left, else right.
inline std::int32_t hammer_speed(std::uint8_t flags) {
    return flags==1||flags==3 ? -0x60000 : 0x60000;
}

// stop charging (also inlined in Action_DblJumpAmy).
template <class Engine>
inline void hammer_reset(HammerPlayer& p, const HammerScene& s, Engine& e) {
    p.hammer_timer = 0;
    e.stop_sfx(s.sfx_charge);
    p.hammer_flag = static_cast<std::uint8_t>((~(s.flags_c2cb4>>4))&1);
}

// the hammer drop.
template <class Engine>
inline void state_hammer_drop(HammerPlayer& p, const HammerScene& s, Engine& e) {
    e.air_control(p);
    if (p.jump_hold!=0) {
        if (p.hammer_flag!=0&&++p.hammer_timer==kHammerCharge) {   // fully charged
            p.hammer_flag = 0;
            e.play_sfx(s.sfx_charge);
        }
    } else if (p.hammer_timer>=kHammerCharge) {   // let go after charging: the charge is lost
        p.hammer_timer = 0;
        e.stop_sfx(s.sfx_charge);
    }
    if (p.on_ground==0) return;
    if (p.hammer_timer>=kHammerCharge) {   // charged landing: slam and rush off
        e.play_sfx(s.sfx_slam);
        p.ground_speed = hammer_speed(p.flags);
        hammer_reset(p, s, e);
        e.set_animation(p, p.ani_frames, 0x47, false, 0);
        state_set(p.state, kStateHammerRush);
    } else {
        state_set(p.state, kStateGround);
    }
}

// the hammer rush, 6px a frame while jump stays held (at most 60 updates).
template <class Engine>
inline void state_hammer_rush(HammerPlayer& p, const HammerScene& s, Engine&) {
    state_set(p.gravity_state, p.on_ground==0 ? kGravityTrue : kGravityFalse);
    ++p.hammer_timer;
    if (p.jump_hold!=0&&p.hammer_timer<kHammerRushTime&&p.ground_speed!=0) {
        if (p.input_right!=0) {
            p.flags = s.floor_mode==2 ? (p.flags|1) : (p.flags&0xfe);
        } else if (p.input_left!=0) {
            p.flags = s.floor_mode==2 ? (p.flags&0xfe) : (p.flags|1);
        }
        p.ground_speed = hammer_speed(p.flags);
        // Keep rushing unless on a wall or ceiling (angle 0x41..0xc0; floor mode 2: outside it).
        const bool steep = static_cast<std::uint32_t>(p.angle)-0x41u<=0x7fu;
        if (s.floor_mode==0) { if (!steep) return; }
        else if (s.floor_mode==2) { if (steep) return; }
        else return;
    }
    p.hammer_timer = 0;
    state_set(p.state, p.on_ground==0 ? kStateAir : kStateGround);
}

}  // namespace s3k_player
