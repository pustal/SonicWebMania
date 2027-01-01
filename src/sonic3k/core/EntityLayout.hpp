// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "player_air_logic.hpp"
#include "player_state_air.hpp"
#include "player_state_ground.hpp"
#include "player_ground_logic.hpp"
#include "player_jump_logic.hpp"
#include "player_ground_animation.hpp"
#include "player_input.hpp"
#include "player_sidekick.hpp"
#include "player_respawn.hpp"
#include "player_update.hpp"
#include "player_create.hpp"
#include "player_physics.hpp"
#include "player_super.hpp"
#include "player_roll_spindash.hpp"
#include "player_tube_roll.hpp"
#include "player_crouch_lookup.hpp"
#include "player_late_update.hpp"
#include "player_abilities.hpp"
#include "player_drop_dash.hpp"
#include "player_bubble_bounce.hpp"
#include "player_fly.hpp"
#include "player_fly_scripted.hpp"
#include "player_carry.hpp"
#include "player_glide.hpp"
#include "player_climb.hpp"
#include "player_hammer.hpp"
#include "camera.hpp"
#include "bounds_marker.hpp"
#include "zone_bounds.hpp"
#include "player_death.hpp"
#include "fx_ani_tiles.hpp"
#include "plane_switch.hpp"
#include "ring.hpp"
#include "player_hurt.hpp"
#include "spikes.hpp"
#include "aiz_rock_pile.hpp"
#include "waterfall_platform.hpp"
#include "zip_rope.hpp"
#include "aiz_path.hpp"
#include "aiz_bridge.hpp"
#include "meramora.hpp"
#include "button.hpp"
#include "cylinder.hpp"
#include "three_path.hpp"
#include "aiz_fire.hpp"
#include "aiz_fire_burn.hpp"
#include "act_transfer.hpp"
#include "debris.hpp"
#include "spring.hpp"
#include "item_box.hpp"
#include "water.hpp"
#include "player_shield.hpp"
#include "explosion.hpp"
#include "invincible_stars.hpp"
#include "music.hpp"
#include "starpost.hpp"
#include "animals.hpp"
#include "score_bonus.hpp"
#include "cyclone.hpp"
#include "tulippon.hpp"
#include "saruder.hpp"
#include "platform.hpp"
#include "collapsing_platform.hpp"
#include "breakable_wall.hpp"
#include "player_boss_hit.hpp"
#include "fire_breath.hpp"
#include "signpost.hpp"
#include "act_clear.hpp"
#include "aiz_act2_start.hpp"
#include "title_seq.hpp"
#include "game_over.hpp"
#include "continue_screen.hpp"
#include "save_menu.hpp"

namespace s3k_layout {

/** How much shorter the engine's entity header is than the original's (4 with 32-bit pointers). */
constexpr std::size_t kHeaderShift = 8 - sizeof(void *);
/** Where the field at original offset @p off is in an engine entity: the header fields move with it. */
constexpr std::size_t host(std::size_t off) { return off >= 8 && off < 0x60 ? off - kHeaderShift : off; }

namespace detail {
inline void load_slot(s3k_player::StateSlot& s, const std::uint8_t* p) {
    std::memcpy(&s.callback, p, 8);
    std::memcpy(&s.timer, p + 8, 4);
    s.priority = p[0xf];
}
inline void store_slot(const s3k_player::StateSlot& s, std::uint8_t* p) {
    std::memcpy(p, &s.callback, 8);
    std::memcpy(p + 8, &s.timer, 4);
    p[0xf] = s.priority;
}
} // namespace detail

// s3k_player::AirPlayer: 16 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_b8, linked_bc.
inline void load(s3k_player::AirPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.draw_mode, e + host(0x151), sizeof(s.draw_mode));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.look_timer, e + host(0x1d8), sizeof(s.look_timer));
    std::memcpy(&s.top_speed, e + host(0x220), sizeof(s.top_speed));
    std::memcpy(&s.air_acceleration, e + host(0x22c), sizeof(s.air_acceleration));
    std::memcpy(&s.gravity, e + host(0x240), sizeof(s.gravity));
    std::memcpy(&s.jump_cap, e + host(0x24c), sizeof(s.jump_cap));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
}
inline void store(const s3k_player::AirPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x151), &s.draw_mode, sizeof(s.draw_mode));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x1d8), &s.look_timer, sizeof(s.look_timer));
    std::memcpy(e + host(0x220), &s.top_speed, sizeof(s.top_speed));
    std::memcpy(e + host(0x22c), &s.air_acceleration, sizeof(s.air_acceleration));
    std::memcpy(e + host(0x240), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0x24c), &s.jump_cap, sizeof(s.jump_cap));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
}

// s3k_player::AirStatePlayer: 27 fields at their entity offsets.
// Not in the entity (filled by the caller): air.has_linked, air.linked_b8, air.linked_bc.
inline void load(s3k_player::AirStatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.air.vx, e + host(0x18), sizeof(s.air.vx));
    std::memcpy(&s.air.vy, e + host(0x1c), sizeof(s.air.vy));
    std::memcpy(&s.air.rotation, e + host(0x30), sizeof(s.air.rotation));
    std::memcpy(&s.air.flags, e + host(0x56), sizeof(s.air.flags));
    std::memcpy(&s.air.collision_mode, e + host(0x5a), sizeof(s.air.collision_mode));
    std::memcpy(&s.air.draw_mode, e + host(0x151), sizeof(s.air.draw_mode));
    std::memcpy(&s.air.animation, e + host(0x144), sizeof(s.air.animation));
    std::memcpy(&s.air.look_timer, e + host(0x1d8), sizeof(s.air.look_timer));
    std::memcpy(&s.air.top_speed, e + host(0x220), sizeof(s.air.top_speed));
    std::memcpy(&s.air.air_acceleration, e + host(0x22c), sizeof(s.air.air_acceleration));
    std::memcpy(&s.air.gravity, e + host(0x240), sizeof(s.air.gravity));
    std::memcpy(&s.air.jump_cap, e + host(0x24c), sizeof(s.air.jump_cap));
    std::memcpy(&s.air.input_left, e + host(0x2b0), sizeof(s.air.input_left));
    std::memcpy(&s.air.input_right, e + host(0x2b4), sizeof(s.air.input_right));
    std::memcpy(&s.air.jump_hold, e + host(0x2bc), sizeof(s.air.jump_hold));
    std::memcpy(&s.air.apply_jump_cap, e + host(0x2c0), sizeof(s.air.apply_jump_cap));
    std::memcpy(&s.scene_value, e + host(0x48), sizeof(s.scene_value));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_ground_state, e + host(0x110));
    detail::load_slot(s.gravity_state, e + host(0x120));
    detail::load_slot(s.ability, e + host(0x2c8));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.stored_animation, e + host(0x194), sizeof(s.stored_animation));
    std::memcpy(&s.skid_timer, e + host(0x1d4), sizeof(s.skid_timer));
}
inline void store(const s3k_player::AirStatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.air.vx, sizeof(s.air.vx));
    std::memcpy(e + host(0x1c), &s.air.vy, sizeof(s.air.vy));
    std::memcpy(e + host(0x30), &s.air.rotation, sizeof(s.air.rotation));
    std::memcpy(e + host(0x56), &s.air.flags, sizeof(s.air.flags));
    std::memcpy(e + host(0x5a), &s.air.collision_mode, sizeof(s.air.collision_mode));
    std::memcpy(e + host(0x151), &s.air.draw_mode, sizeof(s.air.draw_mode));
    std::memcpy(e + host(0x144), &s.air.animation, sizeof(s.air.animation));
    std::memcpy(e + host(0x1d8), &s.air.look_timer, sizeof(s.air.look_timer));
    std::memcpy(e + host(0x220), &s.air.top_speed, sizeof(s.air.top_speed));
    std::memcpy(e + host(0x22c), &s.air.air_acceleration, sizeof(s.air.air_acceleration));
    std::memcpy(e + host(0x240), &s.air.gravity, sizeof(s.air.gravity));
    std::memcpy(e + host(0x24c), &s.air.jump_cap, sizeof(s.air.jump_cap));
    std::memcpy(e + host(0x2b0), &s.air.input_left, sizeof(s.air.input_left));
    std::memcpy(e + host(0x2b4), &s.air.input_right, sizeof(s.air.input_right));
    std::memcpy(e + host(0x2bc), &s.air.jump_hold, sizeof(s.air.jump_hold));
    std::memcpy(e + host(0x2c0), &s.air.apply_jump_cap, sizeof(s.air.apply_jump_cap));
    std::memcpy(e + host(0x48), &s.scene_value, sizeof(s.scene_value));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_ground_state, e + host(0x110));
    detail::store_slot(s.gravity_state, e + host(0x120));
    detail::store_slot(s.ability, e + host(0x2c8));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x194), &s.stored_animation, sizeof(s.stored_animation));
    std::memcpy(e + host(0x1d4), &s.skid_timer, sizeof(s.skid_timer));
}

// s3k_player::GroundStatePlayer: 22 fields at their entity offsets.
inline void load(s3k_player::GroundStatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.push, e + host(0x1d8), sizeof(s.push));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.jumping, e + host(0x1f0), sizeof(s.jumping));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
    std::memcpy(&s.field_370, e + host(0x370), sizeof(s.field_370));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
}
inline void store(const s3k_player::GroundStatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1d8), &s.push, sizeof(s.push));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x1f0), &s.jumping, sizeof(s.jumping));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
    std::memcpy(e + host(0x370), &s.field_370, sizeof(s.field_370));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
}

// s3k_player::RollPlayer: 10 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_c4.
inline void load(s3k_player::RollPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.push, e + host(0x1d8), sizeof(s.push));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
}
inline void store(const s3k_player::RollPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1d8), &s.push, sizeof(s.push));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
}

// s3k_player::GroundPlayer: 18 fields at their entity offsets.
inline void load(s3k_player::GroundPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.draw_mode, e + host(0x151), sizeof(s.draw_mode));
    std::memcpy(&s.turn_timer, e + host(0x1d4), sizeof(s.turn_timer));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.top_speed, e + host(0x220), sizeof(s.top_speed));
    std::memcpy(&s.acceleration, e + host(0x224), sizeof(s.acceleration));
    std::memcpy(&s.friction, e + host(0x228), sizeof(s.friction));
    std::memcpy(&s.deceleration, e + host(0x234), sizeof(s.deceleration));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
}
inline void store(const s3k_player::GroundPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x151), &s.draw_mode, sizeof(s.draw_mode));
    std::memcpy(e + host(0x1d4), &s.turn_timer, sizeof(s.turn_timer));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x220), &s.top_speed, sizeof(s.top_speed));
    std::memcpy(e + host(0x224), &s.acceleration, sizeof(s.acceleration));
    std::memcpy(e + host(0x228), &s.friction, sizeof(s.friction));
    std::memcpy(e + host(0x234), &s.deceleration, sizeof(s.deceleration));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
}

// s3k_player::JumpPlayer: 25 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_b8, linked_bc.
inline void load(s3k_player::JumpPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.field_5e, e + host(0x5e), sizeof(s.field_5e));
    std::memcpy(&s.field_78, e + host(0x78), sizeof(s.field_78));
    std::memcpy(&s.field_7c, e + host(0x7c), sizeof(s.field_7c));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.field_1cc, e + host(0x1cc), sizeof(s.field_1cc));
    std::memcpy(&s.skid_timer, e + host(0x1d4), sizeof(s.skid_timer));
    std::memcpy(&s.jumping, e + host(0x1f0), sizeof(s.jumping));
    std::memcpy(&s.field_20c, e + host(0x20c), sizeof(s.field_20c));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
    std::memcpy(&s.jump_strength, e + host(0x248), sizeof(s.jump_strength));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.jump_ability, e + host(0x2c4), sizeof(s.jump_ability));
}
inline void store(const s3k_player::JumpPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x5e), &s.field_5e, sizeof(s.field_5e));
    std::memcpy(e + host(0x78), &s.field_78, sizeof(s.field_78));
    std::memcpy(e + host(0x7c), &s.field_7c, sizeof(s.field_7c));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1cc), &s.field_1cc, sizeof(s.field_1cc));
    std::memcpy(e + host(0x1d4), &s.skid_timer, sizeof(s.skid_timer));
    std::memcpy(e + host(0x1f0), &s.jumping, sizeof(s.jumping));
    std::memcpy(e + host(0x20c), &s.field_20c, sizeof(s.field_20c));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
    std::memcpy(e + host(0x248), &s.jump_strength, sizeof(s.jump_strength));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2c4), &s.jump_ability, sizeof(s.jump_ability));
}

// s3k_player::GroundAnimPlayer: 27 fields at their entity offsets.
inline void load(s3k_player::GroundAnimPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.jog_threshold, e + host(0x178), sizeof(s.jog_threshold));
    std::memcpy(&s.dash_threshold, e + host(0x17c), sizeof(s.dash_threshold));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.frame_count, e + host(0x14e), sizeof(s.frame_count));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.idle_timer, e + host(0x1b0), sizeof(s.idle_timer));
    std::memcpy(&s.skid_timer, e + host(0x1d4), sizeof(s.skid_timer));
    std::memcpy(&s.push, e + host(0x1d8), sizeof(s.push));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.acceleration, e + host(0x224), sizeof(s.acceleration));
    std::memcpy(&s.balance_mask, e + host(0x250), sizeof(s.balance_mask));
    std::memcpy(&s.sensor_depth, e + host(0x268), sizeof(s.sensor_depth));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
}
inline void store(const s3k_player::GroundAnimPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x178), &s.jog_threshold, sizeof(s.jog_threshold));
    std::memcpy(e + host(0x17c), &s.dash_threshold, sizeof(s.dash_threshold));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x14e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1b0), &s.idle_timer, sizeof(s.idle_timer));
    std::memcpy(e + host(0x1d4), &s.skid_timer, sizeof(s.skid_timer));
    std::memcpy(e + host(0x1d8), &s.push, sizeof(s.push));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x224), &s.acceleration, sizeof(s.acceleration));
    std::memcpy(e + host(0x250), &s.balance_mask, sizeof(s.balance_mask));
    std::memcpy(e + host(0x268), &s.sensor_depth, sizeof(s.sensor_depth));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
}

// s3k_player_input::InputPlayer: 21 fields at their entity offsets.
inline void load(s3k_player_input::InputPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.field_54, e + host(0x54), sizeof(s.field_54));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.field_5d, e + host(0x5d), sizeof(s.field_5d));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    detail::load_slot(s.input, e + host(0x290));
    std::memcpy(&s.controller, e + host(0x2a0), sizeof(s.controller));
    std::memcpy(&s.up, e + host(0x2a8), sizeof(s.up));
    std::memcpy(&s.down, e + host(0x2ac), sizeof(s.down));
    std::memcpy(&s.left, e + host(0x2b0), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x2b4), sizeof(s.right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.field_2fc, e + host(0x2fc), sizeof(s.field_2fc));
    detail::load_slot(s.saved_input, e + host(0x378));
}
inline void store(const s3k_player_input::InputPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x54), &s.field_54, sizeof(s.field_54));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.field_5d, sizeof(s.field_5d));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    detail::store_slot(s.input, e + host(0x290));
    std::memcpy(e + host(0x2a0), &s.controller, sizeof(s.controller));
    std::memcpy(e + host(0x2a8), &s.up, sizeof(s.up));
    std::memcpy(e + host(0x2ac), &s.down, sizeof(s.down));
    std::memcpy(e + host(0x2b0), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x2b4), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x2fc), &s.field_2fc, sizeof(s.field_2fc));
    detail::store_slot(s.saved_input, e + host(0x378));
}

// s3k_player_input::SidekickPlayer: 27 fields at their entity offsets.
inline void load(s3k_player_input::SidekickPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.field_78, e + host(0x78), sizeof(s.field_78));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    detail::load_slot(s.input, e + host(0x290));
    std::memcpy(&s.controller, e + host(0x2a0), sizeof(s.controller));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.up, e + host(0x2a8), sizeof(s.up));
    std::memcpy(&s.down, e + host(0x2ac), sizeof(s.down));
    std::memcpy(&s.left, e + host(0x2b0), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x2b4), sizeof(s.right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.field_2fc, e + host(0x2fc), sizeof(s.field_2fc));
}
inline void store(const s3k_player_input::SidekickPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x78), &s.field_78, sizeof(s.field_78));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    detail::store_slot(s.input, e + host(0x290));
    std::memcpy(e + host(0x2a0), &s.controller, sizeof(s.controller));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x2a8), &s.up, sizeof(s.up));
    std::memcpy(e + host(0x2ac), &s.down, sizeof(s.down));
    std::memcpy(e + host(0x2b0), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x2b4), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2fc), &s.field_2fc, sizeof(s.field_2fc));
}

// s3k_player_respawn::RespawnPlayer: 28 fields at their entity offsets.
inline void load(s3k_player_respawn::RespawnPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.field_196, e + host(0x196), sizeof(s.field_196));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.field_1cc, e + host(0x1cc), sizeof(s.field_1cc));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    detail::load_slot(s.input, e + host(0x290));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.field_300, e + host(0x300), sizeof(s.field_300));
    std::memcpy(&s.timer_308, e + host(0x308), sizeof(s.timer_308));
    std::memcpy(&s.field_370, e + host(0x370), sizeof(s.field_370));
}
inline void store(const s3k_player_respawn::RespawnPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.field_196, sizeof(s.field_196));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1cc), &s.field_1cc, sizeof(s.field_1cc));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    detail::store_slot(s.input, e + host(0x290));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x300), &s.field_300, sizeof(s.field_300));
    std::memcpy(e + host(0x308), &s.timer_308, sizeof(s.timer_308));
    std::memcpy(e + host(0x370), &s.field_370, sizeof(s.field_370));
}

// s3k_player_respawn::RespawnTarget: 9 fields at their entity offsets.
inline void load(s3k_player_respawn::RespawnTarget& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.field_2fc, e + host(0x2fc), sizeof(s.field_2fc));
}
inline void store(const s3k_player_respawn::RespawnTarget& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x2fc), &s.field_2fc, sizeof(s.field_2fc));
}

// s3k_player_respawn::RespawnMarker: 5 fields at their entity offsets.
inline void load(s3k_player_respawn::RespawnMarker& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.permanent, e + host(0x44), sizeof(s.permanent));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
}
inline void store(const s3k_player_respawn::RespawnMarker& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x44), &s.permanent, sizeof(s.permanent));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
}

// s3k_player_update::UpdatePlayer: 56 fields at their entity offsets.
// Not in the entity (filled by the caller): camera, outer_box, inner_box.
inline void load(s3k_player_update::UpdatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.field_48, e + host(0x48), sizeof(s.field_48));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.field_5b, e + host(0x5b), sizeof(s.field_5b));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.tile_collisions, e + host(0x78), sizeof(s.tile_collisions));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.field_e9, e + host(0xe9), sizeof(s.field_e9));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.slot_100, e + host(0x100));
    detail::load_slot(s.slot_110, e + host(0x110));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.sprite_set, e + host(0x190), sizeof(s.sprite_set));
    std::memcpy(&s.field_196, e + host(0x196), sizeof(s.field_196));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.field_1c0, e + host(0x1c0), sizeof(s.field_1c0));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.speed_shoes, e + host(0x1c8), sizeof(s.speed_shoes));
    std::memcpy(&s.blink_timer, e + host(0x1cc), sizeof(s.blink_timer));
    std::memcpy(&s.camera_timer, e + host(0x1d0), sizeof(s.camera_timer));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    std::memcpy(&s.field_1e4, e + host(0x1e4), sizeof(s.field_1e4));
    std::memcpy(&s.field_1ec, e + host(0x1ec), sizeof(s.field_1ec));
    std::memcpy(&s.field_1f0, e + host(0x1f0), sizeof(s.field_1f0));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.field_218, e + host(0x218), sizeof(s.field_218));
    std::memcpy(&s.field_21c, e + host(0x21c), sizeof(s.field_21c));
    std::memcpy(&s.fly_accel, e + host(0x244), sizeof(s.fly_accel));
    std::memcpy(&s.field_250, e + host(0x250), sizeof(s.field_250));
    std::memcpy(&s.field_26c, e + host(0x26c), sizeof(s.field_26c));
    std::memcpy(&s.field_270, e + host(0x270), sizeof(s.field_270));
    std::memcpy(&s.field_274, e + host(0x274), sizeof(s.field_274));
    std::memcpy(&s.field_278, e + host(0x278), sizeof(s.field_278));
    detail::load_slot(s.input_parked, e + host(0x280));
    detail::load_slot(s.input, e + host(0x290));
    std::memcpy(&s.controller, e + host(0x2a0), sizeof(s.controller));
    std::memcpy(&s.field_2fc, e + host(0x2fc), sizeof(s.field_2fc));
    std::memcpy(&s.respawn, e + host(0x300), sizeof(s.respawn));
    std::memcpy(&s.field_304, e + host(0x304), sizeof(s.field_304));
    std::memcpy(&s.field_308, e + host(0x308), sizeof(s.field_308));
    std::memcpy(&s.field_368, e + host(0x368), sizeof(s.field_368));
    std::memcpy(&s.field_3a4, e + host(0x3a4), sizeof(s.field_3a4));
    std::memcpy(&s.field_3ac, e + host(0x3ac), sizeof(s.field_3ac));
    std::memcpy(&s.field_3b9, e + host(0x3b9), sizeof(s.field_3b9));
}
inline void store(const s3k_player_update::UpdatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x48), &s.field_48, sizeof(s.field_48));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x5b), &s.field_5b, sizeof(s.field_5b));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x78), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xe9), &s.field_e9, sizeof(s.field_e9));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.slot_100, e + host(0x100));
    detail::store_slot(s.slot_110, e + host(0x110));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.sprite_set, sizeof(s.sprite_set));
    std::memcpy(e + host(0x196), &s.field_196, sizeof(s.field_196));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1c0), &s.field_1c0, sizeof(s.field_1c0));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1c8), &s.speed_shoes, sizeof(s.speed_shoes));
    std::memcpy(e + host(0x1cc), &s.blink_timer, sizeof(s.blink_timer));
    std::memcpy(e + host(0x1d0), &s.camera_timer, sizeof(s.camera_timer));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    std::memcpy(e + host(0x1e4), &s.field_1e4, sizeof(s.field_1e4));
    std::memcpy(e + host(0x1ec), &s.field_1ec, sizeof(s.field_1ec));
    std::memcpy(e + host(0x1f0), &s.field_1f0, sizeof(s.field_1f0));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x218), &s.field_218, sizeof(s.field_218));
    std::memcpy(e + host(0x21c), &s.field_21c, sizeof(s.field_21c));
    std::memcpy(e + host(0x244), &s.fly_accel, sizeof(s.fly_accel));
    std::memcpy(e + host(0x250), &s.field_250, sizeof(s.field_250));
    std::memcpy(e + host(0x26c), &s.field_26c, sizeof(s.field_26c));
    std::memcpy(e + host(0x270), &s.field_270, sizeof(s.field_270));
    std::memcpy(e + host(0x274), &s.field_274, sizeof(s.field_274));
    std::memcpy(e + host(0x278), &s.field_278, sizeof(s.field_278));
    detail::store_slot(s.input_parked, e + host(0x280));
    detail::store_slot(s.input, e + host(0x290));
    std::memcpy(e + host(0x2a0), &s.controller, sizeof(s.controller));
    std::memcpy(e + host(0x2fc), &s.field_2fc, sizeof(s.field_2fc));
    std::memcpy(e + host(0x300), &s.respawn, sizeof(s.respawn));
    std::memcpy(e + host(0x304), &s.field_304, sizeof(s.field_304));
    std::memcpy(e + host(0x308), &s.field_308, sizeof(s.field_308));
    std::memcpy(e + host(0x368), &s.field_368, sizeof(s.field_368));
    std::memcpy(e + host(0x3a4), &s.field_3a4, sizeof(s.field_3a4));
    std::memcpy(e + host(0x3ac), &s.field_3ac, sizeof(s.field_3ac));
    std::memcpy(e + host(0x3b9), &s.field_3b9, sizeof(s.field_3b9));
}

// s3k_player_create::CreatePlayer: 39 fields at their entity offsets.
inline void load(s3k_player_create::CreatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.scene_value, e + host(0x48), sizeof(s.scene_value));
    std::memcpy(&s.field_54, e + host(0x54), sizeof(s.field_54));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.field_5b, e + host(0x5b), sizeof(s.field_5b));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.field_cc, e + host(0xcc), sizeof(s.field_cc));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.lives, e + host(0xd4), sizeof(s.lives));
    std::memcpy(&s.score, e + host(0xd8), sizeof(s.score));
    std::memcpy(&s.field_dc, e + host(0xdc), sizeof(s.field_dc));
    std::memcpy(&s.next_life_score, e + host(0xe0), sizeof(s.next_life_score));
    std::memcpy(&s.field_e4, e + host(0xe4), sizeof(s.field_e4));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.field_178, e + host(0x178), sizeof(s.field_178));
    std::memcpy(&s.field_17c, e + host(0x17c), sizeof(s.field_17c));
    std::memcpy(&s.field_180, e + host(0x180), sizeof(s.field_180));
    std::memcpy(&s.sprite_set, e + host(0x190), sizeof(s.sprite_set));
    std::memcpy(&s.tail_sprite_set, e + host(0x192), sizeof(s.tail_sprite_set));
    std::memcpy(&s.slot, e + host(0x196), sizeof(s.slot));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.field_214, e + host(0x214), sizeof(s.field_214));
    std::memcpy(&s.field_254, e + host(0x254), sizeof(s.field_254));
    std::memcpy(&s.field_258, e + host(0x258), sizeof(s.field_258));
    std::memcpy(&s.field_25c, e + host(0x25c), sizeof(s.field_25c));
    std::memcpy(&s.field_260, e + host(0x260), sizeof(s.field_260));
    std::memcpy(&s.field_264, e + host(0x264), sizeof(s.field_264));
    std::memcpy(&s.field_268, e + host(0x268), sizeof(s.field_268));
    detail::load_slot(s.input, e + host(0x290));
    std::memcpy(&s.controller, e + host(0x2a0), sizeof(s.controller));
    detail::load_slot(s.ability, e + host(0x2c8));
    detail::load_slot(s.slot_2d8, e + host(0x2d8));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
    detail::load_slot(s.saved_input, e + host(0x378));
}
inline void store(const s3k_player_create::CreatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x48), &s.scene_value, sizeof(s.scene_value));
    std::memcpy(e + host(0x54), &s.field_54, sizeof(s.field_54));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x5b), &s.field_5b, sizeof(s.field_5b));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0xcc), &s.field_cc, sizeof(s.field_cc));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xd4), &s.lives, sizeof(s.lives));
    std::memcpy(e + host(0xd8), &s.score, sizeof(s.score));
    std::memcpy(e + host(0xdc), &s.field_dc, sizeof(s.field_dc));
    std::memcpy(e + host(0xe0), &s.next_life_score, sizeof(s.next_life_score));
    std::memcpy(e + host(0xe4), &s.field_e4, sizeof(s.field_e4));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x178), &s.field_178, sizeof(s.field_178));
    std::memcpy(e + host(0x17c), &s.field_17c, sizeof(s.field_17c));
    std::memcpy(e + host(0x180), &s.field_180, sizeof(s.field_180));
    std::memcpy(e + host(0x190), &s.sprite_set, sizeof(s.sprite_set));
    std::memcpy(e + host(0x192), &s.tail_sprite_set, sizeof(s.tail_sprite_set));
    std::memcpy(e + host(0x196), &s.slot, sizeof(s.slot));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x214), &s.field_214, sizeof(s.field_214));
    std::memcpy(e + host(0x254), &s.field_254, sizeof(s.field_254));
    std::memcpy(e + host(0x258), &s.field_258, sizeof(s.field_258));
    std::memcpy(e + host(0x25c), &s.field_25c, sizeof(s.field_25c));
    std::memcpy(e + host(0x260), &s.field_260, sizeof(s.field_260));
    std::memcpy(e + host(0x264), &s.field_264, sizeof(s.field_264));
    std::memcpy(e + host(0x268), &s.field_268, sizeof(s.field_268));
    detail::store_slot(s.input, e + host(0x290));
    std::memcpy(e + host(0x2a0), &s.controller, sizeof(s.controller));
    detail::store_slot(s.ability, e + host(0x2c8));
    detail::store_slot(s.slot_2d8, e + host(0x2d8));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
    detail::store_slot(s.saved_input, e + host(0x378));
}

