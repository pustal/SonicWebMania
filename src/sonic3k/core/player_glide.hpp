// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_roll_spindash.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateGlideLeftCb = 0x1e9290;   // State_GlideLeft
constexpr std::uint64_t kStateGlideRightCb = 0x1e9930;  // State_GlideRight
constexpr std::uint64_t kStateGlideDrop = 0x1e8fc0;     // State_GlideDrop
constexpr std::uint64_t kStateGlideSlide = 0x1e9f70;    // State_GlideSlide
constexpr std::uint64_t kStateClimb = 0x1e6c50;         // State_Climb
constexpr std::uint64_t kStateCrouchCb = 0x1e74e0;      // State_Crouch
constexpr std::uint64_t kDustGlideTrail = 0x1c7670;     // Dust State_GlideTrail

struct GlidePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    bool has_linked = false;
    std::int32_t camera_bc = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t anim_14a = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t glide_angle = 0;
    std::int32_t field_1b0 = 0;
    std::int32_t charge = 0;
    std::int32_t charge_count = 0;
    std::int32_t skid_timer = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t jumping = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t ability_speed = 0;
    std::int32_t input_down = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_press = 0;
    std::int32_t jump_hold = 0;
    std::int32_t ability_timer = 0;
    std::int32_t field_36c = 0;
    std::int32_t field_3a4 = 0;
};

struct GlideScene {
    std::uint8_t floor_mode = 0;
    std::int32_t zone_220 = 0;
    std::int32_t bounds_top = 0;
    std::int32_t bounds_bottom = 0;
    std::uint16_t sfx_charge = 0;
    std::uint16_t sfx_grab = 0;
    std::uint16_t sfx_land = 0;
    std::uint16_t sfx_slide = 0;
    std::uint16_t sfx_super_grab = 0;
    std::uint16_t dust_class = 0;      // Dust static +0
    std::uint16_t dust_frames = 0;     // Dust static +4
};

// Glide close to the top bound (bottom in floor mode 2): no more horizontal motion.
inline void glide_bounds(GlidePlayer& p, const GlideScene& s) {
    if ((p.y<rs_add(s.bounds_top, 0x100000)&&s.floor_mode==0)||
        (p.y>rs_sub(s.bounds_bottom, 0x100000)&&s.floor_mode==2)) {
        p.vx = 0;
        p.ability_speed = 0;
    }
}

// Inlined landing part shared by the glide states (debug name Gravityfalse).
inline void glide_landed_common(GlidePlayer& p) {
    if (p.has_linked) p.camera_bc = 0;
    p.ability_timer = 0;
}

// Touching down while gliding: slide on the floor (or ceiling), otherwise State_Ground.
template <class Engine>
inline void glide_land(GlidePlayer& p, const GlideScene& s, Engine& engine) {
    if (p.collision_mode==s.floor_mode) {
        p.glide_angle = p.field_1b0 = 0;
        state_set(p.state, kStateGlideSlide);
        engine.set_animation(p, p.ani_frames, 0x4a, false, 0);
        if (s.floor_mode==0) p.ground_speed = p.vx;
        else if (s.floor_mode==2) p.ground_speed = rs_sub(0, p.vx);
        SpindashDust& d = engine.spawn_spindash_dust(p, s.dust_class, p.x, p.y);
        state_set(d.state, kDustGlideTrail);
        return;
    }
    state_set(p.state, kStateGround);
    glide_landed_common(p);
    p.skid_timer = 0;
}

template <class Engine>
inline void glide_release(GlidePlayer& p, const GlideScene& s, bool right, Engine& engine) {
    p.vx >>= 2;
    const std::int32_t z = s.zone_220;
    if (!right&&z<-0x10000) {
        const std::int32_t lim = rs_sub(0x10000, z);
        if (p.vx>lim) p.vx = lim;
    } else if (right&&z>0x10000) {
        const std::int32_t lim = rs_sub(z, 0x10000);
        if (p.vx<lim) p.vx = lim;
    }
    p.ability_speed = 0;
    engine.set_animation(p, p.ani_frames, 0x48, false, 0);
    state_set(p.state, kStateGlideDrop);
}

