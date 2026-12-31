// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_roll_spindash.hpp"
namespace s3k_player {

constexpr std::uint64_t kInputAIFollow = 0x1e3a90;      // Input_AI_Follow (sidekick input)
constexpr std::uint64_t kGravityNull = 0x1e31d0;        // Gravitynull
constexpr std::uint64_t kStateBubbleBounce = 0x1e66a0;  // State_BubbleBounce
constexpr std::uint64_t kStateDropDash = 0x1e7c20;      // State_DropDash
constexpr std::uint64_t kStateFly = 0x1e80b0;           // State_Fly
constexpr std::uint64_t kStateGlideLeft = 0x1e9290;     // State_GlideLeft
constexpr std::uint64_t kStateGlideRight = 0x1e9930;    // State_GlideRight
constexpr std::uint64_t kStateHammerDrop = 0x1ea5e0;    // Amy's hammer drop (no debug name)
constexpr std::uint64_t kShieldBubbleDrop = 0x1f3820;   // Shield State_BubbleDrop
constexpr std::uint64_t kShieldFireDash = 0x1f3a10;     // Shield State_FireDash
constexpr std::uint64_t kShieldInsta = 0x1f3ac0;        // Shield State_Insta
constexpr std::uint64_t kShieldLightning = 0x1f3c40;    // Shield State_LightningSparks

struct AbilityAnimator {
    std::int32_t frame_id = 0;         // animator +8
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
};

struct ShieldEntity {
    std::int32_t field_2c = 0;
    std::uint16_t class_id = 0;
    std::uint8_t flags = 0;
    std::uint8_t field_5c = 0;
    StateSlot state;
    AbilityAnimator anim;
    AbilityAnimator anim2;
};

struct AbilityPlayer {
    std::int32_t vx = 0, vy = 0;
    std::uint8_t flags = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    StateSlot air_state;
    StateSlot landing_state;
    StateSlot gravity_state;
    bool has_linked = false;
    StateSlot linked_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t field_1ac = 0, field_1b0 = 0;
    std::int32_t invincibility = 0;
    std::int32_t camera_lag = 0;
    std::int32_t field_1dc = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t field_20c = 0;
    std::int32_t ability_speed = 0;
    std::uint64_t input_callback = 0;
    std::int32_t input_up = 0;
    std::int32_t jump_press = 0;
    std::int32_t jump_hold = 0;
    std::int32_t ability_timer = 0;
    std::int32_t field_36c = 0;
    std::int32_t field_3a4 = 0;
    std::int32_t hammer_timer = 0;
    std::uint8_t hammer_flag = 0;
};

struct AbilityScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_0 = 0;          // scene +0 (1: the sidekick cannot use abilities)
    std::uint32_t flags_c2cb4 = 0;
    std::int32_t scene_4c34dc = 0;
    std::int32_t zone_220 = 0;
    bool stat_hook = false;
    std::int32_t transform_button = 0;
    std::uint16_t shield_slot_base = 0;
    std::uint16_t sfx_drop_dash = 0;
    std::uint16_t sfx_hammer = 0;
    std::uint16_t shield_class = 0;       // Shield static +0
    std::uint16_t shield_frames = 0;      // Shield static +4
    std::uint16_t sfx_insta = 0, sfx_bubble = 0, sfx_fire = 0, sfx_lightning = 0;
};

// 2 (drop dash allowed) unless scene bit 4 is set.
inline std::int32_t ability_rearm(const AbilityScene& s) {return (~(s.flags_c2cb4>>3))&2;}

inline bool ability_blocked(const AbilityPlayer& p, std::uint8_t shield_mask) {
    return (p.shield&shield_mask)!=0&&p.field_20c==0&&p.input_up!=0&&p.field_1f4!=2;
}

// The sidekick (AI input) needs up held, and none in scene mode 1.
inline bool ability_ai_allows(const AbilityPlayer& p, const AbilityScene& s, bool up_nonzero) {
    if (p.input_callback!=kInputAIFollow) return true;
    return (up_nonzero ? p.input_up!=0 : p.input_up==1)&&s.scene_0!=1;
}