// s3k_player_physics::PhysicsPlayer: 16 fields at their entity offsets.
inline void load(s3k_player_physics::PhysicsPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.speed_shoes, e + host(0x1c8), sizeof(s.speed_shoes));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.top_speed, e + host(0x220), sizeof(s.top_speed));
    std::memcpy(&s.acceleration, e + host(0x224), sizeof(s.acceleration));
    std::memcpy(&s.friction, e + host(0x228), sizeof(s.friction));
    std::memcpy(&s.air_acceleration, e + host(0x22c), sizeof(s.air_acceleration));
    std::memcpy(&s.field_230, e + host(0x230), sizeof(s.field_230));
    std::memcpy(&s.deceleration, e + host(0x234), sizeof(s.deceleration));
    std::memcpy(&s.roll_friction, e + host(0x238), sizeof(s.roll_friction));
    std::memcpy(&s.roll_deceleration, e + host(0x23c), sizeof(s.roll_deceleration));
    std::memcpy(&s.gravity, e + host(0x240), sizeof(s.gravity));
    std::memcpy(&s.jump_strength, e + host(0x248), sizeof(s.jump_strength));
    std::memcpy(&s.jump_cap, e + host(0x24c), sizeof(s.jump_cap));
}
inline void store(const s3k_player_physics::PhysicsPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1c8), &s.speed_shoes, sizeof(s.speed_shoes));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x220), &s.top_speed, sizeof(s.top_speed));
    std::memcpy(e + host(0x224), &s.acceleration, sizeof(s.acceleration));
    std::memcpy(e + host(0x228), &s.friction, sizeof(s.friction));
    std::memcpy(e + host(0x22c), &s.air_acceleration, sizeof(s.air_acceleration));
    std::memcpy(e + host(0x230), &s.field_230, sizeof(s.field_230));
    std::memcpy(e + host(0x234), &s.deceleration, sizeof(s.deceleration));
    std::memcpy(e + host(0x238), &s.roll_friction, sizeof(s.roll_friction));
    std::memcpy(e + host(0x23c), &s.roll_deceleration, sizeof(s.roll_deceleration));
    std::memcpy(e + host(0x240), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0x248), &s.jump_strength, sizeof(s.jump_strength));
    std::memcpy(e + host(0x24c), &s.jump_cap, sizeof(s.jump_cap));
}

// s3k_player_super::SuperPlayer: 15 fields at their entity offsets.
inline void load(s3k_player_super::SuperPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.frame, e + host(0x140), sizeof(s.frame));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.sprite_set, e + host(0x190), sizeof(s.sprite_set));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.ring_timer, e + host(0x1f8), sizeof(s.ring_timer));
    std::memcpy(&s.palette_timer, e + host(0x204), sizeof(s.palette_timer));
    std::memcpy(&s.palette_pos, e + host(0x208), sizeof(s.palette_pos));
    detail::load_slot(s.ability, e + host(0x2c8));
    std::memcpy(&s.field_3a4, e + host(0x3a4), sizeof(s.field_3a4));
    std::memcpy(&s.hyper, e + host(0x3a8), sizeof(s.hyper));
}
inline void store(const s3k_player_super::SuperPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0x140), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.sprite_set, sizeof(s.sprite_set));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x1f8), &s.ring_timer, sizeof(s.ring_timer));
    std::memcpy(e + host(0x204), &s.palette_timer, sizeof(s.palette_timer));
    std::memcpy(e + host(0x208), &s.palette_pos, sizeof(s.palette_pos));
    detail::store_slot(s.ability, e + host(0x2c8));
    std::memcpy(e + host(0x3a4), &s.field_3a4, sizeof(s.field_3a4));
    std::memcpy(e + host(0x3a8), &s.hyper, sizeof(s.hyper));
}

// s3k_player::RollStatePlayer: 8 fields at their entity offsets.
inline void load(s3k_player::RollStatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
}
inline void store(const s3k_player::RollStatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
}

// s3k_player::RollMovePlayer: 16 fields at their entity offsets.
inline void load(s3k_player::RollMovePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
    std::memcpy(&s.roll_friction, e + host(0x238), sizeof(s.roll_friction));
    std::memcpy(&s.roll_deceleration, e + host(0x23c), sizeof(s.roll_deceleration));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
}
inline void store(const s3k_player::RollMovePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
    std::memcpy(e + host(0x238), &s.roll_friction, sizeof(s.roll_friction));
    std::memcpy(e + host(0x23c), &s.roll_deceleration, sizeof(s.roll_deceleration));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
}

// s3k_player::SpindashPlayer: 20 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_state.callback, linked_state.timer, linked_state.priority.
inline void load(s3k_player::SpindashPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.air_state, e + host(0x100));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.charge, e + host(0x1b4), sizeof(s.charge));
    std::memcpy(&s.charge_count, e + host(0x1b8), sizeof(s.charge_count));
    std::memcpy(&s.camera_lag, e + host(0x1d0), sizeof(s.camera_lag));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
}
inline void store(const s3k_player::SpindashPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.air_state, e + host(0x100));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1b4), &s.charge, sizeof(s.charge));
    std::memcpy(e + host(0x1b8), &s.charge_count, sizeof(s.charge_count));
    std::memcpy(e + host(0x1d0), &s.camera_lag, sizeof(s.camera_lag));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
}

// s3k_player::TubePlayer: 11 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_bc.
inline void load(s3k_player::TubePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.state_110, e + host(0x110));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
}
inline void store(const s3k_player::TubePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.state_110, e + host(0x110));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
}

// s3k_player::CrouchPlayer: 23 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, camera_offset.
inline void load(s3k_player::CrouchPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.air_state, e + host(0x100));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.look_timer, e + host(0x1ac), sizeof(s.look_timer));
    std::memcpy(&s.charge, e + host(0x1b4), sizeof(s.charge));
    std::memcpy(&s.charge_count, e + host(0x1b8), sizeof(s.charge_count));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    detail::load_slot(s.up_jump, e + host(0x2d8));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
}
inline void store(const s3k_player::CrouchPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.air_state, e + host(0x100));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.look_timer, sizeof(s.look_timer));
    std::memcpy(e + host(0x1b4), &s.charge, sizeof(s.charge));
    std::memcpy(e + host(0x1b8), &s.charge_count, sizeof(s.charge_count));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    detail::store_slot(s.up_jump, e + host(0x2d8));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
}

// s3k_player_late_update::LatePlayer: 50 fields at their entity offsets.
// Not in the entity (filled by the caller): camera.
inline void load(s3k_player_late_update::LatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.field_38, e + host(0x38), sizeof(s.field_38));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.air_state, e + host(0x100));
    detail::load_slot(s.ground_state, e + host(0x110));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.tail_speed, e + host(0x168), sizeof(s.tail_speed));
    std::memcpy(&s.tail_rotation, e + host(0x188), sizeof(s.tail_rotation));
    std::memcpy(&s.tail_direction, e + host(0x18c), sizeof(s.tail_direction));
    std::memcpy(&s.tail_frames, e + host(0x192), sizeof(s.tail_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.speed_shoes, e + host(0x1c8), sizeof(s.speed_shoes));
    std::memcpy(&s.camera_timer, e + host(0x1d0), sizeof(s.camera_timer));
    std::memcpy(&s.field_1d4, e + host(0x1d4), sizeof(s.field_1d4));
    std::memcpy(&s.field_1dc, e + host(0x1dc), sizeof(s.field_1dc));
    std::memcpy(&s.field_1f0, e + host(0x1f0), sizeof(s.field_1f0));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.field_210, e + host(0x210), sizeof(s.field_210));
    std::memcpy(&s.field_214, e + host(0x214), sizeof(s.field_214));
    std::memcpy(&s.field_218, e + host(0x218), sizeof(s.field_218));
    std::memcpy(&s.field_21c, e + host(0x21c), sizeof(s.field_21c));
    std::memcpy(&s.field_240, e + host(0x240), sizeof(s.field_240));
    std::memcpy(&s.controller, e + host(0x2a0), sizeof(s.controller));
    std::memcpy(&s.carry_x, e + host(0x2f4), sizeof(s.carry_x));
    std::memcpy(&s.carry_y, e + host(0x2f8), sizeof(s.carry_y));
    std::memcpy(&s.death_type, e + host(0x2fc), sizeof(s.death_type));
    std::memcpy(&s.field_308, e + host(0x308), sizeof(s.field_308));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
    std::memcpy(&s.hammer_state, e + host(0x3a4), sizeof(s.hammer_state));
}
inline void store(const s3k_player_late_update::LatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x38), &s.field_38, sizeof(s.field_38));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.air_state, e + host(0x100));
    detail::store_slot(s.ground_state, e + host(0x110));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x168), &s.tail_speed, sizeof(s.tail_speed));
    std::memcpy(e + host(0x188), &s.tail_rotation, sizeof(s.tail_rotation));
    std::memcpy(e + host(0x18c), &s.tail_direction, sizeof(s.tail_direction));
    std::memcpy(e + host(0x192), &s.tail_frames, sizeof(s.tail_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1c8), &s.speed_shoes, sizeof(s.speed_shoes));
    std::memcpy(e + host(0x1d0), &s.camera_timer, sizeof(s.camera_timer));
    std::memcpy(e + host(0x1d4), &s.field_1d4, sizeof(s.field_1d4));
    std::memcpy(e + host(0x1dc), &s.field_1dc, sizeof(s.field_1dc));
    std::memcpy(e + host(0x1f0), &s.field_1f0, sizeof(s.field_1f0));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x210), &s.field_210, sizeof(s.field_210));
    std::memcpy(e + host(0x214), &s.field_214, sizeof(s.field_214));
    std::memcpy(e + host(0x218), &s.field_218, sizeof(s.field_218));
    std::memcpy(e + host(0x21c), &s.field_21c, sizeof(s.field_21c));
    std::memcpy(e + host(0x240), &s.field_240, sizeof(s.field_240));
    std::memcpy(e + host(0x2a0), &s.controller, sizeof(s.controller));
    std::memcpy(e + host(0x2f4), &s.carry_x, sizeof(s.carry_x));
    std::memcpy(e + host(0x2f8), &s.carry_y, sizeof(s.carry_y));
    std::memcpy(e + host(0x2fc), &s.death_type, sizeof(s.death_type));
    std::memcpy(e + host(0x308), &s.field_308, sizeof(s.field_308));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
    std::memcpy(e + host(0x3a4), &s.hammer_state, sizeof(s.hammer_state));
}

// s3k_player::AbilityPlayer: 30 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_state.callback, linked_state.timer, linked_state.priority.
inline void load(s3k_player::AbilityPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.air_state, e + host(0x100));
    detail::load_slot(s.landing_state, e + host(0x110));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.camera_lag, e + host(0x1d0), sizeof(s.camera_lag));
    std::memcpy(&s.field_1dc, e + host(0x1dc), sizeof(s.field_1dc));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.field_20c, e + host(0x20c), sizeof(s.field_20c));
    std::memcpy(&s.ability_speed, e + host(0x244), sizeof(s.ability_speed));
    std::memcpy(&s.input_callback, e + host(0x290), sizeof(s.input_callback));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.ability_timer, e + host(0x2c4), sizeof(s.ability_timer));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
    std::memcpy(&s.field_3a4, e + host(0x3a4), sizeof(s.field_3a4));
    std::memcpy(&s.hammer_timer, e + host(0x3b4), sizeof(s.hammer_timer));
    std::memcpy(&s.hammer_flag, e + host(0x3b8), sizeof(s.hammer_flag));
}
inline void store(const s3k_player::AbilityPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.air_state, e + host(0x100));
    detail::store_slot(s.landing_state, e + host(0x110));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1d0), &s.camera_lag, sizeof(s.camera_lag));
    std::memcpy(e + host(0x1dc), &s.field_1dc, sizeof(s.field_1dc));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x20c), &s.field_20c, sizeof(s.field_20c));
    std::memcpy(e + host(0x244), &s.ability_speed, sizeof(s.ability_speed));
    std::memcpy(e + host(0x290), &s.input_callback, sizeof(s.input_callback));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x2c4), &s.ability_timer, sizeof(s.ability_timer));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
    std::memcpy(e + host(0x3a4), &s.field_3a4, sizeof(s.field_3a4));
    std::memcpy(e + host(0x3b4), &s.hammer_timer, sizeof(s.hammer_timer));
    std::memcpy(e + host(0x3b8), &s.hammer_flag, sizeof(s.hammer_flag));
}

// s3k_player::ShieldEntity: 5 fields at their entity offsets.
// Not in the entity (filled by the caller): anim, anim2.
inline void load(s3k_player::ShieldEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.field_2c, e + host(0x2c), sizeof(s.field_2c));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.field_5c, e + host(0x5c), sizeof(s.field_5c));
    detail::load_slot(s.state, e + host(0x68));
}
inline void store(const s3k_player::ShieldEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x2c), &s.field_2c, sizeof(s.field_2c));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x5c), &s.field_5c, sizeof(s.field_5c));
    detail::store_slot(s.state, e + host(0x68));
}

// s3k_player::DropDashPlayer: 21 fields at their entity offsets.
// Not in the entity (filled by the caller): has_camera, camera_screen, camera_state.callback, camera_state.timer, camera_state.priority.
inline void load(s3k_player::DropDashPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.camera_lag, e + host(0x1d0), sizeof(s.camera_lag));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.ability_flag, e + host(0x2c4), sizeof(s.ability_flag));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
}
inline void store(const s3k_player::DropDashPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1d0), &s.camera_lag, sizeof(s.camera_lag));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x2c4), &s.ability_flag, sizeof(s.ability_flag));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
}

// s3k_player::BubblePlayer: 18 fields at their entity offsets.
// Not in the entity (filled by the caller): camera.
inline void load(s3k_player::BubblePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.field_2a4, e + host(0x2a4), sizeof(s.field_2a4));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.ability_flag, e + host(0x2c4), sizeof(s.ability_flag));
}
inline void store(const s3k_player::BubblePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x2a4), &s.field_2a4, sizeof(s.field_2a4));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2c4), &s.ability_flag, sizeof(s.ability_flag));
}

// s3k_player::FlyPlayer: 17 fields at their entity offsets.
inline void load(s3k_player::FlyPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.fly_timer, e + host(0x1ac), sizeof(s.fly_timer));
    std::memcpy(&s.hover_timer, e + host(0x1bc), sizeof(s.hover_timer));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.field_20c, e + host(0x20c), sizeof(s.field_20c));
    std::memcpy(&s.fly_accel, e + host(0x244), sizeof(s.fly_accel));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
}
inline void store(const s3k_player::FlyPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.fly_timer, sizeof(s.fly_timer));
    std::memcpy(e + host(0x1bc), &s.hover_timer, sizeof(s.hover_timer));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x20c), &s.field_20c, sizeof(s.field_20c));
    std::memcpy(e + host(0x244), &s.fly_accel, sizeof(s.fly_accel));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
}

// s3k_player::FlyScriptPlayer: 39 fields at their entity offsets.
// Not in the entity (filled by the caller): camera, marker.
inline void load(s3k_player::FlyScriptPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.field_48, e + host(0x48), sizeof(s.field_48));
    std::memcpy(&s.field_4c, e + host(0x4c), sizeof(s.field_4c));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_flags, e + host(0x5b), sizeof(s.draw_flags));
    std::memcpy(&s.field_5d, e + host(0x5d), sizeof(s.field_5d));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.field_196, e + host(0x196), sizeof(s.field_196));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.fly_timer, e + host(0x1ac), sizeof(s.fly_timer));
    std::memcpy(&s.hover_timer, e + host(0x1bc), sizeof(s.hover_timer));
    std::memcpy(&s.field_1c4, e + host(0x1c4), sizeof(s.field_1c4));
    std::memcpy(&s.field_1cc, e + host(0x1cc), sizeof(s.field_1cc));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.field_20c, e + host(0x20c), sizeof(s.field_20c));
    std::memcpy(&s.fly_accel, e + host(0x244), sizeof(s.fly_accel));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.arrived, e + host(0x308), sizeof(s.arrived));
    std::memcpy(&s.field_30c, e + host(0x30c), sizeof(s.field_30c));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
}
inline void store(const s3k_player::FlyScriptPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x48), &s.field_48, sizeof(s.field_48));
    std::memcpy(e + host(0x4c), &s.field_4c, sizeof(s.field_4c));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_flags, sizeof(s.draw_flags));
    std::memcpy(e + host(0x5d), &s.field_5d, sizeof(s.field_5d));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.field_196, sizeof(s.field_196));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1ac), &s.fly_timer, sizeof(s.fly_timer));
    std::memcpy(e + host(0x1bc), &s.hover_timer, sizeof(s.hover_timer));
    std::memcpy(e + host(0x1c4), &s.field_1c4, sizeof(s.field_1c4));
    std::memcpy(e + host(0x1cc), &s.field_1cc, sizeof(s.field_1cc));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x20c), &s.field_20c, sizeof(s.field_20c));
    std::memcpy(e + host(0x244), &s.fly_accel, sizeof(s.fly_accel));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x308), &s.arrived, sizeof(s.arrived));
    std::memcpy(e + host(0x30c), &s.field_30c, sizeof(s.field_30c));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
}

// s3k_player::FlyPartner: 20 fields at their entity offsets.
inline void load(s3k_player::FlyPartner& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.field_3e, e + host(0x3e), sizeof(s.field_3e));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    detail::load_slot(s.input_state, e + host(0x290));
    detail::load_slot(s.saved_input, e + host(0x378));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.field_30c, e + host(0x30c), sizeof(s.field_30c));
}
inline void store(const s3k_player::FlyPartner& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x3e), &s.field_3e, sizeof(s.field_3e));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    detail::store_slot(s.input_state, e + host(0x290));
    detail::store_slot(s.saved_input, e + host(0x378));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x30c), &s.field_30c, sizeof(s.field_30c));
}

// s3k_player::CarryPlayer: 31 fields at their entity offsets.
inline void load(s3k_player::CarryPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.slot_100, e + host(0x100));
    detail::load_slot(s.slot_110, e + host(0x110));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.jumping, e + host(0x1f0), sizeof(s.jumping));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
    std::memcpy(&s.field_21c, e + host(0x21c), sizeof(s.field_21c));
    std::memcpy(&s.field_26c, e + host(0x26c), sizeof(s.field_26c));
    std::memcpy(&s.field_270, e + host(0x270), sizeof(s.field_270));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.ability_timer, e + host(0x2c4), sizeof(s.ability_timer));
    std::memcpy(&s.carry_cooldown, e + host(0x2e8), sizeof(s.carry_cooldown));
    std::memcpy(&s.carry_x, e + host(0x2ec), sizeof(s.carry_x));
    std::memcpy(&s.carry_y, e + host(0x2f0), sizeof(s.carry_y));
    std::memcpy(&s.field_2f4, e + host(0x2f4), sizeof(s.field_2f4));
}
inline void store(const s3k_player::CarryPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.slot_100, e + host(0x100));
    detail::store_slot(s.slot_110, e + host(0x110));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1f0), &s.jumping, sizeof(s.jumping));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
    std::memcpy(e + host(0x21c), &s.field_21c, sizeof(s.field_21c));
    std::memcpy(e + host(0x26c), &s.field_26c, sizeof(s.field_26c));
    std::memcpy(e + host(0x270), &s.field_270, sizeof(s.field_270));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2c4), &s.ability_timer, sizeof(s.ability_timer));
    std::memcpy(e + host(0x2e8), &s.carry_cooldown, sizeof(s.carry_cooldown));
    std::memcpy(e + host(0x2ec), &s.carry_x, sizeof(s.carry_x));
    std::memcpy(e + host(0x2f0), &s.carry_y, sizeof(s.carry_y));
    std::memcpy(e + host(0x2f4), &s.field_2f4, sizeof(s.field_2f4));
}

// s3k_player::GlidePlayer: 34 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, camera_bc.
inline void load(s3k_player::GlidePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.anim_14a, e + host(0x14a), sizeof(s.anim_14a));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.glide_angle, e + host(0x1ac), sizeof(s.glide_angle));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.charge, e + host(0x1b4), sizeof(s.charge));
    std::memcpy(&s.charge_count, e + host(0x1b8), sizeof(s.charge_count));
    std::memcpy(&s.skid_timer, e + host(0x1d4), sizeof(s.skid_timer));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.jumping, e + host(0x1f0), sizeof(s.jumping));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.ability_speed, e + host(0x244), sizeof(s.ability_speed));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.ability_timer, e + host(0x2c4), sizeof(s.ability_timer));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
    std::memcpy(&s.field_3a4, e + host(0x3a4), sizeof(s.field_3a4));
}
inline void store(const s3k_player::GlidePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x14a), &s.anim_14a, sizeof(s.anim_14a));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.glide_angle, sizeof(s.glide_angle));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1b4), &s.charge, sizeof(s.charge));
    std::memcpy(e + host(0x1b8), &s.charge_count, sizeof(s.charge_count));
    std::memcpy(e + host(0x1d4), &s.skid_timer, sizeof(s.skid_timer));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f0), &s.jumping, sizeof(s.jumping));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x244), &s.ability_speed, sizeof(s.ability_speed));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x2c4), &s.ability_timer, sizeof(s.ability_timer));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
    std::memcpy(e + host(0x3a4), &s.field_3a4, sizeof(s.field_3a4));
}

// s3k_player::ClimbPlayer: 34 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, camera_bc, has_hitbox, hitbox.left, hitbox.top, hitbox.right, hitbox.bottom.
inline void load(s3k_player::ClimbPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.field_48, e + host(0x48), sizeof(s.field_48));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.anim_138, e + host(0x138), sizeof(s.anim_138));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_146, e + host(0x146), sizeof(s.anim_146));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.anim_14a, e + host(0x14a), sizeof(s.anim_14a));
    std::memcpy(&s.anim_14c, e + host(0x14c), sizeof(s.anim_14c));
    std::memcpy(&s.frame_count, e + host(0x14e), sizeof(s.frame_count));
    std::memcpy(&s.anim_150, e + host(0x150), sizeof(s.anim_150));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.climb_timer, e + host(0x1ac), sizeof(s.climb_timer));
    std::memcpy(&s.field_1b0, e + host(0x1b0), sizeof(s.field_1b0));
    std::memcpy(&s.field_1dc, e + host(0x1dc), sizeof(s.field_1dc));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_down, e + host(0x2ac), sizeof(s.input_down));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.ability_timer, e + host(0x2c4), sizeof(s.ability_timer));
    std::memcpy(&s.field_36c, e + host(0x36c), sizeof(s.field_36c));
}
inline void store(const s3k_player::ClimbPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x48), &s.field_48, sizeof(s.field_48));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x138), &s.anim_138, sizeof(s.anim_138));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x146), &s.anim_146, sizeof(s.anim_146));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x14a), &s.anim_14a, sizeof(s.anim_14a));
    std::memcpy(e + host(0x14c), &s.anim_14c, sizeof(s.anim_14c));
    std::memcpy(e + host(0x14e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x150), &s.anim_150, sizeof(s.anim_150));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1ac), &s.climb_timer, sizeof(s.climb_timer));
    std::memcpy(e + host(0x1b0), &s.field_1b0, sizeof(s.field_1b0));
    std::memcpy(e + host(0x1dc), &s.field_1dc, sizeof(s.field_1dc));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2ac), &s.input_down, sizeof(s.input_down));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2c4), &s.ability_timer, sizeof(s.ability_timer));
    std::memcpy(e + host(0x36c), &s.field_36c, sizeof(s.field_36c));
}

// s3k_player::HammerPlayer: 15 fields at their entity offsets.
inline void load(s3k_player::HammerPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.flags, e + host(0x56), sizeof(s.flags));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_hold, e + host(0x2bc), sizeof(s.jump_hold));
    std::memcpy(&s.hammer_timer, e + host(0x3b4), sizeof(s.hammer_timer));
    std::memcpy(&s.hammer_flag, e + host(0x3b8), sizeof(s.hammer_flag));
}
inline void store(const s3k_player::HammerPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.flags, sizeof(s.flags));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2bc), &s.jump_hold, sizeof(s.jump_hold));
    std::memcpy(e + host(0x3b4), &s.hammer_timer, sizeof(s.hammer_timer));
    std::memcpy(e + host(0x3b8), &s.hammer_flag, sizeof(s.hammer_flag));
}

// s3k_camera::CameraEntity: 35 fields at their entity offsets.
// Not in the entity (filled by the caller): target.
inline void load(s3k_camera::CameraEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.screen, e + host(0x78), sizeof(s.screen));
    std::memcpy(&s.center_x, e + host(0x7c), sizeof(s.center_x));
    std::memcpy(&s.center_y, e + host(0x80), sizeof(s.center_y));
    std::memcpy(&s.target_move_x, e + host(0x84), sizeof(s.target_move_x));
    std::memcpy(&s.target_move_y, e + host(0x88), sizeof(s.target_move_y));
    std::memcpy(&s.last_x, e + host(0x8c), sizeof(s.last_x));
    std::memcpy(&s.last_y, e + host(0x90), sizeof(s.last_y));
    std::memcpy(&s.shake_x, e + host(0x94), sizeof(s.shake_x));
    std::memcpy(&s.shake_y, e + host(0x98), sizeof(s.shake_y));
    std::memcpy(&s.shake_period_x, e + host(0x9c), sizeof(s.shake_period_x));
    std::memcpy(&s.shake_period_y, e + host(0xa0), sizeof(s.shake_period_y));
    std::memcpy(&s.shake_timer_x, e + host(0xa4), sizeof(s.shake_timer_x));
    std::memcpy(&s.shake_timer_y, e + host(0xa8), sizeof(s.shake_timer_y));
    std::memcpy(&s.look_x, e + host(0xac), sizeof(s.look_x));
    std::memcpy(&s.look_y, e + host(0xb0), sizeof(s.look_y));
    std::memcpy(&s.offset_x, e + host(0xb4), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0xb8), sizeof(s.offset_y));
    std::memcpy(&s.offset_y_hold, e + host(0xbc), sizeof(s.offset_y_hold));
    std::memcpy(&s.center_offset_y, e + host(0xc0), sizeof(s.center_offset_y));
    std::memcpy(&s.adjust_y, e + host(0xc4), sizeof(s.adjust_y));
    std::memcpy(&s.bound_speed_h, e + host(0xe4), sizeof(s.bound_speed_h));
    std::memcpy(&s.bound_speed_v, e + host(0xe8), sizeof(s.bound_speed_v));
    std::memcpy(&s.bound_speed_h_reset, e + host(0xec), sizeof(s.bound_speed_h_reset));
    std::memcpy(&s.bound_speed_v_reset, e + host(0xf0), sizeof(s.bound_speed_v_reset));
    std::memcpy(&s.bound_l, e + host(0xf4), sizeof(s.bound_l));
    std::memcpy(&s.bound_r, e + host(0xf8), sizeof(s.bound_r));
    std::memcpy(&s.bound_t, e + host(0xfc), sizeof(s.bound_t));
    std::memcpy(&s.bound_b, e + host(0x100), sizeof(s.bound_b));
    std::memcpy(&s.bound_b_step, e + host(0x104), sizeof(s.bound_b_step));
}
inline void store(const s3k_camera::CameraEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x78), &s.screen, sizeof(s.screen));
    std::memcpy(e + host(0x7c), &s.center_x, sizeof(s.center_x));
    std::memcpy(e + host(0x80), &s.center_y, sizeof(s.center_y));
    std::memcpy(e + host(0x84), &s.target_move_x, sizeof(s.target_move_x));
    std::memcpy(e + host(0x88), &s.target_move_y, sizeof(s.target_move_y));
    std::memcpy(e + host(0x8c), &s.last_x, sizeof(s.last_x));
    std::memcpy(e + host(0x90), &s.last_y, sizeof(s.last_y));
    std::memcpy(e + host(0x94), &s.shake_x, sizeof(s.shake_x));
    std::memcpy(e + host(0x98), &s.shake_y, sizeof(s.shake_y));
    std::memcpy(e + host(0x9c), &s.shake_period_x, sizeof(s.shake_period_x));
    std::memcpy(e + host(0xa0), &s.shake_period_y, sizeof(s.shake_period_y));
    std::memcpy(e + host(0xa4), &s.shake_timer_x, sizeof(s.shake_timer_x));
    std::memcpy(e + host(0xa8), &s.shake_timer_y, sizeof(s.shake_timer_y));
    std::memcpy(e + host(0xac), &s.look_x, sizeof(s.look_x));
    std::memcpy(e + host(0xb0), &s.look_y, sizeof(s.look_y));
    std::memcpy(e + host(0xb4), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0xb8), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0xbc), &s.offset_y_hold, sizeof(s.offset_y_hold));
    std::memcpy(e + host(0xc0), &s.center_offset_y, sizeof(s.center_offset_y));
    std::memcpy(e + host(0xc4), &s.adjust_y, sizeof(s.adjust_y));
    std::memcpy(e + host(0xe4), &s.bound_speed_h, sizeof(s.bound_speed_h));
    std::memcpy(e + host(0xe8), &s.bound_speed_v, sizeof(s.bound_speed_v));
    std::memcpy(e + host(0xec), &s.bound_speed_h_reset, sizeof(s.bound_speed_h_reset));
    std::memcpy(e + host(0xf0), &s.bound_speed_v_reset, sizeof(s.bound_speed_v_reset));
    std::memcpy(e + host(0xf4), &s.bound_l, sizeof(s.bound_l));
    std::memcpy(e + host(0xf8), &s.bound_r, sizeof(s.bound_r));
    std::memcpy(e + host(0xfc), &s.bound_t, sizeof(s.bound_t));
    std::memcpy(e + host(0x100), &s.bound_b, sizeof(s.bound_b));
    std::memcpy(e + host(0x104), &s.bound_b_step, sizeof(s.bound_b_step));
}

