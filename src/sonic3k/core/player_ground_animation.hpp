// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"
namespace s3k_player {

constexpr std::uint64_t kDustState = 0x1c7520;   // state given to the skid dust entity

enum : std::uint16_t {
    kAnimBored1 = 1, kAnimBored2 = 2, kAnimRun = 11, kAnimDash = 13, kAnimPush = 21,
    kAnimBalance1 = 25, kAnimBalance2 = 26,
};

struct GroundAnimPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::uint8_t flags = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t collision_plane = 0;
    std::uint64_t state = 0;
    std::int32_t jog_threshold = 0;
    std::int32_t dash_threshold = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t frame_count = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t character_id = 0;
    std::int32_t field_1ac = 0;
    std::int32_t idle_timer = 0;
    std::int32_t skid_timer = 0;
    std::int32_t push = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t acceleration = 0;
    std::int32_t balance_mask = 0;
    std::int32_t sensor[5] = {0, 0, 0, 0, 0};
    std::int32_t sensor_depth = 0;
    std::int32_t field_36c = 0;
};

// Scene and static values the routine reads.
struct GroundAnimScene {
    std::uint8_t floor_mode = 0;
    std::uint8_t flags_c2cb4 = 0;
    std::uint8_t byte_4 = 0;
    std::uint16_t sfx_skid = 0;
    std::uint16_t dust_class = 0;
};

inline std::int32_t anim_abs(std::int32_t v) {
    return v<0 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(v)) : v;
}
inline std::int32_t anim_mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t anim_add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}

// idle and bored animations by character. Called at a standstill on level ground.
template <class Engine>
inline void idle_animation(GroundAnimPlayer& p, Engine& engine) {
    auto set = [&](std::uint16_t a) {engine.set_animation(p, p.ani_frames, a, false, 0);};
    const std::int32_t t = p.idle_timer;
    switch (p.character_id) {
    case 1:
        if (p.field_36c!=0) {
            if (t==0x2d0&&p.field_1e8==0&&p.field_1f4!=2) {
                if (p.animation!=kAnimBored2) set(kAnimBored2);
                else if (p.frame_id==0x43) p.idle_timer = 0;
                return;
            }
            p.idle_timer = t+1;
            if (t<0xf0) set(kAnimIdle);
            else if (p.animation!=kAnimBored1) set(kAnimBored1);
            else if (p.frame_id==0x29) p.idle_timer = 0;
        } else if (t>=0xf0&&p.field_1f4==0) {
            set(kAnimBored1);
        } else {
            p.idle_timer = t+1;
            set(kAnimIdle);
        }
        return;
    case 2:   // Tails
        if (p.field_36c!=0) {
            if (t<0xf0) {p.idle_timer = t+1;set(kAnimIdle);}
            else if (p.animation!=kAnimBored1) set(kAnimBored1);
            else if (p.frame_id==0x2d) p.idle_timer = 0;
        } else if (t<0xf0) {
            p.idle_timer = t+1;set(kAnimIdle);
        } else {
            set(kAnimBored1);
        }
        return;
    case 4:   // Knuckles
        if (p.field_36c!=0) {
            if (t<0xf0) {p.idle_timer = t+1;set(kAnimIdle);}
            else if (p.animation!=kAnimBored1) set(kAnimBored1);
            else if (p.frame_id==0x45) p.idle_timer = 0;
        } else if (t<0xf0) {
            p.idle_timer = t+1;set(kAnimIdle);
        } else {
            set(kAnimBored1);   // restart the timer once the bored animation has played through
            if (p.frame_id==static_cast<std::int32_t>(p.frame_count)-1) p.idle_timer = 0;
        }
        return;
    case 8:   // Amy: Bored 2 at exactly 1087 updates
        if (t==0x43f&&p.field_1e8==0) {
            if (p.animation!=kAnimBored2) set(kAnimBored2);
            return;
        }
        p.idle_timer = t+1;
        if (t<0xf0) set(kAnimIdle);
        else if (p.animation!=kAnimBored1) set(kAnimBored1);
        return;
    default:
        return;
    }
}