template <class Engine>
inline void ability_stat(const AbilityScene& s, std::int32_t character, std::int32_t id, std::int32_t a,
                         std::int32_t b, Engine& engine) {
    if (engine.character_at(0)==character&&s.stat_hook) engine.report_stat(id, a, b, 0);
}

// Tails starts flying.
template <class Engine>
inline void action_dbljump_tails(AbilityPlayer& p, const AbilityScene& s, Engine& engine) {
    if (!(p.jump_press==1&&p.ability_timer==1&&ability_ai_allows(p, s, false))) {
        if (s.transform_button==1) engine.try_transform(p);
        return;
    }
    if (p.swap_inputs==1) return;
    ability_stat(s, 2, 0x8e, 0, 1, engine);
    p.ability_speed = 0x800;
    p.ability_timer = 0;
    p.field_1ac = p.field_1b0 = 0;
    engine.set_animation(p, p.ani_frames, p.field_1dc!=0 ? 0x50 : 0x4b, false, 0);
    state_set(p.state, kStateFly);
    state_set(p.gravity_state, kGravityNull);
    state_set(p.landing_state, 0);
    state_set(p.air_state, 0);
}

// Knuckles starts gliding (only on floor modes 0 and 2).
template <class Engine>
inline void action_dbljump_knux(AbilityPlayer& p, const AbilityScene& s, Engine& engine) {
    if (!(p.jump_press==1&&p.ability_timer==1&&ability_ai_allows(p, s, false))) {
        if (s.transform_button==1) engine.try_transform(p);
        return;
    }
    if (p.swap_inputs==1) return;
    p.ability_speed = 0x40000;
    p.ability_timer = 0;
    ability_stat(s, 4, 0xa5, 1, 0, engine);
    if (s.floor_mode==0||s.floor_mode==2) {
        bool left = (p.flags&1)!=0;
        if (s.floor_mode==0) {   // +2px downward; a remaining rise is cut to 0
            p.vy = rs_add(p.vy, 0x20000);
            if (p.vy<0) p.vy = 0;
        } else {
            p.vy = rs_add(p.vy, -0x20000);
            if (p.vy>0) p.vy = 0;
            left = !left;
        }
        if (left) {
            state_set(p.state, kStateGlideLeft);
            state_set(p.gravity_state, kGravityNull);
            p.vx = -0x40000;
            p.field_1ac = 0x100;
        } else {
            state_set(p.state, kStateGlideRight);
            state_set(p.gravity_state, kGravityNull);
            p.vx = 0x40000;
            p.field_1ac = p.field_1b0 = 0;
        }
    }
    state_set(p.landing_state, 0);
    state_set(p.air_state, 0);
    engine.set_animation(p, p.ani_frames, 0x47, false, p.field_36c!=0 ? 6 : 2);
}

// Amy's hammer drop.
template <class Engine>
inline void action_dbljump_amy(AbilityPlayer& p, const AbilityScene& s, Engine& engine) {
    if (ability_blocked(p, 0xff)) return;
    if (!(p.jump_press!=0&&p.ability_timer!=0&&ability_ai_allows(p, s, true))) {
        if (s.transform_button!=0) engine.try_transform(p);
        return;
    }
    ability_stat(s, 8, 0xa5, 0, 1, engine);
    engine.play_sfx(s.sfx_hammer);
    p.hammer_timer = 0;
    engine.stop_sfx(s.sfx_drop_dash);
    p.hammer_flag = static_cast<std::uint8_t>((~(s.flags_c2cb4>>4))&1);
    const std::int32_t frame = p.frame_id;   // the animation changes, the animator position stays
    const std::uint16_t speed = p.anim_speed;
    engine.set_animation(p, p.ani_frames, 0x46, false, 0);
    p.frame_id = frame;
    p.anim_speed = speed;
    state_set(p.state, kStateHammerDrop);
    state_set(p.landing_state, 0);
}

