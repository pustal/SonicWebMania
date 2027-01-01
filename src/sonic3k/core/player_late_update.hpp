// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_late_update {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t STATE_FLY_TO_PLAYER = 0x1e89e0, STATE_HURT = 0x1eaa20, STATE_CARRIED = 0x1e69b0;
constexpr std::uint64_t STATE_DEBUG_BLOCK = 0x1ec280, STATE_DEATH = 0x1e7ac0, STATE_DROWN = 0x1e7f80;
constexpr std::uint64_t STATE_FLY_CARRY_TAIL = 0x1ec560;   // the tail animator is cleared in it while moving
constexpr std::uint64_t GRAVITY_FALSE = 0x1e31a0, GRAVITY_NULL = 0x1e31d0, GRAVITY_TRUE = 0x1e31e0;
constexpr std::uint64_t SHIELD_INSTA = 0x1f3ac0;            // the insta-shield attack
constexpr std::uint16_t NO_TAIL = 0xffff;
constexpr std::uint16_t ANIM_JUMP = 0xf;

struct LateCamera {
    StateSlot state;
    std::int32_t field_c4 = 0;
};

struct LateShield {                        // the shield entity of the player
    std::uint16_t class_id = 0;
    std::uint64_t state = 0;
    std::uint16_t frame_count = 0;
};

struct LatePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_vel = 0;
    std::int32_t field_38 = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t interaction = 0;
    std::int32_t on_ground = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    StateSlot air_state;
    StateSlot ground_state;
    StateSlot gravity_state;
    LateCamera* camera = nullptr;
    std::uint16_t animation = 0;
    std::int16_t tail_speed = 0;
    std::int32_t tail_rotation = 0;
    std::int32_t tail_direction = 0;
    std::uint16_t tail_frames = 0;
    std::uint16_t player_id = 0;
    std::int32_t field_1b0 = 0;
    std::int32_t invincibility = 0;
    std::int32_t speed_shoes = 0;
    std::int32_t camera_timer = 0;
    std::int32_t field_1d4 = 0;
    std::int32_t field_1dc = 0;
    std::int32_t field_1f0 = 0;
    std::int32_t super_state = 0;
    std::int32_t sidekick = 0;
    std::int32_t field_210 = 0;
    std::int32_t field_214 = 0;
    std::int32_t field_218 = 0, field_21c = 0;
    std::int32_t field_240 = 0;
    std::uint8_t controller = 0;
    std::int32_t carry_x = 0, carry_y = 0;
    std::uint8_t death_type = 0;
    std::int32_t field_308 = 0;
    std::int32_t field_36c = 0;
    std::int32_t hammer_state = 0;
};

struct LateContext {
    std::int32_t game_mode = 0;            // scene +0
    std::int32_t scene_4c33e4 = 0;
    std::int32_t scene_4c3404 = 0;
    std::uint8_t floor_mode = 0;
    const std::int32_t* zone_top = nullptr;
    std::uint8_t zone_draw_group = 0;
    std::uint16_t shield_base = 0;
    std::uint16_t sfx_hurt = 0;
    std::uint16_t sfx_drown = 0;
    std::uint16_t shield_class = 0;
    std::uint16_t shield_frames = 0;       // Shield static +4
    std::int32_t debug_setting = 0;
    const std::int32_t (*buttons)[36] = nullptr;   // controller tables (stride 0x90)
};

namespace detail {
inline std::int32_t wrap_add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
template <class E>
void run(StateSlot& s, LatePlayer& p, E& e) {
    if (s.timer!=0) --s.timer;
    if (s.callback!=0) e.run_state(s.callback, &p);
}
template <class E>
void release_camera(LatePlayer& p, E&) {
    if (p.camera==nullptr) return;
    p.camera_timer = 2;
    state_set(p.camera->state, 0);
}
// the end of a death or drowning start: the stage stops for the leader (not in competition)
template <class E>
void stop_stage(LatePlayer& p, const LateContext& c, E& e) {
    if (p.sidekick!=0) return;
    if (c.game_mode==1) {
        const std::uint16_t cls = e.entity_class(1);
        if (c.scene_4c33e4!=0 || cls!=0) { release_camera(p, e); return; }
    } else if (c.game_mode==3) {
        return;
    }
    e.api_b0(3);
    e.clear_time();
    release_camera(p, e);
}
}  // namespace detail

template <class E>
void tail_roll(LatePlayer& p, E& e) {
    e.set_tail_animation(p, p.tail_frames, 1);
    const bool on_surface = p.field_38==1 || (p.field_38!=2 && p.on_ground!=0);
    if (on_surface) {
        p.tail_rotation = p.rotation;
        if (p.ground_vel<0) p.tail_direction |= 1;
        else p.tail_direction = p.direction;
        return;
    }
    const std::int32_t a = e.atan2(p.vx, p.vy);
    p.tail_rotation = detail::wrap_add(a, a);
    if (p.direction&1) p.tail_rotation = detail::wrap_add(p.tail_rotation, -0x100)&0x1ff;
    p.tail_direction = p.direction;
}

