// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_fly.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateStatic = 0x15fa20;   // State_Static
constexpr std::uint64_t kInputNull = 0x1e4590;     // Input_NULL
constexpr std::uint64_t kStateDeath = 0x1e7ac0;    // State_Death
constexpr std::uint64_t kStateDrown = 0x1e7f80;    // State_Drown

struct FlyMarker {
    std::int32_t x = 0, y = 0;
};

struct FlyCamera {
    std::int32_t x = 0, y = 0;
    bool targets_marker = false;
    std::int32_t screen = 0;
};

struct FlyPartner {                    // the leading player (entity 0) or the Zone stand-in
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::uint16_t field_3e = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    StateSlot gravity_state;
    StateSlot input_state;
    StateSlot saved_input;
    std::int32_t underwater = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t input_up = 0, input_down = 0, input_left = 0, input_right = 0;
    std::int32_t jump_press = 0, jump_hold = 0;
    std::int32_t field_30c = 0;
};

struct FlyScriptPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t field_48 = 0, field_4c = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_flags = 0;
    std::uint8_t field_5d = 0;
    StateSlot state;
    StateSlot gravity_state;
    FlyCamera* camera = nullptr;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t field_196 = 0;
    std::int32_t character_id = 0;
    std::int32_t fly_timer = 0;
    std::int32_t hover_timer = 0;
    std::int32_t field_1c4 = 0;
    std::int32_t field_1cc = 0;
    std::int32_t underwater = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t field_20c = 0;
    std::int32_t fly_accel = 0;
    std::int32_t input_up = 0, input_down = 0, input_left = 0, input_right = 0;
    std::int32_t jump_press = 0, jump_hold = 0;
    std::int32_t arrived = 0;
    std::int32_t field_30c = 0;
    FlyMarker* marker = nullptr;
    std::int32_t field_36c = 0;
};

struct FlyBossScene {
    FlyScene fly;
    std::int32_t screen_y = 0;
    std::int32_t screen_h = 0;
    std::uint16_t sfx_boss = 0;
};

struct FlyToScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_0 = 0;          // scene +0
    std::int32_t scene_4c34a8 = 0;
    std::int32_t screen_y = 0, screen_w = 0, screen_h = 0, center_x = 0, center_y = 0;
    bool has_water = false;
    std::int32_t water_level = 0;
    std::int32_t zone_220 = 0;
    std::uint8_t zone_261 = 0;
    std::uint16_t static_0 = 0;        // Player static +0
    std::int32_t static_1218 = 0;
    std::int32_t dest_x = 0, dest_y = 0;
};

inline std::int32_t fly_ypix(std::int32_t y) {
    return static_cast<std::int16_t>(static_cast<std::uint32_t>(y)>>16);
}
inline void fly_set_ypix(std::int32_t& y, std::int32_t v) {
    y = static_cast<std::int32_t>((static_cast<std::uint32_t>(y)&0xffffu)|(static_cast<std::uint32_t>(v)&0xffffu)<<16);
}
inline std::int32_t fly_shl16(std::int32_t v) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16);
}
inline std::int32_t fly_abs(std::int32_t v) {
    return v<0 ? rs_sub(0, v) : v;
}
template <class P>
inline void fly_clear_inputs(P& p) {
    p.input_up = p.input_down = p.input_left = p.input_right = p.jump_press = p.jump_hold = 0;
}