// s3k_camera::CameraTarget: 5 fields at their entity offsets.
inline void load(s3k_camera::CameraTarget& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
}
inline void store(const s3k_camera::CameraTarget& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
}

// s3k_bounds::BoundsMarker: 26 fields at their entity offsets.
// Not in the entity (filled by the caller): saved_death[4], saved_camera_t[4], saved_camera_b[4], saved_camera_l[4], saved_camera_r[4], saved_active_t[4], saved_active_b[4], saved_active_l[4], saved_active_r[4], restored[4], locked_l[4], locked_r[4], applied[4].
inline void load(s3k_bounds::BoundsMarker& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x90), sizeof(s.type));
    std::memcpy(&s.align_from, e + host(0x91), sizeof(s.align_from));
    std::memcpy(&s.width, e + host(0x94), sizeof(s.width));
    std::memcpy(&s.offset, e + host(0x98), sizeof(s.offset));
    std::memcpy(&s.restore_spd_x, e + host(0x9c), sizeof(s.restore_spd_x));
    std::memcpy(&s.restore_spd_y, e + host(0xa0), sizeof(s.restore_spd_y));
    std::memcpy(&s.lock_left, e + host(0xa4), sizeof(s.lock_left));
    std::memcpy(&s.lock_right, e + host(0xa8), sizeof(s.lock_right));
    std::memcpy(&s.vs_disable, e + host(0xac), sizeof(s.vs_disable));
    std::memcpy(&s.deactivated, e + host(0xb0), sizeof(s.deactivated));
    std::memcpy(&s.has_saved, e + host(0x174), sizeof(s.has_saved));
    std::memcpy(&s.destroy_restored, e + host(0x188), sizeof(s.destroy_restored));
    std::memcpy(&s.on_exit, e + host(0x18c), sizeof(s.on_exit));
    std::memcpy(&s.restore_accel_x, e + host(0x190), sizeof(s.restore_accel_x));
    std::memcpy(&s.restore_accel_y, e + host(0x194), sizeof(s.restore_accel_y));
    std::memcpy(&s.was_applied, e + host(0x198), sizeof(s.was_applied));
    std::memcpy(&s.scene_width, e + host(0x19c), sizeof(s.scene_width));
    std::memcpy(&s.parameter, e + host(0x1a0), sizeof(s.parameter));
}
inline void store(const s3k_bounds::BoundsMarker& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x90), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x91), &s.align_from, sizeof(s.align_from));
    std::memcpy(e + host(0x94), &s.width, sizeof(s.width));
    std::memcpy(e + host(0x98), &s.offset, sizeof(s.offset));
    std::memcpy(e + host(0x9c), &s.restore_spd_x, sizeof(s.restore_spd_x));
    std::memcpy(e + host(0xa0), &s.restore_spd_y, sizeof(s.restore_spd_y));
    std::memcpy(e + host(0xa4), &s.lock_left, sizeof(s.lock_left));
    std::memcpy(e + host(0xa8), &s.lock_right, sizeof(s.lock_right));
    std::memcpy(e + host(0xac), &s.vs_disable, sizeof(s.vs_disable));
    std::memcpy(e + host(0xb0), &s.deactivated, sizeof(s.deactivated));
    std::memcpy(e + host(0x174), &s.has_saved, sizeof(s.has_saved));
    std::memcpy(e + host(0x188), &s.destroy_restored, sizeof(s.destroy_restored));
    std::memcpy(e + host(0x18c), &s.on_exit, sizeof(s.on_exit));
    std::memcpy(e + host(0x190), &s.restore_accel_x, sizeof(s.restore_accel_x));
    std::memcpy(e + host(0x194), &s.restore_accel_y, sizeof(s.restore_accel_y));
    std::memcpy(e + host(0x198), &s.was_applied, sizeof(s.was_applied));
    std::memcpy(e + host(0x19c), &s.scene_width, sizeof(s.scene_width));
    std::memcpy(e + host(0x1a0), &s.parameter, sizeof(s.parameter));
}

// s3k_bounds::BoundsPlayer: 7 fields at their entity offsets.
// Not in the entity (filled by the caller): camera.
inline void load(s3k_bounds::BoundsPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.screen, e + host(0x196), sizeof(s.screen));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.field_2fc, e + host(0x2fc), sizeof(s.field_2fc));
}
inline void store(const s3k_bounds::BoundsPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x196), &s.screen, sizeof(s.screen));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2fc), &s.field_2fc, sizeof(s.field_2fc));
}

// s3k_bounds::BoundsCamera: 5 fields at their entity offsets.
inline void load(s3k_bounds::BoundsCamera& s, const std::uint8_t* e) {
    std::memcpy(&s.screen, e + host(0x78), sizeof(s.screen));
    std::memcpy(&s.bound_l, e + host(0xf4), sizeof(s.bound_l));
    std::memcpy(&s.bound_r, e + host(0xf8), sizeof(s.bound_r));
    std::memcpy(&s.bound_t, e + host(0xfc), sizeof(s.bound_t));
    std::memcpy(&s.bound_b, e + host(0x100), sizeof(s.bound_b));
}
inline void store(const s3k_bounds::BoundsCamera& s, std::uint8_t* e) {
    std::memcpy(e + host(0x78), &s.screen, sizeof(s.screen));
    std::memcpy(e + host(0xf4), &s.bound_l, sizeof(s.bound_l));
    std::memcpy(e + host(0xf8), &s.bound_r, sizeof(s.bound_r));
    std::memcpy(e + host(0xfc), &s.bound_t, sizeof(s.bound_t));
    std::memcpy(e + host(0x100), &s.bound_b, sizeof(s.bound_b));
}

// s3k_zone_bounds::ZonePlayer: 11 fields at their entity offsets.
inline void load(s3k_zone_bounds::ZonePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.push, e + host(0x1d8), sizeof(s.push));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.crushable, e + host(0x218), sizeof(s.crushable));
    std::memcpy(&s.death_type, e + host(0x2fc), sizeof(s.death_type));
}
inline void store(const s3k_zone_bounds::ZonePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x1d8), &s.push, sizeof(s.push));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x218), &s.crushable, sizeof(s.crushable));
    std::memcpy(e + host(0x2fc), &s.death_type, sizeof(s.death_type));
}

// s3k_player_death::DeathPlayer: 35 fields at their entity offsets.
// Not in the entity (filled by the caller): camera.
inline void load(s3k_player_death::DeathPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.draw_fx, e + host(0x28), sizeof(s.draw_fx));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.field_48, e + host(0x48), sizeof(s.field_48));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.lives, e + host(0xd4), sizeof(s.lives));
    std::memcpy(&s.score, e + host(0xd8), sizeof(s.score));
    std::memcpy(&s.ring_extra_life, e + host(0xdc), sizeof(s.ring_extra_life));
    std::memcpy(&s.score_extra_life, e + host(0xe0), sizeof(s.score_extra_life));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air_state, e + host(0x100));
    detail::load_slot(s.next_ground_state, e + host(0x110));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.field_1c0, e + host(0x1c0), sizeof(s.field_1c0));
    std::memcpy(&s.blink_timer, e + host(0x1cc), sizeof(s.blink_timer));
    std::memcpy(&s.camera_lock, e + host(0x1d0), sizeof(s.camera_lock));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.gravity, e + host(0x240), sizeof(s.gravity));
    detail::load_slot(s.state_input, e + host(0x290));
    std::memcpy(&s.death_type, e + host(0x2fc), sizeof(s.death_type));
    std::memcpy(&s.field_308, e + host(0x308), sizeof(s.field_308));
    std::memcpy(&s.dust, e + host(0x328), sizeof(s.dust));
    std::memcpy(&s.field_390, e + host(0x390), sizeof(s.field_390));
    std::memcpy(&s.field_398, e + host(0x398), sizeof(s.field_398));
    std::memcpy(&s.field_3a0, e + host(0x3a0), sizeof(s.field_3a0));
}
inline void store(const s3k_player_death::DeathPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x48), &s.field_48, sizeof(s.field_48));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xd4), &s.lives, sizeof(s.lives));
    std::memcpy(e + host(0xd8), &s.score, sizeof(s.score));
    std::memcpy(e + host(0xdc), &s.ring_extra_life, sizeof(s.ring_extra_life));
    std::memcpy(e + host(0xe0), &s.score_extra_life, sizeof(s.score_extra_life));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air_state, e + host(0x100));
    detail::store_slot(s.next_ground_state, e + host(0x110));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1c0), &s.field_1c0, sizeof(s.field_1c0));
    std::memcpy(e + host(0x1cc), &s.blink_timer, sizeof(s.blink_timer));
    std::memcpy(e + host(0x1d0), &s.camera_lock, sizeof(s.camera_lock));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x240), &s.gravity, sizeof(s.gravity));
    detail::store_slot(s.state_input, e + host(0x290));
    std::memcpy(e + host(0x2fc), &s.death_type, sizeof(s.death_type));
    std::memcpy(e + host(0x308), &s.field_308, sizeof(s.field_308));
    std::memcpy(e + host(0x328), &s.dust, sizeof(s.dust));
    std::memcpy(e + host(0x390), &s.field_390, sizeof(s.field_390));
    std::memcpy(e + host(0x398), &s.field_398, sizeof(s.field_398));
    std::memcpy(e + host(0x3a0), &s.field_3a0, sizeof(s.field_3a0));
}

// s3k_player_death::ZoneFade: 8 fields at their entity offsets.
inline void load(s3k_player_death::ZoneFade& s, const std::uint8_t* e) {
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.timer, e + host(0x80), sizeof(s.timer));
    std::memcpy(&s.fade, e + host(0x84), sizeof(s.fade));
    std::memcpy(&s.speed, e + host(0x88), sizeof(s.speed));
    std::memcpy(&s.colour, e + host(0x8c), sizeof(s.colour));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
}
inline void store(const s3k_player_death::ZoneFade& s, std::uint8_t* e) {
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0x80), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x84), &s.fade, sizeof(s.fade));
    std::memcpy(e + host(0x88), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0x8c), &s.colour, sizeof(s.colour));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
}

// s3k_fx_ani_tiles::AniTiles: 7 fields at their entity offsets.
inline void load(s3k_fx_ani_tiles::AniTiles& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.ani_id, e + host(0x80), sizeof(s.ani_id));
    std::memcpy(&s.frame_id, e + host(0x84), sizeof(s.frame_id));
    std::memcpy(&s.tile_id, e + host(0x88), sizeof(s.tile_id));
    std::memcpy(&s.animate, e + host(0x8c), sizeof(s.animate));
    std::memcpy(&s.disable, e + host(0x90), sizeof(s.disable));
    std::memcpy(&s.control_flag, e + host(0x94), sizeof(s.control_flag));
}
inline void store(const s3k_fx_ani_tiles::AniTiles& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x80), &s.ani_id, sizeof(s.ani_id));
    std::memcpy(e + host(0x84), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x88), &s.tile_id, sizeof(s.tile_id));
    std::memcpy(e + host(0x8c), &s.animate, sizeof(s.animate));
    std::memcpy(e + host(0x90), &s.disable, sizeof(s.disable));
    std::memcpy(e + host(0x94), &s.control_flag, sizeof(s.control_flag));
}

// s3k_plane_switch::PlaneSwitchEntity: 12 fields at their entity offsets.
inline void load(s3k_plane_switch::PlaneSwitchEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.flags, e + host(0x60), sizeof(s.flags));
    std::memcpy(&s.size, e + host(0x64), sizeof(s.size));
    std::memcpy(&s.on_path, e + host(0x68), sizeof(s.on_path));
    std::memcpy(&s.neg_angle, e + host(0x6c), sizeof(s.neg_angle));
}
inline void store(const s3k_plane_switch::PlaneSwitchEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.flags, sizeof(s.flags));
    std::memcpy(e + host(0x64), &s.size, sizeof(s.size));
    std::memcpy(e + host(0x68), &s.on_path, sizeof(s.on_path));
    std::memcpy(e + host(0x6c), &s.neg_angle, sizeof(s.neg_angle));
}

// s3k_plane_switch::Passer: 7 fields at their entity offsets.
inline void load(s3k_plane_switch::Passer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
}
inline void store(const s3k_plane_switch::Passer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
}

// s3k_ring::RingEntity: 42 fields at their entity offsets.
inline void load(s3k_ring::RingEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.group, e + host(0x3c), sizeof(s.group));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.is_permanent, e + host(0x44), sizeof(s.is_permanent));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink_effect, e + host(0x5c), sizeof(s.ink_effect));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.type, e + host(0x80), sizeof(s.type));
    std::memcpy(&s.plane_filter, e + host(0x84), sizeof(s.plane_filter));
    std::memcpy(&s.ring_amount, e + host(0x88), sizeof(s.ring_amount));
    std::memcpy(&s.timer, e + host(0x8c), sizeof(s.timer));
    std::memcpy(&s.max_frame, e + host(0x90), sizeof(s.max_frame));
    std::memcpy(&s.sparkle_cycle, e + host(0x94), sizeof(s.sparkle_cycle));
    std::memcpy(&s.stored_player, e + host(0x98), sizeof(s.stored_player));
    std::memcpy(&s.move_type, e + host(0xa0), sizeof(s.move_type));
    std::memcpy(&s.amplitude_x, e + host(0xa4), sizeof(s.amplitude_x));
    std::memcpy(&s.amplitude_y, e + host(0xa8), sizeof(s.amplitude_y));
    std::memcpy(&s.speed, e + host(0xac), sizeof(s.speed));
    std::memcpy(&s.draw_x, e + host(0xb0), sizeof(s.draw_x));
    std::memcpy(&s.draw_y, e + host(0xb4), sizeof(s.draw_y));
    std::memcpy(&s.frame_id, e + host(0xc0), sizeof(s.frame_id));
    std::memcpy(&s.animation_id, e + host(0xc4), sizeof(s.animation_id));
    std::memcpy(&s.anim_speed, e + host(0xc8), sizeof(s.anim_speed));
    std::memcpy(&s.frame_count, e + host(0xce), sizeof(s.frame_count));
    std::memcpy(&s.reborn_timer, e + host(0xd8), sizeof(s.reborn_timer));
    std::memcpy(&s.origin_x, e + host(0xdc), sizeof(s.origin_x));
    std::memcpy(&s.origin_y, e + host(0xe0), sizeof(s.origin_y));
}
inline void store(const s3k_ring::RingEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x3c), &s.group, sizeof(s.group));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x44), &s.is_permanent, sizeof(s.is_permanent));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink_effect, sizeof(s.ink_effect));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0x80), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x84), &s.plane_filter, sizeof(s.plane_filter));
    std::memcpy(e + host(0x88), &s.ring_amount, sizeof(s.ring_amount));
    std::memcpy(e + host(0x8c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x90), &s.max_frame, sizeof(s.max_frame));
    std::memcpy(e + host(0x94), &s.sparkle_cycle, sizeof(s.sparkle_cycle));
    std::memcpy(e + host(0x98), &s.stored_player, sizeof(s.stored_player));
    std::memcpy(e + host(0xa0), &s.move_type, sizeof(s.move_type));
    std::memcpy(e + host(0xa4), &s.amplitude_x, sizeof(s.amplitude_x));
    std::memcpy(e + host(0xa8), &s.amplitude_y, sizeof(s.amplitude_y));
    std::memcpy(e + host(0xac), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0xb0), &s.draw_x, sizeof(s.draw_x));
    std::memcpy(e + host(0xb4), &s.draw_y, sizeof(s.draw_y));
    std::memcpy(e + host(0xc0), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0xc4), &s.animation_id, sizeof(s.animation_id));
    std::memcpy(e + host(0xc8), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0xce), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0xd8), &s.reborn_timer, sizeof(s.reborn_timer));
    std::memcpy(e + host(0xdc), &s.origin_x, sizeof(s.origin_x));
    std::memcpy(e + host(0xe0), &s.origin_y, sizeof(s.origin_y));
}

// s3k_ring::RingPlayer: 9 fields at their entity offsets.
inline void load(s3k_ring::RingPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.lives, e + host(0xd4), sizeof(s.lives));
    std::memcpy(&s.ring_extra_life, e + host(0xdc), sizeof(s.ring_extra_life));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.e9, e + host(0xe9), sizeof(s.e9));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
}
inline void store(const s3k_ring::RingPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xd4), &s.lives, sizeof(s.lives));
    std::memcpy(e + host(0xdc), &s.ring_extra_life, sizeof(s.ring_extra_life));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0xe9), &s.e9, sizeof(s.e9));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
}

// s3k_player_hurt::Player: 23 fields at their entity offsets.
inline void load(s3k_player_hurt::Player& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.field_57, e + host(0x57), sizeof(s.field_57));
    std::memcpy(&s.field_59, e + host(0x59), sizeof(s.field_59));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.ring_extra_life, e + host(0xdc), sizeof(s.ring_extra_life));
    std::memcpy(&s.hyper_ring, e + host(0xe4), sizeof(s.hyper_ring));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.field_e9, e + host(0xe9), sizeof(s.field_e9));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air_state, e + host(0x100));
    detail::load_slot(s.next_ground_state, e + host(0x110));
    detail::load_slot(s.state_input, e + host(0x120));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.invincible_timer, e + host(0x1c4), sizeof(s.invincible_timer));
    std::memcpy(&s.blink_timer, e + host(0x1cc), sizeof(s.blink_timer));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.death_flag, e + host(0x2fc), sizeof(s.death_flag));
}
inline void store(const s3k_player_hurt::Player& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x57), &s.field_57, sizeof(s.field_57));
    std::memcpy(e + host(0x59), &s.field_59, sizeof(s.field_59));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xdc), &s.ring_extra_life, sizeof(s.ring_extra_life));
    std::memcpy(e + host(0xe4), &s.hyper_ring, sizeof(s.hyper_ring));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0xe9), &s.field_e9, sizeof(s.field_e9));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air_state, e + host(0x100));
    detail::store_slot(s.next_ground_state, e + host(0x110));
    detail::store_slot(s.state_input, e + host(0x120));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1c4), &s.invincible_timer, sizeof(s.invincible_timer));
    std::memcpy(e + host(0x1cc), &s.blink_timer, sizeof(s.blink_timer));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2fc), &s.death_flag, sizeof(s.death_flag));
}

// s3k_player_hurt::HurtStatePlayer: 12 fields at their entity offsets.
// Not in the entity (filled by the caller): has_linked, linked_b8, linked_bc.
inline void load(s3k_player_hurt::HurtStatePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.gravity_state, e + host(0x120));
    std::memcpy(&s.field_1ac, e + host(0x1ac), sizeof(s.field_1ac));
    std::memcpy(&s.field_1d4, e + host(0x1d4), sizeof(s.field_1d4));
    std::memcpy(&s.field_1d8, e + host(0x1d8), sizeof(s.field_1d8));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_2a4, e + host(0x2a4), sizeof(s.field_2a4));
}
inline void store(const s3k_player_hurt::HurtStatePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.gravity_state, e + host(0x120));
    std::memcpy(e + host(0x1ac), &s.field_1ac, sizeof(s.field_1ac));
    std::memcpy(e + host(0x1d4), &s.field_1d4, sizeof(s.field_1d4));
    std::memcpy(e + host(0x1d8), &s.field_1d8, sizeof(s.field_1d8));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x2a4), &s.field_2a4, sizeof(s.field_2a4));
}

// s3k_spikes::SpikesEntity: 27 fields at their entity offsets.
inline void load(s3k_spikes::SpikesEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    std::memcpy(&s.type, e + host(0x60), sizeof(s.type));
    std::memcpy(&s.moving, e + host(0x64), sizeof(s.moving));
    std::memcpy(&s.count, e + host(0x68), sizeof(s.count));
    std::memcpy(&s.stagger, e + host(0x69), sizeof(s.stagger));
    std::memcpy(&s.timer, e + host(0x6a), sizeof(s.timer));
    std::memcpy(&s.plane_filter, e + host(0x6c), sizeof(s.plane_filter));
    std::memcpy(&s.move_state, e + host(0x70), sizeof(s.move_state));
    std::memcpy(&s.move_offset, e + host(0x74), sizeof(s.move_offset));
    std::memcpy(&s.offset_x, e + host(0x78), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0x7c), sizeof(s.offset_y));
    std::memcpy(&s.hitbox_left, e + host(0x84), sizeof(s.hitbox_left));
    std::memcpy(&s.hitbox_top, e + host(0x86), sizeof(s.hitbox_top));
    std::memcpy(&s.hitbox_right, e + host(0x88), sizeof(s.hitbox_right));
    std::memcpy(&s.hitbox_bottom, e + host(0x8a), sizeof(s.hitbox_bottom));
}
inline void store(const s3k_spikes::SpikesEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    std::memcpy(e + host(0x60), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x64), &s.moving, sizeof(s.moving));
    std::memcpy(e + host(0x68), &s.count, sizeof(s.count));
    std::memcpy(e + host(0x69), &s.stagger, sizeof(s.stagger));
    std::memcpy(e + host(0x6a), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x6c), &s.plane_filter, sizeof(s.plane_filter));
    std::memcpy(e + host(0x70), &s.move_state, sizeof(s.move_state));
    std::memcpy(e + host(0x74), &s.move_offset, sizeof(s.move_offset));
    std::memcpy(e + host(0x78), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0x7c), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0x84), &s.hitbox_left, sizeof(s.hitbox_left));
    std::memcpy(e + host(0x86), &s.hitbox_top, sizeof(s.hitbox_top));
    std::memcpy(e + host(0x88), &s.hitbox_right, sizeof(s.hitbox_right));
    std::memcpy(e + host(0x8a), &s.hitbox_bottom, sizeof(s.hitbox_bottom));
}

// s3k_spikes::SpikesPlayer: 28 fields at their entity offsets.
inline void load(s3k_spikes::SpikesPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air_state, e + host(0x100));
    detail::load_slot(s.next_ground_state, e + host(0x110));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.invincible_timer, e + host(0x1c4), sizeof(s.invincible_timer));
    std::memcpy(&s.blink_timer, e + host(0x1cc), sizeof(s.blink_timer));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    std::memcpy(&s.field_218, e + host(0x218), sizeof(s.field_218));
    std::memcpy(&s.field_21c, e + host(0x21c), sizeof(s.field_21c));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.apply_jump_cap, e + host(0x2c0), sizeof(s.apply_jump_cap));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
    std::memcpy(&s.death_flag, e + host(0x2fc), sizeof(s.death_flag));
    std::memcpy(&s.field_388, e + host(0x388), sizeof(s.field_388));
    std::memcpy(&s.field_38c, e + host(0x38c), sizeof(s.field_38c));
}
inline void store(const s3k_spikes::SpikesPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air_state, e + host(0x100));
    detail::store_slot(s.next_ground_state, e + host(0x110));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1c4), &s.invincible_timer, sizeof(s.invincible_timer));
    std::memcpy(e + host(0x1cc), &s.blink_timer, sizeof(s.blink_timer));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    std::memcpy(e + host(0x218), &s.field_218, sizeof(s.field_218));
    std::memcpy(e + host(0x21c), &s.field_21c, sizeof(s.field_21c));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2c0), &s.apply_jump_cap, sizeof(s.apply_jump_cap));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
    std::memcpy(e + host(0x2fc), &s.death_flag, sizeof(s.death_flag));
    std::memcpy(e + host(0x388), &s.field_388, sizeof(s.field_388));
    std::memcpy(e + host(0x38c), &s.field_38c, sizeof(s.field_38c));
}

// s3k_rock_pile::RockPileEntity: 20 fields at their entity offsets.
inline void load(s3k_rock_pile::RockPileEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.smash_top, e + host(0x60), sizeof(s.smash_top));
    std::memcpy(&s.pushable, e + host(0x64), sizeof(s.pushable));
    std::memcpy(&s.smash_sides, e + host(0x68), sizeof(s.smash_sides));
    std::memcpy(&s.size, e + host(0x6c), sizeof(s.size));
    std::memcpy(&s.only_knux, e + host(0x70), sizeof(s.only_knux));
    std::memcpy(&s.only_mighty, e + host(0x74), sizeof(s.only_mighty));
    std::memcpy(&s.offsets, e + host(0x78), sizeof(s.offsets));
    std::memcpy(&s.speeds_top, e + host(0x80), sizeof(s.speeds_top));
    std::memcpy(&s.speeds_right, e + host(0x88), sizeof(s.speeds_right));
    std::memcpy(&s.speeds_left, e + host(0x90), sizeof(s.speeds_left));
    std::memcpy(&s.start_x, e + host(0xb8), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xbc), sizeof(s.start_y));
    std::memcpy(&s.push_timer, e + host(0xc0), sizeof(s.push_timer));
}
inline void store(const s3k_rock_pile::RockPileEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.smash_top, sizeof(s.smash_top));
    std::memcpy(e + host(0x64), &s.pushable, sizeof(s.pushable));
    std::memcpy(e + host(0x68), &s.smash_sides, sizeof(s.smash_sides));
    std::memcpy(e + host(0x6c), &s.size, sizeof(s.size));
    std::memcpy(e + host(0x70), &s.only_knux, sizeof(s.only_knux));
    std::memcpy(e + host(0x74), &s.only_mighty, sizeof(s.only_mighty));
    std::memcpy(e + host(0x78), &s.offsets, sizeof(s.offsets));
    std::memcpy(e + host(0x80), &s.speeds_top, sizeof(s.speeds_top));
    std::memcpy(e + host(0x88), &s.speeds_right, sizeof(s.speeds_right));
    std::memcpy(e + host(0x90), &s.speeds_left, sizeof(s.speeds_left));
    std::memcpy(e + host(0xb8), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xbc), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xc0), &s.push_timer, sizeof(s.push_timer));
}

// s3k_rock_pile::RockPlayer: 16 fields at their entity offsets.
inline void load(s3k_rock_pile::RockPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    std::memcpy(&s.field_1f4, e + host(0x1f4), sizeof(s.field_1f4));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
}
inline void store(const s3k_rock_pile::RockPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    std::memcpy(e + host(0x1f4), &s.field_1f4, sizeof(s.field_1f4));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
}

// s3k_waterfall_platform::WaterfallEntity: 13 fields at their entity offsets.
// Not in the entity (filled by the caller): ledge.frame_id, ledge.animation_id, ledge.frame_count, ledge.loop_index, splash.frame_id, splash.animation_id, splash.frame_count, splash.loop_index.
inline void load(s3k_waterfall_platform::WaterfallEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.frequency, e + host(0x60), sizeof(s.frequency));
    std::memcpy(&s.frequency_offset, e + host(0x64), sizeof(s.frequency_offset));
    std::memcpy(&s.out_time, e + host(0x68), sizeof(s.out_time));
    detail::load_slot(s.state, e + host(0x70));
    std::memcpy(&s.start_x, e + host(0xc0), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xc4), sizeof(s.start_y));
}
inline void store(const s3k_waterfall_platform::WaterfallEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.frequency, sizeof(s.frequency));
    std::memcpy(e + host(0x64), &s.frequency_offset, sizeof(s.frequency_offset));
    std::memcpy(e + host(0x68), &s.out_time, sizeof(s.out_time));
    detail::store_slot(s.state, e + host(0x70));
    std::memcpy(e + host(0xc0), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xc4), &s.start_y, sizeof(s.start_y));
}

// s3k_zip_rope::ZipEntity: 31 fields at their entity offsets.
// Not in the entity (filled by the caller): draw_groups[4], kept[4].
inline void load(s3k_zip_rope::ZipEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.segments, e + host(0x90), sizeof(s.segments));
    std::memcpy(&s.cooldown, e + host(0x94), sizeof(s.cooldown));
    std::memcpy(&s.slide_timer, e + host(0x98), sizeof(s.slide_timer));
    std::memcpy(&s.swing, e + host(0x9c), sizeof(s.swing));
    std::memcpy(&s.step, e + host(0xa0), sizeof(s.step));
    std::memcpy(&s.phase, e + host(0xa4), sizeof(s.phase));
    std::memcpy(&s.drawn_x, e + host(0xbc), sizeof(s.drawn_x));
    std::memcpy(&s.drawn_y, e + host(0xc0), sizeof(s.drawn_y));
    std::memcpy(&s.end_x, e + host(0xc4), sizeof(s.end_x));
    std::memcpy(&s.end_y, e + host(0xc8), sizeof(s.end_y));
    std::memcpy(&s.segment_frame, e + host(0xd8), sizeof(s.segment_frame));
    std::memcpy(&s.catch_fire, e + host(0x130), sizeof(s.catch_fire));
    std::memcpy(&s.limit, e + host(0x134), sizeof(s.limit));
    std::memcpy(&s.rest_amp, e + host(0x138), sizeof(s.rest_amp));
    std::memcpy(&s.held, e + host(0x139), sizeof(s.held));
    std::memcpy(&s.debris_slot, e + host(0x13c), sizeof(s.debris_slot));
    std::memcpy(&s.start_x, e + host(0x140), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0x144), sizeof(s.start_y));
}
inline void store(const s3k_zip_rope::ZipEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x90), &s.segments, sizeof(s.segments));
    std::memcpy(e + host(0x94), &s.cooldown, sizeof(s.cooldown));
    std::memcpy(e + host(0x98), &s.slide_timer, sizeof(s.slide_timer));
    std::memcpy(e + host(0x9c), &s.swing, sizeof(s.swing));
    std::memcpy(e + host(0xa0), &s.step, sizeof(s.step));
    std::memcpy(e + host(0xa4), &s.phase, sizeof(s.phase));
    std::memcpy(e + host(0xbc), &s.drawn_x, sizeof(s.drawn_x));
    std::memcpy(e + host(0xc0), &s.drawn_y, sizeof(s.drawn_y));
    std::memcpy(e + host(0xc4), &s.end_x, sizeof(s.end_x));
    std::memcpy(e + host(0xc8), &s.end_y, sizeof(s.end_y));
    std::memcpy(e + host(0xd8), &s.segment_frame, sizeof(s.segment_frame));
    std::memcpy(e + host(0x130), &s.catch_fire, sizeof(s.catch_fire));
    std::memcpy(e + host(0x134), &s.limit, sizeof(s.limit));
    std::memcpy(e + host(0x138), &s.rest_amp, sizeof(s.rest_amp));
    std::memcpy(e + host(0x139), &s.held, sizeof(s.held));
    std::memcpy(e + host(0x13c), &s.debris_slot, sizeof(s.debris_slot));
    std::memcpy(e + host(0x140), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0x144), &s.start_y, sizeof(s.start_y));
}

