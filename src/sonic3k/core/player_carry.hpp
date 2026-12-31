// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_climb.hpp"
#include "player_crouch_lookup.hpp"
#include "player_fly.hpp"
namespace s3k_player {

constexpr std::int32_t kCarryDistance = 0x1c0000;      // the leader hangs 28px below Tails
constexpr std::uint16_t kAnimHang = 0x23;              // the leader's carried animation

struct TileLayer {
    std::int32_t offset_x = 0;
    std::int32_t offset_y = 0;
};

struct CarryPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    StateSlot slot_100;
    StateSlot slot_110;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t field_1ac = 0;
    std::int32_t field_1b0 = 0;
    std::int32_t underwater = 0;
    std::int32_t jumping = 0;
    std::int32_t jump_offset = 0;
    std::int32_t field_21c = 0;
    std::int32_t field_26c = 0;
    std::int32_t field_270 = 0;
    std::int32_t input_down = 0;
    std::int32_t jump_press = 0;
    std::int32_t ability_timer = 0;
    std::int32_t carry_cooldown = 0;
    std::int32_t carry_x = 0;
    std::int32_t carry_y = 0;
    std::int32_t field_2f4 = 0;
};

struct CarryScene {
    std::uint8_t floor_mode = 0;
    std::uint32_t zone_254 = 0;
    std::uint16_t zone_246 = 0;
    bool alt_movement = false;
    std::uint16_t sfx_jump = 0;
    std::uint16_t sfx_grab = 0;
};

inline std::int32_t carry_abs(std::int32_t v) {
    return v<0 ? rs_sub(0, v) : v;
}

// Before moving an entity on a layer that moves, the tile layer takes the entity's offset.
template <class Engine>
inline void carry_layer_offset(const CarryPlayer& p, const CarryScene& s, Engine& e) {
    if ((s.zone_254&p.collision_layers)==0) return;
    TileLayer& layer = e.tile_layer(s.zone_246);
    layer.offset_x = rs_sub(0, p.field_26c)>>16;
    layer.offset_y = rs_sub(0, p.field_270)>>16;
}

template <class Engine>
inline void carry_move(CarryPlayer& p, CarryPlayer& owner, const CarryScene& s, const Hitbox* outer,
                       const Hitbox* inner, Engine& e) {
    carry_layer_offset(p, s, e);
    if (s.alt_movement) e.process_object_movement_alt(p, owner, outer, inner);
    else e.process_object_movement(p, outer, inner);
}

inline void carry_ground_flags(const CarryPlayer& t, CarryPlayer& l) {
    if (t.on_ground!=1) return;
    if (t.collision_mode==0) l.field_21c |= 1;
    else if (t.collision_mode==2) l.field_21c |= 2;
}