template <class Engine>
inline void glide_state(GlidePlayer& p, const GlideScene& s, bool right, Engine& engine) {
    const std::int32_t speed0 = p.ability_speed;
    if (p.on_ground!=0) {
        glide_land(p, s, engine);
        glide_bounds(p, s);
        return;
    }
    if (p.jump_hold!=1) {
        p.glide_angle = p.field_1b0 = 0;
        glide_release(p, s, right, engine);
        glide_bounds(p, s);
        return;
    }
    const std::int32_t target = right ? 0 : 0x100;
    const std::int32_t a = p.glide_angle;
    if (a==target) {   // turned fully: accelerate up to 24px
        p.anim_speed = 1;
        if (speed0<0x180000) p.ability_speed = rs_add(speed0, p.field_1f4==2 ? 0x800 : 0x400);
    } else {           // still turning: 4 angle steps per update
        p.anim_speed = 0;
        if (speed0<0x40000) p.ability_speed = rs_add(speed0, 0x1000);
        if (!right&&a<0x100) p.glide_angle = a+4;
        if (right&&a>0) p.glide_angle = a-4;
    }
    const std::int32_t x0 = p.x;
    std::int32_t probe_a, probe_b;   // wall probe heights
    if (s.floor_mode!=2) {
        p.vy = rs_add(p.vy, p.vy<=0x8000 ? 0x2000 : -0x2000);   // settle toward 0.5px down
        probe_a = p.field_1e8!=0 ? -0x10000 : -0x20000;
        probe_b = p.field_1e8!=0 ? 0x30000 : 0xb0000;
    } else {
        p.vy = rs_add(p.vy, p.vy>=-0x8000 ? -0x2000 : 0x2000);
        probe_a = p.field_1e8!=0 ? 0x10000 : 0x20000;
        probe_b = p.field_1e8!=0 ? -0x30000 : -0xb0000;
    }
    const bool leftish = p.glide_angle>=0x80;
    if (p.field_36c==0) {
        if (s.floor_mode==0) p.flags = leftish ? (p.flags|1) : (p.flags&0xfe);
        else if (s.floor_mode==2) p.flags = leftish ? (p.flags&0xfe) : (p.flags|1);
    }
    bool hit_a = false, hit_b = false;
    std::int32_t x_a = 0, x_b = 0;
    if (leftish!=right) {   // probing the wall ahead at the next position
        const std::uint8_t mode = right ? 1 : 3;
        const std::int32_t xo = right ? 0xc0000 : -0xc0000;
        p.x = rs_add(p.vx, x0);
        hit_a = engine.tile_collision(p, p.collision_layers, mode, p.collision_plane, xo, probe_a, true);
        x_a = p.x;
        p.x = rs_add(p.vx, x0);
        hit_b = engine.tile_collision(p, p.collision_layers, mode, p.collision_plane, xo, probe_b, true);
        x_b = p.x;
    }
    const std::int32_t old_vx = p.vx;
    p.vx = rs_mul(engine.cos512(p.glide_angle), p.ability_speed)>>9;
    if (old_vx==0&&p.vx!=0) {   // starting from a standstill: 4px
        p.ability_speed = 0x40000;
        p.vx = rs_mul(engine.cos512(p.glide_angle), p.ability_speed)>>9;
    }
    p.x = x0;
    if (p.field_36c==0) {   // turning frames by angle
        const std::int32_t g = p.glide_angle;
        if (g>0x56&&g<0xaa) p.frame_id = 0;
        else if ((g>0x2c&&g<=0x56)||(g>=0xaa&&g<0xd4)) p.frame_id = 1;
        else if (p.frame_id<2) p.frame_id = 2;
    }
    if ((right ? p.input_left : p.input_right)==1) {   // turn around
        state_set(p.state, right ? kStateGlideLeftCb : kStateGlideRightCb);
        if (p.field_36c!=0) {
            if (s.floor_mode==0) p.flags = right ? (p.flags|1) : (p.flags&0xfe);
            else if (s.floor_mode==2) p.flags = right ? (p.flags&0xfe) : (p.flags|1);
            p.frame_id = 0;
            p.anim_14a = 0;
        }
    } else if (old_vx==0&&p.glide_angle==target&&(hit_a||hit_b)) {
        if (x_a==x_b) {   // both probes stopped at the same x: grab the wall
            if (p.field_3a4!=0&&speed0>=0x45555) {
                p.field_3a4 = 5;
                engine.camera_shake(0, 8, 0, 1, 1);
                engine.play_sfx(s.sfx_super_grab);
            }
            state_set(p.state, kStateClimb);
            if (right) p.ground_speed = 0;
            else p.ability_speed = 0;
            p.vx = p.vy = 0;
            p.x = rs_add(p.x, right ? -0x10000 : 0x10000);
            p.glide_angle = p.field_1b0 = 0;
            engine.play_sfx(s.sfx_grab);
        } else {          // the probes stopped at different x (an edge): drop off
            p.field_1b0 = 0;
            glide_release(p, s, right, engine);
        }
    }
    glide_bounds(p, s);
}