// State_FlyBoss, then State_Fly with a fresh flight timer of 120.
template <class Engine>
inline void state_fly_boss(FlyScriptPlayer& p, const FlyBossScene& s, Engine& e) {
    const std::int32_t top = rs_add(rs_sub(s.screen_h, 0x38), s.screen_y);      // turn back below this
    const std::int32_t bottom = rs_add(rs_add(s.screen_h, 0x40), s.screen_y);   // the screen bottom
    if (p.field_196!=0) {
        FlyPartner& l = e.leader_entity(0);
        switch (l.field_30c) {
        case 0:   // sink to the bottom and pick the leader up
            l.input_up = l.input_down = 0;
            p.input_up = p.input_down = 0;
            p.jump_press = 0;
            p.hover_timer = 0x63;
            p.vy = rs_add(p.vy, 0x1c00);
            if (fly_ypix(p.y)>rs_sub(bottom, 0x18)) {
                fly_set_ypix(p.y, rs_sub(bottom, 0x18));
                p.vx = p.vy = 0;
                p.flags &= 0xfe;
                l.vx = l.vy = 0;
                fly_set_ypix(l.y, fly_ypix(p.y)+0xe);
                p.x = l.x;
                l.flags &= 0xfe;
                e.restore_input(l);
                if (l.state.callback==kStateCarried) {
                    l.field_30c = 2;
                } else {
                    state_set(l.state, kStateAir);
                    l.field_30c = 1;
                }
            }
            break;
        case 1:
            l.input_down = 0;
            p.jump_press = 0;
            p.vx = p.vy = 0;
            fly_set_ypix(p.y, rs_sub(bottom, 0x18));
            if (fly_ypix(l.y)>bottom) {
                l.vx = 0;
                l.x = p.x;
                fly_set_ypix(l.y, fly_ypix(p.y)+0x12);
                e.carry(p, l);
            }
            if (l.state.callback==kStateCarried) {
                p.flags &= 0xfe;
                p.jump_press = 1;
                fly_set_ypix(p.vy, -1);
                p.field_1c4 = 0;
                p.field_1cc = 0;
                p.field_5d = 1;
                l.vx = l.vy = 0;
                l.flags &= 0xfe;
                l.field_30c = 2;
            }
            break;
        case 2:   // rise
            p.jump_press = 1;
            if (fly_ypix(p.y)<top) l.field_30c = 3;
            l.input_down = 0;
            break;
        case 3:
            p.jump_press = 0;
            if (l.state.callback==kStateCarried) {
                p.jump_press = l.input_up!=0;
                if (l.input_down==0&&p.vy>=0x10c00) {
                    p.vy = 0x10c00;
                    p.jump_press = 1;
                }
            }
            if (fly_ypix(p.y)>bottom) {
                fly_set_ypix(p.y, bottom);
                p.vx = p.vy = 0;
                l.field_30c = 4;
                e.play_sfx(s.sfx_boss);
            }
            if (fly_ypix(p.y)>rs_sub(bottom, 0x30)) {
                p.jump_press = 1;
                l.field_30c = 2;
            }
            break;
        case 4:
            p.jump_press = 0;
            p.vx = p.vy = 0;
            fly_set_ypix(p.y, bottom);
            break;
        default:
            break;
        }
        // The leader fell off the screen bottom: hold him there (State_Static, no input, no gravity).
        if (l.state.callback!=kStateStatic&&l.field_30c>1&&fly_ypix(l.y)>rs_add(bottom, 0x20)) {
            fly_set_ypix(l.y, rs_add(bottom, 0x20));
            l.vx = l.vy = 0;
            fly_clear_inputs(l);
            if (l.input_state.callback!=kInputNull) l.saved_input = l.input_state;
            state_set(l.input_state, kInputNull);
            state_set(l.gravity_state, kGravityNull);
            state_set(l.state, kStateStatic);
            l.field_30c = 0;
        }
    } else {
        switch (p.field_30c) {
        case 0:
            p.input_up = p.input_down = 0;
            p.hover_timer = 0x63;
            p.vy = rs_add(p.vy, 0x1c00);
            if (fly_ypix(p.y)>rs_sub(bottom, 0x18)) {
                fly_set_ypix(p.y, rs_sub(bottom, 0x18));
                p.vx = p.vy = 0;
                p.flags &= 0xfe;
                p.field_30c = 2;
            }
            break;
        case 1:
            p.vx = p.vy = 0;
            fly_set_ypix(p.y, rs_sub(bottom, 0x18));
            p.field_1c4 = 0;
            fly_set_ypix(p.vy, -1);
            p.field_1cc = 0;
            p.field_5d = 1;
            p.jump_press = 1;
            p.flags &= 0xfe;
            p.field_30c = 2;
            break;
        case 2:
            p.jump_press = 1;
            if (fly_ypix(p.y)<top) p.field_30c = 3;
            break;
        case 3:
            if (fly_ypix(p.y)>bottom) {
                fly_set_ypix(p.y, bottom);
                p.vx = p.vy = 0;
                p.field_30c = 2;
                p.flags &= 0xfe;
            }
            break;
        case 4:
            p.jump_press = 0;
            p.vx = p.vy = 0;
            fly_set_ypix(p.y, bottom);
            break;
        default:
            break;
        }
        if (fly_ypix(p.y)>rs_add(bottom, 0x20)) {
            fly_set_ypix(p.y, rs_add(bottom, 0x20));
            p.vx = p.vy = 0;
            fly_clear_inputs(p);
            p.field_30c = 0;
        }
    }
    p.fly_timer = 0x78;
    state_fly(p, s.fly, e);
}