// s3k_zip_rope::ZipPlayer: 20 fields at their entity offsets.
inline void load(s3k_zip_rope::ZipPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air, e + host(0x100));
    detail::load_slot(s.next_ground, e + host(0x110));
    detail::load_slot(s.gravity, e + host(0x120));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.left, e + host(0x2b0), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x2b4), sizeof(s.right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.field_2c0, e + host(0x2c0), sizeof(s.field_2c0));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
}
inline void store(const s3k_zip_rope::ZipPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air, e + host(0x100));
    detail::store_slot(s.next_ground, e + host(0x110));
    detail::store_slot(s.gravity, e + host(0x120));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x2b0), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x2b4), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2c0), &s.field_2c0, sizeof(s.field_2c0));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
}

// s3k_aiz_path::PathPlayer: 26 fields at their entity offsets.
inline void load(s3k_aiz_path::PathPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air, e + host(0x100));
    detail::load_slot(s.next_ground, e + host(0x110));
    detail::load_slot(s.gravity, e + host(0x120));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.anim_id, e + host(0x144), sizeof(s.anim_id));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.frame_count, e + host(0x14e), sizeof(s.frame_count));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.field_1d8, e + host(0x1d8), sizeof(s.field_1d8));
    std::memcpy(&s.ball_offset, e + host(0x214), sizeof(s.ball_offset));
    std::memcpy(&s.left, e + host(0x2b0), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x2b4), sizeof(s.right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
    std::memcpy(&s.field_2c0, e + host(0x2c0), sizeof(s.field_2c0));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
}
inline void store(const s3k_aiz_path::PathPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air, e + host(0x100));
    detail::store_slot(s.next_ground, e + host(0x110));
    detail::store_slot(s.gravity, e + host(0x120));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x144), &s.anim_id, sizeof(s.anim_id));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x14e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1d8), &s.field_1d8, sizeof(s.field_1d8));
    std::memcpy(e + host(0x214), &s.ball_offset, sizeof(s.ball_offset));
    std::memcpy(e + host(0x2b0), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x2b4), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
    std::memcpy(e + host(0x2c0), &s.field_2c0, sizeof(s.field_2c0));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
}

// s3k_aiz_path::SwingEntity: 22 fields at their entity offsets.
// Not in the entity (filled by the caller): cooldown[4], draw_groups[4], held[4].
inline void load(s3k_aiz_path::SwingEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.handle_slot, e + host(0x38), sizeof(s.handle_slot));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.segments, e + host(0x60), sizeof(s.segments));
    std::memcpy(&s.swing, e + host(0x74), sizeof(s.swing));
    std::memcpy(&s.step, e + host(0x78), sizeof(s.step));
    std::memcpy(&s.angle_offset, e + host(0x8c), sizeof(s.angle_offset));
    std::memcpy(&s.drawn_x, e + host(0x90), sizeof(s.drawn_x));
    std::memcpy(&s.drawn_y, e + host(0x94), sizeof(s.drawn_y));
    std::memcpy(&s.end_x, e + host(0x98), sizeof(s.end_x));
    std::memcpy(&s.end_y, e + host(0x9c), sizeof(s.end_y));
    std::memcpy(&s.segment_frame, e + host(0xa8), sizeof(s.segment_frame));
}
inline void store(const s3k_aiz_path::SwingEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x38), &s.handle_slot, sizeof(s.handle_slot));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.segments, sizeof(s.segments));
    std::memcpy(e + host(0x74), &s.swing, sizeof(s.swing));
    std::memcpy(e + host(0x78), &s.step, sizeof(s.step));
    std::memcpy(e + host(0x8c), &s.angle_offset, sizeof(s.angle_offset));
    std::memcpy(e + host(0x90), &s.drawn_x, sizeof(s.drawn_x));
    std::memcpy(e + host(0x94), &s.drawn_y, sizeof(s.drawn_y));
    std::memcpy(e + host(0x98), &s.end_x, sizeof(s.end_x));
    std::memcpy(e + host(0x9c), &s.end_y, sizeof(s.end_y));
    std::memcpy(e + host(0xa8), &s.segment_frame, sizeof(s.segment_frame));
}

// s3k_aiz_path::HandleEntity: 2 fields at their entity offsets.
inline void load(s3k_aiz_path::HandleEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.animating, e + host(0xfc), sizeof(s.animating));
}
inline void store(const s3k_aiz_path::HandleEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0xfc), &s.animating, sizeof(s.animating));
}

// s3k_aiz_path::LogEntity: 17 fields at their entity offsets.
inline void load(s3k_aiz_path::LogEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.phase, e + host(0x70), sizeof(s.phase));
    std::memcpy(&s.frame_id, e + host(0x80), sizeof(s.frame_id));
    std::memcpy(&s.start_x, e + host(0x98), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0x9c), sizeof(s.start_y));
    std::memcpy(&s.frame_timer, e + host(0xa0), sizeof(s.frame_timer));
    std::memcpy(&s.stood_on, e + host(0xa4), sizeof(s.stood_on));
    std::memcpy(&s.move_y, e + host(0xac), sizeof(s.move_y));
    std::memcpy(&s.sink, e + host(0xb0), sizeof(s.sink));
    std::memcpy(&s.rock, e + host(0xb4), sizeof(s.rock));
}
inline void store(const s3k_aiz_path::LogEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.phase, sizeof(s.phase));
    std::memcpy(e + host(0x80), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x98), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0x9c), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xa0), &s.frame_timer, sizeof(s.frame_timer));
    std::memcpy(e + host(0xa4), &s.stood_on, sizeof(s.stood_on));
    std::memcpy(e + host(0xac), &s.move_y, sizeof(s.move_y));
    std::memcpy(e + host(0xb0), &s.sink, sizeof(s.sink));
    std::memcpy(e + host(0xb4), &s.rock, sizeof(s.rock));
}

// s3k_aiz_path::SpinEntity: 13 fields at their entity offsets.
inline void load(s3k_aiz_path::SpinEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.size, e + host(0x60), sizeof(s.size));
    std::memcpy(&s.neg_angle, e + host(0x64), sizeof(s.neg_angle));
    std::memcpy(&s.frame_id, e + host(0x70), sizeof(s.frame_id));
}
inline void store(const s3k_aiz_path::SpinEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.size, sizeof(s.size));
    std::memcpy(e + host(0x64), &s.neg_angle, sizeof(s.neg_angle));
    std::memcpy(e + host(0x70), &s.frame_id, sizeof(s.frame_id));
}

// s3k_aiz_path::RampEntity: 4 fields at their entity offsets.
inline void load(s3k_aiz_path::RampEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
}
inline void store(const s3k_aiz_path::RampEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
}

// s3k_aiz_bridge::FlipEntity: 25 fields at their entity offsets.
// Not in the entity (filled by the caller): hitbox.
inline void load(s3k_aiz_bridge::FlipEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.field_38, e + host(0x38), sizeof(s.field_38));
    std::memcpy(&s.permanent, e + host(0x44), sizeof(s.permanent));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.type, e + host(0x60), sizeof(s.type));
    std::memcpy(&s.count, e + host(0x61), sizeof(s.count));
    std::memcpy(&s.animation, e + host(0x64), sizeof(s.animation));
    std::memcpy(&s.frequency, e + host(0x68), sizeof(s.frequency));
    std::memcpy(&s.frequency_offset, e + host(0x6c), sizeof(s.frequency_offset));
    std::memcpy(&s.offset_x, e + host(0x70), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0x74), sizeof(s.offset_y));
    std::memcpy(&s.group, e + host(0x78), sizeof(s.group));
    std::memcpy(&s.play_sound, e + host(0x7c), sizeof(s.play_sound));
    std::memcpy(&s.frame_id, e + host(0x88), sizeof(s.frame_id));
    std::memcpy(&s.start_x, e + host(0xa0), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xa4), sizeof(s.start_y));
    std::memcpy(&s.is_end, e + host(0xb0), sizeof(s.is_end));
    std::memcpy(&s.owner_slot, e + host(0xb4), sizeof(s.owner_slot));
    std::memcpy(&s.center_x, e + host(0xb8), sizeof(s.center_x));
    std::memcpy(&s.center_y, e + host(0xbc), sizeof(s.center_y));
}
inline void store(const s3k_aiz_bridge::FlipEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x38), &s.field_38, sizeof(s.field_38));
    std::memcpy(e + host(0x44), &s.permanent, sizeof(s.permanent));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x61), &s.count, sizeof(s.count));
    std::memcpy(e + host(0x64), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x68), &s.frequency, sizeof(s.frequency));
    std::memcpy(e + host(0x6c), &s.frequency_offset, sizeof(s.frequency_offset));
    std::memcpy(e + host(0x70), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0x74), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0x78), &s.group, sizeof(s.group));
    std::memcpy(e + host(0x7c), &s.play_sound, sizeof(s.play_sound));
    std::memcpy(e + host(0x88), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0xa0), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xa4), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xb0), &s.is_end, sizeof(s.is_end));
    std::memcpy(e + host(0xb4), &s.owner_slot, sizeof(s.owner_slot));
    std::memcpy(e + host(0xb8), &s.center_x, sizeof(s.center_x));
    std::memcpy(e + host(0xbc), &s.center_y, sizeof(s.center_y));
}

// s3k_aiz_bridge::BridgePlayer: 3 fields at their entity offsets.
inline void load(s3k_aiz_bridge::BridgePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
}
inline void store(const s3k_aiz_bridge::BridgePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
}

// s3k_aiz_bridge::FallLogEntity: 25 fields at their entity offsets.
inline void load(s3k_aiz_bridge::FallLogEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x80), sizeof(s.type));
    std::memcpy(&s.collision, e + host(0x95), sizeof(s.collision));
    std::memcpy(&s.center_x, e + host(0xa0), sizeof(s.center_x));
    std::memcpy(&s.center_y, e + host(0xa4), sizeof(s.center_y));
    std::memcpy(&s.draw_x, e + host(0xa8), sizeof(s.draw_x));
    std::memcpy(&s.draw_y, e + host(0xac), sizeof(s.draw_y));
    std::memcpy(&s.timer, e + host(0xbc), sizeof(s.timer));
    std::memcpy(&s.frequency, e + host(0xf8), sizeof(s.frequency));
    std::memcpy(&s.fall_x, e + host(0xfc), sizeof(s.fall_x));
    std::memcpy(&s.fall_y, e + host(0x100), sizeof(s.fall_y));
    std::memcpy(&s.count, e + host(0x10c), sizeof(s.count));
    std::memcpy(&s.id, e + host(0x130), sizeof(s.id));
    std::memcpy(&s.from_spawner, e + host(0x134), sizeof(s.from_spawner));
}
inline void store(const s3k_aiz_bridge::FallLogEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x80), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x95), &s.collision, sizeof(s.collision));
    std::memcpy(e + host(0xa0), &s.center_x, sizeof(s.center_x));
    std::memcpy(e + host(0xa4), &s.center_y, sizeof(s.center_y));
    std::memcpy(e + host(0xa8), &s.draw_x, sizeof(s.draw_x));
    std::memcpy(e + host(0xac), &s.draw_y, sizeof(s.draw_y));
    std::memcpy(e + host(0xbc), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xf8), &s.frequency, sizeof(s.frequency));
    std::memcpy(e + host(0xfc), &s.fall_x, sizeof(s.fall_x));
    std::memcpy(e + host(0x100), &s.fall_y, sizeof(s.fall_y));
    std::memcpy(e + host(0x10c), &s.count, sizeof(s.count));
    std::memcpy(e + host(0x130), &s.id, sizeof(s.id));
    std::memcpy(e + host(0x134), &s.from_spawner, sizeof(s.from_spawner));
}

// s3k_meramora::MeramoraEntity: 15 fields at their entity offsets.
// Not in the entity (filled by the caller): part[kParts], vel[kParts], part_direction[kParts], angle[kParts].
inline void load(s3k_meramora::MeramoraEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
    std::memcpy(&s.start_x, e + host(0x74), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0x78), sizeof(s.start_y));
    std::memcpy(&s.left, e + host(0x13c), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x140), sizeof(s.right));
}
inline void store(const s3k_meramora::MeramoraEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x74), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0x78), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0x13c), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x140), &s.right, sizeof(s.right));
}

// s3k_button::ButtonEntity: 22 fields at their entity offsets.
// Not in the entity (filled by the caller): hitbox.
inline void load(s3k_button::ButtonEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.type, e + host(0x60), sizeof(s.type));
    std::memcpy(&s.walk_onto, e + host(0x64), sizeof(s.walk_onto));
    std::memcpy(&s.tag, e + host(0x68), sizeof(s.tag));
    std::memcpy(&s.pressed, e + host(0x6c), sizeof(s.pressed));
    std::memcpy(&s.toggle, e + host(0x70), sizeof(s.toggle));
    std::memcpy(&s.just_pressed, e + host(0x74), sizeof(s.just_pressed));
    std::memcpy(&s.was_pressed, e + host(0x78), sizeof(s.was_pressed));
    std::memcpy(&s.held, e + host(0x7c), sizeof(s.held));
    std::memcpy(&s.offset, e + host(0x80), sizeof(s.offset));
    std::memcpy(&s.plate_frame, e + host(0xb8), sizeof(s.plate_frame));
    std::memcpy(&s.silent, e + host(0xd0), sizeof(s.silent));
    std::memcpy(&s.light, e + host(0xd4), sizeof(s.light));
}
inline void store(const s3k_button::ButtonEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x64), &s.walk_onto, sizeof(s.walk_onto));
    std::memcpy(e + host(0x68), &s.tag, sizeof(s.tag));
    std::memcpy(e + host(0x6c), &s.pressed, sizeof(s.pressed));
    std::memcpy(e + host(0x70), &s.toggle, sizeof(s.toggle));
    std::memcpy(e + host(0x74), &s.just_pressed, sizeof(s.just_pressed));
    std::memcpy(e + host(0x78), &s.was_pressed, sizeof(s.was_pressed));
    std::memcpy(e + host(0x7c), &s.held, sizeof(s.held));
    std::memcpy(e + host(0x80), &s.offset, sizeof(s.offset));
    std::memcpy(e + host(0xb8), &s.plate_frame, sizeof(s.plate_frame));
    std::memcpy(e + host(0xd0), &s.silent, sizeof(s.silent));
    std::memcpy(e + host(0xd4), &s.light, sizeof(s.light));
}

// s3k_button::ButtonPlayer: 3 fields at their entity offsets.
inline void load(s3k_button::ButtonPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
}
inline void store(const s3k_button::ButtonPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
}

// s3k_button::ModifierEntity: 18 fields at their entity offsets.
inline void load(s3k_button::ModifierEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.origin_x, e + host(0xc0), sizeof(s.origin_x));
    std::memcpy(&s.origin_y, e + host(0xc4), sizeof(s.origin_y));
    std::memcpy(&s.range_x, e + host(0xc8), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0xcc), sizeof(s.range_y));
    std::memcpy(&s.activated, e + host(0xd0), sizeof(s.activated));
    std::memcpy(&s.time, e + host(0xd4), sizeof(s.time));
    std::memcpy(&s.count, e + host(0xd8), sizeof(s.count));
    std::memcpy(&s.step_x, e + host(0xdc), sizeof(s.step_x));
    std::memcpy(&s.step_y, e + host(0xe0), sizeof(s.step_y));
    std::memcpy(&s.timer, e + host(0xe4), sizeof(s.timer));
    std::memcpy(&s.parameter, e + host(0xe8), sizeof(s.parameter));
}
inline void store(const s3k_button::ModifierEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0xc0), &s.origin_x, sizeof(s.origin_x));
    std::memcpy(e + host(0xc4), &s.origin_y, sizeof(s.origin_y));
    std::memcpy(e + host(0xc8), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0xcc), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0xd0), &s.activated, sizeof(s.activated));
    std::memcpy(e + host(0xd4), &s.time, sizeof(s.time));
    std::memcpy(e + host(0xd8), &s.count, sizeof(s.count));
    std::memcpy(e + host(0xdc), &s.step_x, sizeof(s.step_x));
    std::memcpy(e + host(0xe0), &s.step_y, sizeof(s.step_y));
    std::memcpy(e + host(0xe4), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xe8), &s.parameter, sizeof(s.parameter));
}

// s3k_cylinder::CylinderEntity: 12 fields at their entity offsets.
// Not in the entity (filled by the caller): step[kPlayers], angle[kPlayers], box, entry, exit, bounds_l[kPlayers], bounds_r[kPlayers].
inline void load(s3k_cylinder::CylinderEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x70), sizeof(s.type));
    std::memcpy(&s.length, e + host(0x74), sizeof(s.length));
    std::memcpy(&s.radius, e + host(0x78), sizeof(s.radius));
    std::memcpy(&s.open_timer, e + host(0x7c), sizeof(s.open_timer));
}
inline void store(const s3k_cylinder::CylinderEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x74), &s.length, sizeof(s.length));
    std::memcpy(e + host(0x78), &s.radius, sizeof(s.radius));
    std::memcpy(e + host(0x7c), &s.open_timer, sizeof(s.open_timer));
}

// s3k_cylinder::CylinderPlayer: 14 fields at their entity offsets.
inline void load(s3k_cylinder::CylinderPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.speed_y, e + host(0x1c), sizeof(s.speed_y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.frame_id, e + host(0x140), sizeof(s.frame_id));
    std::memcpy(&s.frame_count, e + host(0x14e), sizeof(s.frame_count));
    std::memcpy(&s.rotation_style, e + host(0x151), sizeof(s.rotation_style));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.index, e + host(0x196), sizeof(s.index));
}
inline void store(const s3k_cylinder::CylinderPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x1c), &s.speed_y, sizeof(s.speed_y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x140), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x14e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x151), &s.rotation_style, sizeof(s.rotation_style));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.index, sizeof(s.index));
}

// s3k_three_path::ThreePathEntity: 9 fields at their entity offsets.
inline void load(s3k_three_path::ThreePathEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.left, e + host(0x80), sizeof(s.left));
    std::memcpy(&s.top, e + host(0x82), sizeof(s.top));
    std::memcpy(&s.right, e + host(0x84), sizeof(s.right));
    std::memcpy(&s.bottom, e + host(0x86), sizeof(s.bottom));
}
inline void store(const s3k_three_path::ThreePathEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x80), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x82), &s.top, sizeof(s.top));
    std::memcpy(e + host(0x84), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x86), &s.bottom, sizeof(s.bottom));
}

// s3k_three_path::ThreePathPlayer: 2 fields at their entity offsets.
inline void load(s3k_three_path::ThreePathPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.field_cc, e + host(0xcc), sizeof(s.field_cc));
}
inline void store(const s3k_three_path::ThreePathPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0xcc), &s.field_cc, sizeof(s.field_cc));
}

// s3k_aiz_fire::FireEntity: 10 fields at their entity offsets.
inline void load(s3k_aiz_fire::FireEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x90), sizeof(s.timer));
}
inline void store(const s3k_aiz_fire::FireEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x90), &s.timer, sizeof(s.timer));
}

// s3k_aiz_fire::FirePlayer: 16 fields at their entity offsets.
inline void load(s3k_aiz_fire::FirePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.gravity, e + host(0x120), sizeof(s.gravity));
    std::memcpy(&s.anim, e + host(0x144), sizeof(s.anim));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.acceleration, e + host(0x224), sizeof(s.acceleration));
    std::memcpy(&s.input_state, e + host(0x290), sizeof(s.input_state));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
}
inline void store(const s3k_aiz_fire::FirePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x120), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0x144), &s.anim, sizeof(s.anim));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x224), &s.acceleration, sizeof(s.acceleration));
    std::memcpy(e + host(0x290), &s.input_state, sizeof(s.input_state));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
}

// s3k_aiz_fire::FireMarker: 4 fields at their entity offsets.
inline void load(s3k_aiz_fire::FireMarker& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.type, e + host(0x90), sizeof(s.type));
    std::memcpy(&s.width, e + host(0x94), sizeof(s.width));
    std::memcpy(&s.parameter, e + host(0x1a0), sizeof(s.parameter));
}
inline void store(const s3k_aiz_fire::FireMarker& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x90), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x94), &s.width, sizeof(s.width));
    std::memcpy(e + host(0x1a0), &s.parameter, sizeof(s.parameter));
}

// s3k_aiz_burn::BurnEntity: 7 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.timer, e + host(0x90), sizeof(s.timer));
    std::memcpy(&s.height, e + host(0x94), sizeof(s.height));
    std::memcpy(&s.counter, e + host(0x98), sizeof(s.counter));
}
inline void store(const s3k_aiz_burn::BurnEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x90), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x94), &s.height, sizeof(s.height));
    std::memcpy(e + host(0x98), &s.counter, sizeof(s.counter));
}

// s3k_aiz_burn::BurnDecoration: 3 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnDecoration& s, const std::uint8_t* e) {
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.frame, e + host(0x68), sizeof(s.frame));
    std::memcpy(&s.anim, e + host(0x6c), sizeof(s.anim));
}
inline void store(const s3k_aiz_burn::BurnDecoration& s, std::uint8_t* e) {
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x68), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0x6c), &s.anim, sizeof(s.anim));
}

// s3k_aiz_burn::BurnPlayer: 6 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.anim, e + host(0x144), sizeof(s.anim));
    std::memcpy(&s.frame_count, e + host(0x14e), sizeof(s.frame_count));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.input_up, e + host(0x2a8), sizeof(s.input_up));
}
inline void store(const s3k_aiz_burn::BurnPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x144), &s.anim, sizeof(s.anim));
    std::memcpy(e + host(0x14e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2a8), &s.input_up, sizeof(s.input_up));
}

// s3k_aiz_burn::BurnBreath: 5 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnBreath& s, const std::uint8_t* e) {
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.field_a4, e + host(0xa4), sizeof(s.field_a4));
    std::memcpy(&s.field_ac, e + host(0xac), sizeof(s.field_ac));
    std::memcpy(&s.field_d4, e + host(0xd4), sizeof(s.field_d4));
}
inline void store(const s3k_aiz_burn::BurnBreath& s, std::uint8_t* e) {
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0xa4), &s.field_a4, sizeof(s.field_a4));
    std::memcpy(e + host(0xac), &s.field_ac, sizeof(s.field_ac));
    std::memcpy(e + host(0xd4), &s.field_d4, sizeof(s.field_d4));
}

// s3k_aiz_burn::BurnPiece: 8 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnPiece& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.field_44, e + host(0x44), sizeof(s.field_44));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.delay, e + host(0x10c), sizeof(s.delay));
}
inline void store(const s3k_aiz_burn::BurnPiece& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x44), &s.field_44, sizeof(s.field_44));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x10c), &s.delay, sizeof(s.delay));
}

// s3k_aiz_burn::BurnSpark: 4 fields at their entity offsets.
inline void load(s3k_aiz_burn::BurnSpark& s, const std::uint8_t* e) {
    std::memcpy(&s.x_px, e + host(0xa), sizeof(s.x_px));
    std::memcpy(&s.y_px, e + host(0xe), sizeof(s.y_px));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.field_84, e + host(0x84), sizeof(s.field_84));
}
inline void store(const s3k_aiz_burn::BurnSpark& s, std::uint8_t* e) {
    std::memcpy(e + host(0xa), &s.x_px, sizeof(s.x_px));
    std::memcpy(e + host(0xe), &s.y_px, sizeof(s.y_px));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x84), &s.field_84, sizeof(s.field_84));
}

// s3k_act_transfer::StoreEntity: 8 fields at their entity offsets.
inline void load(s3k_act_transfer::StoreEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.field_38, e + host(0x38), sizeof(s.field_38));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.state, e + host(0x60), sizeof(s.state));
    std::memcpy(&s.state_rest, e + host(0x68), sizeof(s.state_rest));
    std::memcpy(&s.saved_state, e + host(0x70), sizeof(s.saved_state));
    std::memcpy(&s.saved_rest, e + host(0x78), sizeof(s.saved_rest));
}
inline void store(const s3k_act_transfer::StoreEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x38), &s.field_38, sizeof(s.field_38));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x60), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x68), &s.state_rest, sizeof(s.state_rest));
    std::memcpy(e + host(0x70), &s.saved_state, sizeof(s.saved_state));
    std::memcpy(e + host(0x78), &s.saved_rest, sizeof(s.saved_rest));
}

// s3k_act_transfer::TrailEntity: 16 fields at their entity offsets.
inline void load(s3k_act_transfer::TrailEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.x0, e + host(0x74), sizeof(s.x0));
    std::memcpy(&s.y0, e + host(0x78), sizeof(s.y0));
    std::memcpy(&s.x1, e + host(0x7c), sizeof(s.x1));
    std::memcpy(&s.y1, e + host(0x80), sizeof(s.y1));
    std::memcpy(&s.x2, e + host(0x84), sizeof(s.x2));
    std::memcpy(&s.y2, e + host(0x88), sizeof(s.y2));
    std::memcpy(&s.x3, e + host(0x8c), sizeof(s.x3));
    std::memcpy(&s.y3, e + host(0x90), sizeof(s.y3));
    std::memcpy(&s.x4, e + host(0x94), sizeof(s.x4));
    std::memcpy(&s.y4, e + host(0x98), sizeof(s.y4));
    std::memcpy(&s.x5, e + host(0x9c), sizeof(s.x5));
    std::memcpy(&s.y5, e + host(0xa0), sizeof(s.y5));
    std::memcpy(&s.x6, e + host(0xa4), sizeof(s.x6));
    std::memcpy(&s.y6, e + host(0xa8), sizeof(s.y6));
}
inline void store(const s3k_act_transfer::TrailEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x74), &s.x0, sizeof(s.x0));
    std::memcpy(e + host(0x78), &s.y0, sizeof(s.y0));
    std::memcpy(e + host(0x7c), &s.x1, sizeof(s.x1));
    std::memcpy(e + host(0x80), &s.y1, sizeof(s.y1));
    std::memcpy(e + host(0x84), &s.x2, sizeof(s.x2));
    std::memcpy(e + host(0x88), &s.y2, sizeof(s.y2));
    std::memcpy(e + host(0x8c), &s.x3, sizeof(s.x3));
    std::memcpy(e + host(0x90), &s.y3, sizeof(s.y3));
    std::memcpy(e + host(0x94), &s.x4, sizeof(s.x4));
    std::memcpy(e + host(0x98), &s.y4, sizeof(s.y4));
    std::memcpy(e + host(0x9c), &s.x5, sizeof(s.x5));
    std::memcpy(e + host(0xa0), &s.y5, sizeof(s.y5));
    std::memcpy(e + host(0xa4), &s.x6, sizeof(s.x6));
    std::memcpy(e + host(0xa8), &s.y6, sizeof(s.y6));
}

// s3k_act_transfer::LeadPlayer: 12 fields at their entity offsets.
inline void load(s3k_act_transfer::LeadPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.lives, e + host(0xd4), sizeof(s.lives));
    std::memcpy(&s.score, e + host(0xd8), sizeof(s.score));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.stat_390, e + host(0x390), sizeof(s.stat_390));
    std::memcpy(&s.stat_394, e + host(0x394), sizeof(s.stat_394));
    std::memcpy(&s.stat_398, e + host(0x398), sizeof(s.stat_398));
    std::memcpy(&s.stat_39c, e + host(0x39c), sizeof(s.stat_39c));
    std::memcpy(&s.stat_39d, e + host(0x39d), sizeof(s.stat_39d));
    std::memcpy(&s.stat_39e, e + host(0x39e), sizeof(s.stat_39e));
    std::memcpy(&s.stat_39f, e + host(0x39f), sizeof(s.stat_39f));
    std::memcpy(&s.stat_3a0, e + host(0x3a0), sizeof(s.stat_3a0));
    std::memcpy(&s.stat_3a1, e + host(0x3a1), sizeof(s.stat_3a1));
}
inline void store(const s3k_act_transfer::LeadPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xd4), &s.lives, sizeof(s.lives));
    std::memcpy(e + host(0xd8), &s.score, sizeof(s.score));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0x390), &s.stat_390, sizeof(s.stat_390));
    std::memcpy(e + host(0x394), &s.stat_394, sizeof(s.stat_394));
    std::memcpy(e + host(0x398), &s.stat_398, sizeof(s.stat_398));
    std::memcpy(e + host(0x39c), &s.stat_39c, sizeof(s.stat_39c));
    std::memcpy(e + host(0x39d), &s.stat_39d, sizeof(s.stat_39d));
    std::memcpy(e + host(0x39e), &s.stat_39e, sizeof(s.stat_39e));
    std::memcpy(e + host(0x39f), &s.stat_39f, sizeof(s.stat_39f));
    std::memcpy(e + host(0x3a0), &s.stat_3a0, sizeof(s.stat_3a0));
    std::memcpy(e + host(0x3a1), &s.stat_3a1, sizeof(s.stat_3a1));
}

