// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_input.hpp"
#include "player_state_air.hpp"

namespace s3k_player_respawn {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateHoldRespawn = 0x1ea790, kStateReturnToPlayer = 0x1eb890, kStateFlyToPlayer = 0x1e89e0;
constexpr std::uint64_t kStateAir = 0x1e63a0, kGravityNull = 0x1e31d0;
constexpr std::uint64_t kInputAI = 0x1e3a90, kInputP1 = 0x1e42a0, kCameraFollowXY = 0x1c2280;
constexpr std::uint16_t kAnimReturn = 15;

struct RespawnPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t ground_vel = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t interaction = 0;
    std::int32_t on_ground = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::uint16_t ani_frames = 0;
    std::uint16_t field_196 = 0;
    std::int32_t character_id = 0;
    std::int32_t field_1cc = 0;
    std::int32_t sidekick = 0;
    StateSlot input;
    std::int32_t control_lock = 0;
    std::int32_t field_300 = 0;
    std::int32_t timer_308 = 0;
    std::int32_t field_370 = 0;
};

/** The leader (slot 0) or the Zone's player stand-in, as these routines read it. */
struct RespawnTarget {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_plane = 0;
    std::uint64_t state = 0;
    std::uint8_t field_2fc = 0;
};

struct RespawnMarker {
    std::int32_t x = 0, y = 0;
    std::int32_t permanent = 0;
    std::uint8_t active = 0;
    std::uint8_t visible = 0;
};

struct Scene {
    std::int32_t game_mode = 0;           // scene +0
    std::uint8_t floor_mode = 0;
    std::int32_t tile_mode = 0;
    std::uint16_t player_class = 0;       // Player static +0
    std::int32_t screen_y = 0, screen_h = 0;
    std::uint8_t zone_261 = 0;
};

inline std::int32_t twelfth_toward_zero(std::int32_t d)
{
    // The compiler's division by -6, then by 2 rounding toward zero: -(d / 12) as the original computes it.
    const std::int64_t product = static_cast<std::int64_t>(d) * static_cast<std::int32_t>(0xd5555555u);
    std::int32_t q = static_cast<std::int32_t>(static_cast<std::uint64_t>(product) >> 32);
    q >>= 1;
    return q + static_cast<std::int32_t>(static_cast<std::uint32_t>(q) >> 31);
}

inline std::int32_t clamp_rise(std::int32_t v)
{
    if (v >= -0x68000)
        return -0x68000;
    if (v > -0xe0000)
        return v;
    return -0xe0000;
}

template <class Engine> inline void state_hold_respawn(RespawnPlayer &p, const Scene &s, Engine &e)
{
    ++p.timer_308;
    RespawnTarget &leader = e.leader();
    p.x       = leader.x;
    p.y       = leader.y;
    p.visible = 0;
    if (p.timer_308 < 2 || leader.class_id != s.player_class)
        return;
    RespawnMarker *marker   = e.create_marker(leader.x, leader.y);
    marker->visible  = 0;
    marker->active   = 0;
    marker->permanent = 1;
    p.visible        = 1;
    if (s.floor_mode == 0)
        marker->y = static_cast<std::int32_t>(static_cast<std::uint32_t>(s.screen_y - 0x80) << 16);
    else if (s.floor_mode == 2)
        marker->y = static_cast<std::int32_t>(static_cast<std::uint32_t>(s.screen_h + 0x80 + s.screen_y) << 16);
    state_set(p.gravity_state, kGravityNull);
    p.tile_collisions = 0;
    p.interaction     = 0;
    p.draw_group      = static_cast<std::uint8_t>(s.zone_261 + 1);
    p.field_300       = 0;
    p.angle           = 0x80;
    if (((static_cast<std::uint32_t>(p.character_id) - 2u) & 0xfffffffdu) == 0 && s.game_mode != 1) {
        state_set(p.state, kStateFlyToPlayer);
        p.timer_308 = 0;
        p.x         = leader.x;
        p.y         = leader.y;
    }
    else {
        state_set(p.state, kStateReturnToPlayer);
        p.draw_fx |= 4;
        p.scale_x = 0x400;
        p.scale_y = 0x400;
        if (s.floor_mode == 0) {
            p.timer_308 = static_cast<std::int32_t>(static_cast<std::uint32_t>(s.screen_h + 0x10 + s.screen_y) << 16) - leader.y;
            p.vy        = clamp_rise(twelfth_toward_zero(p.timer_308));
        }
        else if (s.floor_mode == 2) {
            p.timer_308 = static_cast<std::int32_t>(static_cast<std::uint32_t>(s.screen_y - 0x10) << 16) - leader.y;
            p.vy        = -clamp_rise(twelfth_toward_zero(p.timer_308));
        }
    }
    e.set_marker(p, marker);
}