template <class Engine>
inline void state_fly_to_player(FlyScriptPlayer& p, FlyToScene& s, Engine& e) {
    FlyPartner& target = p.field_196==0 ? e.zone_player() : e.leader_entity(0);
    s.static_1218 = 0;
    const std::int32_t ch = p.character_id;
    const bool flier = ch==2||ch==4;
    p.field_48 = p.field_4c = 0;
    FlyMarker& m = *p.marker;
    if (ch!=2) {
        if (ch==4) {
            e.set_animation(p, p.ani_frames, 0x47, false, 0);
            p.scale_x = p.scale_y = 0x200;
            p.draw_flags &= 0xfb;
        } else {
            e.set_animation(p, p.ani_frames, kAnimJump, false, 0);
        }
    } else {
        const std::uint16_t anim = s.has_water&&m.y>s.water_level ? 0x50 : 0x4b;
        e.set_animation(p, p.ani_frames, anim, false, 0);
        p.scale_x = p.scale_y = 0x200;
        p.draw_flags &= 0xfb;
    }
    // Note: the original reads the water object here without checking for one.
    p.draw_group = target.underwater!=0&&target.y<s.water_level ? target.draw_group : s.zone_261;

    // A marker off the screen around the target restarts at the screen top (bottom in floor mode 2).
    const std::int32_t hx = fly_shl16(rs_add(s.center_x, s.screen_w)), hy = fly_shl16(rs_add(s.center_y, s.screen_h));
    if (m.x<rs_sub(target.x, hx)||m.x>rs_add(target.x, hx)||m.y<rs_sub(target.y, hy)||m.y>rs_add(hy, target.y)) {
        m.x = target.x;
        m.y = target.y;
        if (s.floor_mode==0) m.y = fly_shl16(rs_sub(s.screen_y, 0x80));
        else if (s.floor_mode==2) m.y = fly_shl16(rs_add(rs_add(s.screen_h, 0x80), s.screen_y));
    }
    if (p.camera&&s.scene_0!=1&&!p.camera->targets_marker) {
        p.camera->x = m.x;
        p.camera->y = m.y;
        e.camera_set_target(p.camera->screen, m);
    }

    std::int32_t dist_x = 0;
    if (p.arrived==0&&!flier) {   // drop in: shrinking from 16x over the swing of a sine
        p.draw_group = s.zone_261;
        if (s.floor_mode==0) {
            m.x = s.dest_x;
            m.y = fly_shl16(rs_add(s.screen_y, rs_add(s.center_y, 0x20)));
            const std::int32_t sn = e.sin512(p.angle);
            m.y = rs_add(m.y, static_cast<std::int32_t>(static_cast<std::uint32_t>(rs_sub(s.center_y, 0x20))*
                                                         static_cast<std::uint32_t>(sn)<<8));
        } else if (s.floor_mode==2) {
            m.x = s.dest_x;
            m.y = fly_shl16(rs_add(s.screen_y, rs_sub(s.center_y, 0x20)));
            const std::int32_t sn = e.sin512(p.angle);
            const std::int32_t d = rs_sub(0, static_cast<std::int32_t>(static_cast<std::uint32_t>(rs_add(s.center_y, 0x20))*
                                                                       static_cast<std::uint32_t>(sn)));
            m.y = rs_add(m.y, static_cast<std::int32_t>(static_cast<std::uint32_t>(d)<<8));
        }
        p.draw_flags |= 4;
        const std::int32_t a = p.angle;
        const std::int32_t sc = rs_sub(rs_sub(0x2000, static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<4)),
                                       static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<3));
        p.scale_x = p.scale_y = sc<0x200 ? 0x200 : sc;
        p.angle = rs_add(a, 3);
        if (p.angle<0x200) {
            if (p.angle<0x170) return;
            if (!((m.y>=target.y&&s.floor_mode==0)||(m.y<=target.y&&s.floor_mode==2))) return;
        }
        p.arrived = 1;
        p.scale_x = p.scale_y = 0x200;
        p.draw_flags &= 0xfb;
        p.x = m.x;
        p.y = m.y;
    } else {   // fly toward the destination (1/16 of the distance, 1.5x for the others)
        dist_x = rs_sub(s.dest_x, m.x);
        std::int32_t step = dist_x>>4;
        if (!flier) step = rs_add(step, step>>1);
        const std::int32_t mx = rs_add(m.x, s.zone_220);
        if (mx<=rs_sub(s.dest_x, 0x20000)) {
            p.flags = s.scene_4c34a8!=1 ? (p.flags|1) : (p.flags&0xfe);
            step = rs_add(step>0xc0000 ? 0xc0000 : step, 0x10000);
        } else if (mx>=rs_add(s.dest_x, 0x20000)) {
            p.flags = s.scene_4c34a8!=1 ? (p.flags&0xfe) : (p.flags|1);
            step = rs_sub(step<-0xc0000 ? -0xc0000 : step, 0x10000);
        }
        m.x = rs_add(m.x, step);
        m.x = rs_add(m.x, s.zone_220);
        const std::int32_t climb = flier ? (s.scene_0==1 ? 0x20000 : 0x10000) : 0x30000;
        if (m.y<s.dest_y) {
            m.y = rs_add(m.y, climb);
            if (p.animation==0x4b) p.anim_speed = 1;
            else if (p.animation==0x50) p.anim_speed = 0x3c;
        } else if (m.y>s.dest_y) {
            m.y = rs_sub(m.y, climb);
            if (p.animation==0x4b) p.anim_speed = 2;
            else if (p.animation==0x50) p.anim_speed = 0x28;
        }
        p.x = target.x;
        p.y = target.y;
    }
    const std::uint64_t cb = target.state.callback;
    if (target.field_3e==s.static_0&&cb!=kStateDeath&&cb!=kStateDrown&&cb!=kStateTubeRoll&&
        rs_add(fly_abs(dist_x), s.zone_220)<=0x200000&&fly_abs(rs_sub(s.dest_y, m.y))<0x200000)
        e.arrive(p, target);
}

}  // namespace s3k_player