// s3k_act_transfer::RestoreEntity: 15 fields at their entity offsets.
inline void load(s3k_act_transfer::RestoreEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.type, e + host(0x70), sizeof(s.type));
    std::memcpy(&s.shield_frame, e + host(0x90), sizeof(s.shield_frame));
    std::memcpy(&s.shield_anim, e + host(0x94), sizeof(s.shield_anim));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.capsule_state, e + host(0x110));
    std::memcpy(&s.capsule_12c, e + host(0x12c), sizeof(s.capsule_12c));
    std::memcpy(&s.anim_frame, e + host(0x140), sizeof(s.anim_frame));
    std::memcpy(&s.anim, e + host(0x144), sizeof(s.anim));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.capsule_158, e + host(0x158), sizeof(s.capsule_158));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
}
inline void store(const s3k_act_transfer::RestoreEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x70), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x90), &s.shield_frame, sizeof(s.shield_frame));
    std::memcpy(e + host(0x94), &s.shield_anim, sizeof(s.shield_anim));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.capsule_state, e + host(0x110));
    std::memcpy(e + host(0x12c), &s.capsule_12c, sizeof(s.capsule_12c));
    std::memcpy(e + host(0x140), &s.anim_frame, sizeof(s.anim_frame));
    std::memcpy(e + host(0x144), &s.anim, sizeof(s.anim));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x158), &s.capsule_158, sizeof(s.capsule_158));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
}

// s3k_act_transfer::RestoreCamera: 8 fields at their entity offsets.
inline void load(s3k_act_transfer::RestoreCamera& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.target, e + host(0x70), sizeof(s.target));
    std::memcpy(&s.bound_l, e + host(0xf4), sizeof(s.bound_l));
    std::memcpy(&s.bound_r, e + host(0xf8), sizeof(s.bound_r));
    std::memcpy(&s.bound_t, e + host(0xfc), sizeof(s.bound_t));
    std::memcpy(&s.bound_b, e + host(0x100), sizeof(s.bound_b));
}
inline void store(const s3k_act_transfer::RestoreCamera& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.target, sizeof(s.target));
    std::memcpy(e + host(0xf4), &s.bound_l, sizeof(s.bound_l));
    std::memcpy(e + host(0xf8), &s.bound_r, sizeof(s.bound_r));
    std::memcpy(e + host(0xfc), &s.bound_t, sizeof(s.bound_t));
    std::memcpy(e + host(0x100), &s.bound_b, sizeof(s.bound_b));
}

// s3k_act_transfer::RestorePlayer: 4 fields at their entity offsets.
inline void load(s3k_act_transfer::RestorePlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.camera, e + host(0x130), sizeof(s.camera));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
}
inline void store(const s3k_act_transfer::RestorePlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x130), &s.camera, sizeof(s.camera));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
}

// s3k_act_transfer::TakeoverLayers: 2 fields at their entity offsets.
inline void load(s3k_act_transfer::TakeoverLayers& s, const std::uint8_t* e) {
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.field_cc, e + host(0xcc), sizeof(s.field_cc));
}
inline void store(const s3k_act_transfer::TakeoverLayers& s, std::uint8_t* e) {
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0xcc), &s.field_cc, sizeof(s.field_cc));
}

// s3k_act_transfer::TakeoverPlayer: 3 fields at their entity offsets.
inline void load(s3k_act_transfer::TakeoverPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.anim_frame_count, e + host(0x14e), sizeof(s.anim_frame_count));
    std::memcpy(&s.anim, e + host(0x144), sizeof(s.anim));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
}
inline void store(const s3k_act_transfer::TakeoverPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x14e), &s.anim_frame_count, sizeof(s.anim_frame_count));
    std::memcpy(e + host(0x144), &s.anim, sizeof(s.anim));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
}

// s3k_debris::DebrisEntity: 27 fields at their entity offsets.
inline void load(s3k_debris::DebrisEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.fragment_timer, e + host(0xf0), sizeof(s.fragment_timer));
    std::memcpy(&s.gravity, e + host(0xf4), sizeof(s.gravity));
    std::memcpy(&s.blink, e + host(0xf8), sizeof(s.blink));
    std::memcpy(&s.animating, e + host(0xfc), sizeof(s.animating));
    std::memcpy(&s.rotate_speed, e + host(0x100), sizeof(s.rotate_speed));
    std::memcpy(&s.delay_rotation, e + host(0x104), sizeof(s.delay_rotation));
    std::memcpy(&s.field_108, e + host(0x108), sizeof(s.field_108));
    std::memcpy(&s.timer, e + host(0x10c), sizeof(s.timer));
    std::memcpy(&s.delay, e + host(0x110), sizeof(s.delay));
    std::memcpy(&s.type, e + host(0x114), sizeof(s.type));
    std::memcpy(&s.start_x, e + host(0x118), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0x11c), sizeof(s.start_y));
    std::memcpy(&s.hurts, e + host(0x120), sizeof(s.hurts));
    std::memcpy(&s.screen_relative, e + host(0x130), sizeof(s.screen_relative));
    detail::load_slot(s.draw, e + host(0x138));
}
inline void store(const s3k_debris::DebrisEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0xf0), &s.fragment_timer, sizeof(s.fragment_timer));
    std::memcpy(e + host(0xf4), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0xf8), &s.blink, sizeof(s.blink));
    std::memcpy(e + host(0xfc), &s.animating, sizeof(s.animating));
    std::memcpy(e + host(0x100), &s.rotate_speed, sizeof(s.rotate_speed));
    std::memcpy(e + host(0x104), &s.delay_rotation, sizeof(s.delay_rotation));
    std::memcpy(e + host(0x108), &s.field_108, sizeof(s.field_108));
    std::memcpy(e + host(0x10c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x110), &s.delay, sizeof(s.delay));
    std::memcpy(e + host(0x114), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x118), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0x11c), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0x120), &s.hurts, sizeof(s.hurts));
    std::memcpy(e + host(0x130), &s.screen_relative, sizeof(s.screen_relative));
    detail::store_slot(s.draw, e + host(0x138));
}

// s3k_spring::SpringEntity: 30 fields at their entity offsets.
inline void load(s3k_spring::SpringEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x70), sizeof(s.type));
    std::memcpy(&s.flip_flag, e + host(0x74), sizeof(s.flip_flag));
    std::memcpy(&s.plane_filter, e + host(0x78), sizeof(s.plane_filter));
    std::memcpy(&s.twirl, e + host(0x7c), sizeof(s.twirl));
    std::memcpy(&s.swap, e + host(0x80), sizeof(s.swap));
    std::memcpy(&s.timer, e + host(0x84), sizeof(s.timer));
    std::memcpy(&s.frame_id, e + host(0x90), sizeof(s.frame_id));
    std::memcpy(&s.anim_speed, e + host(0x98), sizeof(s.anim_speed));
    std::memcpy(&s.anim_timer, e + host(0x9a), sizeof(s.anim_timer));
    std::memcpy(&s.frame_count, e + host(0x9e), sizeof(s.frame_count));
    std::memcpy(&s.hitbox_left, e + host(0xa8), sizeof(s.hitbox_left));
    std::memcpy(&s.hitbox_top, e + host(0xaa), sizeof(s.hitbox_top));
    std::memcpy(&s.hitbox_right, e + host(0xac), sizeof(s.hitbox_right));
    std::memcpy(&s.hitbox_bottom, e + host(0xae), sizeof(s.hitbox_bottom));
    std::memcpy(&s.pass_through, e + host(0xb0), sizeof(s.pass_through));
    std::memcpy(&s.vel_override, e + host(0xb4), sizeof(s.vel_override));
}
inline void store(const s3k_spring::SpringEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x74), &s.flip_flag, sizeof(s.flip_flag));
    std::memcpy(e + host(0x78), &s.plane_filter, sizeof(s.plane_filter));
    std::memcpy(e + host(0x7c), &s.twirl, sizeof(s.twirl));
    std::memcpy(e + host(0x80), &s.swap, sizeof(s.swap));
    std::memcpy(e + host(0x84), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x90), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x98), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x9a), &s.anim_timer, sizeof(s.anim_timer));
    std::memcpy(e + host(0x9e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0xa8), &s.hitbox_left, sizeof(s.hitbox_left));
    std::memcpy(e + host(0xaa), &s.hitbox_top, sizeof(s.hitbox_top));
    std::memcpy(e + host(0xac), &s.hitbox_right, sizeof(s.hitbox_right));
    std::memcpy(e + host(0xae), &s.hitbox_bottom, sizeof(s.hitbox_bottom));
    std::memcpy(e + host(0xb0), &s.pass_through, sizeof(s.pass_through));
    std::memcpy(e + host(0xb4), &s.vel_override, sizeof(s.vel_override));
}

// s3k_spring::SpringPlayer: 22 fields at their entity offsets.
inline void load(s3k_spring::SpringPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.tile_mode, e + host(0x48), sizeof(s.tile_mode));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.prev_animation, e + host(0x194), sizeof(s.prev_animation));
    std::memcpy(&s.field_1d4, e + host(0x1d4), sizeof(s.field_1d4));
    std::memcpy(&s.field_1d8, e + host(0x1d8), sizeof(s.field_1d8));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
    std::memcpy(&s.control_lock, e + host(0x2a4), sizeof(s.control_lock));
    std::memcpy(&s.field_2c0, e + host(0x2c0), sizeof(s.field_2c0));
    std::memcpy(&s.super, e + host(0x36c), sizeof(s.super));
}
inline void store(const s3k_spring::SpringPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x48), &s.tile_mode, sizeof(s.tile_mode));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x194), &s.prev_animation, sizeof(s.prev_animation));
    std::memcpy(e + host(0x1d4), &s.field_1d4, sizeof(s.field_1d4));
    std::memcpy(e + host(0x1d8), &s.field_1d8, sizeof(s.field_1d8));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
    std::memcpy(e + host(0x2a4), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x2c0), &s.field_2c0, sizeof(s.field_2c0));
    std::memcpy(e + host(0x36c), &s.super, sizeof(s.super));
}

// s3k_item_box::ItemBoxEntity: 46 fields at their entity offsets.
inline void load(s3k_item_box::ItemBoxEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.platform_x, e + host(0x10), sizeof(s.platform_x));
    std::memcpy(&s.platform_y, e + host(0x14), sizeof(s.platform_y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink_effect, e + host(0x5c), sizeof(s.ink_effect));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x70), sizeof(s.type));
    std::memcpy(&s.contents_x, e + host(0x74), sizeof(s.contents_x));
    std::memcpy(&s.contents_y, e + host(0x78), sizeof(s.contents_y));
    std::memcpy(&s.move_x, e + host(0x7c), sizeof(s.move_x));
    std::memcpy(&s.move_y, e + host(0x80), sizeof(s.move_y));
    std::memcpy(&s.contents_speed, e + host(0x84), sizeof(s.contents_speed));
    std::memcpy(&s.stored_player, e + host(0x88), sizeof(s.stored_player));
    std::memcpy(&s.sparkle_timer, e + host(0x90), sizeof(s.sparkle_timer));
    std::memcpy(&s.is_falling, e + host(0x94), sizeof(s.is_falling));
    std::memcpy(&s.is_contents, e + host(0x98), sizeof(s.is_contents));
    std::memcpy(&s.hidden, e + host(0x9c), sizeof(s.hidden));
    std::memcpy(&s.plane_filter, e + host(0xa0), sizeof(s.plane_filter));
    std::memcpy(&s.box_frames, e + host(0xa8), sizeof(s.box_frames));
    std::memcpy(&s.box_frame, e + host(0xb0), sizeof(s.box_frame));
    std::memcpy(&s.box_anim, e + host(0xb4), sizeof(s.box_anim));
    std::memcpy(&s.box_count, e + host(0xbe), sizeof(s.box_count));
    std::memcpy(&s.contents_frames, e + host(0xc8), sizeof(s.contents_frames));
    std::memcpy(&s.contents_frame, e + host(0xd0), sizeof(s.contents_frame));
    std::memcpy(&s.contents_anim, e + host(0xd4), sizeof(s.contents_anim));
    std::memcpy(&s.contents_count, e + host(0xde), sizeof(s.contents_count));
    std::memcpy(&s.overlay_frames, e + host(0xe8), sizeof(s.overlay_frames));
    std::memcpy(&s.overlay_frame, e + host(0xf0), sizeof(s.overlay_frame));
    std::memcpy(&s.overlay_anim, e + host(0xf4), sizeof(s.overlay_anim));
    std::memcpy(&s.sparkle_frames, e + host(0x108), sizeof(s.sparkle_frames));
    std::memcpy(&s.sparkle_frame, e + host(0x110), sizeof(s.sparkle_frame));
    std::memcpy(&s.sparkle_anim, e + host(0x114), sizeof(s.sparkle_anim));
    std::memcpy(&s.sparkle_duration, e + host(0x11c), sizeof(s.sparkle_duration));
    std::memcpy(&s.platform, e + host(0x128), sizeof(s.platform));
    std::memcpy(&s.respawn_time, e + host(0x130), sizeof(s.respawn_time));
}
inline void store(const s3k_item_box::ItemBoxEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.platform_x, sizeof(s.platform_x));
    std::memcpy(e + host(0x14), &s.platform_y, sizeof(s.platform_y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink_effect, sizeof(s.ink_effect));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x74), &s.contents_x, sizeof(s.contents_x));
    std::memcpy(e + host(0x78), &s.contents_y, sizeof(s.contents_y));
    std::memcpy(e + host(0x7c), &s.move_x, sizeof(s.move_x));
    std::memcpy(e + host(0x80), &s.move_y, sizeof(s.move_y));
    std::memcpy(e + host(0x84), &s.contents_speed, sizeof(s.contents_speed));
    std::memcpy(e + host(0x88), &s.stored_player, sizeof(s.stored_player));
    std::memcpy(e + host(0x90), &s.sparkle_timer, sizeof(s.sparkle_timer));
    std::memcpy(e + host(0x94), &s.is_falling, sizeof(s.is_falling));
    std::memcpy(e + host(0x98), &s.is_contents, sizeof(s.is_contents));
    std::memcpy(e + host(0x9c), &s.hidden, sizeof(s.hidden));
    std::memcpy(e + host(0xa0), &s.plane_filter, sizeof(s.plane_filter));
    std::memcpy(e + host(0xa8), &s.box_frames, sizeof(s.box_frames));
    std::memcpy(e + host(0xb0), &s.box_frame, sizeof(s.box_frame));
    std::memcpy(e + host(0xb4), &s.box_anim, sizeof(s.box_anim));
    std::memcpy(e + host(0xbe), &s.box_count, sizeof(s.box_count));
    std::memcpy(e + host(0xc8), &s.contents_frames, sizeof(s.contents_frames));
    std::memcpy(e + host(0xd0), &s.contents_frame, sizeof(s.contents_frame));
    std::memcpy(e + host(0xd4), &s.contents_anim, sizeof(s.contents_anim));
    std::memcpy(e + host(0xde), &s.contents_count, sizeof(s.contents_count));
    std::memcpy(e + host(0xe8), &s.overlay_frames, sizeof(s.overlay_frames));
    std::memcpy(e + host(0xf0), &s.overlay_frame, sizeof(s.overlay_frame));
    std::memcpy(e + host(0xf4), &s.overlay_anim, sizeof(s.overlay_anim));
    std::memcpy(e + host(0x108), &s.sparkle_frames, sizeof(s.sparkle_frames));
    std::memcpy(e + host(0x110), &s.sparkle_frame, sizeof(s.sparkle_frame));
    std::memcpy(e + host(0x114), &s.sparkle_anim, sizeof(s.sparkle_anim));
    std::memcpy(e + host(0x11c), &s.sparkle_duration, sizeof(s.sparkle_duration));
    std::memcpy(e + host(0x128), &s.platform, sizeof(s.platform));
    std::memcpy(e + host(0x130), &s.respawn_time, sizeof(s.respawn_time));
}

// s3k_item_box::ItemPlayer: 38 fields at their entity offsets.
inline void load(s3k_item_box::ItemPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.field_28, e + host(0x28), sizeof(s.field_28));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.field_48, e + host(0x48), sizeof(s.field_48));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.tile_collisions, e + host(0x58), sizeof(s.tile_collisions));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.hyper_ring, e + host(0xe4), sizeof(s.hyper_ring));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.state_100, e + host(0x100));
    detail::load_slot(s.state_110, e + host(0x110));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.air_timer, e + host(0x1c0), sizeof(s.air_timer));
    std::memcpy(&s.invincibility_timer, e + host(0x1c4), sizeof(s.invincibility_timer));
    std::memcpy(&s.speed_shoes_timer, e + host(0x1c8), sizeof(s.speed_shoes_timer));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    detail::load_slot(s.state_290, e + host(0x290));
    std::memcpy(&s.field_2a0, e + host(0x2a0), sizeof(s.field_2a0));
    std::memcpy(&s.pound, e + host(0x2c4), sizeof(s.pound));
    std::memcpy(&s.field_308, e + host(0x308), sizeof(s.field_308));
    std::memcpy(&s.dust, e + host(0x328), sizeof(s.dust));
}
inline void store(const s3k_item_box::ItemPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x28), &s.field_28, sizeof(s.field_28));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x48), &s.field_48, sizeof(s.field_48));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x58), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0xe4), &s.hyper_ring, sizeof(s.hyper_ring));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.state_100, e + host(0x100));
    detail::store_slot(s.state_110, e + host(0x110));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1c0), &s.air_timer, sizeof(s.air_timer));
    std::memcpy(e + host(0x1c4), &s.invincibility_timer, sizeof(s.invincibility_timer));
    std::memcpy(e + host(0x1c8), &s.speed_shoes_timer, sizeof(s.speed_shoes_timer));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    detail::store_slot(s.state_290, e + host(0x290));
    std::memcpy(e + host(0x2a0), &s.field_2a0, sizeof(s.field_2a0));
    std::memcpy(e + host(0x2c4), &s.pound, sizeof(s.pound));
    std::memcpy(e + host(0x308), &s.field_308, sizeof(s.field_308));
    std::memcpy(e + host(0x328), &s.dust, sizeof(s.dust));
}

// s3k_water::WaterEntity: 59 fields at their entity offsets.
inline void load(s3k_water::WaterEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.field_44, e + host(0x44), sizeof(s.field_44));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.type, e + host(0x80), sizeof(s.type));
    std::memcpy(&s.link, e + host(0x88), sizeof(s.link));
    std::memcpy(&s.link_x, e + host(0x90), sizeof(s.link_x));
    std::memcpy(&s.bubble_index, e + host(0x94), sizeof(s.bubble_index));
    std::memcpy(&s.duds_left, e + host(0x95), sizeof(s.duds_left));
    std::memcpy(&s.flags_96, e + host(0x96), sizeof(s.flags_96));
    std::memcpy(&s.size_offset, e + host(0x97), sizeof(s.size_offset));
    std::memcpy(&s.num_duds, e + host(0x98), sizeof(s.num_duds));
    std::memcpy(&s.number, e + host(0x9c), sizeof(s.number));
    std::memcpy(&s.breathing, e + host(0xa0), sizeof(s.breathing));
    std::memcpy(&s.size_x, e + host(0xa4), sizeof(s.size_x));
    std::memcpy(&s.size_y, e + host(0xa8), sizeof(s.size_y));
    std::memcpy(&s.height_left, e + host(0xac), sizeof(s.height_left));
    std::memcpy(&s.height_right, e + host(0xb0), sizeof(s.height_right));
    std::memcpy(&s.destroy_on_trigger, e + host(0xc8), sizeof(s.destroy_on_trigger));
    std::memcpy(&s.tagged_button, e + host(0xf8), sizeof(s.tagged_button));
    std::memcpy(&s.button_tag, e + host(0xb8), sizeof(s.button_tag));
    std::memcpy(&s.color_r, e + host(0xbc), sizeof(s.color_r));
    std::memcpy(&s.color_g, e + host(0xbd), sizeof(s.color_g));
    std::memcpy(&s.color_b, e + host(0xbe), sizeof(s.color_b));
    std::memcpy(&s.priority, e + host(0xc4), sizeof(s.priority));
    std::memcpy(&s.speed, e + host(0xb4), sizeof(s.speed));
    std::memcpy(&s.hitbox_l, e + host(0xcc), sizeof(s.hitbox_l));
    std::memcpy(&s.hitbox_t, e + host(0xce), sizeof(s.hitbox_t));
    std::memcpy(&s.hitbox_r, e + host(0xd0), sizeof(s.hitbox_r));
    std::memcpy(&s.hitbox_b, e + host(0xd2), sizeof(s.hitbox_b));
    std::memcpy(&s.popping, e + host(0xd4), sizeof(s.popping));
    std::memcpy(&s.pop_timer, e + host(0xd8), sizeof(s.pop_timer));
    std::memcpy(&s.field_dc, e + host(0xdc), sizeof(s.field_dc));
    std::memcpy(&s.players, e + host(0xe0), sizeof(s.players));
    std::memcpy(&s.extra_vx, e + host(0xe4), sizeof(s.extra_vx));
    std::memcpy(&s.extra_vy, e + host(0xe8), sizeof(s.extra_vy));
    std::memcpy(&s.alt_vx, e + host(0xec), sizeof(s.alt_vx));
    std::memcpy(&s.alt_vy, e + host(0xf0), sizeof(s.alt_vy));
    std::memcpy(&s.surface_waves, e + host(0x100), sizeof(s.surface_waves));
    std::memcpy(&s.frame_id, e + host(0x110), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x114), sizeof(s.animation));
    std::memcpy(&s.frame_count, e + host(0x11e), sizeof(s.frame_count));
    std::memcpy(&s.loop_index, e + host(0x120), sizeof(s.loop_index));
}
inline void store(const s3k_water::WaterEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x44), &s.field_44, sizeof(s.field_44));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0x80), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x88), &s.link, sizeof(s.link));
    std::memcpy(e + host(0x90), &s.link_x, sizeof(s.link_x));
    std::memcpy(e + host(0x94), &s.bubble_index, sizeof(s.bubble_index));
    std::memcpy(e + host(0x95), &s.duds_left, sizeof(s.duds_left));
    std::memcpy(e + host(0x96), &s.flags_96, sizeof(s.flags_96));
    std::memcpy(e + host(0x97), &s.size_offset, sizeof(s.size_offset));
    std::memcpy(e + host(0x98), &s.num_duds, sizeof(s.num_duds));
    std::memcpy(e + host(0x9c), &s.number, sizeof(s.number));
    std::memcpy(e + host(0xa0), &s.breathing, sizeof(s.breathing));
    std::memcpy(e + host(0xa4), &s.size_x, sizeof(s.size_x));
    std::memcpy(e + host(0xa8), &s.size_y, sizeof(s.size_y));
    std::memcpy(e + host(0xac), &s.height_left, sizeof(s.height_left));
    std::memcpy(e + host(0xb0), &s.height_right, sizeof(s.height_right));
    std::memcpy(e + host(0xc8), &s.destroy_on_trigger, sizeof(s.destroy_on_trigger));
    std::memcpy(e + host(0xf8), &s.tagged_button, sizeof(s.tagged_button));
    std::memcpy(e + host(0xb8), &s.button_tag, sizeof(s.button_tag));
    std::memcpy(e + host(0xbc), &s.color_r, sizeof(s.color_r));
    std::memcpy(e + host(0xbd), &s.color_g, sizeof(s.color_g));
    std::memcpy(e + host(0xbe), &s.color_b, sizeof(s.color_b));
    std::memcpy(e + host(0xc4), &s.priority, sizeof(s.priority));
    std::memcpy(e + host(0xb4), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0xcc), &s.hitbox_l, sizeof(s.hitbox_l));
    std::memcpy(e + host(0xce), &s.hitbox_t, sizeof(s.hitbox_t));
    std::memcpy(e + host(0xd0), &s.hitbox_r, sizeof(s.hitbox_r));
    std::memcpy(e + host(0xd2), &s.hitbox_b, sizeof(s.hitbox_b));
    std::memcpy(e + host(0xd4), &s.popping, sizeof(s.popping));
    std::memcpy(e + host(0xd8), &s.pop_timer, sizeof(s.pop_timer));
    std::memcpy(e + host(0xdc), &s.field_dc, sizeof(s.field_dc));
    std::memcpy(e + host(0xe0), &s.players, sizeof(s.players));
    std::memcpy(e + host(0xe4), &s.extra_vx, sizeof(s.extra_vx));
    std::memcpy(e + host(0xe8), &s.extra_vy, sizeof(s.extra_vy));
    std::memcpy(e + host(0xec), &s.alt_vx, sizeof(s.alt_vx));
    std::memcpy(e + host(0xf0), &s.alt_vy, sizeof(s.alt_vy));
    std::memcpy(e + host(0x100), &s.surface_waves, sizeof(s.surface_waves));
    std::memcpy(e + host(0x110), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x114), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x11e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0x120), &s.loop_index, sizeof(s.loop_index));
}

// s3k_water::WaterPlayer: 17 fields at their entity offsets.
inline void load(s3k_water::WaterPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.next_air_state, e + host(0x100));
    std::memcpy(&s.air_timer, e + host(0x1c0), sizeof(s.air_timer));
    std::memcpy(&s.invincible_timer, e + host(0x1c4), sizeof(s.invincible_timer));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.death_type, e + host(0x2fc), sizeof(s.death_type));
    std::memcpy(&s.field_304, e + host(0x304), sizeof(s.field_304));
    std::memcpy(&s.field_3a4, e + host(0x3a4), sizeof(s.field_3a4));
}
inline void store(const s3k_water::WaterPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.next_air_state, e + host(0x100));
    std::memcpy(e + host(0x1c0), &s.air_timer, sizeof(s.air_timer));
    std::memcpy(e + host(0x1c4), &s.invincible_timer, sizeof(s.invincible_timer));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2fc), &s.death_type, sizeof(s.death_type));
    std::memcpy(e + host(0x304), &s.field_304, sizeof(s.field_304));
    std::memcpy(e + host(0x3a4), &s.field_3a4, sizeof(s.field_3a4));
}

// s3k_water::RunPlayer: 8 fields at their entity offsets.
inline void load(s3k_water::RunPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.jumping, e + host(0x1f0), sizeof(s.jumping));
    std::memcpy(&s.input_left, e + host(0x2b0), sizeof(s.input_left));
    std::memcpy(&s.input_right, e + host(0x2b4), sizeof(s.input_right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
}
inline void store(const s3k_water::RunPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x1f0), &s.jumping, sizeof(s.jumping));
    std::memcpy(e + host(0x2b0), &s.input_left, sizeof(s.input_left));
    std::memcpy(e + host(0x2b4), &s.input_right, sizeof(s.input_right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
}

// s3k_water::BreathPlayer: 13 fields at their entity offsets.
inline void load(s3k_water::BreathPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.air_timer, e + host(0x1c0), sizeof(s.air_timer));
    std::memcpy(&s.underwater, e + host(0x1dc), sizeof(s.underwater));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
}
inline void store(const s3k_water::BreathPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1c0), &s.air_timer, sizeof(s.air_timer));
    std::memcpy(e + host(0x1dc), &s.underwater, sizeof(s.underwater));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
}

// s3k_water::WaterShield: 2 fields at their entity offsets.
inline void load(s3k_water::WaterShield& s, const std::uint8_t* e) {
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x68));
}
inline void store(const s3k_water::WaterShield& s, std::uint8_t* e) {
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x68));
}

// s3k_player::ShieldObject: 17 fields at their entity offsets.
// Not in the entity (filled by the caller): parent, anim, anim2.
inline void load(s3k_player::ShieldObject& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.field_38, e + host(0x38), sizeof(s.field_38));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x68));
    std::memcpy(&s.type, e + host(0x78), sizeof(s.type));
    std::memcpy(&s.timer, e + host(0x7c), sizeof(s.timer));
    std::memcpy(&s.frame_flags, e + host(0x80), sizeof(s.frame_flags));
    std::memcpy(&s.shown, e + host(0x84), sizeof(s.shown));
}
inline void store(const s3k_player::ShieldObject& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x38), &s.field_38, sizeof(s.field_38));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x68));
    std::memcpy(e + host(0x78), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x7c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x80), &s.frame_flags, sizeof(s.frame_flags));
    std::memcpy(e + host(0x84), &s.shown, sizeof(s.shown));
}

