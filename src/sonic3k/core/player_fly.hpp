// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_abilities.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateFlyBoss = 0x1e8540;       // State_FlyBoss
constexpr std::uint64_t kStateFlyToPlayer = 0x1e89e0;   // State_FlyToPlayer
constexpr std::uint64_t kStateCarried = 0x1e69b0;       // State_Carried
constexpr std::int32_t kFlyDuration = 0x1e0;            // 480 updates

struct FlyPlayer {
    std::int32_t y = 0;
    std::int32_t vy = 0;
    std::int32_t on_ground = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t fly_timer = 0;
    std::int32_t hover_timer = 0;
    std::int32_t underwater = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t field_20c = 0;
    std::int32_t fly_accel = 0;
    std::int32_t jump_press = 0;
    std::int32_t field_36c = 0;
};

struct FlyScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_0 = 0;          // scene +0 (3: no carrying)
    std::uint16_t slot = 0;
    std::int32_t bounds_top[4] = {};
    std::int32_t bounds_bottom[4] = {};
};

// Rising: upward in floor mode 0, downward in floor mode 2.
inline bool fly_rising(std::int32_t vy, std::uint8_t fm) {
    return (vy<0&&fm==0)||(vy>0&&fm==2);
}

template <class Player, class Leader>
inline std::uint16_t fly_tired_animation(const Player& p, const Leader& leader) {
    const bool carrying = leader.state.callback==kStateCarried;
    if (p.underwater==0) return carrying ? 0x4f : 0x4c;
    return carrying ? 0x52 : 0x51;
}

// State_Fly (any player type with the FlyPlayer fields).
template <class Player, class Engine>
inline void state_fly(Player& p, const FlyScene& s, Engine& e) {
    e.air_control(p);
    if (p.on_ground!=0) {
        state_set(p.state, kStateGround);
        state_set(p.gravity_state, kGravityTrue);
        return;
    }
    const std::uint16_t idx = p.field_20c==1 ? 0 : s.slot;
    auto& leader = e.leader_entity(0);
    const std::uint8_t fm = s.floor_mode;
    if (fm==0||fm==2) {
        // The lift fades after a rise of over 1px or 60 updates of hovering (vy in -1px..0, mirrored).
        const std::int32_t vy = p.vy;
        const bool hover = fm==0 ? (vy>=-0x10000&&vy<=0) : (vy>=0&&vy<=0x10000);
        if ((fm==0&&vy<-0x10000)||(fm==2&&vy>0x10000)) p.fly_accel = 0x800;
        else if (hover) {
            if (p.hover_timer<60) ++p.hover_timer;
            else p.fly_accel = 0x800;
        }
        const bool boss_ok = p.state.callback!=kStateFlyBoss||leader.field_30c==3;
        if (fm==0) {
            p.vy = rs_add(p.fly_accel, p.vy);
            if (p.y<rs_add(s.bounds_top[idx], 0x100000)&&boss_ok&&p.vy<0) p.vy = 0;
        } else {
            p.vy = rs_sub(p.vy, p.fly_accel);
            if (p.y>rs_sub(s.bounds_bottom[idx], 0x100000)&&boss_ok&&p.vy>0) p.vy = 0;
        }
    }
    if (s.scene_0!=3&&p.field_1e8==0&&leader.field_1e8==0) e.carry(p, leader);

    const bool carrying = leader.state.callback==kStateCarried;
    if (p.fly_timer>=kFlyDuration) {
        e.set_animation(p, p.ani_frames, fly_tired_animation(p, leader), false, 0);
        return;
    }
    const bool fast = p.field_36c==1;
    if (p.underwater==0) {
        const std::uint16_t anim = carrying ? (fly_rising(p.vy, fm) ? 0x4d : 0x4e) : 0x4b;
        e.set_animation(p, p.ani_frames, anim, false, 0);
        if (fly_rising(p.vy, s.floor_mode)) p.anim_speed = fast ? 0x100 : 0x80;
        else p.anim_speed = fast ? 0x80 : 0x40;
    } else if (carrying) {
        e.set_animation(p, p.ani_frames, 0x52, false, 0);
    } else {
        e.set_animation(p, p.ani_frames, 0x50, false, 0);
        if (fly_rising(p.vy, s.floor_mode)) p.anim_speed = fast ? 0x80 : 0x40;
        else p.anim_speed = fast ? 0x40 : 0x20;
    }
    p.fly_timer = rs_add(p.fly_timer, 1);
    if (p.fly_timer==kFlyDuration) {
        e.set_animation(p, p.ani_frames, fly_tired_animation(p, leader), false, 0);
        return;
    }
    if (p.jump_press==1&&(p.underwater==0||leader.state.callback!=kStateCarried)) {
        p.fly_accel = -0x2000;
        p.hover_timer = 0;
    }
}

}  // namespace s3k_player