/** the sidekick (or a player) arrives at @p target. */
template <class Engine> inline void arrive(RespawnPlayer &p, RespawnTarget &target, const Scene &s, Engine &e)
{
    RespawnMarker *marker = e.marker(p);
    e.set_marker(p, nullptr);
    state_set(p.state, kStateAir);
    e.set_animation(p, p.ani_frames, kAnimReturn, false, 0);
    p.on_ground       = 0;
    p.tile_collisions = s.tile_mode;
    p.interaction     = 1;
    p.control_lock    = 0;
    p.angle           = static_cast<std::int32_t>(s.floor_mode) << 6;
    if (p.sidekick != 0) {
        state_set(p.input, kInputAI);
        RespawnTarget &leader = e.leader();
        p.vx         = leader.vx;
        p.vy         = 0;
        p.ground_vel = leader.ground_vel;
        e.clear_delayed_inputs();
    }
    else {
        state_set(p.input, kInputP1);
    }
    p.scale_x         = 0x200;
    p.scale_y         = 0x200;
    p.collision_plane = target.collision_plane;
    p.draw_group      = target.draw_group;
    p.active          = 2;
    p.field_370       = 0;
    p.interaction     = 1;
    if (p.field_196 == 0)
        p.field_1cc = 0x78;
    if (marker) {
        p.x = marker->x;
        p.y = marker->y;
        e.follow_camera(p);
        e.reset_marker(*marker);
    }
    e.clear_delayed_inputs();
    e.update_physics(p);
    e.bounds_apply(p);
    e.water_reset();
}

template <class Engine> inline void state_return_to_player(RespawnPlayer &p, const Scene &s, Engine &e)
{
    RespawnTarget &target = p.field_196 == 0 ? e.zone_player() : e.leader();
    e.set_animation(p, p.ani_frames, kAnimReturn, false, 0);
    RespawnMarker *marker = e.marker(p);
    s3k_player_input::InputContext can;
    can.player_class = s.player_class;
    if (s.floor_mode == 0) {
        if (s3k_player_input::can_act(target, can)) {
            marker->x = target.x;
            marker->y = target.y - 0x180000;
        }
        p.vx = 0;
        p.vy += 0x4800;
        p.timer_308 += p.vy;
        p.x = marker->x;
        p.y = marker->y + p.timer_308;
    }
    else if (s.floor_mode == 2) {
        if (s3k_player_input::can_act(target, can)) {
            marker->x = target.x;
            marker->y = target.y + 0x180000;
        }
        p.vx = 0;
        p.vy -= 0x4800;
        p.timer_308 -= p.vy;
        p.x = marker->x;
        p.y = marker->y - p.timer_308;
    }
    p.on_ground = 0;
    if (p.scale_x > 0x200) {
        p.scale_x -= 10;
        if (p.scale_x <= 0x200) {
            p.scale_x = 0x200;
            p.draw_fx &= 0xfb;
        }
        p.scale_y = p.scale_x;
    }
    bool arrived = false;
    if (s.floor_mode == 0)
        arrived = p.vy >= 0 && p.y >= marker->y;
    else if (s.floor_mode == 2)
        arrived = p.vy <= 0 && p.y <= marker->y;
    if (!arrived)
        return;
    p.scale_x = 0x200;
    p.scale_y = 0x200;
    p.draw_fx &= 0xfb;
    e.arrive(p, target);
}

} // namespace s3k_player_respawn
