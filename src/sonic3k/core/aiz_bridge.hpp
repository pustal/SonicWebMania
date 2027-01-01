// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "plane_switch.hpp"
#include "player_state_air.hpp"

namespace s3k_aiz_bridge {

using s3k_player::StateSlot;
using s3k_player::state_set;
using s3k_plane_switch::detail::add32;
using s3k_plane_switch::detail::mul32;
using s3k_plane_switch::detail::sub32;

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct BridgeContext {
    bool in_editor = false;
    std::int32_t zone_timer = 0;
    std::uint8_t group = 0;
    bool water = false;              // there is a Water static
    std::int32_t water_level = 0;
};

// ---------------------------------------------------------------------------------------------------------------
// FlipBridge: one entity is placed (type 0) and makes the planks (type 1) while it is near the screen.

struct FlipEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t field_38 = 0;
    std::int32_t permanent = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::uint8_t type = 0;
    std::uint8_t count = 0;
    std::int32_t animation = 0;
    std::int32_t frequency = 0;
    std::int32_t frequency_offset = 0;
    std::int32_t offset_x = 0, offset_y = 0;
    std::int32_t group = 0;
    std::int32_t play_sound = 0;
    std::int32_t frame_id = 0;
    std::int32_t start_x = 0, start_y = 0;
    Box hitbox;
    std::int32_t is_end = 0;
    std::int32_t owner_slot = 0;
    std::int32_t center_x = 0, center_y = 0;
};

/** The fields of a player the planks read and write. */
struct BridgePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t ground_vel = 0;
};

template <class Engine>
inline void flip_create(FlipEntity& e, int data, std::int32_t& next_group, const BridgeContext& c, Engine& engine) {
    if (c.in_editor) return;
    if (data!=0) e.type = static_cast<std::uint8_t>(data);
    e.active = 4;
    e.visible = 1;
    e.update_range_x = e.update_range_y = 0x800000;
    e.draw_group = c.group;
    e.start_x = e.x, e.start_y = e.y;
    if (e.type==0) {
        e.group = next_group;
        next_group = add32(next_group, 1);
        e.update_range_x = mul32(e.count+1, e.offset_x);
    }
    engine.set_animation(e, 0);
    e.hitbox = engine.hitbox(e);
}

namespace detail {
/** Whether a plank starts to turn in this frame. */
inline bool turns(const FlipEntity& e, std::int32_t timer) {
    return sub32(sub32(timer, e.frequency_offset), 1) % e.frequency==0;
}
}  // namespace detail

template <class Engine>
inline void flip_update_owner(FlipEntity& e, Engine& engine) {
    if (e.active!=4) {
        if (engine.on_screen(e)) return;
        engine.for_each_bridge([&](FlipEntity& other) {
            if (other.type==0||other.group!=e.group) return;
            other.permanent = 0;
            engine.reset(other);
        });
        e.x = e.start_x, e.y = e.start_y;
        e.active = 4;
        return;
    }
    std::int32_t x = e.x, y = e.y;
    e.owner_slot = engine.slot();
    for (int i = 0; i<=e.count; ++i) {
        engine.create_plank(x, y, [&](FlipEntity& plank) {
            if (i==0||i==e.count) {
                plank.is_end = 1;
                plank.field_38 = mul32(e.frequency/e.frequency_offset, 2);
            }
            plank.permanent = 1;
            plank.frequency = e.frequency;
            plank.frequency_offset = mul32(i, e.frequency_offset);
            plank.animation = e.animation;
            plank.group = e.group;
            plank.owner_slot = e.owner_slot;
            plank.play_sound = e.play_sound!=0 ? (~i&1) : 0;
        });
        x = add32(x, e.offset_x), y = add32(y, e.offset_y);
    }
    // It waits in the middle of its planks.
    e.x = sub32(add32(e.x, sub32(x, e.start_x)/2), e.offset_x/2);
    e.y = sub32(add32(e.y, sub32(y, e.start_y)/2), e.offset_y/2);
    e.center_x = e.x, e.center_y = e.y;
    e.active = 2;
    e.visible = 0;
}

