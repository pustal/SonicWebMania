// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_waterfall_platform {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x27ac80, kStateIdle = 0x27ab70;

/** The animator fields the core reads (the engine's SetSpriteAnimation and ProcessAnimation write them), at these
 * offsets in an animator. */
struct AnimatorView {
    std::int32_t frame_id = 0;
    std::uint16_t animation_id = 0;
    std::uint16_t frame_count = 0;
    std::uint8_t loop_index = 0;
};

struct WaterfallEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int32_t frequency = 0;
    std::int32_t frequency_offset = 0;
    std::int32_t out_time = 0;
    StateSlot state;
    AnimatorView ledge;
    AnimatorView splash;
    std::int32_t start_x = 0, start_y = 0;
};

struct WaterfallContext {
    bool in_editor = false;
    std::int32_t timer = 0;
    std::uint8_t draw_group = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t sfx_splash = 0;
};

/** A hitbox as the engine's GetHitbox returns it. */
struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

enum Which : int { LEDGE = 0, SPLASH = 1 };

/** The beat's remainder: (timer - frequencyOffset - 1) % frequency, 32-bit wrapping, signed. */
inline std::int32_t beat(const WaterfallEntity& e, const WaterfallContext& c) {
    const std::int32_t n = static_cast<std::int32_t>(static_cast<std::uint32_t>(c.timer)
                                                     -static_cast<std::uint32_t>(e.frequency_offset)-1u);
    if (e.frequency==0||(e.frequency==-1&&n==INT32_MIN)) return 0;   // a fault in the original
    return n%e.frequency;
}

/**
 * Create. Engine: set_animation(e, which, frames, anim, frame) (forced; it writes the animator's view).
 */
template <class Engine>
inline void create(WaterfallEntity& e, const WaterfallContext& c, Engine& engine) {
    if (c.in_editor) return;
    e.active = 4;
    e.visible = 1;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000/2;
    e.draw_group = c.draw_group;
    e.start_x = e.x;
    e.start_y = e.y;
    state_set(e.state, kStateInit, 0);
    engine.set_animation(e, LEDGE, c.ani_frames, 0, 0);
    engine.set_animation(e, SPLASH, c.ani_frames, 2, 0);
}

/** State_Init. */
template <class Engine>
inline void state_init(WaterfallEntity& e, const WaterfallContext& c, Engine& engine) {
    e.visible = 1;
    e.active = 2;
    const std::uint16_t anim = beat(e, c)>=e.out_time ? 1 : 0;
    engine.set_animation(e, LEDGE, c.ani_frames, anim, 0);
    engine.set_animation(e, LEDGE, c.ani_frames, anim, static_cast<std::int32_t>(e.ledge.frame_count)-1);
    state_set(e.state, kStateIdle, 0);
}

/** State_Idle. Engine: process_animation(e, which), play_sfx(sfx, x, y). */
template <class Engine>
inline void state_idle(WaterfallEntity& e, const WaterfallContext& c, Engine& engine) {
    engine.process_animation(e, LEDGE);
    engine.process_animation(e, SPLASH);
    const std::int32_t rem = beat(e, c);
    if (rem==0&&e.ledge.animation_id!=0) {
        engine.set_animation(e, LEDGE, c.ani_frames, 0, 0);
        engine.play_sfx(c.sfx_splash, e.x, e.y);
    }
    if (e.ledge.animation_id!=0) return;
    if (e.ledge.frame_id>=static_cast<std::int32_t>(e.ledge.loop_index)&&rem>=e.out_time)
        engine.set_animation(e, LEDGE, c.ani_frames, 1, 0);
}

/**
 * Update. Engine: run_state(e, callback) (a callback that is neither state), hitbox(e) (GetHitbox of
 * the ledge animator, 1), for_each_player(f) (the active players), check_box(p, box) (Player_CheckCollisionBox
 * against the entity, its result unused), on_screen(x, y, range_x, range_y) (CheckOnScreen of the entity at its
 * position, then CheckPosOnScreen of its start, with its range).
 */
template <class Engine>
inline void update(WaterfallEntity& e, const WaterfallContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    if (e.state.callback==kStateInit) state_init(e, c, engine);
    else if (e.state.callback==kStateIdle) state_idle(e, c, engine);
    else if (e.state.callback!=0) engine.run_state(e, e.state.callback);
    const Box box = engine.hitbox(e);
    if (box.left!=0||box.top!=0||box.right!=0||box.bottom!=0)
        engine.for_each_player([&](auto& p) { engine.check_box(p, box); });
    if (e.active!=2) return;
    if (engine.on_screen(e.x, e.y, e.update_range_x, e.update_range_y)) return;
    if (engine.on_screen(e.start_x, e.start_y, e.update_range_x, e.update_range_y)) return;
    e.x = e.start_x;
    e.y = e.start_y;
    state_set(e.state, kStateInit, 0);
    e.visible = 0;
    e.active = 4;
}

/** Draw: true when the splash is drawn after the ledge. */
inline bool draw_splash(const WaterfallEntity& e) {
    if (e.ledge.animation_id==0) return e.ledge.frame_id>=static_cast<std::int32_t>(e.ledge.loop_index);
    return e.ledge.animation_id==1&&e.ledge.frame_id==0;
}

}  // namespace s3k_waterfall_platform
