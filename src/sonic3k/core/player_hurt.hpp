// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_hurt {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t STATE_HURT = 0x1eaa20, STATE_DEATH = 0x1e7ac0, STATE_DROWN = 0x1e7f80,
                        STATE_INPUT = 0x1e31d0;
constexpr std::uint16_t ANI_HURT = 0x16;

struct Player {
    std::int32_t x = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t on_ground = 0;
    std::uint8_t field_57 = 0;
    std::uint8_t field_59 = 0;
    std::int32_t rings = 0;
    std::int32_t ring_extra_life = 0;
    std::int32_t hyper_ring = 0;
    std::int8_t shield = 0;
    std::uint8_t field_e9 = 0;
    StateSlot state;
    StateSlot next_air_state;
    StateSlot next_ground_state;
    StateSlot state_input;
    std::uint16_t ani_frames = 0;
    std::uint16_t player_id = 0;
    std::int32_t invincible_timer = 0;
    std::int32_t blink_timer = 0;
    std::int32_t underwater = 0;
    std::int32_t sidekick = 0;
    std::uint8_t death_flag = 0;
};

struct Context {
    std::uint16_t player_count = 0;
    std::int32_t* got_hit = nullptr;
    std::uint16_t shield_class = 0;
    std::uint16_t sfx_lose_rings = 0;
    std::uint16_t sfx_hurt = 0;
    std::int32_t game_mode = 0;         // scene +0
    std::int32_t* cool_bonus = nullptr;
    std::int32_t air_tile_collisions = 0;
    std::uint8_t floor_mode = 0;
};

namespace detail {
inline void knock_up(Player& p, const Context& c) {
    if (c.floor_mode==0) p.vy = -0x40000;
    else if (c.floor_mode==2) p.vy = 0x40000;
    p.on_ground = 0;
    p.tile_collisions = c.air_tile_collisions;
    p.blink_timer = 120;
    if (p.underwater) {
        p.vx >>= 1;
        p.vy >>= 1;
    }
}
}  // namespace detail

// The damage kind: a sidekick, or a player with a shield, only gets knocked back
// (kind 1); without one it loses its rings (2), or dies with none (3); force_kill makes it 3.
// Shield values from 5 up are reduced modulo 5 (kind 1); otherwise a Shield entity in the slot
// after the players is removed (kind 1). Not for a sidekick: the player's "got hit" flag is set.
template <class Engine>
inline void hurt(Player& p, bool force_kill, const Context& c, Engine& engine) {
    int kind;
    if (p.sidekick) {
        kind = 1;
    } else {
        const std::uint16_t slot = static_cast<std::uint16_t>(c.player_count+engine.entity_slot());
        const std::uint16_t cls = engine.entity_class(slot);   // looked up before the shield test
        if (p.shield>=5) {
            p.shield = static_cast<std::int8_t>(p.shield%5);
            kind = 1;
        } else if (cls==c.shield_class) {
            p.shield = 0;
            engine.reset_entity(slot);
            kind = 1;
        } else {
            kind = p.rings<=0 ? 3 : 2;
        }
        if (c.got_hit[p.player_id]==0) c.got_hit[p.player_id] = 1;
    }
    state_set(p.next_air_state, 0, 0);
    state_set(p.next_ground_state, 0, 0);
    std::int32_t& bonus = c.cool_bonus[p.player_id];
    if (bonus>0) bonus -= 1000;
    if (force_kill) kind = 3;
    switch (kind) {
    case 1:
        state_set(p.state, STATE_HURT, 0);
        engine.set_animation(p.ani_frames, ANI_HURT, false, 0);
        detail::knock_up(p, c);
        engine.play_sfx(c.sfx_hurt);
        break;
    case 2:
        state_set(p.state, STATE_HURT, 0);
        engine.set_animation(p.ani_frames, ANI_HURT, false, 0);
        detail::knock_up(p, c);
        engine.lose_rings(p.hyper_ring!=0, p.rings, p.field_59, p.field_57);
        p.hyper_ring = 0;
        p.rings = 0;
        p.ring_extra_life = 100;
        if (c.game_mode==3) p.field_e9 = 0;
        engine.play_sfx(c.sfx_lose_rings);
        break;
    default:
        p.death_flag = 1;
        break;
    }
    state_set(p.state_input, STATE_INPUT, 0);
}

/** The fields State_Hurt touches (the camera's as the other cores name them). */
struct HurtStatePlayer {
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::int32_t field_1ac = 0;
    std::int32_t field_1d4 = 0;
    std::int32_t field_1d8 = 0;
    std::int32_t underwater = 0;
    std::int32_t field_2a4 = 0;
    bool has_linked = false;
    std::int32_t linked_b8 = 0, linked_bc = 0;
};

constexpr std::uint64_t STATE_GROUND = 0x1ea160, STATE_GRAVITY = 0x1e31a0;

inline void state_hurt(HurtStatePlayer& p, std::uint8_t floor_mode) {
    if (p.on_ground==0) {
        p.collision_mode = floor_mode;
        if (p.has_linked) {
            p.linked_bc = 1;
            p.linked_b8 = 0x200000;
        }
        if (floor_mode==0) p.vy = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.vy)+(p.underwater ? 0xf00u : 0x3000u));
        else if (floor_mode==2) p.vy = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.vy)-(p.underwater ? 0xf00u : 0x3000u));
        p.field_1ac = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.field_1ac)+1u);
        p.field_1d4 = 0;
        return;
    }
    p.field_1ac = 0;
    state_set(p.state, STATE_GROUND, 0);
    if (p.vx<-0x20000) p.ground_speed = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.ground_speed)+0x20000u);
    else if (p.vx>0x20000) p.ground_speed = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.ground_speed)-0x20000u);
    else p.ground_speed = 0;
    p.field_1d8 = 0;
    p.field_2a4 = 0;
    state_set(p.gravity_state, STATE_GRAVITY, 0);
    p.field_1d4 = 0;
}

template <class Engine>
inline void hurt(Player& p, const Context& c, Engine& engine) {
    hurt(p, false, c, engine);
}

// unless hurt, dead, drowning, invincible or blinking, the player is knocked away from
// the entity (2px/frame, to the left when at or left of it) and hurt; returns whether it was.
template <class Engine>
inline bool check_hit(Player& p, std::int32_t entity_x, const Context& c, Engine& engine) {
    const std::uint64_t s = p.state.callback;
    if (s==STATE_HURT||s==STATE_DEATH||s==STATE_DROWN||p.invincible_timer||p.blink_timer) return false;
    p.vx = p.x<=entity_x ? -0x20000 : 0x20000;
    hurt(p, false, c, engine);
    return true;
}

}  // namespace s3k_player_hurt
