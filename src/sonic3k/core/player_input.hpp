// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_input {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t STATE_INPUT_PARKED = 0x1e4590;
constexpr std::uint64_t STATE_AI = 0x1e3a90;             // sidekick AI follow state
constexpr std::uint64_t STATE_AI_3F30 = 0x1e3f30, STATE_AI_4030 = 0x1e4030, STATE_AI_CATCH_UP = 0x1e4110;
constexpr std::uint64_t STATE_DEBUG_BLOCK = 0x1ec280;   // no debug entry (and no acting) in this state
constexpr std::uint64_t CANNOT_ACT[7] = {0x1e7bf0, 0x1e7ac0, 0x1e7f80, 0x1ea790, 0x1e89e0, 0x1eb890, 0x1ec280};
constexpr std::int32_t IDLE_TO_AI = 600;   // frames without input before the AI takes player 2 over

// Byte offsets in a controller entry (stride 0x90) / stick entry (stride 0x48), as int indices.
enum : int { UP = 0x0/4, DOWN = 0xc/4, LEFT = 0x18/4, RIGHT = 0x24/4, A_DOWN = 0x30/4, A_PRESS = 0x34/4,
             B_DOWN = 0x3c/4, B_PRESS = 0x40/4, C_DOWN = 0x48/4, C_PRESS = 0x4c/4, X_DOWN = 0x54/4,
             X_PRESS = 0x58/4, BUTTON_64 = 0x64/4 };

struct InputPlayer {
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::uint8_t field_54 = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t field_5d = 0;
    std::uint64_t state = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t player_id = 0;
    std::int32_t field_1ac = 0;
    StateSlot input;
    std::uint8_t controller = 0;
    std::int32_t up = 0, down = 0, left = 0, right = 0;
    std::int32_t jump_press = 0, jump_hold = 0;
    std::uint8_t field_2fc = 0;
    StateSlot saved_input;
};

struct InputContext {
    const std::int32_t (*buttons)[36] = nullptr;   // *per controller id
    const std::int32_t (*sticks)[18] = nullptr;    // *per controller id
    std::int32_t game_mode = 0;          // scene +0
    std::uint8_t floor_mode = 0;
    std::int32_t debug_setting = 0;
    std::int32_t flag_688_20 = 0;
    std::uint16_t player_class = 0;      // Player static +0
    std::uint16_t sfx_127e = 0;
    std::int32_t* idle_timer = nullptr;
    std::int32_t* flag_12cc = nullptr;
    std::uint16_t debug_class = 0;
    std::uint8_t* debug_flag = nullptr;
    std::uint8_t debug_draw_group = 0;
};

template <class P>
inline bool can_act(const P& p, const InputContext& c) {
    if (p.class_id!=c.player_class||p.field_2fc!=0) return false;
    for (std::uint64_t s : CANNOT_ACT)
        if (p.state==s) return false;
    return true;
}

inline void disable_inputs(InputPlayer& p, bool park) {
    p.up = p.down = p.left = p.right = 0;
    p.jump_press = p.jump_hold = 0;
    if (!park) return;
    if (p.input.callback!=STATE_INPUT_PARKED) p.saved_input = p.input;
    state_set(p.input, STATE_INPUT_PARKED);
}

inline void restore_inputs(InputPlayer& p) {
    const std::uint64_t s = p.saved_input.callback;
    if (s==STATE_AI||s==STATE_AI_3F30||s==STATE_AI_4030||s==STATE_AI_CATCH_UP) {
        p.field_1ac = -15;
        state_set(p.input, STATE_AI_CATCH_UP);
        return;
    }
    p.input = p.saved_input;
}

namespace detail {
// Directions from the buttons and the stick (both left and right exactly 1: neither).
inline void directions(InputPlayer& p, const std::int32_t* b, const std::int32_t* s) {
    p.up = b[UP]|s[UP];
    p.down = b[DOWN]|s[DOWN];
    p.left = b[LEFT]|s[LEFT];
    p.right = b[RIGHT]|s[RIGHT];
    if (p.left==1&&p.right==1) p.left = p.right = 0;
}
}  // namespace detail

template <class Engine>
inline void input_parked(InputPlayer& p, const InputContext& c, Engine& engine) {
    if (p.controller==1&&c.debug_setting==1&&p.state!=STATE_DEBUG_BLOCK&&c.buttons[1][X_PRESS]==1&&c.game_mode!=2) {
        p.class_id = c.debug_class;
        p.vx = p.vy = 0;
        p.ground_vel = 0;
        p.draw_group = c.debug_draw_group;
        engine.set_animation(p, p.ani_frames, 7);
        engine.api_b0(true);
        p.jump_press = p.jump_hold = 0;
        restore_inputs(p);
        p.field_5d = 1;
        p.field_54 = 2;
        *c.debug_flag = 1;
    }
    if (p.player_id==0) *c.flag_12cc = 1;
}

template <class Engine>
inline void input_p1(InputPlayer& p, const InputContext& c, Engine& engine) {
    if (p.controller>4) return;
    const std::int32_t* b = c.buttons[p.controller];
    detail::directions(p, b, c.sticks[p.controller]);
    p.jump_press = (b[A_PRESS]|b[B_PRESS]|b[C_PRESS])!=0;
    p.jump_hold = (b[A_DOWN]|b[B_DOWN]|b[C_DOWN])!=0;
    if (c.game_mode==1&&b[BUTTON_64]==1) {
        if (c.flag_688_20==0) (void)can_act(p, c);   // called, result unused
        engine.play_sfx(c.sfx_127e);
    }
    input_parked(p, c, engine);
}

template <class Engine>
inline void input_p2(InputPlayer& p, const InputContext& c, Engine& engine) {
    if (p.controller>4) return;
    if (engine.controller_connected(p.controller)) {
        const std::int32_t* b = c.buttons[p.controller];
        detail::directions(p, b, c.sticks[p.controller]);
        p.jump_press = (b[A_PRESS]|b[B_PRESS]|b[C_PRESS]|b[X_PRESS])!=0;
        p.jump_hold = (b[A_DOWN]|b[B_DOWN]|b[C_DOWN]|b[X_DOWN])!=0;
        if (p.up|p.down|p.left|p.right|p.jump_hold) {
            *c.idle_timer = 0;
            return;
        }
        if (++*c.idle_timer<IDLE_TO_AI) return;
    }
    state_set(p.input, STATE_AI);
    engine.assign_controller(p.controller, -1);
}

}  // namespace s3k_player_input