// s3k_player::ShieldParent: 14 fields at their entity offsets.
inline void load(s3k_player::ShieldParent& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.swap_inputs, e + host(0x1e4), sizeof(s.swap_inputs));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
}
inline void store(const s3k_player::ShieldParent& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1e4), &s.swap_inputs, sizeof(s.swap_inputs));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
}

// s3k_player::ShieldSpark: 7 fields at their entity offsets.
inline void load(s3k_player::ShieldSpark& s, const std::uint8_t* e) {
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.lifetime, e + host(0x10c), sizeof(s.lifetime));
}
inline void store(const s3k_player::ShieldSpark& s, std::uint8_t* e) {
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x10c), &s.lifetime, sizeof(s.lifetime));
}

// s3k_player::RestoreShield: 5 fields at their entity offsets.
inline void load(s3k_player::RestoreShield& s, const std::uint8_t* e) {
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.state, e + host(0x68), sizeof(s.state));
    std::memcpy(&s.type, e + host(0x78), sizeof(s.type));
    std::memcpy(&s.frame_id, e + host(0x90), sizeof(s.frame_id));
    std::memcpy(&s.animation, e + host(0x94), sizeof(s.animation));
}
inline void store(const s3k_player::RestoreShield& s, std::uint8_t* e) {
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x68), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x78), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x90), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x94), &s.animation, sizeof(s.animation));
}

// s3k_player_late_update::LateShield: 3 fields at their entity offsets.
inline void load(s3k_player_late_update::LateShield& s, const std::uint8_t* e) {
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.state, e + host(0x68), sizeof(s.state));
    std::memcpy(&s.frame_count, e + host(0x9e), sizeof(s.frame_count));
}
inline void store(const s3k_player_late_update::LateShield& s, std::uint8_t* e) {
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x68), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x9e), &s.frame_count, sizeof(s.frame_count));
}

// s3k_explosion::ExplosionEntity: 30 fields at their entity offsets.
inline void load(s3k_explosion::ExplosionEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.count, e + host(0x28), sizeof(s.count));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.anim.frame_id, e + host(0x68), sizeof(s.anim.frame_id));
    std::memcpy(&s.anim.animation, e + host(0x6c), sizeof(s.anim.animation));
    std::memcpy(&s.anim.frame_count, e + host(0x76), sizeof(s.anim.frame_count));
    std::memcpy(&s.field_80, e + host(0x80), sizeof(s.field_80));
    std::memcpy(&s.type, e + host(0x84), sizeof(s.type));
    std::memcpy(&s.spawn_type, e + host(0x85), sizeof(s.spawn_type));
    std::memcpy(&s.parent, e + host(0x88), sizeof(s.parent));
    std::memcpy(&s.range_x, e + host(0x90), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x94), sizeof(s.range_y));
    std::memcpy(&s.offset_x, e + host(0x98), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0x9c), sizeof(s.offset_y));
    std::memcpy(&s.anchor, e + host(0xa0), sizeof(s.anchor));
    std::memcpy(&s.interval, e + host(0xa8), sizeof(s.interval));
    std::memcpy(&s.timer, e + host(0xaa), sizeof(s.timer));
    std::memcpy(&s.hurts, e + host(0xac), sizeof(s.hurts));
    std::memcpy(&s.silent, e + host(0xb0), sizeof(s.silent));
    std::memcpy(&s.parameter, e + host(0xb4), sizeof(s.parameter));
    std::memcpy(&s.ani_id, e + host(0xb8), sizeof(s.ani_id));
    std::memcpy(&s.sound_id, e + host(0xbc), sizeof(s.sound_id));
    std::memcpy(&s.accel_x, e + host(0xc0), sizeof(s.accel_x));
    std::memcpy(&s.accel_y, e + host(0xc4), sizeof(s.accel_y));
    std::memcpy(&s.on_screen, e + host(0xc8), sizeof(s.on_screen));
}
inline void store(const s3k_explosion::ExplosionEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x28), &s.count, sizeof(s.count));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x68), &s.anim.frame_id, sizeof(s.anim.frame_id));
    std::memcpy(e + host(0x6c), &s.anim.animation, sizeof(s.anim.animation));
    std::memcpy(e + host(0x76), &s.anim.frame_count, sizeof(s.anim.frame_count));
    std::memcpy(e + host(0x80), &s.field_80, sizeof(s.field_80));
    std::memcpy(e + host(0x84), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x85), &s.spawn_type, sizeof(s.spawn_type));
    std::memcpy(e + host(0x88), &s.parent, sizeof(s.parent));
    std::memcpy(e + host(0x90), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x94), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x98), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0x9c), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0xa0), &s.anchor, sizeof(s.anchor));
    std::memcpy(e + host(0xa8), &s.interval, sizeof(s.interval));
    std::memcpy(e + host(0xaa), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xac), &s.hurts, sizeof(s.hurts));
    std::memcpy(e + host(0xb0), &s.silent, sizeof(s.silent));
    std::memcpy(e + host(0xb4), &s.parameter, sizeof(s.parameter));
    std::memcpy(e + host(0xb8), &s.ani_id, sizeof(s.ani_id));
    std::memcpy(e + host(0xbc), &s.sound_id, sizeof(s.sound_id));
    std::memcpy(e + host(0xc0), &s.accel_x, sizeof(s.accel_x));
    std::memcpy(e + host(0xc4), &s.accel_y, sizeof(s.accel_y));
    std::memcpy(e + host(0xc8), &s.on_screen, sizeof(s.on_screen));
}

// s3k_explosion::ExplosionParent: 4 fields at their entity offsets.
inline void load(s3k_explosion::ExplosionParent& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
}
inline void store(const s3k_explosion::ExplosionParent& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
}

// s3k_explosion::ExplosionPlayer: 6 fields at their entity offsets.
inline void load(s3k_explosion::ExplosionPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.blink, e + host(0x1cc), sizeof(s.blink));
}
inline void store(const s3k_explosion::ExplosionPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1cc), &s.blink, sizeof(s.blink));
}

// s3k_invincible_stars::StarsEntity: 34 fields at their entity offsets.
inline void load(s3k_invincible_stars::StarsEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.player_slot, e + host(0x60), sizeof(s.player_slot));
    std::memcpy(&s.x0, e + host(0x64), sizeof(s.x0));
    std::memcpy(&s.y0, e + host(0x68), sizeof(s.y0));
    std::memcpy(&s.x1, e + host(0x6c), sizeof(s.x1));
    std::memcpy(&s.y1, e + host(0x70), sizeof(s.y1));
    std::memcpy(&s.x2, e + host(0x74), sizeof(s.x2));
    std::memcpy(&s.y2, e + host(0x78), sizeof(s.y2));
    std::memcpy(&s.x3, e + host(0x7c), sizeof(s.x3));
    std::memcpy(&s.y3, e + host(0x80), sizeof(s.y3));
    std::memcpy(&s.x4, e + host(0x84), sizeof(s.x4));
    std::memcpy(&s.y4, e + host(0x88), sizeof(s.y4));
    std::memcpy(&s.x5, e + host(0x8c), sizeof(s.x5));
    std::memcpy(&s.y5, e + host(0x90), sizeof(s.y5));
    std::memcpy(&s.x6, e + host(0x94), sizeof(s.x6));
    std::memcpy(&s.y6, e + host(0x98), sizeof(s.y6));
    std::memcpy(&s.x7, e + host(0x9c), sizeof(s.x7));
    std::memcpy(&s.y7, e + host(0xa0), sizeof(s.y7));
    std::memcpy(&s.lead_angle, e + host(0xa4), sizeof(s.lead_angle));
    std::memcpy(&s.angle, e + host(0xa8), sizeof(s.angle));
    std::memcpy(&s.counter12, e + host(0xac), sizeof(s.counter12));
    std::memcpy(&s.counter10, e + host(0xb0), sizeof(s.counter10));
    std::memcpy(&s.shift, e + host(0xb4), sizeof(s.shift));
    std::memcpy(&s.frame0, e + host(0xc0), sizeof(s.frame0));
    std::memcpy(&s.frame1, e + host(0xe0), sizeof(s.frame1));
    std::memcpy(&s.frame2, e + host(0x100), sizeof(s.frame2));
    std::memcpy(&s.frame3, e + host(0x120), sizeof(s.frame3));
}
inline void store(const s3k_invincible_stars::StarsEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.player_slot, sizeof(s.player_slot));
    std::memcpy(e + host(0x64), &s.x0, sizeof(s.x0));
    std::memcpy(e + host(0x68), &s.y0, sizeof(s.y0));
    std::memcpy(e + host(0x6c), &s.x1, sizeof(s.x1));
    std::memcpy(e + host(0x70), &s.y1, sizeof(s.y1));
    std::memcpy(e + host(0x74), &s.x2, sizeof(s.x2));
    std::memcpy(e + host(0x78), &s.y2, sizeof(s.y2));
    std::memcpy(e + host(0x7c), &s.x3, sizeof(s.x3));
    std::memcpy(e + host(0x80), &s.y3, sizeof(s.y3));
    std::memcpy(e + host(0x84), &s.x4, sizeof(s.x4));
    std::memcpy(e + host(0x88), &s.y4, sizeof(s.y4));
    std::memcpy(e + host(0x8c), &s.x5, sizeof(s.x5));
    std::memcpy(e + host(0x90), &s.y5, sizeof(s.y5));
    std::memcpy(e + host(0x94), &s.x6, sizeof(s.x6));
    std::memcpy(e + host(0x98), &s.y6, sizeof(s.y6));
    std::memcpy(e + host(0x9c), &s.x7, sizeof(s.x7));
    std::memcpy(e + host(0xa0), &s.y7, sizeof(s.y7));
    std::memcpy(e + host(0xa4), &s.lead_angle, sizeof(s.lead_angle));
    std::memcpy(e + host(0xa8), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0xac), &s.counter12, sizeof(s.counter12));
    std::memcpy(e + host(0xb0), &s.counter10, sizeof(s.counter10));
    std::memcpy(e + host(0xb4), &s.shift, sizeof(s.shift));
    std::memcpy(e + host(0xc0), &s.frame0, sizeof(s.frame0));
    std::memcpy(e + host(0xe0), &s.frame1, sizeof(s.frame1));
    std::memcpy(e + host(0x100), &s.frame2, sizeof(s.frame2));
    std::memcpy(e + host(0x120), &s.frame3, sizeof(s.frame3));
}

// s3k_invincible_stars::StarsPlayer: 12 fields at their entity offsets.
inline void load(s3k_invincible_stars::StarsPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.field_1e4, e + host(0x1e4), sizeof(s.field_1e4));
    std::memcpy(&s.field_1e8, e + host(0x1e8), sizeof(s.field_1e8));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
}
inline void store(const s3k_invincible_stars::StarsPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1e4), &s.field_1e4, sizeof(s.field_1e4));
    std::memcpy(e + host(0x1e8), &s.field_1e8, sizeof(s.field_1e8));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
}

// s3k_music::MusicEntity: 15 fields at their entity offsets.
inline void load(s3k_music::MusicEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.state, e + host(0x60), sizeof(s.state));
    std::memcpy(&s.state_timer, e + host(0x68), sizeof(s.state_timer));
    std::memcpy(&s.state_priority, e + host(0x6f), sizeof(s.state_priority));
    std::memcpy(&s.track_file_length, e + host(0x78), sizeof(s.track_file_length));
    std::memcpy(&s.track_id, e + host(0x90), sizeof(s.track_id));
    std::memcpy(&s.track_loop, e + host(0x94), sizeof(s.track_loop));
    std::memcpy(&s.play_on_load, e + host(0x98), sizeof(s.play_on_load));
    std::memcpy(&s.restart_track, e + host(0x9c), sizeof(s.restart_track));
    std::memcpy(&s.timer, e + host(0xa0), sizeof(s.timer));
    std::memcpy(&s.priority, e + host(0xa4), sizeof(s.priority));
    std::memcpy(&s.start_pos, e + host(0xa8), sizeof(s.start_pos));
    std::memcpy(&s.volume, e + host(0xac), sizeof(s.volume));
    std::memcpy(&s.fade_speed, e + host(0xb0), sizeof(s.fade_speed));
}
inline void store(const s3k_music::MusicEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x60), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x68), &s.state_timer, sizeof(s.state_timer));
    std::memcpy(e + host(0x6f), &s.state_priority, sizeof(s.state_priority));
    std::memcpy(e + host(0x78), &s.track_file_length, sizeof(s.track_file_length));
    std::memcpy(e + host(0x90), &s.track_id, sizeof(s.track_id));
    std::memcpy(e + host(0x94), &s.track_loop, sizeof(s.track_loop));
    std::memcpy(e + host(0x98), &s.play_on_load, sizeof(s.play_on_load));
    std::memcpy(e + host(0x9c), &s.restart_track, sizeof(s.restart_track));
    std::memcpy(e + host(0xa0), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xa4), &s.priority, sizeof(s.priority));
    std::memcpy(e + host(0xa8), &s.start_pos, sizeof(s.start_pos));
    std::memcpy(e + host(0xac), &s.volume, sizeof(s.volume));
    std::memcpy(e + host(0xb0), &s.fade_speed, sizeof(s.fade_speed));
}

// s3k_music::MusicPlayer: 2 fields at their entity offsets.
inline void load(s3k_music::MusicPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.invincibility, e + host(0x1c4), sizeof(s.invincibility));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
}
inline void store(const s3k_music::MusicPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x1c4), &s.invincibility, sizeof(s.invincibility));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
}

// s3k_starpost::StarPostEntity: 28 fields at their entity offsets.
inline void load(s3k_starpost::StarPostEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.id, e + host(0x70), sizeof(s.id));
    std::memcpy(&s.vs_remove, e + host(0x74), sizeof(s.vs_remove));
    std::memcpy(&s.ball_speed, e + host(0x78), sizeof(s.ball_speed));
    std::memcpy(&s.turns, e + host(0x7c), sizeof(s.turns));
    std::memcpy(&s.star_timer, e + host(0x80), sizeof(s.star_timer));
    std::memcpy(&s.bonus_stage, e + host(0x84), sizeof(s.bonus_stage));
    std::memcpy(&s.star_angle_x, e + host(0x88), sizeof(s.star_angle_x));
    std::memcpy(&s.star_angle_y, e + host(0x8c), sizeof(s.star_angle_y));
    std::memcpy(&s.star_radius, e + host(0x90), sizeof(s.star_radius));
    std::memcpy(&s.ball_x, e + host(0x94), sizeof(s.ball_x));
    std::memcpy(&s.ball_y, e + host(0x98), sizeof(s.ball_y));
    std::memcpy(&s.ball_anim_speed, e + host(0xd0), sizeof(s.ball_anim_speed));
    std::memcpy(&s.star_frame, e + host(0xe8), sizeof(s.star_frame));
    std::memcpy(&s.bonus_left, e + host(0x100), sizeof(s.bonus_left));
    std::memcpy(&s.bonus_top, e + host(0x102), sizeof(s.bonus_top));
    std::memcpy(&s.bonus_right, e + host(0x104), sizeof(s.bonus_right));
    std::memcpy(&s.bonus_bottom, e + host(0x106), sizeof(s.bonus_bottom));
    std::memcpy(&s.interactions, e + host(0x108), sizeof(s.interactions));
}
inline void store(const s3k_starpost::StarPostEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.id, sizeof(s.id));
    std::memcpy(e + host(0x74), &s.vs_remove, sizeof(s.vs_remove));
    std::memcpy(e + host(0x78), &s.ball_speed, sizeof(s.ball_speed));
    std::memcpy(e + host(0x7c), &s.turns, sizeof(s.turns));
    std::memcpy(e + host(0x80), &s.star_timer, sizeof(s.star_timer));
    std::memcpy(e + host(0x84), &s.bonus_stage, sizeof(s.bonus_stage));
    std::memcpy(e + host(0x88), &s.star_angle_x, sizeof(s.star_angle_x));
    std::memcpy(e + host(0x8c), &s.star_angle_y, sizeof(s.star_angle_y));
    std::memcpy(e + host(0x90), &s.star_radius, sizeof(s.star_radius));
    std::memcpy(e + host(0x94), &s.ball_x, sizeof(s.ball_x));
    std::memcpy(e + host(0x98), &s.ball_y, sizeof(s.ball_y));
    std::memcpy(e + host(0xd0), &s.ball_anim_speed, sizeof(s.ball_anim_speed));
    std::memcpy(e + host(0xe8), &s.star_frame, sizeof(s.star_frame));
    std::memcpy(e + host(0x100), &s.bonus_left, sizeof(s.bonus_left));
    std::memcpy(e + host(0x102), &s.bonus_top, sizeof(s.bonus_top));
    std::memcpy(e + host(0x104), &s.bonus_right, sizeof(s.bonus_right));
    std::memcpy(e + host(0x106), &s.bonus_bottom, sizeof(s.bonus_bottom));
    std::memcpy(e + host(0x108), &s.interactions, sizeof(s.interactions));
}

// s3k_starpost::StarPostPlayer: 17 fields at their entity offsets.
inline void load(s3k_starpost::StarPostPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.velocity_x, e + host(0x18), sizeof(s.velocity_x));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.stat_390, e + host(0x390), sizeof(s.stat_390));
    std::memcpy(&s.stat_394, e + host(0x394), sizeof(s.stat_394));
    std::memcpy(&s.stat_398, e + host(0x398), sizeof(s.stat_398));
    std::memcpy(&s.stat_39c, e + host(0x39c), sizeof(s.stat_39c));
    std::memcpy(&s.stat_39d, e + host(0x39d), sizeof(s.stat_39d));
    std::memcpy(&s.stat_39e, e + host(0x39e), sizeof(s.stat_39e));
    std::memcpy(&s.stat_39f, e + host(0x39f), sizeof(s.stat_39f));
    std::memcpy(&s.stat_3a0, e + host(0x3a0), sizeof(s.stat_3a0));
    std::memcpy(&s.stat_3a1, e + host(0x3a1), sizeof(s.stat_3a1));
}
inline void store(const s3k_starpost::StarPostPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.velocity_x, sizeof(s.velocity_x));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x390), &s.stat_390, sizeof(s.stat_390));
    std::memcpy(e + host(0x394), &s.stat_394, sizeof(s.stat_394));
    std::memcpy(e + host(0x398), &s.stat_398, sizeof(s.stat_398));
    std::memcpy(e + host(0x39c), &s.stat_39c, sizeof(s.stat_39c));
    std::memcpy(e + host(0x39d), &s.stat_39d, sizeof(s.stat_39d));
    std::memcpy(e + host(0x39e), &s.stat_39e, sizeof(s.stat_39e));
    std::memcpy(e + host(0x39f), &s.stat_39f, sizeof(s.stat_39f));
    std::memcpy(e + host(0x3a0), &s.stat_3a0, sizeof(s.stat_3a0));
    std::memcpy(e + host(0x3a1), &s.stat_3a1, sizeof(s.stat_3a1));
}

// s3k_animals::AnimalEntity: 22 fields at their entity offsets.
// Not in the entity (filled by the caller): hitbox.
inline void load(s3k_animals::AnimalEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.parent, e + host(0x38), sizeof(s.parent));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.collision_layers, e + host(0x58), sizeof(s.collision_layers));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
    std::memcpy(&s.type, e + host(0x74), sizeof(s.type));
    std::memcpy(&s.behaviour, e + host(0x78), sizeof(s.behaviour));
    std::memcpy(&s.frame_id, e + host(0x88), sizeof(s.frame_id));
    std::memcpy(&s.offset_x, e + host(0xa8), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0xac), sizeof(s.offset_y));
}
inline void store(const s3k_animals::AnimalEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x38), &s.parent, sizeof(s.parent));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x58), &s.collision_layers, sizeof(s.collision_layers));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x74), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x78), &s.behaviour, sizeof(s.behaviour));
    std::memcpy(e + host(0x88), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0xa8), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0xac), &s.offset_y, sizeof(s.offset_y));
}

// s3k_score_bonus::ScoreBonusEntity: 8 fields at their entity offsets.
inline void load(s3k_score_bonus::ScoreBonusEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.timer, e + host(0x60), sizeof(s.timer));
}
inline void store(const s3k_score_bonus::ScoreBonusEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.timer, sizeof(s.timer));
}

// s3k_cyclone::CycloneEntity: 25 fields at their entity offsets.
inline void load(s3k_cyclone::CycloneEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.turn, e + host(0x70));
    std::memcpy(&s.field_80, e + host(0x80), sizeof(s.field_80));
    std::memcpy(&s.timer, e + host(0x84), sizeof(s.timer));
    std::memcpy(&s.facing, e + host(0x88), sizeof(s.facing));
    std::memcpy(&s.moving, e + host(0x8c), sizeof(s.moving));
    std::memcpy(&s.dust, e + host(0x90), sizeof(s.dust));
    std::memcpy(&s.accel, e + host(0x94), sizeof(s.accel));
    std::memcpy(&s.top_speed, e + host(0x98), sizeof(s.top_speed));
    std::memcpy(&s.start_x, e + host(0x9c), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xa0), sizeof(s.start_y));
    std::memcpy(&s.start_dir, e + host(0xa4), sizeof(s.start_dir));
}
inline void store(const s3k_cyclone::CycloneEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.turn, e + host(0x70));
    std::memcpy(e + host(0x80), &s.field_80, sizeof(s.field_80));
    std::memcpy(e + host(0x84), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x88), &s.facing, sizeof(s.facing));
    std::memcpy(e + host(0x8c), &s.moving, sizeof(s.moving));
    std::memcpy(e + host(0x90), &s.dust, sizeof(s.dust));
    std::memcpy(e + host(0x94), &s.accel, sizeof(s.accel));
    std::memcpy(e + host(0x98), &s.top_speed, sizeof(s.top_speed));
    std::memcpy(e + host(0x9c), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xa0), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xa4), &s.start_dir, sizeof(s.start_dir));
}

// s3k_tulippon::TulipponEntity: 14 fields at their entity offsets.
inline void load(s3k_tulippon::TulipponEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.interaction, e + host(0x4c), sizeof(s.interaction));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
}
inline void store(const s3k_tulippon::TulipponEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x4c), &s.interaction, sizeof(s.interaction));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
}

// s3k_saruder::SaruderEntity: 29 fields at their entity offsets.
// Not in the entity (filled by the caller): arm_state[4], angle[4], arm_dir[4], delay[4].
inline void load(s3k_saruder::SaruderEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.link, e + host(0x38), sizeof(s.link));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
    std::memcpy(&s.done, e + host(0x74), sizeof(s.done));
    std::memcpy(&s.target, e + host(0x78), sizeof(s.target));
    std::memcpy(&s.arm, e + host(0xf0), sizeof(s.arm));
    std::memcpy(&s.start_x, e + host(0xf4), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xf8), sizeof(s.start_y));
    std::memcpy(&s.start_dir, e + host(0xfc), sizeof(s.start_dir));
    std::memcpy(&s.hands_y, e + host(0x100), sizeof(s.hands_y));
    std::memcpy(&s.moves, e + host(0x104), sizeof(s.moves));
    std::memcpy(&s.nummoves, e + host(0x108), sizeof(s.nummoves));
    std::memcpy(&s.throw_state, e + host(0x10c), sizeof(s.throw_state));
    std::memcpy(&s.speed, e + host(0x110), sizeof(s.speed));
    std::memcpy(&s.body_frame, e + host(0x120), sizeof(s.body_frame));
    std::memcpy(&s.field_158, e + host(0x158), sizeof(s.field_158));
}
inline void store(const s3k_saruder::SaruderEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x38), &s.link, sizeof(s.link));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x74), &s.done, sizeof(s.done));
    std::memcpy(e + host(0x78), &s.target, sizeof(s.target));
    std::memcpy(e + host(0xf0), &s.arm, sizeof(s.arm));
    std::memcpy(e + host(0xf4), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xf8), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xfc), &s.start_dir, sizeof(s.start_dir));
    std::memcpy(e + host(0x100), &s.hands_y, sizeof(s.hands_y));
    std::memcpy(e + host(0x104), &s.moves, sizeof(s.moves));
    std::memcpy(e + host(0x108), &s.nummoves, sizeof(s.nummoves));
    std::memcpy(e + host(0x10c), &s.throw_state, sizeof(s.throw_state));
    std::memcpy(e + host(0x110), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0x120), &s.body_frame, sizeof(s.body_frame));
    std::memcpy(e + host(0x158), &s.field_158, sizeof(s.field_158));
}

// s3k_saruder::SaruderDebris: 7 fields at their entity offsets.
inline void load(s3k_saruder::SaruderDebris& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.link, e + host(0x38), sizeof(s.link));
    std::memcpy(&s.permanent, e + host(0x44), sizeof(s.permanent));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0x60));
}
inline void store(const s3k_saruder::SaruderDebris& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x38), &s.link, sizeof(s.link));
    std::memcpy(e + host(0x44), &s.permanent, sizeof(s.permanent));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0x60));
}

// s3k_platform::PlatformEntity: 47 fields at their entity offsets.
// Not in the entity (filled by the caller): hitbox.
inline void load(s3k_platform::PlatformEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.field_38, e + host(0x38), sizeof(s.field_38));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.collide, e + host(0x70));
    std::memcpy(&s.type, e + host(0x80), sizeof(s.type));
    std::memcpy(&s.amplitude_x, e + host(0x84), sizeof(s.amplitude_x));
    std::memcpy(&s.amplitude_y, e + host(0x88), sizeof(s.amplitude_y));
    std::memcpy(&s.speed, e + host(0x8c), sizeof(s.speed));
    std::memcpy(&s.has_tension, e + host(0x90), sizeof(s.has_tension));
    std::memcpy(&s.frame_id, e + host(0x94), sizeof(s.frame_id));
    std::memcpy(&s.collision, e + host(0x95), sizeof(s.collision));
    std::memcpy(&s.tile_origin_x, e + host(0x98), sizeof(s.tile_origin_x));
    std::memcpy(&s.tile_origin_y, e + host(0x9c), sizeof(s.tile_origin_y));
    std::memcpy(&s.center_x, e + host(0xa0), sizeof(s.center_x));
    std::memcpy(&s.center_y, e + host(0xa4), sizeof(s.center_y));
    std::memcpy(&s.draw_x, e + host(0xa8), sizeof(s.draw_x));
    std::memcpy(&s.draw_y, e + host(0xac), sizeof(s.draw_y));
    std::memcpy(&s.offset_x, e + host(0xb0), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0xb4), sizeof(s.offset_y));
    std::memcpy(&s.stood, e + host(0xb8), sizeof(s.stood));
    std::memcpy(&s.timer, e + host(0xbc), sizeof(s.timer));
    std::memcpy(&s.stood_angle, e + host(0xc0), sizeof(s.stood_angle));
    std::memcpy(&s.stood_players, e + host(0xc4), sizeof(s.stood_players));
    std::memcpy(&s.push_l, e + host(0xc5), sizeof(s.push_l));
    std::memcpy(&s.push_r, e + host(0xc6), sizeof(s.push_r));
    std::memcpy(&s.anim_frame, e + host(0xd8), sizeof(s.anim_frame));
    std::memcpy(&s.anim_speed, e + host(0xe0), sizeof(s.anim_speed));
    std::memcpy(&s.anim_duration, e + host(0xe4), sizeof(s.anim_duration));
    std::memcpy(&s.anim_count, e + host(0xe6), sizeof(s.anim_count));
    std::memcpy(&s.anim_loop, e + host(0xe8), sizeof(s.anim_loop));
    std::memcpy(&s.child_count, e + host(0xf0), sizeof(s.child_count));
    std::memcpy(&s.chain_dir, e + host(0xf4), sizeof(s.chain_dir));
}
inline void store(const s3k_platform::PlatformEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x38), &s.field_38, sizeof(s.field_38));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.collide, e + host(0x70));
    std::memcpy(e + host(0x80), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x84), &s.amplitude_x, sizeof(s.amplitude_x));
    std::memcpy(e + host(0x88), &s.amplitude_y, sizeof(s.amplitude_y));
    std::memcpy(e + host(0x8c), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0x90), &s.has_tension, sizeof(s.has_tension));
    std::memcpy(e + host(0x94), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x95), &s.collision, sizeof(s.collision));
    std::memcpy(e + host(0x98), &s.tile_origin_x, sizeof(s.tile_origin_x));
    std::memcpy(e + host(0x9c), &s.tile_origin_y, sizeof(s.tile_origin_y));
    std::memcpy(e + host(0xa0), &s.center_x, sizeof(s.center_x));
    std::memcpy(e + host(0xa4), &s.center_y, sizeof(s.center_y));
    std::memcpy(e + host(0xa8), &s.draw_x, sizeof(s.draw_x));
    std::memcpy(e + host(0xac), &s.draw_y, sizeof(s.draw_y));
    std::memcpy(e + host(0xb0), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0xb4), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0xb8), &s.stood, sizeof(s.stood));
    std::memcpy(e + host(0xbc), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xc0), &s.stood_angle, sizeof(s.stood_angle));
    std::memcpy(e + host(0xc4), &s.stood_players, sizeof(s.stood_players));
    std::memcpy(e + host(0xc5), &s.push_l, sizeof(s.push_l));
    std::memcpy(e + host(0xc6), &s.push_r, sizeof(s.push_r));
    std::memcpy(e + host(0xd8), &s.anim_frame, sizeof(s.anim_frame));
    std::memcpy(e + host(0xe0), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0xe4), &s.anim_duration, sizeof(s.anim_duration));
    std::memcpy(e + host(0xe6), &s.anim_count, sizeof(s.anim_count));
    std::memcpy(e + host(0xe8), &s.anim_loop, sizeof(s.anim_loop));
    std::memcpy(e + host(0xf0), &s.child_count, sizeof(s.child_count));
    std::memcpy(e + host(0xf4), &s.chain_dir, sizeof(s.chain_dir));
}