template <class Engine>
inline void flip_update_plank(FlipEntity& e, const BridgeContext& c, Engine& engine) {
    if (e.center_x==0&&e.center_y==0) engine.owner_center(e.owner_slot, e.center_x, e.center_y);
    if (detail::turns(e, c.zone_timer)) engine.set_animation(e, 1);
    // The planks at the ends make the sounds of the whole bridge.
    if (e.is_end!=0&&engine.seen(e.x, e.y, e.update_range_x/4, e.update_range_y/4)) {
        engine.for_each_bridge([&](FlipEntity& other) {
            if (other.type!=0&&other.group==e.group&&other.play_sound!=0&&c.zone_timer>1&&detail::turns(other, c.zone_timer))
                engine.play_turn(e.center_x, e.center_y);
        });
    }
    if (e.frame_id!=0) {
        engine.process_animation(e);
        return;
    }
    engine.for_each_player([&](BridgePlayer& p) {
        const std::int32_t before = p.y;
        if (!engine.check_platform(p, e)) return;
        const std::int32_t top = e.hitbox.top;
        if ((before >> 16)+engine.player_hitbox(p).bottom<=(e.y >> 16)+top) return;
        // One who comes from below its edge is lifted half the way, unless he is fast.
        const std::int32_t speed = p.ground_vel >> 16;
        if ((speed<0 ? -speed : speed)/2>=(top<0 ? -top : top)) return;
        p.y = add32(before, mul32(top/2, 0x10000));
    });
}

template <class Engine>
inline void flip_update(FlipEntity& e, const BridgeContext& c, Engine& engine) {
    if (e.type!=0) flip_update_plank(e, c, engine);
    else flip_update_owner(e, engine);
}

// ---------------------------------------------------------------------------------------------------------------
// WaterfallLog: a Platform. The placed one (type 0) lets logs (type 1) fall.

constexpr std::uint64_t kLogInit = 0x27a450, kLogSpawner = 0x27a610, kLogFall = 0x27a3c0, kLogVanish = 0x27a6e0;

struct FallLogEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t type = 0;
    std::uint8_t collision = 0;
    std::int32_t center_x = 0, center_y = 0;
    std::int32_t draw_x = 0, draw_y = 0;
    std::int32_t timer = 0;
    std::int32_t frequency = 0;
    std::int32_t fall_x = 0, fall_y = 0;
    std::int32_t count = 0;
    std::int32_t id = 0;
    std::int32_t from_spawner = 0;
};

template <class Engine>
inline void fall_create(FallLogEntity& e, int data, std::int32_t id, std::int32_t act, const BridgeContext& c, Engine& engine) {
    if (c.in_editor) return;
    const std::int32_t given = data!=0 ? static_cast<std::int8_t>(data) : e.type, type = static_cast<std::int8_t>(given);
    e.type = 19;
    e.collision = given==1 ? 0 : 4;
    engine.platform_create(e);
    e.active = 4;
    e.visible = 1;
    e.type = type;
    e.update_range_x = e.update_range_y = 0x800000;
    e.draw_group = c.group;
    e.center_x = e.x, e.center_y = e.y;
    state_set(e.state, kLogInit, 0);
    if (type==0) {
        const std::int32_t length = mul32(e.frequency, e.count);
        e.update_range_x = mul32(e.fall_x, length);
        e.update_range_y = mul32(e.fall_y, length);
        if (e.update_range_x==0) e.update_range_x = mul32(length, 0x10000);
        if (e.update_range_y==0) e.update_range_y = mul32(length, 0x10000);
        e.id = id;
    } else {
        e.ink = 2;
    }
    engine.set_animation(e, 0, 0, act);
    engine.set_animation(e, 1, act+1, 0);
}

