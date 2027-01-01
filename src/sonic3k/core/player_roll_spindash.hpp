// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateTubeRoll = 0x1ec680;     // State_TubeRoll
constexpr std::uint64_t kDustSpinDash = 0x1c77d0;      // Dust State_SpinDash
constexpr std::uint64_t kCameraFollowY = 0x1c2560;     // Camera State_FollowY

inline std::int32_t rs_add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t rs_sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t rs_mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
// cvttss2si: truncate toward zero, 0x80000000 when out of range.
inline std::int32_t rs_truncate(float f) {
    if (!(f>=-2147483648.0f&&f<2147483648.0f)) return static_cast<std::int32_t>(0x80000000u);
    return static_cast<std::int32_t>(f);
}

// ---------------------------------------------------------------- State_Roll
struct RollStatePlayer {
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    StateSlot state;
    StateSlot gravity_state;
    std::uint16_t anim_speed = 0;
    std::int32_t character_id = 0;
    std::int32_t jump_press = 0;
    std::int32_t apply_jump_cap = 0;
};

inline std::uint16_t roll_animation_speed(std::int32_t ground_speed, std::int32_t character_id) {
    if (character_id==2) return 0x78;
    const std::int32_t a = ground_speed<0 ? rs_sub(0, ground_speed) : ground_speed;
    const std::uint16_t s = static_cast<std::uint16_t>(rs_mul(a, 0xf0)/0x60000+0x30);
    return s<=0xf0 ? s : std::uint16_t(0xf0);
}

// State_Roll.
template <class Engine>
inline void state_roll(RollStatePlayer& p, Engine& engine) {
    engine.smooth_rotation(p);
    engine.roll_movement(p);
    p.apply_jump_cap = 0;
    if (p.on_ground==0) {
        state_set(p.state, kStateAir);
        state_set(p.gravity_state, kGravityTrue);
        return;
    }
    p.anim_speed = roll_animation_speed(p.ground_speed, p.character_id);
    state_set(p.gravity_state, kGravityFalse);
    if (p.jump_press==1) engine.jump_start(p);
}

// ---------------------------------------------------------------- roll movement
struct RollMovePlayer {
    std::int32_t y = 0;
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::uint8_t flags = 0;
    std::uint8_t collision_mode = 0;
    StateSlot state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t jump_offset = 0;
    std::int32_t roll_friction = 0;
    std::int32_t roll_deceleration = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
};

// braking, friction and slope force while rolling; stopping returns to State_Ground.
template <class Engine>
inline void roll_movement(RollMovePlayer& p, std::uint8_t floor_mode, Engine& engine) {
    const std::int32_t start = p.ground_speed;
    const std::uint8_t eff = static_cast<std::uint8_t>((floor_mode<<6)+p.angle);
    const bool swapped = p.swap_inputs==1||floor_mode==2;
    const std::int32_t back = swapped ? p.input_right : p.input_left;
    const std::int32_t fwd = swapped ? p.input_left : p.input_right;
    // Braking against the direction of travel.
    if (fwd==1&&start<0) p.ground_speed = rs_add(p.roll_deceleration, start);
    if (back==1&&p.ground_speed>0) p.ground_speed = rs_sub(p.ground_speed, p.roll_deceleration);
    // Slope force: (sin * 5 << 12) >> 8 downhill, << 10 uphill.
    auto slope = [&](int shift) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(rs_mul(engine.sin256(eff), 5))<<shift)>>8;
    };
    std::int32_t gs = p.ground_speed;
    if (gs==0) {
        p.ground_speed = rs_add(gs, slope(12));
    } else if (gs>0) {
        p.ground_speed = rs_sub(gs, p.roll_friction);
        const int shift = engine.sin256(eff)>0 ? 12 : 10;
        p.ground_speed = rs_add(p.ground_speed, slope(shift));
        if (p.ground_speed>0x120000) p.ground_speed = 0x120000;
    } else {
        p.ground_speed = rs_add(gs, p.roll_friction);
        const int shift = engine.sin256(eff)<0 ? 12 : 10;
        p.ground_speed = rs_add(p.ground_speed, slope(shift));
        if (p.ground_speed<-0x120000) p.ground_speed = -0x120000;
    }
    gs = p.ground_speed;
    // Floor or ceiling: rolling stops once the speed reaches zero or turns (State_TubeRoll keeps 4px).
    const auto handle = [&](bool tube, std::int32_t y_sign) {
        if (tube) {
            if (static_cast<std::uint32_t>(gs)+0xffffu<=0x1fffeu)
                p.ground_speed = (p.flags&2)!=0 ? -0x40000 : 0x40000;
            return;
        }
        if (start>0 ? gs>0 : gs<0) return;
        p.ground_speed = 0;
        state_set(p.state, kStateGround);
        engine.set_animation(p, p.ani_frames, kAnimIdle, true, 0);
        p.y = y_sign>0 ? rs_add(p.y, p.jump_offset) : rs_sub(p.y, p.jump_offset);
    };
    if (p.collision_mode==0) handle(p.state.callback==kStateTubeRoll, -1);
    else if (p.collision_mode==2) handle(p.swap_inputs!=1&&p.state.callback==kStateTubeRoll, 1);
    // Walls and ceiling: below 2px the player falls off.
    if (static_cast<std::uint8_t>(eff-0x40)<=0x80&&static_cast<std::uint32_t>(p.ground_speed)+0x1ffffu<=0x3fffeu)
        engine.leave_ground(p);
}