// s3k_platform::ChildEntity: 13 fields at their entity offsets.
inline void load(s3k_platform::ChildEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_x, e + host(0x10), sizeof(s.scale_x));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.class_id, e + host(0x3e), sizeof(s.class_id));
    std::memcpy(&s.tile_collisions, e + host(0x48), sizeof(s.tile_collisions));
    std::memcpy(&s.field_78, e + host(0x78), sizeof(s.field_78));
    std::memcpy(&s.field_7c, e + host(0x7c), sizeof(s.field_7c));
    std::memcpy(&s.field_8c, e + host(0x8c), sizeof(s.field_8c));
    std::memcpy(&s.center_x, e + host(0xa0), sizeof(s.center_x));
    std::memcpy(&s.center_y, e + host(0xa4), sizeof(s.center_y));
}
inline void store(const s3k_platform::ChildEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x10), &s.scale_x, sizeof(s.scale_x));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x3e), &s.class_id, sizeof(s.class_id));
    std::memcpy(e + host(0x48), &s.tile_collisions, sizeof(s.tile_collisions));
    std::memcpy(e + host(0x78), &s.field_78, sizeof(s.field_78));
    std::memcpy(e + host(0x7c), &s.field_7c, sizeof(s.field_7c));
    std::memcpy(e + host(0x8c), &s.field_8c, sizeof(s.field_8c));
    std::memcpy(e + host(0xa0), &s.center_x, sizeof(s.center_x));
    std::memcpy(e + host(0xa4), &s.center_y, sizeof(s.center_y));
}

// s3k_platform::PlatformPlayer: 19 fields at their entity offsets.
inline void load(s3k_platform::PlatformPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.field_e8, e + host(0xe8), sizeof(s.field_e8));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.field_1cc, e + host(0x1cc), sizeof(s.field_1cc));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.pushed_x, e + host(0x218), sizeof(s.pushed_x));
    std::memcpy(&s.pushed_y, e + host(0x21c), sizeof(s.pushed_y));
    std::memcpy(&s.push_speed, e + host(0x224), sizeof(s.push_speed));
    std::memcpy(&s.left, e + host(0x2b0), sizeof(s.left));
    std::memcpy(&s.right, e + host(0x2b4), sizeof(s.right));
    std::memcpy(&s.jump_press, e + host(0x2b8), sizeof(s.jump_press));
}
inline void store(const s3k_platform::PlatformPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0xe8), &s.field_e8, sizeof(s.field_e8));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1cc), &s.field_1cc, sizeof(s.field_1cc));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x218), &s.pushed_x, sizeof(s.pushed_x));
    std::memcpy(e + host(0x21c), &s.pushed_y, sizeof(s.pushed_y));
    std::memcpy(e + host(0x224), &s.push_speed, sizeof(s.push_speed));
    std::memcpy(e + host(0x2b0), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x2b4), &s.right, sizeof(s.right));
    std::memcpy(e + host(0x2b8), &s.jump_press, sizeof(s.jump_press));
}

// s3k_collapsing_platform::CollapsingEntity: 27 fields at their entity offsets.
// Not in the entity (filled by the caller): tiles[kMaxTiles], hitbox.
inline void load(s3k_collapsing_platform::CollapsingEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.size_x, e + host(0x70), sizeof(s.size_x));
    std::memcpy(&s.size_y, e + host(0x74), sizeof(s.size_y));
    std::memcpy(&s.respawn, e + host(0x78), sizeof(s.respawn));
    std::memcpy(&s.target_layer, e + host(0x7c), sizeof(s.target_layer));
    std::memcpy(&s.type, e + host(0x7e), sizeof(s.type));
    std::memcpy(&s.delay, e + host(0x80), sizeof(s.delay));
    std::memcpy(&s.event_only, e + host(0x84), sizeof(s.event_only));
    std::memcpy(&s.mighty_only, e + host(0x88), sizeof(s.mighty_only));
    std::memcpy(&s.button_tag, e + host(0x8c), sizeof(s.button_tag));
    std::memcpy(&s.shift, e + host(0x90), sizeof(s.shift));
    std::memcpy(&s.timer, e + host(0x98), sizeof(s.timer));
    std::memcpy(&s.stood_pos, e + host(0x2a4), sizeof(s.stood_pos));
    std::memcpy(&s.origin_x, e + host(0x2a8), sizeof(s.origin_x));
    std::memcpy(&s.origin_y, e + host(0x2ac), sizeof(s.origin_y));
    std::memcpy(&s.wrap_flag, e + host(0x2b0), sizeof(s.wrap_flag));
    std::memcpy(&s.setup_done, e + host(0x2b4), sizeof(s.setup_done));
    std::memcpy(&s.fall_factor, e + host(0x2d0), sizeof(s.fall_factor));
}
inline void store(const s3k_collapsing_platform::CollapsingEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.size_x, sizeof(s.size_x));
    std::memcpy(e + host(0x74), &s.size_y, sizeof(s.size_y));
    std::memcpy(e + host(0x78), &s.respawn, sizeof(s.respawn));
    std::memcpy(e + host(0x7c), &s.target_layer, sizeof(s.target_layer));
    std::memcpy(e + host(0x7e), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x80), &s.delay, sizeof(s.delay));
    std::memcpy(e + host(0x84), &s.event_only, sizeof(s.event_only));
    std::memcpy(e + host(0x88), &s.mighty_only, sizeof(s.mighty_only));
    std::memcpy(e + host(0x8c), &s.button_tag, sizeof(s.button_tag));
    std::memcpy(e + host(0x90), &s.shift, sizeof(s.shift));
    std::memcpy(e + host(0x98), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x2a4), &s.stood_pos, sizeof(s.stood_pos));
    std::memcpy(e + host(0x2a8), &s.origin_x, sizeof(s.origin_x));
    std::memcpy(e + host(0x2ac), &s.origin_y, sizeof(s.origin_y));
    std::memcpy(e + host(0x2b0), &s.wrap_flag, sizeof(s.wrap_flag));
    std::memcpy(e + host(0x2b4), &s.setup_done, sizeof(s.setup_done));
    std::memcpy(e + host(0x2d0), &s.fall_factor, sizeof(s.fall_factor));
}

// s3k_collapsing_platform::PieceEntity: 26 fields at their entity offsets.
inline void load(s3k_collapsing_platform::PieceEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.angle, e + host(0x28), sizeof(s.angle));
    std::memcpy(&s.rotation, e + host(0x30), sizeof(s.rotation));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw_state, e + host(0x70));
    std::memcpy(&s.size_x, e + host(0x8c), sizeof(s.size_x));
    std::memcpy(&s.size_y, e + host(0x90), sizeof(s.size_y));
    std::memcpy(&s.tile, e + host(0x98), sizeof(s.tile));
    std::memcpy(&s.layer, e + host(0x9a), sizeof(s.layer));
    std::memcpy(&s.timer, e + host(0x9c), sizeof(s.timer));
    std::memcpy(&s.tile_x, e + host(0xa0), sizeof(s.tile_x));
    std::memcpy(&s.tile_y, e + host(0xa4), sizeof(s.tile_y));
    std::memcpy(&s.spin, e + host(0xa8), sizeof(s.spin));
    std::memcpy(&s.gravity, e + host(0xac), sizeof(s.gravity));
    std::memcpy(&s.start_x, e + host(0xb8), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xbc), sizeof(s.start_y));
    std::memcpy(&s.wrap_flag, e + host(0xc0), sizeof(s.wrap_flag));
}
inline void store(const s3k_collapsing_platform::PieceEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x28), &s.angle, sizeof(s.angle));
    std::memcpy(e + host(0x30), &s.rotation, sizeof(s.rotation));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw_state, e + host(0x70));
    std::memcpy(e + host(0x8c), &s.size_x, sizeof(s.size_x));
    std::memcpy(e + host(0x90), &s.size_y, sizeof(s.size_y));
    std::memcpy(e + host(0x98), &s.tile, sizeof(s.tile));
    std::memcpy(e + host(0x9a), &s.layer, sizeof(s.layer));
    std::memcpy(e + host(0x9c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0xa0), &s.tile_x, sizeof(s.tile_x));
    std::memcpy(e + host(0xa4), &s.tile_y, sizeof(s.tile_y));
    std::memcpy(e + host(0xa8), &s.spin, sizeof(s.spin));
    std::memcpy(e + host(0xac), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0xb8), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xbc), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xc0), &s.wrap_flag, sizeof(s.wrap_flag));
}

// s3k_collapsing_platform::CollapsingPlayer: 7 fields at their entity offsets.
inline void load(s3k_collapsing_platform::CollapsingPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.state, e + host(0xf0), sizeof(s.state));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
}
inline void store(const s3k_collapsing_platform::CollapsingPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0xf0), &s.state, sizeof(s.state));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
}

// s3k_breakable_wall::WallEntity: 28 fields at their entity offsets.
// Not in the entity (filled by the caller): hitbox.
inline void load(s3k_breakable_wall::WallEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.update_range_x, e + host(0x20), sizeof(s.update_range_x));
    std::memcpy(&s.update_range_y, e + host(0x24), sizeof(s.update_range_y));
    std::memcpy(&s.layers_broken, e + host(0x38), sizeof(s.layers_broken));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw_state, e + host(0x70));
    std::memcpy(&s.type, e + host(0x80), sizeof(s.type));
    std::memcpy(&s.only_knux, e + host(0x84), sizeof(s.only_knux));
    std::memcpy(&s.only_mighty, e + host(0x88), sizeof(s.only_mighty));
    std::memcpy(&s.size_x, e + host(0x8c), sizeof(s.size_x));
    std::memcpy(&s.size_y, e + host(0x90), sizeof(s.size_y));
    std::memcpy(&s.no_hammer, e + host(0x94), sizeof(s.no_hammer));
    std::memcpy(&s.layer, e + host(0x9a), sizeof(s.layer));
    std::memcpy(&s.gravity, e + host(0xac), sizeof(s.gravity));
    std::memcpy(&s.start_x, e + host(0xb8), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xbc), sizeof(s.start_y));
    std::memcpy(&s.wrap_flag, e + host(0xc0), sizeof(s.wrap_flag));
    std::memcpy(&s.layer_group, e + host(0xc4), sizeof(s.layer_group));
    std::memcpy(&s.reverse_x, e + host(0xc8), sizeof(s.reverse_x));
    std::memcpy(&s.reverse_y, e + host(0xcc), sizeof(s.reverse_y));
    std::memcpy(&s.repeat, e + host(0xd0), sizeof(s.repeat));
    std::memcpy(&s.top_offset, e + host(0xd1), sizeof(s.top_offset));
}
inline void store(const s3k_breakable_wall::WallEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x20), &s.update_range_x, sizeof(s.update_range_x));
    std::memcpy(e + host(0x24), &s.update_range_y, sizeof(s.update_range_y));
    std::memcpy(e + host(0x38), &s.layers_broken, sizeof(s.layers_broken));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw_state, e + host(0x70));
    std::memcpy(e + host(0x80), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x84), &s.only_knux, sizeof(s.only_knux));
    std::memcpy(e + host(0x88), &s.only_mighty, sizeof(s.only_mighty));
    std::memcpy(e + host(0x8c), &s.size_x, sizeof(s.size_x));
    std::memcpy(e + host(0x90), &s.size_y, sizeof(s.size_y));
    std::memcpy(e + host(0x94), &s.no_hammer, sizeof(s.no_hammer));
    std::memcpy(e + host(0x9a), &s.layer, sizeof(s.layer));
    std::memcpy(e + host(0xac), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0xb8), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xbc), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xc0), &s.wrap_flag, sizeof(s.wrap_flag));
    std::memcpy(e + host(0xc4), &s.layer_group, sizeof(s.layer_group));
    std::memcpy(e + host(0xc8), &s.reverse_x, sizeof(s.reverse_x));
    std::memcpy(e + host(0xcc), &s.reverse_y, sizeof(s.reverse_y));
    std::memcpy(e + host(0xd0), &s.repeat, sizeof(s.repeat));
    std::memcpy(e + host(0xd1), &s.top_offset, sizeof(s.top_offset));
}

// s3k_breakable_wall::WallPlayer: 24 fields at their entity offsets.
inline void load(s3k_breakable_wall::WallPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.collision_plane, e + host(0x59), sizeof(s.collision_plane));
    std::memcpy(&s.collision_mode, e + host(0x5a), sizeof(s.collision_mode));
    std::memcpy(&s.shield, e + host(0xe8), sizeof(s.shield));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.state_100, e + host(0x100));
    detail::load_slot(s.state_110, e + host(0x110));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.field_1d8, e + host(0x1d8), sizeof(s.field_1d8));
    std::memcpy(&s.field_1e0, e + host(0x1e0), sizeof(s.field_1e0));
    std::memcpy(&s.super_state, e + host(0x1f4), sizeof(s.super_state));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
    std::memcpy(&s.pushing, e + host(0x218), sizeof(s.pushing));
    std::memcpy(&s.jump_offset, e + host(0x214), sizeof(s.jump_offset));
    std::memcpy(&s.standing, e + host(0x21c), sizeof(s.standing));
    std::memcpy(&s.ability_speed, e + host(0x244), sizeof(s.ability_speed));
}
inline void store(const s3k_breakable_wall::WallPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x59), &s.collision_plane, sizeof(s.collision_plane));
    std::memcpy(e + host(0x5a), &s.collision_mode, sizeof(s.collision_mode));
    std::memcpy(e + host(0xe8), &s.shield, sizeof(s.shield));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.state_100, e + host(0x100));
    detail::store_slot(s.state_110, e + host(0x110));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1d8), &s.field_1d8, sizeof(s.field_1d8));
    std::memcpy(e + host(0x1e0), &s.field_1e0, sizeof(s.field_1e0));
    std::memcpy(e + host(0x1f4), &s.super_state, sizeof(s.super_state));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
    std::memcpy(e + host(0x218), &s.pushing, sizeof(s.pushing));
    std::memcpy(e + host(0x214), &s.jump_offset, sizeof(s.jump_offset));
    std::memcpy(e + host(0x21c), &s.standing, sizeof(s.standing));
    std::memcpy(e + host(0x244), &s.ability_speed, sizeof(s.ability_speed));
}

// s3k_player_badnik::BossPlayer: 11 fields at their entity offsets.
// Not in the entity (filled by the caller): state.
inline void load(s3k_player_badnik::BossPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vx, e + host(0x18), sizeof(s.vx));
    std::memcpy(&s.vy, e + host(0x1c), sizeof(s.vy));
    std::memcpy(&s.ground_vel, e + host(0x34), sizeof(s.ground_vel));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
    std::memcpy(&s.ani_frames, e + host(0x190), sizeof(s.ani_frames));
    std::memcpy(&s.character_id, e + host(0x1a8), sizeof(s.character_id));
    std::memcpy(&s.invincible_timer, e + host(0x1c4), sizeof(s.invincible_timer));
    std::memcpy(&s.blink_timer, e + host(0x1cc), sizeof(s.blink_timer));
    std::memcpy(&s.hyper, e + host(0x3a4), sizeof(s.hyper));
}
inline void store(const s3k_player_badnik::BossPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vx, sizeof(s.vx));
    std::memcpy(e + host(0x1c), &s.vy, sizeof(s.vy));
    std::memcpy(e + host(0x34), &s.ground_vel, sizeof(s.ground_vel));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0x190), &s.ani_frames, sizeof(s.ani_frames));
    std::memcpy(e + host(0x1a8), &s.character_id, sizeof(s.character_id));
    std::memcpy(e + host(0x1c4), &s.invincible_timer, sizeof(s.invincible_timer));
    std::memcpy(e + host(0x1cc), &s.blink_timer, sizeof(s.blink_timer));
    std::memcpy(e + host(0x3a4), &s.hyper, sizeof(s.hyper));
}

// s3k_fire_breath::FireBreath: 43 fields at their entity offsets.
inline void load(s3k_fire_breath::FireBreath& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.field_5b, e + host(0x5b), sizeof(s.field_5b));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.on_screen, e + host(0x5e), sizeof(s.on_screen));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x90), sizeof(s.timer));
    std::memcpy(&s.defeated, e + host(0x94), sizeof(s.defeated));
    std::memcpy(&s.left, e + host(0x98), sizeof(s.left));
    std::memcpy(&s.top, e + host(0x9c), sizeof(s.top));
    std::memcpy(&s.right, e + host(0xa0), sizeof(s.right));
    std::memcpy(&s.target_y, e + host(0xa4), sizeof(s.target_y));
    std::memcpy(&s.speed, e + host(0xa8), sizeof(s.speed));
    std::memcpy(&s.health, e + host(0xac), sizeof(s.health));
    std::memcpy(&s.hit_timer, e + host(0xb0), sizeof(s.hit_timer));
    std::memcpy(&s.bob_down, e + host(0xc4), sizeof(s.bob_down));
    std::memcpy(&s.bob_max, e + host(0xc8), sizeof(s.bob_max));
    std::memcpy(&s.bob_accel, e + host(0xcc), sizeof(s.bob_accel));
    std::memcpy(&s.bobs, e + host(0xd1), sizeof(s.bobs));
    std::memcpy(&s.mode, e + host(0xd4), sizeof(s.mode));
    std::memcpy(&s.h0_x, e + host(0xd8), sizeof(s.h0_x));
    std::memcpy(&s.h0_y, e + host(0xdc), sizeof(s.h0_y));
    std::memcpy(&s.h0_frame, e + host(0xe0), sizeof(s.h0_frame));
    std::memcpy(&s.h0_timer, e + host(0xe4), sizeof(s.h0_timer));
    detail::load_slot(s.h0_state, e + host(0xe8));
    std::memcpy(&s.h1_x, e + host(0xf8), sizeof(s.h1_x));
    std::memcpy(&s.h1_y, e + host(0xfc), sizeof(s.h1_y));
    std::memcpy(&s.h1_frame, e + host(0x100), sizeof(s.h1_frame));
    std::memcpy(&s.h1_timer, e + host(0x104), sizeof(s.h1_timer));
    detail::load_slot(s.h1_state, e + host(0x108));
    std::memcpy(&s.h2_x, e + host(0x118), sizeof(s.h2_x));
    std::memcpy(&s.h2_y, e + host(0x11c), sizeof(s.h2_y));
    std::memcpy(&s.h2_frame, e + host(0x120), sizeof(s.h2_frame));
    std::memcpy(&s.h2_timer, e + host(0x124), sizeof(s.h2_timer));
    detail::load_slot(s.h2_state, e + host(0x128));
    std::memcpy(&s.hatch, e + host(0x138), sizeof(s.hatch));
}
inline void store(const s3k_fire_breath::FireBreath& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.field_5b, sizeof(s.field_5b));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x5e), &s.on_screen, sizeof(s.on_screen));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x90), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x94), &s.defeated, sizeof(s.defeated));
    std::memcpy(e + host(0x98), &s.left, sizeof(s.left));
    std::memcpy(e + host(0x9c), &s.top, sizeof(s.top));
    std::memcpy(e + host(0xa0), &s.right, sizeof(s.right));
    std::memcpy(e + host(0xa4), &s.target_y, sizeof(s.target_y));
    std::memcpy(e + host(0xa8), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0xac), &s.health, sizeof(s.health));
    std::memcpy(e + host(0xb0), &s.hit_timer, sizeof(s.hit_timer));
    std::memcpy(e + host(0xc4), &s.bob_down, sizeof(s.bob_down));
    std::memcpy(e + host(0xc8), &s.bob_max, sizeof(s.bob_max));
    std::memcpy(e + host(0xcc), &s.bob_accel, sizeof(s.bob_accel));
    std::memcpy(e + host(0xd1), &s.bobs, sizeof(s.bobs));
    std::memcpy(e + host(0xd4), &s.mode, sizeof(s.mode));
    std::memcpy(e + host(0xd8), &s.h0_x, sizeof(s.h0_x));
    std::memcpy(e + host(0xdc), &s.h0_y, sizeof(s.h0_y));
    std::memcpy(e + host(0xe0), &s.h0_frame, sizeof(s.h0_frame));
    std::memcpy(e + host(0xe4), &s.h0_timer, sizeof(s.h0_timer));
    detail::store_slot(s.h0_state, e + host(0xe8));
    std::memcpy(e + host(0xf8), &s.h1_x, sizeof(s.h1_x));
    std::memcpy(e + host(0xfc), &s.h1_y, sizeof(s.h1_y));
    std::memcpy(e + host(0x100), &s.h1_frame, sizeof(s.h1_frame));
    std::memcpy(e + host(0x104), &s.h1_timer, sizeof(s.h1_timer));
    detail::store_slot(s.h1_state, e + host(0x108));
    std::memcpy(e + host(0x118), &s.h2_x, sizeof(s.h2_x));
    std::memcpy(e + host(0x11c), &s.h2_y, sizeof(s.h2_y));
    std::memcpy(e + host(0x120), &s.h2_frame, sizeof(s.h2_frame));
    std::memcpy(e + host(0x124), &s.h2_timer, sizeof(s.h2_timer));
    detail::store_slot(s.h2_state, e + host(0x128));
    std::memcpy(e + host(0x138), &s.hatch, sizeof(s.hatch));
}

// s3k_fire_breath::Piece: 21 fields at their entity offsets.
inline void load(s3k_fire_breath::Piece& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.mode, e + host(0x28), sizeof(s.mode));
    std::memcpy(&s.owner, e + host(0x38), sizeof(s.owner));
    std::memcpy(&s.field_44, e + host(0x44), sizeof(s.field_44));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.frame, e + host(0x78), sizeof(s.frame));
    std::memcpy(&s.frame_count, e + host(0x86), sizeof(s.frame_count));
    std::memcpy(&s.gravity, e + host(0xf4), sizeof(s.gravity));
    std::memcpy(&s.blink, e + host(0xf8), sizeof(s.blink));
    std::memcpy(&s.field_fc, e + host(0xfc), sizeof(s.field_fc));
    std::memcpy(&s.delay, e + host(0x10c), sizeof(s.delay));
    std::memcpy(&s.kind, e + host(0x114), sizeof(s.kind));
    std::memcpy(&s.off_x, e + host(0x118), sizeof(s.off_x));
    std::memcpy(&s.off_y, e + host(0x11c), sizeof(s.off_y));
    std::memcpy(&s.parent, e + host(0x128), sizeof(s.parent));
}
inline void store(const s3k_fire_breath::Piece& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x28), &s.mode, sizeof(s.mode));
    std::memcpy(e + host(0x38), &s.owner, sizeof(s.owner));
    std::memcpy(e + host(0x44), &s.field_44, sizeof(s.field_44));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x78), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0x86), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0xf4), &s.gravity, sizeof(s.gravity));
    std::memcpy(e + host(0xf8), &s.blink, sizeof(s.blink));
    std::memcpy(e + host(0xfc), &s.field_fc, sizeof(s.field_fc));
    std::memcpy(e + host(0x10c), &s.delay, sizeof(s.delay));
    std::memcpy(e + host(0x114), &s.kind, sizeof(s.kind));
    std::memcpy(e + host(0x118), &s.off_x, sizeof(s.off_x));
    std::memcpy(e + host(0x11c), &s.off_y, sizeof(s.off_y));
    std::memcpy(e + host(0x128), &s.parent, sizeof(s.parent));
}

// s3k_fire_breath::Spawner: 8 fields at their entity offsets.
inline void load(s3k_fire_breath::Spawner& s, const std::uint8_t* e) {
    std::memcpy(&s.field_44, e + host(0x44), sizeof(s.field_44));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.spawn_type, e + host(0x85), sizeof(s.spawn_type));
    std::memcpy(&s.parent, e + host(0x88), sizeof(s.parent));
    std::memcpy(&s.range_x, e + host(0x92), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x96), sizeof(s.range_y));
    std::memcpy(&s.interval, e + host(0xa8), sizeof(s.interval));
    std::memcpy(&s.frames, e + host(0xaa), sizeof(s.frames));
}
inline void store(const s3k_fire_breath::Spawner& s, std::uint8_t* e) {
    std::memcpy(e + host(0x44), &s.field_44, sizeof(s.field_44));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x85), &s.spawn_type, sizeof(s.spawn_type));
    std::memcpy(e + host(0x88), &s.parent, sizeof(s.parent));
    std::memcpy(e + host(0x92), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x96), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0xa8), &s.interval, sizeof(s.interval));
    std::memcpy(e + host(0xaa), &s.frames, sizeof(s.frames));
}

// s3k_fire_breath::Marker: 1 fields at their entity offsets.
inline void load(s3k_fire_breath::Marker& s, const std::uint8_t* e) {
    std::memcpy(&s.parameter, e + host(0x1a0), sizeof(s.parameter));
}
inline void store(const s3k_fire_breath::Marker& s, std::uint8_t* e) {
    std::memcpy(e + host(0x1a0), &s.parameter, sizeof(s.parameter));
}

// s3k_fire_breath::Player: 1 fields at their entity offsets.
inline void load(s3k_fire_breath::Player& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
}
inline void store(const s3k_fire_breath::Player& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
}

// s3k_signpost::SignPost: 29 fields at their entity offsets.
inline void load(s3k_signpost::SignPost& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.scale_y, e + host(0x14), sizeof(s.scale_y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.landed, e + host(0x38), sizeof(s.landed));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.type, e + host(0x70), sizeof(s.type));
    std::memcpy(&s.size_x, e + host(0x74), sizeof(s.size_x));
    std::memcpy(&s.size_y, e + host(0x78), sizeof(s.size_y));
    std::memcpy(&s.offset_x, e + host(0x7c), sizeof(s.offset_x));
    std::memcpy(&s.offset_y, e + host(0x80), sizeof(s.offset_y));
    std::memcpy(&s.extend_top, e + host(0x84), sizeof(s.extend_top));
    std::memcpy(&s.extend_bottom, e + host(0x88), sizeof(s.extend_bottom));
    std::memcpy(&s.timer, e + host(0x8c), sizeof(s.timer));
    std::memcpy(&s.spins, e + host(0x94), sizeof(s.spins));
    std::memcpy(&s.spin_accel, e + host(0x98), sizeof(s.spin_accel));
    std::memcpy(&s.spin_speed, e + host(0x9c), sizeof(s.spin_speed));
    std::memcpy(&s.sparkle, e + host(0xa0), sizeof(s.sparkle));
    std::memcpy(&s.boxes, e + host(0xa4), sizeof(s.boxes));
    std::memcpy(&s.plate_frame, e + host(0xd0), sizeof(s.plate_frame));
    std::memcpy(&s.plate_speed, e + host(0xd8), sizeof(s.plate_speed));
    std::memcpy(&s.debug, e + host(0x16c), sizeof(s.debug));
}
inline void store(const s3k_signpost::SignPost& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x14), &s.scale_y, sizeof(s.scale_y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x38), &s.landed, sizeof(s.landed));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x74), &s.size_x, sizeof(s.size_x));
    std::memcpy(e + host(0x78), &s.size_y, sizeof(s.size_y));
    std::memcpy(e + host(0x7c), &s.offset_x, sizeof(s.offset_x));
    std::memcpy(e + host(0x80), &s.offset_y, sizeof(s.offset_y));
    std::memcpy(e + host(0x84), &s.extend_top, sizeof(s.extend_top));
    std::memcpy(e + host(0x88), &s.extend_bottom, sizeof(s.extend_bottom));
    std::memcpy(e + host(0x8c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x94), &s.spins, sizeof(s.spins));
    std::memcpy(e + host(0x98), &s.spin_accel, sizeof(s.spin_accel));
    std::memcpy(e + host(0x9c), &s.spin_speed, sizeof(s.spin_speed));
    std::memcpy(e + host(0xa0), &s.sparkle, sizeof(s.sparkle));
    std::memcpy(e + host(0xa4), &s.boxes, sizeof(s.boxes));
    std::memcpy(e + host(0xd0), &s.plate_frame, sizeof(s.plate_frame));
    std::memcpy(e + host(0xd8), &s.plate_speed, sizeof(s.plate_speed));
    std::memcpy(e + host(0x16c), &s.debug, sizeof(s.debug));
}

// s3k_signpost::SignPlayer: 4 fields at their entity offsets.
inline void load(s3k_signpost::SignPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.animation, e + host(0x144), sizeof(s.animation));
}
inline void store(const s3k_signpost::SignPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x144), &s.animation, sizeof(s.animation));
}