// ground animation (skid, push, balance, idle, walk, run, dash).
template <class Engine>
inline void ground_animation(GroundAnimPlayer& p, const GroundAnimScene& scene, Engine& engine) {
    auto set = [&](std::uint16_t a, std::int32_t frame) {engine.set_animation(p, p.ani_frames, a, false, frame);};
    const std::uint8_t fm = scene.floor_mode;
    const std::uint8_t eff = static_cast<std::uint8_t>((fm<<6)+p.angle);

    if (p.skid_timer>0) {
        const std::uint16_t a = p.animation;
        if (a==kAnimSkid) {   // skid continues while the speed points the way the player faces
            const std::uint16_t speed = p.anim_speed;
            const bool left = (p.flags&1)!=0;
            if (!(left ? p.ground_speed<0 : p.ground_speed>0)) {
                set(kAnimWalk, 0);
                p.skid_timer = 0;
            }
            p.anim_speed = speed;
        } else if (a!=kAnimSkidTurn&&p.state==kStateGround) {   // start skidding
            const std::int32_t s = anim_abs(p.ground_speed);
            set(kAnimSkid, 0);
            if (s<0x60000) p.skid_timer = anim_add(p.skid_timer, -8);
            else p.anim_speed = s<0xa0000 ? 0x90 : 0x40;
            engine.play_sfx(scene.sfx_skid);
            state_set(engine.spawn_dust(p, scene.dust_class, p.x, p.y), kDustState);
        } else if (p.frame_id==static_cast<std::int32_t>(p.frame_count)-1) {   // turn finished
            p.flags ^= 1;
            p.skid_timer = 1;
            set(kAnimWalk, 0);
        }
        --p.skid_timer;
        p.balance_mask = 0;
        return;
    }

    if (static_cast<std::uint32_t>(p.push)+2u>4u) {   // pushing against a wall
        if (p.push<-3) p.push = -3;
        else if (p.push>3) p.push = 3;
        set(kAnimPush, 0);
        p.balance_mask = 0;
        return;
    }

    if (p.ground_speed==0&&(static_cast<std::uint8_t>(eff-0x20)>0xc0||p.swap_inputs==1)) {
        // Standing on level ground: probe for a ledge below five points along the floor.
        const std::int32_t sx = p.x, sy = p.y;
        if (p.balance_mask>=0&&fm<=3) {
            const std::int32_t depth = p.sensor_depth;
            const std::int32_t neg = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(depth));
            for (int i = 0;i<5;++i) {
                const std::int32_t s = p.sensor[i];
                std::int32_t xo = 0, yo = 0;
                switch (fm) {
                case 0: xo = s;yo = depth;break;
                case 1: xo = depth;yo = s;break;
                case 2: xo = s;yo = neg;break;
                default: xo = neg;yo = s;break;
                }
                const std::int32_t hit = engine.tile_grip(p, p.collision_layers, fm, p.collision_plane, xo, yo, 10);
                p.balance_mask = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.balance_mask)|(static_cast<std::uint32_t>(hit)<<i));
            }
        }
        p.y = sy;
        p.x = sx;
        const bool second = p.field_1f4!=2&&(p.character_id==1||p.character_id==8);
        const auto face = [&](bool left_when_floor) {   // in other floor modes the facing is mirrored
            const bool left = fm!=0 ? !left_when_floor : left_when_floor;
            p.flags = left ? (p.flags|1) : (p.flags&0xfe);
        };
        switch (p.balance_mask) {
        case 1:  face(true);set(second ? kAnimBalance2 : kAnimBalance1, 0);break;
        case 16: face(false);set(second ? kAnimBalance2 : kAnimBalance1, 0);break;
        case 2: case 3:   face(true);set(kAnimBalance1, 0);break;
        case 8: case 24:  face(false);set(kAnimBalance1, 0);break;
        default: idle_animation(p, engine);break;
        }
        p.balance_mask = 0;
        return;
    }

    p.field_1ac = 0;p.idle_timer = 0;
    const std::int32_t s = anim_abs(p.ground_speed);
    const std::int32_t extra = p.field_1f4==2 ? 0x20000 : 0;
    const bool dash_scene = (scene.flags_c2cb4&4)!=0;
    const std::int32_t run_limit = dash_scene&&scene.byte_4==1 ? 0x98000 : 0x68000;
    if (s<anim_add(extra, p.jog_threshold)) {   // walk
        const std::uint16_t a = p.animation;
        if (a==kAnimJog) {
            if (p.frame_id==9) set(kAnimWalk, 9);
        } else {
            set(kAnimWalk, a==kAnimFall ? p.frame_id : 0);
        }
        p.jog_threshold = 0x60000;
        p.dash_threshold = p.field_36c==0 ? 0x70000 : 0xa0000;
        p.anim_speed = static_cast<std::uint16_t>(anim_mul(s, 0x3c)/0x60000+0x14);
    } else if (s>=anim_add(extra, p.dash_threshold)
               &&((p.character_id==1&&dash_scene)||p.character_id==2)) {   // dash
        set(kAnimDash, 0);
        p.jog_threshold = 0x58000;
        p.dash_threshold = p.field_36c!=0 ? 0x98000 : run_limit;
    } else {   // run
        set(kAnimRun, 0);
        const std::int32_t m = p.field_36c;
        if (m!=0) {
            const std::uint16_t v = static_cast<std::uint16_t>(anim_mul(s, 80)/0x60000);
            p.anim_speed = v<=0x200 ? v : std::uint16_t(0x200);
        } else if (s>anim_add(anim_mul(p.acceleration, 2), 0x60000)) {
            p.anim_speed = s<0x70000 ? 0xa0 : 0xf0;
        } else {
            p.anim_speed = 0x50;
        }
        p.jog_threshold = 0x58000;
        p.dash_threshold = m!=0 ? 0xa0000 : run_limit;
    }
    p.balance_mask = 0;
}

}  // namespace s3k_player