// ---------------------------------------------------------------- State_Spindash
struct SpindashDust {
    StateSlot state;
    std::uint8_t draw_group = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
};

struct SpindashPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t angle = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    StateSlot air_state;
    bool has_linked = false;
    StateSlot linked_state;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t charge = 0;
    std::int32_t charge_count = 0;
    std::int32_t camera_lag = 0;
    std::int32_t field_1e0 = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t input_down = 0;
    std::int32_t jump_press = 0;
};

struct SpindashScene {
    std::int32_t zone_220 = 0;
    std::int32_t scene_0 = 0;
    std::uint8_t scene_4c33f0 = 0;
    std::uint16_t sfx_charge = 0;
    std::uint16_t sfx_release = 0;
    std::uint16_t dust_class = 0;      // Dust static +0
    std::uint16_t dust_frames = 0;     // Dust static +4
};

// State_Spindash.
template <class Engine>
inline void state_spindash(SpindashPlayer& p, const SpindashScene& scene, Engine& engine) {
    if (p.on_ground!=0&&p.field_1e0==0) {
        state_set(p.air_state, kStateAir);
        if (p.angle>=0x20) {
            state_set(p.state, kStateGround);   // too steep to spindash
        } else {
            bool found = false;   // one spindash dust per player
            engine.for_each_entity(scene.dust_class, [&](std::uint64_t state, const void* parent) {
                if (state==kDustSpinDash&&parent==&p) found = true;
            });
            if (!found) {
                SpindashDust& d = engine.spawn_spindash_dust(p, scene.dust_class, p.x, p.y);
                engine.set_animation(d, scene.dust_frames, 1, true, 0);
                state_set(d.state, kDustSpinDash);
                d.draw_group = p.draw_group;
                p.ground_speed = 0;
            }
        }
    } else if (p.jump_press==1) {   // charge
        const std::int32_t c = rs_add(p.charge, 0x20000);
        p.charge = c>0x90000 ? 0x90000 : c;
        if (p.charge_count<12) ++p.charge_count;
        engine.set_animation(p, p.ani_frames, kAnimSpindash, true, 0);
        const std::int32_t channel = engine.play_sfx(scene.sfx_charge);
        engine.set_channel_attributes(channel, 1.0f, 0.0f, engine.spindash_pitch(p.charge_count));
    } else {   // the charge decays by 1/32 per update
        p.charge = rs_sub(p.charge, p.charge>>5);
    }
    if (p.input_down!=0) return;

    engine.set_animation(p, p.ani_frames, kAnimJump, false, 0);
    engine.process_animation(p);
    if (p.has_linked&&scene.zone_220==0) {
        p.camera_lag = 0xf;
        state_set(p.linked_state, kCameraFollowY);
    }
    std::int32_t speed = static_cast<std::int32_t>((static_cast<std::uint32_t>(p.charge)>>1)&0x7fff8000u);
    speed = rs_add(speed, p.field_1f4==2 ? 0xb0000 : 0x80000);
    if (p.flags&1) speed = rs_sub(0, speed);
    p.ground_speed = speed;
    if (scene.scene_0==3&&(scene.scene_4c33f0&8)==0)
        p.ground_speed = rs_truncate(static_cast<float>(p.ground_speed)*1.5f);
    engine.stop_sfx(scene.sfx_charge);
    engine.play_sfx(scene.sfx_release);
    engine.roll_start(p);
}

}  // namespace s3k_player