// s3k_signpost::SparkleRing: 18 fields at their entity offsets.
inline void load(s3k_signpost::SparkleRing& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.timer, e + host(0x8c), sizeof(s.timer));
    std::memcpy(&s.last_frame, e + host(0x90), sizeof(s.last_frame));
    std::memcpy(&s.sign_group, e + host(0x94), sizeof(s.sign_group));
    std::memcpy(&s.home_x, e + host(0xb0), sizeof(s.home_x));
    std::memcpy(&s.home_x2, e + host(0xb4), sizeof(s.home_x2));
    std::memcpy(&s.animation, e + host(0xc4), sizeof(s.animation));
    std::memcpy(&s.speed, e + host(0xc8), sizeof(s.speed));
    std::memcpy(&s.frame_count, e + host(0xce), sizeof(s.frame_count));
}
inline void store(const s3k_signpost::SparkleRing& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0x8c), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x90), &s.last_frame, sizeof(s.last_frame));
    std::memcpy(e + host(0x94), &s.sign_group, sizeof(s.sign_group));
    std::memcpy(e + host(0xb0), &s.home_x, sizeof(s.home_x));
    std::memcpy(e + host(0xb4), &s.home_x2, sizeof(s.home_x2));
    std::memcpy(e + host(0xc4), &s.animation, sizeof(s.animation));
    std::memcpy(e + host(0xc8), &s.speed, sizeof(s.speed));
    std::memcpy(e + host(0xce), &s.frame_count, sizeof(s.frame_count));
}

// s3k_signpost::SignItemBox: 5 fields at their entity offsets.
inline void load(s3k_signpost::SignItemBox& s, const std::uint8_t* e) {
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.is_falling, e + host(0x94), sizeof(s.is_falling));
    std::memcpy(&s.hidden, e + host(0x9c), sizeof(s.hidden));
}
inline void store(const s3k_signpost::SignItemBox& s, std::uint8_t* e) {
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x94), &s.is_falling, sizeof(s.is_falling));
    std::memcpy(e + host(0x9c), &s.hidden, sizeof(s.hidden));
}

// s3k_act_clear::ActClear: 34 fields at their entity offsets.
inline void load(s3k_act_clear::ActClear& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
    std::memcpy(&s.recover_timer, e + host(0x74), sizeof(s.recover_timer));
    std::memcpy(&s.time_bonus, e + host(0x78), sizeof(s.time_bonus));
    std::memcpy(&s.ring_bonus, e + host(0x7c), sizeof(s.ring_bonus));
    std::memcpy(&s.cool_bonus, e + host(0x80), sizeof(s.cool_bonus));
    std::memcpy(&s.total, e + host(0x84), sizeof(s.total));
    std::memcpy(&s.field_8c, e + host(0x8c), sizeof(s.field_8c));
    std::memcpy(&s.show_cool, e + host(0x92), sizeof(s.show_cool));
    std::memcpy(&s.name_x, e + host(0x94), sizeof(s.name_x));
    std::memcpy(&s.name_y, e + host(0x98), sizeof(s.name_y));
    std::memcpy(&s.through_x, e + host(0x9c), sizeof(s.through_x));
    std::memcpy(&s.through_y, e + host(0xa0), sizeof(s.through_y));
    std::memcpy(&s.time_x, e + host(0xa4), sizeof(s.time_x));
    std::memcpy(&s.time_y, e + host(0xa8), sizeof(s.time_y));
    std::memcpy(&s.ring_x, e + host(0xac), sizeof(s.ring_x));
    std::memcpy(&s.ring_y, e + host(0xb0), sizeof(s.ring_y));
    std::memcpy(&s.cool_x, e + host(0xb4), sizeof(s.cool_x));
    std::memcpy(&s.cool_y, e + host(0xb8), sizeof(s.cool_y));
    std::memcpy(&s.total_x, e + host(0xbc), sizeof(s.total_x));
    std::memcpy(&s.total_y, e + host(0xc0), sizeof(s.total_y));
    std::memcpy(&s.player, e + host(0xc8), sizeof(s.player));
    std::memcpy(&s.line_frame, e + host(0xd8), sizeof(s.line_frame));
    std::memcpy(&s.line_animation, e + host(0xdc), sizeof(s.line_animation));
    std::memcpy(&s.digit_frame, e + host(0xf8), sizeof(s.digit_frame));
    std::memcpy(&s.name_frame, e + host(0x118), sizeof(s.name_frame));
    std::memcpy(&s.name_count, e + host(0x126), sizeof(s.name_count));
    std::memcpy(&s.through_frame, e + host(0x138), sizeof(s.through_frame));
    std::memcpy(&s.act_frame, e + host(0x158), sizeof(s.act_frame));
    std::memcpy(&s.icon, e + host(0x190), sizeof(s.icon));
    std::memcpy(&s.list_pos, e + host(0x194), sizeof(s.list_pos));
}
inline void store(const s3k_act_clear::ActClear& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x74), &s.recover_timer, sizeof(s.recover_timer));
    std::memcpy(e + host(0x78), &s.time_bonus, sizeof(s.time_bonus));
    std::memcpy(e + host(0x7c), &s.ring_bonus, sizeof(s.ring_bonus));
    std::memcpy(e + host(0x80), &s.cool_bonus, sizeof(s.cool_bonus));
    std::memcpy(e + host(0x84), &s.total, sizeof(s.total));
    std::memcpy(e + host(0x8c), &s.field_8c, sizeof(s.field_8c));
    std::memcpy(e + host(0x92), &s.show_cool, sizeof(s.show_cool));
    std::memcpy(e + host(0x94), &s.name_x, sizeof(s.name_x));
    std::memcpy(e + host(0x98), &s.name_y, sizeof(s.name_y));
    std::memcpy(e + host(0x9c), &s.through_x, sizeof(s.through_x));
    std::memcpy(e + host(0xa0), &s.through_y, sizeof(s.through_y));
    std::memcpy(e + host(0xa4), &s.time_x, sizeof(s.time_x));
    std::memcpy(e + host(0xa8), &s.time_y, sizeof(s.time_y));
    std::memcpy(e + host(0xac), &s.ring_x, sizeof(s.ring_x));
    std::memcpy(e + host(0xb0), &s.ring_y, sizeof(s.ring_y));
    std::memcpy(e + host(0xb4), &s.cool_x, sizeof(s.cool_x));
    std::memcpy(e + host(0xb8), &s.cool_y, sizeof(s.cool_y));
    std::memcpy(e + host(0xbc), &s.total_x, sizeof(s.total_x));
    std::memcpy(e + host(0xc0), &s.total_y, sizeof(s.total_y));
    std::memcpy(e + host(0xc8), &s.player, sizeof(s.player));
    std::memcpy(e + host(0xd8), &s.line_frame, sizeof(s.line_frame));
    std::memcpy(e + host(0xdc), &s.line_animation, sizeof(s.line_animation));
    std::memcpy(e + host(0xf8), &s.digit_frame, sizeof(s.digit_frame));
    std::memcpy(e + host(0x118), &s.name_frame, sizeof(s.name_frame));
    std::memcpy(e + host(0x126), &s.name_count, sizeof(s.name_count));
    std::memcpy(e + host(0x138), &s.through_frame, sizeof(s.through_frame));
    std::memcpy(e + host(0x158), &s.act_frame, sizeof(s.act_frame));
    std::memcpy(e + host(0x190), &s.icon, sizeof(s.icon));
    std::memcpy(e + host(0x194), &s.list_pos, sizeof(s.list_pos));
}

// s3k_act_clear::ClearPlayer: 13 fields at their entity offsets.
inline void load(s3k_act_clear::ClearPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.ground_speed, e + host(0x34), sizeof(s.ground_speed));
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    detail::load_slot(s.state, e + host(0xf0));
    detail::load_slot(s.slot_100, e + host(0x100));
    detail::load_slot(s.slot_110, e + host(0x110));
    std::memcpy(&s.anim_speed, e + host(0x148), sizeof(s.anim_speed));
    std::memcpy(&s.frames, e + host(0x190), sizeof(s.frames));
    std::memcpy(&s.character, e + host(0x1a8), sizeof(s.character));
    std::memcpy(&s.control_lock, e + host(0x1ac), sizeof(s.control_lock));
    std::memcpy(&s.skidding, e + host(0x1c0), sizeof(s.skidding));
    std::memcpy(&s.field_2c4, e + host(0x2c4), sizeof(s.field_2c4));
}
inline void store(const s3k_act_clear::ClearPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x34), &s.ground_speed, sizeof(s.ground_speed));
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    detail::store_slot(s.state, e + host(0xf0));
    detail::store_slot(s.slot_100, e + host(0x100));
    detail::store_slot(s.slot_110, e + host(0x110));
    std::memcpy(e + host(0x148), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x190), &s.frames, sizeof(s.frames));
    std::memcpy(e + host(0x1a8), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x1ac), &s.control_lock, sizeof(s.control_lock));
    std::memcpy(e + host(0x1c0), &s.skidding, sizeof(s.skidding));
    std::memcpy(e + host(0x2c4), &s.field_2c4, sizeof(s.field_2c4));
}

// s3k_act_clear::VictoryPlayer: 3 fields at their entity offsets.
inline void load(s3k_act_clear::VictoryPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.on_ground, e + host(0x50), sizeof(s.on_ground));
    std::memcpy(&s.frames, e + host(0x190), sizeof(s.frames));
    std::memcpy(&s.was_on_ground, e + host(0x1e0), sizeof(s.was_on_ground));
}
inline void store(const s3k_act_clear::VictoryPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x50), &s.on_ground, sizeof(s.on_ground));
    std::memcpy(e + host(0x190), &s.frames, sizeof(s.frames));
    std::memcpy(e + host(0x1e0), &s.was_on_ground, sizeof(s.was_on_ground));
}

// s3k_act_clear::FollowPlayer: 5 fields at their entity offsets.
inline void load(s3k_act_clear::FollowPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.sidekick, e + host(0x20c), sizeof(s.sidekick));
}
inline void store(const s3k_act_clear::FollowPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x20c), &s.sidekick, sizeof(s.sidekick));
}

// s3k_act_clear::NextPlayer: 2 fields at their entity offsets.
inline void load(s3k_act_clear::NextPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.rings, e + host(0xd0), sizeof(s.rings));
    std::memcpy(&s.next_life, e + host(0xdc), sizeof(s.next_life));
}
inline void store(const s3k_act_clear::NextPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0xd0), &s.rings, sizeof(s.rings));
    std::memcpy(e + host(0xdc), &s.next_life, sizeof(s.next_life));
}

// s3k_act_clear::ClearAnimal: 3 fields at their entity offsets.
inline void load(s3k_act_clear::ClearAnimal& s, const std::uint8_t* e) {
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.behaviour, e + host(0x78), sizeof(s.behaviour));
}
inline void store(const s3k_act_clear::ClearAnimal& s, std::uint8_t* e) {
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x78), &s.behaviour, sizeof(s.behaviour));
}

// s3k_aiz_act2::StartMarker: 3 fields at their entity offsets.
inline void load(s3k_aiz_act2::StartMarker& s, const std::uint8_t* e) {
    std::memcpy(&s.type, e + host(0x90), sizeof(s.type));
    std::memcpy(&s.deactivated, e + host(0xb0), sizeof(s.deactivated));
    std::memcpy(&s.parameter, e + host(0x1a0), sizeof(s.parameter));
}
inline void store(const s3k_aiz_act2::StartMarker& s, std::uint8_t* e) {
    std::memcpy(e + host(0x90), &s.type, sizeof(s.type));
    std::memcpy(e + host(0xb0), &s.deactivated, sizeof(s.deactivated));
    std::memcpy(e + host(0x1a0), &s.parameter, sizeof(s.parameter));
}

// s3k_aiz_act2::StartPlayer: 4 fields at their entity offsets.
inline void load(s3k_aiz_act2::StartPlayer& s, const std::uint8_t* e) {
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    detail::load_slot(s.state, e + host(0xf0));
    std::memcpy(&s.camera, e + host(0x130), sizeof(s.camera));
    std::memcpy(&s.player_id, e + host(0x196), sizeof(s.player_id));
}
inline void store(const s3k_aiz_act2::StartPlayer& s, std::uint8_t* e) {
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    detail::store_slot(s.state, e + host(0xf0));
    std::memcpy(e + host(0x130), &s.camera, sizeof(s.camera));
    std::memcpy(e + host(0x196), &s.player_id, sizeof(s.player_id));
}

// s3k_title_seq::TitleSeqEntity: 6 fields at their entity offsets.
inline void load(s3k_title_seq::TitleSeqEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.timer, e + host(0xa0), sizeof(s.timer));
}
inline void store(const s3k_title_seq::TitleSeqEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0xa0), &s.timer, sizeof(s.timer));
}

// s3k_title_seq::TitleElementEntity: 18 fields at their entity offsets.
inline void load(s3k_title_seq::TitleElementEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.blink, e + host(0x70), sizeof(s.blink));
    std::memcpy(&s.frame, e + host(0x80), sizeof(s.frame));
    std::memcpy(&s.type, e + host(0xd8), sizeof(s.type));
    std::memcpy(&s.start_x, e + host(0xdc), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xe0), sizeof(s.start_y));
    std::memcpy(&s.sway, e + host(0xe4), sizeof(s.sway));
    std::memcpy(&s.sub, e + host(0xe8), sizeof(s.sub));
}
inline void store(const s3k_title_seq::TitleElementEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.blink, sizeof(s.blink));
    std::memcpy(e + host(0x80), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0xd8), &s.type, sizeof(s.type));
    std::memcpy(e + host(0xdc), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xe0), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xe4), &s.sway, sizeof(s.sway));
    std::memcpy(e + host(0xe8), &s.sub, sizeof(s.sub));
}

// s3k_game_over::GameOverEntity: 12 fields at their entity offsets.
// Not in the entity (filled by the caller): letters[16].
inline void load(s3k_game_over::GameOverEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.timer, e + host(0x70), sizeof(s.timer));
    std::memcpy(&s.player_id, e + host(0x74), sizeof(s.player_id));
    std::memcpy(&s.left_x, e + host(0xa0), sizeof(s.left_x));
    std::memcpy(&s.left_y, e + host(0xa4), sizeof(s.left_y));
    std::memcpy(&s.right_x, e + host(0xa8), sizeof(s.right_x));
    std::memcpy(&s.right_y, e + host(0xac), sizeof(s.right_y));
    std::memcpy(&s.frame, e + host(0x1c8), sizeof(s.frame));
    std::memcpy(&s.anim, e + host(0x1cc), sizeof(s.anim));
}
inline void store(const s3k_game_over::GameOverEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x70), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x74), &s.player_id, sizeof(s.player_id));
    std::memcpy(e + host(0xa0), &s.left_x, sizeof(s.left_x));
    std::memcpy(e + host(0xa4), &s.left_y, sizeof(s.left_y));
    std::memcpy(e + host(0xa8), &s.right_x, sizeof(s.right_x));
    std::memcpy(e + host(0xac), &s.right_y, sizeof(s.right_y));
    std::memcpy(e + host(0x1c8), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0x1cc), &s.anim, sizeof(s.anim));
}

// s3k_continue::PropEntity: 29 fields at their entity offsets.
inline void load(s3k_continue::PropEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.continues, e + host(0x28), sizeof(s.continues));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.phase, e + host(0x38), sizeof(s.phase));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.type, e + host(0x60), sizeof(s.type));
    std::memcpy(&s.subtype, e + host(0x61), sizeof(s.subtype));
    std::memcpy(&s.parameter, e + host(0x64), sizeof(s.parameter));
    std::memcpy(&s.anim, e + host(0x68), sizeof(s.anim));
    std::memcpy(&s.frame, e + host(0x6c), sizeof(s.frame));
    std::memcpy(&s.scratch, e + host(0x70), sizeof(s.scratch));
    std::memcpy(&s.screen_coords, e + host(0x74), sizeof(s.screen_coords));
    detail::load_slot(s.state, e + host(0x78));
    std::memcpy(&s.frame_id, e + host(0x90), sizeof(s.frame_id));
    std::memcpy(&s.anim_id, e + host(0x94), sizeof(s.anim_id));
    std::memcpy(&s.anim_speed, e + host(0x98), sizeof(s.anim_speed));
    std::memcpy(&s.frame_count, e + host(0x9e), sizeof(s.frame_count));
    std::memcpy(&s.start_x, e + host(0xa8), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xac), sizeof(s.start_y));
    std::memcpy(&s.run_speed, e + host(0xb8), sizeof(s.run_speed));
    std::memcpy(&s.blend, e + host(0xbc), sizeof(s.blend));
    std::memcpy(&s.delay, e + host(0xc0), sizeof(s.delay));
}
inline void store(const s3k_continue::PropEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x28), &s.continues, sizeof(s.continues));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x38), &s.phase, sizeof(s.phase));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x60), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x61), &s.subtype, sizeof(s.subtype));
    std::memcpy(e + host(0x64), &s.parameter, sizeof(s.parameter));
    std::memcpy(e + host(0x68), &s.anim, sizeof(s.anim));
    std::memcpy(e + host(0x6c), &s.frame, sizeof(s.frame));
    std::memcpy(e + host(0x70), &s.scratch, sizeof(s.scratch));
    std::memcpy(e + host(0x74), &s.screen_coords, sizeof(s.screen_coords));
    detail::store_slot(s.state, e + host(0x78));
    std::memcpy(e + host(0x90), &s.frame_id, sizeof(s.frame_id));
    std::memcpy(e + host(0x94), &s.anim_id, sizeof(s.anim_id));
    std::memcpy(e + host(0x98), &s.anim_speed, sizeof(s.anim_speed));
    std::memcpy(e + host(0x9e), &s.frame_count, sizeof(s.frame_count));
    std::memcpy(e + host(0xa8), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xac), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xb8), &s.run_speed, sizeof(s.run_speed));
    std::memcpy(e + host(0xbc), &s.blend, sizeof(s.blend));
    std::memcpy(e + host(0xc0), &s.delay, sizeof(s.delay));
}

// s3k_continue::TextEntity: 9 fields at their entity offsets.
// Not in the entity (filled by the caller): length.
inline void load(s3k_continue::TextEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    std::memcpy(&s.list_id, e + host(0x84), sizeof(s.list_id));
    std::memcpy(&s.align, e + host(0x88), sizeof(s.align));
    std::memcpy(&s.highlighted, e + host(0x9c), sizeof(s.highlighted));
    std::memcpy(&s.anim_id, e + host(0xac), sizeof(s.anim_id));
}
inline void store(const s3k_continue::TextEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    std::memcpy(e + host(0x84), &s.list_id, sizeof(s.list_id));
    std::memcpy(e + host(0x88), &s.align, sizeof(s.align));
    std::memcpy(e + host(0x9c), &s.highlighted, sizeof(s.highlighted));
    std::memcpy(e + host(0xac), &s.anim_id, sizeof(s.anim_id));
}

// s3k_continue::RoboEntity: 28 fields at their entity offsets.
inline void load(s3k_continue::RoboEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.vel_y, e + host(0x1c), sizeof(s.vel_y));
    std::memcpy(&s.range_x, e + host(0x20), sizeof(s.range_x));
    std::memcpy(&s.range_y, e + host(0x24), sizeof(s.range_y));
    std::memcpy(&s.timer, e + host(0x28), sizeof(s.timer));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.body_frame, e + host(0x78), sizeof(s.body_frame));
    std::memcpy(&s.legs_frame, e + host(0x98), sizeof(s.legs_frame));
    std::memcpy(&s.box_left, e + host(0xb0), sizeof(s.box_left));
    std::memcpy(&s.box_top, e + host(0xb2), sizeof(s.box_top));
    std::memcpy(&s.box_right, e + host(0xb4), sizeof(s.box_right));
    std::memcpy(&s.box_bottom, e + host(0xb6), sizeof(s.box_bottom));
    std::memcpy(&s.start_x, e + host(0xb8), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0xbc), sizeof(s.start_y));
    std::memcpy(&s.start_direction, e + host(0xc0), sizeof(s.start_direction));
    std::memcpy(&s.type, e + host(0xc1), sizeof(s.type));
    std::memcpy(&s.id, e + host(0xc2), sizeof(s.id));
    std::memcpy(&s.hover, e + host(0xc8), sizeof(s.hover));
    std::memcpy(&s.hover_up, e + host(0xcc), sizeof(s.hover_up));
    std::memcpy(&s.body_y, e + host(0xdc), sizeof(s.body_y));
    std::memcpy(&s.shown_y, e + host(0xe0), sizeof(s.shown_y));
}
inline void store(const s3k_continue::RoboEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x1c), &s.vel_y, sizeof(s.vel_y));
    std::memcpy(e + host(0x20), &s.range_x, sizeof(s.range_x));
    std::memcpy(e + host(0x24), &s.range_y, sizeof(s.range_y));
    std::memcpy(e + host(0x28), &s.timer, sizeof(s.timer));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x78), &s.body_frame, sizeof(s.body_frame));
    std::memcpy(e + host(0x98), &s.legs_frame, sizeof(s.legs_frame));
    std::memcpy(e + host(0xb0), &s.box_left, sizeof(s.box_left));
    std::memcpy(e + host(0xb2), &s.box_top, sizeof(s.box_top));
    std::memcpy(e + host(0xb4), &s.box_right, sizeof(s.box_right));
    std::memcpy(e + host(0xb6), &s.box_bottom, sizeof(s.box_bottom));
    std::memcpy(e + host(0xb8), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0xbc), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0xc0), &s.start_direction, sizeof(s.start_direction));
    std::memcpy(e + host(0xc1), &s.type, sizeof(s.type));
    std::memcpy(e + host(0xc2), &s.id, sizeof(s.id));
    std::memcpy(e + host(0xc8), &s.hover, sizeof(s.hover));
    std::memcpy(e + host(0xcc), &s.hover_up, sizeof(s.hover_up));
    std::memcpy(e + host(0xdc), &s.body_y, sizeof(s.body_y));
    std::memcpy(e + host(0xe0), &s.shown_y, sizeof(s.shown_y));
}

// s3k_save_menu::SaveMenuEntity: 11 fields at their entity offsets.
inline void load(s3k_save_menu::SaveMenuEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.vel_x, e + host(0x18), sizeof(s.vel_x));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    detail::load_slot(s.draw, e + host(0x70));
    std::memcpy(&s.fade, e + host(0x80), sizeof(s.fade));
    std::memcpy(&s.cursor_frame, e + host(0xb0), sizeof(s.cursor_frame));
    std::memcpy(&s.scroll_x, e + host(0xc8), sizeof(s.scroll_x));
    std::memcpy(&s.selected, e + host(0xcc), sizeof(s.selected));
}
inline void store(const s3k_save_menu::SaveMenuEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x18), &s.vel_x, sizeof(s.vel_x));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    detail::store_slot(s.draw, e + host(0x70));
    std::memcpy(e + host(0x80), &s.fade, sizeof(s.fade));
    std::memcpy(e + host(0xb0), &s.cursor_frame, sizeof(s.cursor_frame));
    std::memcpy(e + host(0xc8), &s.scroll_x, sizeof(s.scroll_x));
    std::memcpy(e + host(0xcc), &s.selected, sizeof(s.selected));
}

// s3k_save_menu::SaveSlotEntity: 33 fields at their entity offsets.
inline void load(s3k_save_menu::SaveSlotEntity& s, const std::uint8_t* e) {
    std::memcpy(&s.x, e + host(0x8), sizeof(s.x));
    std::memcpy(&s.y, e + host(0xc), sizeof(s.y));
    std::memcpy(&s.alpha, e + host(0x2c), sizeof(s.alpha));
    std::memcpy(&s.active, e + host(0x54), sizeof(s.active));
    std::memcpy(&s.direction, e + host(0x56), sizeof(s.direction));
    std::memcpy(&s.draw_group, e + host(0x57), sizeof(s.draw_group));
    std::memcpy(&s.draw_fx, e + host(0x5b), sizeof(s.draw_fx));
    std::memcpy(&s.ink, e + host(0x5c), sizeof(s.ink));
    std::memcpy(&s.visible, e + host(0x5d), sizeof(s.visible));
    detail::load_slot(s.state, e + host(0x60));
    std::memcpy(&s.body_frame, e + host(0x78), sizeof(s.body_frame));
    std::memcpy(&s.body_loop, e + host(0x88), sizeof(s.body_loop));
    std::memcpy(&s.player_frame, e + host(0xb8), sizeof(s.player_frame));
    std::memcpy(&s.eggman_frame, e + host(0xd8), sizeof(s.eggman_frame));
    std::memcpy(&s.eggman_anim, e + host(0xdc), sizeof(s.eggman_anim));
    std::memcpy(&s.eggman_count, e + host(0xe6), sizeof(s.eggman_count));
    std::memcpy(&s.eggman_loop, e + host(0xe8), sizeof(s.eggman_loop));
    std::memcpy(&s.icon_frame, e + host(0xf8), sizeof(s.icon_frame));
    std::memcpy(&s.number_frame, e + host(0x118), sizeof(s.number_frame));
    std::memcpy(&s.player_icon_frame, e + host(0x138), sizeof(s.player_icon_frame));
    std::memcpy(&s.start_x, e + host(0x164), sizeof(s.start_x));
    std::memcpy(&s.start_y, e + host(0x168), sizeof(s.start_y));
    std::memcpy(&s.type, e + host(0x16c), sizeof(s.type));
    std::memcpy(&s.slot_id, e + host(0x16d), sizeof(s.slot_id));
    std::memcpy(&s.selected, e + host(0x16e), sizeof(s.selected));
    std::memcpy(&s.at_end, e + host(0x16f), sizeof(s.at_end));
    std::memcpy(&s.zone, e + host(0x170), sizeof(s.zone));
    std::memcpy(&s.emeralds, e + host(0x172), sizeof(s.emeralds));
    std::memcpy(&s.lives, e + host(0x174), sizeof(s.lives));
    std::memcpy(&s.continues, e + host(0x175), sizeof(s.continues));
    std::memcpy(&s.character, e + host(0x176), sizeof(s.character));
    std::memcpy(&s.is_new, e + host(0x177), sizeof(s.is_new));
    std::memcpy(&s.is_clear, e + host(0x178), sizeof(s.is_clear));
}
inline void store(const s3k_save_menu::SaveSlotEntity& s, std::uint8_t* e) {
    std::memcpy(e + host(0x8), &s.x, sizeof(s.x));
    std::memcpy(e + host(0xc), &s.y, sizeof(s.y));
    std::memcpy(e + host(0x2c), &s.alpha, sizeof(s.alpha));
    std::memcpy(e + host(0x54), &s.active, sizeof(s.active));
    std::memcpy(e + host(0x56), &s.direction, sizeof(s.direction));
    std::memcpy(e + host(0x57), &s.draw_group, sizeof(s.draw_group));
    std::memcpy(e + host(0x5b), &s.draw_fx, sizeof(s.draw_fx));
    std::memcpy(e + host(0x5c), &s.ink, sizeof(s.ink));
    std::memcpy(e + host(0x5d), &s.visible, sizeof(s.visible));
    detail::store_slot(s.state, e + host(0x60));
    std::memcpy(e + host(0x78), &s.body_frame, sizeof(s.body_frame));
    std::memcpy(e + host(0x88), &s.body_loop, sizeof(s.body_loop));
    std::memcpy(e + host(0xb8), &s.player_frame, sizeof(s.player_frame));
    std::memcpy(e + host(0xd8), &s.eggman_frame, sizeof(s.eggman_frame));
    std::memcpy(e + host(0xdc), &s.eggman_anim, sizeof(s.eggman_anim));
    std::memcpy(e + host(0xe6), &s.eggman_count, sizeof(s.eggman_count));
    std::memcpy(e + host(0xe8), &s.eggman_loop, sizeof(s.eggman_loop));
    std::memcpy(e + host(0xf8), &s.icon_frame, sizeof(s.icon_frame));
    std::memcpy(e + host(0x118), &s.number_frame, sizeof(s.number_frame));
    std::memcpy(e + host(0x138), &s.player_icon_frame, sizeof(s.player_icon_frame));
    std::memcpy(e + host(0x164), &s.start_x, sizeof(s.start_x));
    std::memcpy(e + host(0x168), &s.start_y, sizeof(s.start_y));
    std::memcpy(e + host(0x16c), &s.type, sizeof(s.type));
    std::memcpy(e + host(0x16d), &s.slot_id, sizeof(s.slot_id));
    std::memcpy(e + host(0x16e), &s.selected, sizeof(s.selected));
    std::memcpy(e + host(0x16f), &s.at_end, sizeof(s.at_end));
    std::memcpy(e + host(0x170), &s.zone, sizeof(s.zone));
    std::memcpy(e + host(0x172), &s.emeralds, sizeof(s.emeralds));
    std::memcpy(e + host(0x174), &s.lives, sizeof(s.lives));
    std::memcpy(e + host(0x175), &s.continues, sizeof(s.continues));
    std::memcpy(e + host(0x176), &s.character, sizeof(s.character));
    std::memcpy(e + host(0x177), &s.is_new, sizeof(s.is_new));
    std::memcpy(e + host(0x178), &s.is_clear, sizeof(s.is_clear));
}

} // namespace s3k_layout