// Sonic: shield moves, insta-shield, super dash and the drop dash charge.
template <class Engine>
inline void action_dbljump_sonic(AbilityPlayer& p, const AbilityScene& s, Engine& engine) {
    if (ability_blocked(p, 0xfb)) return;
    const std::int32_t a = p.ability_timer;
    if (a!=1) {   // drop dash: charges while jump is held, State_DropDash after 21 updates
        if (a<=1||p.jump_hold!=1) return;
        p.ability_timer = rs_add(a, 1);
        if (p.ability_timer<=0x15) return;
        state_set(p.state, kStateDropDash);
        state_set(p.landing_state, 0);
        state_set(p.air_state, 0);
        engine.set_animation(p, p.ani_frames, 0x46, false, 0);
        engine.play_sfx(s.sfx_drop_dash);
        return;
    }
    if (!ability_ai_allows(p, s, false)) return;
    if (p.jump_press==0) {
        if (s.transform_button!=0) engine.try_transform(p);
        return;
    }
    if (p.field_3a4!=0&&p.jump_hold!=0) {
        engine.super_dash(p);
        p.ability_timer = ability_rearm(s);
        return;
    }
    const std::uint16_t slot = engine.entity_slot(p);
    ShieldEntity& shield = engine.shield_at(static_cast<std::uint16_t>(s.shield_slot_base+slot));
    const std::int32_t inv = p.invincibility;
    if (inv!=0&&!(shield.class_id==s.shield_class&&shield.anim.animation==0xb)) {
        if ((s.flags_c2cb4&0x10)==0) p.ability_timer = 2;
        return;
    }
    switch (static_cast<std::int8_t>(p.shield)) {
    case 0:
        if ((s.flags_c2cb4&8)!=0) {   // insta-shield
            if (inv<=0) p.invincibility = -8;
            else if (inv<8) p.invincibility = 8;
            engine.play_sfx(s.sfx_insta);
            engine.reset_entity(shield, s.shield_class, p);
            if (s.scene_4c34dc!=0) {
                shield.field_5c = 3;
                shield.field_2c = 0x100;
            }
            engine.set_animation(shield.anim, s.shield_frames, 0xb, true, 0);
            state_set(shield.state, kShieldInsta);
        }
        p.ability_timer = ability_rearm(s);
        return;
    case 1:
        p.ability_timer = ability_rearm(s);
        return;
    case 2:   // bubble bounce: straight down at 8px
        if (s.floor_mode==0||s.floor_mode==2) {
            p.vy = s.floor_mode==0 ? 0x80000 : -0x80000;
            if (s.scene_4c34dc==1) p.vx >>= 1;
            else p.vx = 0;
        }
        state_set(p.state, kStateBubbleBounce);
        state_set(p.landing_state, 0);
        state_set(p.air_state, 0);
        engine.set_animation(shield.anim2, s.shield_frames, 7, true, 0);
        engine.set_animation(shield.anim, s.shield_frames, 8, true, 0);
        state_set(shield.state, kShieldBubbleDrop);
        engine.play_sfx(s.sfx_bubble);
        return;
    case 3: {   // fire dash: 8px forward, no fall
        p.ability_timer = 0;
        const bool left = (p.flags&1)!=0;
        if (s.floor_mode==0) p.vx = left ? -0x80000 : 0x80000;
        else if (s.floor_mode==2) p.vx = left ? 0x80000 : -0x80000;
        p.vy = 0;
        engine.set_animation(shield.anim, s.shield_frames, 2, true, 0);
        state_set(shield.state, kShieldFireDash);
        shield.flags = p.flags;
        if (p.has_linked&&s.zone_220==0) {
            p.camera_lag = 0xf;
            if (p.linked_state.callback!=0) state_set(p.linked_state, kCameraFollowY);
        }
        engine.play_sfx(s.sfx_fire);
        return;
    }
    case 4:   // lightning jump: 5.5px up
        p.vy = (p.swap_inputs==1||s.floor_mode==2) ? 0x58000 : -0x58000;
        p.ability_timer = 0;
        state_set(shield.state, kShieldLightning);
        engine.play_sfx(s.sfx_lightning);
        return;
    default:
        return;
    }
}

}  // namespace s3k_player