/** Engine: create_log(x, y, f(FallLogEntity&)), reset(e). */
template <class Engine>
inline void fall_init(FallLogEntity& e, const BridgeContext& c, Engine& engine) {
    e.visible = 1;
    e.active = 2;
    if (e.type!=0) {
        if (c.water&&e.y>=c.water_level) {
            e.y = c.water_level;
            engine.reset(e);
            return;
        }
        if (e.from_spawner==0) e.vel_x = e.fall_x, e.vel_y = e.fall_y;
        state_set(e.state, kLogFall, 0);
        return;
    }
    e.vel_x = e.vel_y = 0;
    e.visible = 0;
    e.timer = sub32(c.zone_timer % e.frequency, 1);
    state_set(e.state, kLogSpawner, 0);
    if (e.from_spawner==0) return;
    std::int32_t x = e.x, y = e.y;
    for (std::int32_t i = 0; i<e.count; ++i) {
        if (i>0||e.timer==0) {
            engine.create_log(x, y, [&](FallLogEntity& log) {
                log.from_spawner = 1;
                log.id = e.id;
                log.vel_x = e.fall_x, log.vel_y = e.fall_y;
                log.active = 2;
                log.alpha = 0x100;
            });
        }
        const std::int32_t frames = add32(e.frequency, e.timer);
        x = add32(x, mul32(e.fall_x, frames)), y = add32(y, mul32(e.fall_y, frames));
    }
}

/** Engine besides: play_splash(x, y) (the sound at a position). */
template <class Engine>
inline void fall_spawner(FallLogEntity& e, Engine& engine) {
    e.timer = add32(e.timer, 1);
    if (e.timer<e.frequency) return;
    e.timer = sub32(e.timer, e.frequency);
    engine.create_log(e.draw_x, e.draw_y, [&](FallLogEntity& log) {
        engine.play_splash(e.draw_x, e.draw_y);
        log.from_spawner = 1;
        log.id = e.id;
        log.vel_x = e.fall_x, log.vel_y = e.fall_y;
        log.active = 2;
        log.alpha = 0;
    });
}

template <class Engine>
inline void fall_fall(FallLogEntity& e, const BridgeContext& c, Engine& engine) {
    engine.process_splash(e);
    e.alpha = add32(e.alpha, 0x18);
    if (e.alpha>=0x100) e.alpha = 0x100;
    e.draw_x = add32(e.draw_x, e.vel_x);
    e.draw_y = add32(e.draw_y, e.vel_y);
    if (!c.water||e.y<c.water_level) return;
    e.y = c.water_level;
    e.vel_x = e.vel_y = 0;
    state_set(e.state, kLogVanish, 0);
}

template <class Engine>
inline void fall_vanish(FallLogEntity& e, Engine& engine) {
    engine.process_splash(e);
    e.alpha = sub32(e.alpha, 4);
    if (e.alpha>0) return;
    e.alpha = 0;
    engine.reset(e);
}

/** Runs the state @p callback of a WaterfallLog, which Platform's Update calls; false for another. */
template <class Engine>
inline bool fall_state(std::uint64_t callback, FallLogEntity& e, const BridgeContext& c, Engine& engine) {
    switch (callback) {
        case kLogInit: fall_init(e, c, engine); return true;
        case kLogSpawner: fall_spawner(e, engine); return true;
        case kLogFall: fall_fall(e, c, engine); return true;
        case kLogVanish: fall_vanish(e, engine); return true;
        default: return false;
    }
}

/** after Platform's Update: off screen it goes back to its start. Engine: seen(x, y, range_x, range_y),
 * for_each_log(f(FallLogEntity&)) (all the others of the class), reset(e). */
template <class Engine>
inline void fall_after_update(FallLogEntity& e, Engine& engine) {
    if (e.active!=2) return;
    const auto seen = [&](std::int32_t x, std::int32_t y) { return engine.seen(x, y, e.update_range_x, e.update_range_y); };
    if (seen(e.draw_x, e.draw_y)) return;
    if (e.type!=0&&e.from_spawner!=0) return;
    if (seen(e.center_x, e.center_y)) return;
    e.x = e.center_x, e.y = e.center_y;
    e.visible = 0;
    e.active = 4;
    state_set(e.state, kLogInit, 0);
    if (e.type!=0) return;
    engine.for_each_log([&](FallLogEntity& log) {
        if (log.from_spawner==0||log.id!=e.id) return;
        if (!engine.seen(log.draw_x, log.draw_y, log.update_range_x, log.update_range_y)) engine.reset(log);
    });
}

}  // namespace s3k_aiz_bridge