// State_GlideDrop.
template <class Engine>
inline void state_glide_drop(GlidePlayer& p, const GlideScene& s, Engine& engine) {
    if (p.on_ground==0) {
        engine.air_control(p);
        engine.gravity_true(p);
        engine.set_animation(p, p.ani_frames, 0x48, false, 0);
        return;
    }
    if (p.glide_angle==0) engine.play_sfx(s.sfx_land);
    glide_landed_common(p);
    const std::int32_t z = s.zone_220;
    const std::int32_t az = z<0 ? rs_sub(0, z) : z;
    if (az<=0x20000) {   // a hard landing: 16 updates of crouching
        p.ground_speed = 0;
        p.vx = 0;
        engine.set_animation(p, p.ani_frames, 0x49, false, 0);
    } else {
        p.ground_speed = p.vx = z>0 ? rs_sub(z, 0x20000) : rs_add(z, 0x20000);
        p.glide_angle = 0x10;
    }
    const std::int32_t a = p.glide_angle;
    if (a>=0x10) {
        state_set(p.state, kStateGround);
        p.skid_timer = 0;
        p.glide_angle = p.field_1b0 = 0;
        return;
    }
    if (p.jump_press!=1) {
        p.glide_angle = a+1;
        return;
    }
    if (p.input_down!=0) {   // spindash straight from the landing
        SpindashDust& d = engine.spawn_spindash_dust(p, s.dust_class, p.x, p.y);
        engine.set_animation(d, s.dust_frames, 1, true, 0);
        state_set(d.state, kDustSpinDash);
        d.draw_group = p.draw_group;
        engine.set_animation(p, p.ani_frames, kAnimSpindash, true, 0);
        state_set(p.state, kStateSpindash);
        p.charge = p.charge_count = 0;
        engine.play_sfx(s.sfx_charge);
        return;
    }
    engine.jump_start(p);
    p.glide_angle = p.field_1b0 = 0;
}

// State_GlideSlide.
template <class Engine>
inline void state_glide_slide(GlidePlayer& p, const GlideScene& s, Engine& engine) {
    if (p.on_ground!=1) {
        p.glide_angle = p.field_1b0 = 0;
        engine.set_animation(p, p.ani_frames, 0x48, false, 0);
        state_set(p.state, kStateGlideDrop);
        return;
    }
    std::int32_t gs = p.ground_speed;
    if (gs!=0&&s.zone_220==0) {
        std::int32_t a = p.glide_angle;
        if (a==0) {   // slide sound every 8 updates
            engine.play_sfx(s.sfx_slide);
            a = p.glide_angle;
            gs = p.ground_speed;
        }
        p.glide_angle = rs_add(a, 1)&7;
        if (p.frame_id==2) p.anim_speed = p.anim_14a = 0;
        bool moving;
        if (gs>0) {
            p.ground_speed = rs_sub(gs, 0x2000);
            moving = p.ground_speed>0;
        } else {
            p.ground_speed = rs_add(gs, 0x2000);
            moving = p.ground_speed<0;
        }
        if (!moving||p.jump_hold==0) {   // stopped, or jump released: get up
            p.glide_angle = p.field_1b0 = 0;
            p.ground_speed = 0;
            p.frame_id = p.field_36c!=0 ? 3 : 2;
        }
    } else {
        glide_landed_common(p);
        p.anim_speed = 1;
        if (p.jump_press==1) {
            engine.jump_start(p);
            if (p.jumping!=0) return;
        }
        const std::int32_t a = p.glide_angle;
        if (a<0x10) p.glide_angle = a+1;
        else {
            state_set(p.state, kStateGround);
            p.skid_timer = 0;
        }
    }
    if (p.frame_id!=0&&p.input_down!=0) state_set(p.state, kStateCrouchCb);
}

}  // namespace s3k_player
