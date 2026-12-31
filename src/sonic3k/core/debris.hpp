// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_debris {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateFragments = 0x1c6530, kState1 = 0x1c69d0, kStateMove = 0x1c6460, kDraw = 0x1c6390;

struct DebrisEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t rotation = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::uint16_t fragment_timer = 0;
    std::int32_t gravity = 0;
    std::int32_t blink = 0;
    std::int32_t animating = 0;
    std::int8_t rotate_speed = 0;
    std::int32_t delay_rotation = 0;
    std::int32_t field_108 = 0;
    std::int32_t timer = 0;
    std::int32_t delay = 0;
    std::int8_t type = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t hurts = 0;
    std::int32_t screen_relative = 0;
    StateSlot draw;
};

struct DebrisContext {
    bool in_editor = false;
    std::uint8_t draw_group = 0;
    bool screen_wrap = false;        // a ScreenWrap object (and its static) exists
};

template <class Engine>
inline void create(DebrisEntity& e, std::uint64_t data, const DebrisContext& c, Engine& engine) {
    state_set(e.draw, kDraw, 0);
    e.active = 4;
    e.visible = 1;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.draw_fx = 3;
    e.draw_group = c.draw_group;
    if (data!=0) e.type = static_cast<std::int8_t>(data);
    if (c.in_editor) return;
    e.start_x = e.x;
    e.start_y = e.y;
    e.animating = 1;
    e.fragment_timer = 0;
    e.hurts = 0;
    e.field_108 = 0;
    engine.clear_animators(e);
    switch (e.type) {
        case 0: state_set(e.state, kStateFragments, 0); break;
        case 1:
            state_set(e.state, kState1, 0);
            e.active = 2;
            break;
        case 2:
            state_set(e.state, kStateMove, 0);
            e.active = 2;
            break;
        case 3:
            state_set(e.state, 0, 0);
            e.active = 2;
            break;
        default: break;
    }
    e.screen_relative = 0;
    if (c.screen_wrap) e.active = 2;
}

template <class Engine>
inline bool state_move(DebrisEntity& e, bool falls, Engine& engine) {
    e.visible = e.blink!=0 ? (e.visible!=1 ? 1 : 0) : 1;
    e.x = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.x)+static_cast<std::uint32_t>(e.vel_x));
    e.y = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.y)+static_cast<std::uint32_t>(e.vel_y));
    e.rotation = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.rotation)+static_cast<std::uint32_t>(e.rotate_speed));
    if (falls) e.vel_y = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.vel_y)+static_cast<std::uint32_t>(e.gravity));
    if (e.animating!=0) {
        engine.process_animation(e);
        if (engine.frame_id(e)==0x39) {
            engine.destroy(e);
            return false;
        }
    }
    if (e.timer>0) {
        if (--e.timer==0) {
            engine.destroy(e);
            return false;
        }
    }
    return true;
}

template <class Engine>
inline void update(DebrisEntity& e, const DebrisContext& c, Engine& engine) {
    bool run = true;
    if (e.state.callback!=kStateFragments&&e.delay!=0) {
        if (--e.delay>0) {
            run = false;
        } else {
            if (e.rotation!=e.delay_rotation) e.rotation = e.delay_rotation;
            e.visible = 1;
        }
    }
    if (run) {
        if (e.state.timer!=0) --e.state.timer;
        if (e.state.callback==kStateMove||e.state.callback==kState1) {
            if (!state_move(e, e.state.callback==kStateMove, engine)) return;
        } else if (e.state.callback!=0) {
            if (!engine.run_state(e, e.state.callback)) return;
        }
    }
    if (e.screen_relative!=0) return;
    if (e.hurts!=0) engine.check_players(e);
    if (e.active!=2) return;
    if (e.update_range_x<0||e.update_range_y<0) return;
    if (c.screen_wrap) {
        if ((static_cast<std::int16_t>(static_cast<std::uint32_t>(e.y) >> 16))<static_cast<std::int32_t>(engine.layer_height()) << 4) return;
    } else if (engine.on_screen(e)) {
        return;
    }
    engine.destroy(e);
}

}  // namespace s3k_debris