// Tails (t) picks up and carries the leader (l).
template <class Engine>
inline void tails_carry(CarryPlayer& t, CarryPlayer& l, const CarryScene& s, Engine& e) {
    if (t.carry_cooldown>0) --t.carry_cooldown;
    const std::int32_t x0 = t.x, y0 = t.y, vx0 = t.vx, vy0 = t.vy;
    const bool jumping = l.animation==kAnimJump;
    std::int32_t hang_y = y0;   // where the leader hangs
    if (s.floor_mode==0) {
        hang_y = rs_add(y0, kCarryDistance);
        if (jumping) hang_y = rs_add(hang_y, t.jump_offset);
    } else if (s.floor_mode==2) {
        hang_y = rs_sub(y0, kCarryDistance);
        if (jumping) hang_y = rs_sub(hang_y, t.jump_offset);
    }
    const std::int32_t dx = rs_sub(x0, l.x), dy = rs_sub(hang_y, l.y);

    if (l.state.callback!=kStateCarried&&(l.on_ground==0||t.vy<0)) {
        const std::uint64_t cb = l.state.callback;
        const bool free = (cb==kStateGround||cb==kStateAir||cb==kStateCrouch||cb==kStateLookUp||cb==kStateRoll)&&
                          l.animation!=0x1e;
        if (free&&carry_abs(dx)<0xc0000&&carry_abs(dy)<0xc0000&&t.carry_cooldown==0&&l.input_down==0&&l.on_ground==0) {
            e.set_animation(l, l.ani_frames, kAnimHang, false, 0);
            state_set(l.state, kStateCarried);
            state_set(l.slot_100, 0);
            state_set(l.slot_110, 0);
            e.play_sfx(s.sfx_grab);
        }
    }
    if (l.state.callback!=kStateCarried) return;

    // Move Tails as he would move, note where he ends up, then put him back and move the leader
    // from 28px below Tails' old position with Tails' velocity instead.
    const Hitbox* t_outer = e.get_hitbox(t, 0);
    const Hitbox* t_inner = e.get_hitbox(t, 1);
    carry_move(t, t, s, t_outer, t_inner, e);
    carry_ground_flags(t, l);
    l.carry_x = static_cast<std::int32_t>(static_cast<std::uint32_t>(t.x)&0xffff0000u);
    l.carry_y = static_cast<std::int32_t>(static_cast<std::uint32_t>(t.y)&0xffff0000u);
    t.x = x0;
    t.y = y0;
    t.vx = vx0;
    t.vy = vy0;
    l.x = x0;
    l.y = y0;
    if (t.collision_mode==0) l.y = rs_add(l.y, kCarryDistance);
    else if (t.collision_mode==2) l.y = rs_sub(l.y, kCarryDistance);
    l.vy = vy0;
    l.vx = vx0;
    const Hitbox* l_outer = e.get_hitbox(l, 0);
    const Hitbox* l_inner = e.get_hitbox(l, 1);
    if (!l_outer) l_outer = e.default_hitbox();
    if (!l_inner) l_inner = e.default_hitbox();
    carry_move(l, t, s, l_outer, l_inner, e);   // the alternative movement gets Tails' animator
    carry_ground_flags(t, l);
    l.collision_plane = t.collision_plane;
    l.flags = t.flags;
    l.vx = l.vy = 0;
}

// Jumping off: 4px up (2px underwater; floor mode 2 down), State_Air and the jump animation.
inline void carried_jump_speed(CarryPlayer& p, const CarryScene& s) {
    if (s.floor_mode==0) p.vy = p.underwater==0 ? -0x40000 : -0x20000;
    else if (s.floor_mode==2) p.vy = p.underwater==0 ? 0x40000 : 0x20000;
}

// State_Carried (p: the carried player; Tails is entity slot 1).
template <class Engine>
inline void state_carried(CarryPlayer& p, const CarryScene& s, Engine& e) {
    auto& tails = e.player_entity(1);
    if (tails.state.callback!=kStateFly&&tails.state.callback!=kStateFlyBoss) state_set(p.state, kStateAir);
    if (p.carry_x!=p.field_2f4) state_set(p.state, kStateAir);
    if (p.on_ground==1&&((p.vy>=0&&s.floor_mode==0)||(p.vy<=0&&s.floor_mode==2))) state_set(p.state, kStateGround);
    const bool carried = p.state.callback==kStateCarried;
    if (tails.state.callback==kStateFlyBoss) {
        if (!carried) {
            tails.carry_cooldown = 60;
            return;
        }
        if (p.jump_press!=1) return;
        carried_jump_speed(p, s);
        p.ability_timer = 1;
        p.input_down = 0;
        p.field_1ac = p.field_1b0 = 0;
        p.jumping = 1;
        p.vx = tails.vx;
        tails.vx = 0;
        tails.carry_cooldown = 60;
        tails.jump_press = 1;
        e.play_sfx(s.sfx_jump);
        state_set(p.state, kStateAir);
        e.set_animation(p, p.ani_frames, kAnimJump, false, 0);
        return;
    }
    if (!carried) {
        tails.carry_cooldown = 30;
        return;
    }
    if (p.jump_press==1&&p.input_down==1) {   // down + jump lets go
        carried_jump_speed(p, s);
        state_set(p.state, kStateAir);
        e.set_animation(p, p.ani_frames, kAnimJump, false, 0);
    }
}

}  // namespace s3k_player
