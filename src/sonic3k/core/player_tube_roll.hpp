// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_roll_spindash.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateTubeAirRoll = 0x1ec590;   // State_TubeAirRoll

struct TubePlayer {
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    StateSlot state;
    StateSlot state_110;
    bool has_linked = false;
    std::int32_t linked_bc = 0;
    std::uint16_t anim_speed = 0;
    std::int32_t character_id = 0;
    std::int32_t control_lock = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t apply_jump_cap = 0;
    std::int32_t field_2c4 = 0;
};

namespace tube_detail {
// The movement with left and right hidden while the control lock runs (it counts down first), then restored.
template <class F> inline void locked(TubePlayer& p, F move) {
    const std::int32_t left = p.input_left, right = p.input_right;
    if (p.control_lock>0) {
        p.input_left = p.input_right = 0;
        --p.control_lock;
    }
    move();
    p.input_left = left;
    p.input_right = right;
}
inline void clear_linked(TubePlayer& p) {
    if (p.has_linked) p.linked_bc = 0;
    p.field_2c4 = 0;
}
}  // namespace tube_detail

// State_TubeRoll: the roll movement; off the ground State_TubeAirRoll (and gravity at once), else the
// rolling animation speed (as State_Roll). No jump.
template <class Engine>
inline void state_tube_roll(TubePlayer& p, Engine& engine) {
    engine.smooth_rotation(p);
    tube_detail::locked(p, [&] { engine.roll_movement(p); });
    p.apply_jump_cap = 0;
    if (p.on_ground==0) {
        state_set(p.state, kStateTubeAirRoll);
        engine.gravity_true(p);
        return;
    }
    p.anim_speed = roll_animation_speed(p.ground_speed, p.character_id);
    tube_detail::clear_linked(p);
}

// State_TubeAirRoll: air control, State_TubeRoll as the state to land in; in the air gravity, on the
// ground State_TubeRoll.
template <class Engine>
inline void state_tube_air_roll(TubePlayer& p, Engine& engine) {
    engine.smooth_rotation(p);
    tube_detail::locked(p, [&] { engine.air_control(p); });
    p.apply_jump_cap = 0;
    state_set(p.state_110, kStateTubeRoll);
    if (p.on_ground==0) {
        engine.gravity_true(p);
        return;
    }
    state_set(p.state, kStateTubeRoll);
    tube_detail::clear_linked(p);
}

}  // namespace s3k_player