template <class E>
void late_update(LatePlayer& p, const LateContext& c, E& e) {
    using namespace detail;
    if (p.state.callback==STATE_FLY_TO_PLAYER) run(p.state, p, e);
    if (p.state.callback==STATE_HURT) {
        const std::int32_t top = wrap_add(c.zone_top[p.player_id], 0x100000);
        if (p.y<top) {
            p.y = top;
            if (p.vy<0) p.vy = 0;
        }
    }
    if (p.super_state==1 && p.state.callback!=STATE_DEBUG_BLOCK) e.try_transform(p);
    if (p.state.callback==STATE_CARRIED) {
        p.carry_x = p.x&~0xffff;
        p.carry_y = p.y&~0xffff;
    }

    if (p.death_type!=0) {
        p.field_308 = 0;
        if (p.sidekick!=1 && c.game_mode!=1 && c.game_mode!=3) {
            p.invincibility = 0;
            p.speed_shoes = 0;
        } else {
            if (p.invincibility>1) p.invincibility = 1;
            if (p.speed_shoes>1) p.speed_shoes = 1;
        }
        p.visible = 1;
        p.on_ground = 0;
        p.ground_vel = 0;
        p.vx = 0;
        state_set(p.ground_state, 0);
        state_set(p.air_state, 0);
        p.tile_collisions = 0;
        p.interaction = 0;
        if (c.game_mode!=3) p.active = 1;
        p.shield = 0;
        p.field_218 = 0;
        p.field_21c = 0;
        p.field_1dc = 0;
        e.update_physics(p);
        e.reset_entity(static_cast<std::uint16_t>(c.shield_base+e.entity_slot(p)));
        switch (p.death_type) {
        case 1:
        case 2:
            if (p.death_type==1 && (p.sidekick==0 || (e.in_range(p) && p.on_screen!=0))) e.play_sfx(c.sfx_hurt);
            p.death_type = 0;
            if (c.floor_mode==0) p.vy = -0x68000;
            else if (c.floor_mode==2) p.vy = 0x68000;
            state_set(p.state, STATE_DEATH);
            state_set(p.gravity_state, GRAVITY_NULL);
            if ((p.draw_fx&4)==0 || p.scale_x==0x200) p.draw_group = c.zone_draw_group;
            stop_stage(p, c, e);
            break;
        case 3:
            p.death_type = 0;
            p.field_240 = 0x1000;
            p.vy = 0;
            e.play_sfx(c.sfx_drown);
            state_set(p.state, STATE_DROWN);
            state_set(p.gravity_state, GRAVITY_NULL);
            if (p.sidekick==0 && c.game_mode==3) e.music(7, 0);
            else stop_stage(p, c, e);
            break;
        default:
            break;
        }
        release_camera(p, e);
    }

    if (p.on_ground==1) {
        if (p.ground_state.callback!=0) {
            LateShield& s = e.shield(static_cast<std::uint16_t>(c.shield_base+p.player_id));
            if (s.class_id==c.shield_class && s.state==SHIELD_INSTA) {
                e.set_shield_animation(c.shield_frames, 0xb, s, true, s.frame_count-1);
                p.invincibility = 0;
            }
            p.state = p.ground_state;
            state_set(p.ground_state, 0);
            state_set(p.gravity_state, GRAVITY_FALSE);
            p.field_1b0 = 0;
            p.field_1d4 = 0;
            if (p.sidekick!=0) e.clear_210(0);
            else p.field_210 = 0;
            if (p.animation==ANIM_JUMP) {
                switch (p.collision_mode) {
                case 0: p.y -= p.field_214; break;
                case 1: p.x -= p.field_214; break;
                case 2: p.y += p.field_214; break;
                case 3: p.x += p.field_214; break;
                default: break;
                }
            }
        }
        if (p.camera!=nullptr && p.animation!=ANIM_JUMP) p.camera->field_c4 = 0;
    } else if (p.air_state.callback!=0) {
        p.state = p.air_state;
        state_set(p.air_state, 0);
        state_set(p.gravity_state, GRAVITY_TRUE);
    }

    if (p.field_1f0!=0) p.field_1f0 = 0;
    else run(p.gravity_state, p, e);

    if (p.hammer_state==2 || p.hammer_state==3) p.hammer_state = 1;
    else if (p.hammer_state==4 || p.hammer_state==5) p.hammer_state = 2;

    if (p.tail_frames!=NO_TAIL) {
        if (p.vx!=0 && p.state.callback==STATE_FLY_CARRY_TAIL) {
            e.set_tail_animation(p, NO_TAIL, 0);
        } else {
            const std::uint16_t a = p.animation;
            int tail = -1;   // -1: no tail animation
            bool keep_rotation = false;
            if (a<=4) {
                tail = 0;
                keep_rotation = true;
            } else if (a==ANIM_JUMP) {
                tail_roll(p, e);
                tail = -2;
            } else if (a==0x12) tail = 5;
            else if (a==0x14) tail = 3;
            else if (a==0x15) tail = 4;
            else if (a==0x21 || a==0x23 || a==0x3f) tail = 9;
            else if (a==0x24) tail = p.field_36c!=0 ? 6 : -1;
            else if (a==0x2c) tail = c.scene_4c3404==3 ? 7 : -1;
            else if (a>=0x4b && a<=0x4f) tail = 8;
            if (tail==-1) {
                e.set_tail_animation(p, NO_TAIL, 0);
            } else if (tail>=0) {
                e.set_tail_animation(p, p.tail_frames, tail);
                p.tail_direction = p.direction;
                if (keep_rotation) p.tail_rotation = p.rotation;
                else if (tail==7) p.tail_rotation = wrap_add(p.rotation, p.direction!=0 ? 0x20 : -0x20);
                else if (tail==8) p.tail_speed = static_cast<std::int16_t>(p.vy<0 ? 2 : 1);
            }
            e.process_tail_animation(p);
        }
    }
    e.process_animation(p);

    if (c.debug_setting==1 && c.buttons[p.controller][25]!=0 && p.state.callback!=STATE_DEBUG_BLOCK &&
        (p.super_state&~2)==0)
        e.flip_gravity();
}

}  // namespace s3k_player_late_update
