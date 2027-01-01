// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_aiz_fire {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x2b0ab0;
constexpr std::uint64_t kStateEnterArena = 0x2b0520;
constexpr std::uint64_t kStateNextStage = 0x2b0b70;
constexpr std::uint64_t kStateWait = 0x2b0fa0;
constexpr std::uint64_t kInputParked = 0x1e4590;
constexpr std::uint64_t kGravityTrue = 0x1e31e0;
constexpr std::uint64_t kPlayerFlyIn = 0x1e89e0;     // a sidekick flying in
constexpr std::uint16_t kAnimLookUp = 3;
constexpr float kFadeSpeed = 0.0175f;                // the music's fade
constexpr std::int32_t kOffsetX = 0x2f000000, kOffsetY = 0x800000;   // 12032, 128 px: Act 2's origin in Act 1

struct FireEntity {
    std::int32_t x = 0;
    std::int32_t vel_x = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    std::int32_t timer = 0;
};

struct FireStatic {
    std::uint16_t ani_frames = 0;
    std::int32_t timer = 0;
};

struct FirePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0;
    std::int32_t ground_speed = 0;
    std::uint16_t class_id = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t on_screen = 0;
    std::uint64_t state = 0;
    std::uint64_t gravity = 0;
    std::uint16_t anim = 0;
    std::int32_t sidekick = 0;
    std::int32_t acceleration = 0;
    std::uint64_t input_state = 0;
    std::int32_t input_up = 0;
    std::int32_t input_left = 0;
};

struct FireMarker {                    // a BoundsMarker
    std::int32_t x = 0;
    std::uint8_t type = 0;
    std::int32_t width = 0;
    std::int32_t parameter = 0;
};

struct FireZone {                      // the Zone static's part
    std::int32_t camera_r = 0;
    std::int32_t camera_t = 0;
    std::int32_t camera_b = 0;
    std::int32_t player_r = 0;
    std::int32_t right_on[2] = {};
};

struct FireScreen {
    std::int32_t x = 0, y = 0, w = 0, h = 0, cx = 0;
};

struct FireGlobals {                   // the scene's globals that outlive the load
    std::int32_t special = 0;
    std::int32_t aiz_flag = 0;
    std::int32_t field_b2cb0 = 0;
    std::int32_t starpost_id = 0;
    std::int32_t starpost_x = 0, starpost_y = 0;
    std::int32_t starpost_dir = 0;
    std::int32_t minutes = 0, seconds = 0, centi = 0;
};

struct FireStarPost {                  // the StarPost static's part
    std::int32_t pos_x = 0, pos_y = 0;
    std::uint8_t dir = 0;
    std::uint16_t id = 0;
};

struct FireContext {
    FireStatic* st = nullptr;
    FireZone* zone = nullptr;
    const FireScreen* screen = nullptr;
    FireGlobals* globals = nullptr;
    const FireStarPost* starpost = nullptr;
    std::uint16_t player_class = 0;    // Player static +0
    std::int32_t setup_cb4 = 0;
    bool in_editor = false;
    std::uint8_t minutes = 0, seconds = 0, centi = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
inline std::int32_t shl16(std::int32_t a) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << 16); }
}  // namespace detail

/** Create. */
template <class Engine>
inline void create(FireEntity& e, const FireContext& c, Engine& engine) {
    e.active = 4;
    e.visible = 1;
    e.range_x = 0x800000;
    e.range_y = 0x800000;
    e.draw_group = 1;
    if (c.in_editor) {
        engine.set_animation(c.st->ani_frames, 0, false, 0);
        return;
    }
    state_set(e.state, kStateInit);
}

/** State_Init. */
template <class Engine>
inline void state_init(FireEntity& e, const FireContext& c, Engine& engine) {
    engine.set_animation(c.st->ani_frames, 0, false, 0);
    state_set(e.state, kStateEnterArena);
}

/** State_Enter_Arena. A bounds marker with parameter 1 and type 0 whose right side (less 32 px) the
 * players' right bound reaches moves the camera's right bound there; once player 1 is past the bound less half a
 * screen and a pixel, the players are held at the right bound and the music fades. */
template <class Engine>
inline void state_enter_arena(FireEntity& e, const FireContext& c, Engine& engine) {
    FirePlayer* p = engine.entity(0);
    if (p->class_id!=c.player_class||p->input_state==kInputParked||c.setup_cb4!=0) return;
    FireZone& z = *c.zone;
    bool found = false;
    engine.for_each_marker([&](FireMarker& m) {
        if (m.parameter!=1||m.type!=0) return;
        if (z.player_r<detail::add(detail::add(m.width, -0x20), m.x)) return;
        found = true;
        z.camera_r = static_cast<std::int16_t>(static_cast<std::uint32_t>(m.x)>>16)+(m.width>>16);
    });
    if (!found) return;
    if (p->x<=detail::add(detail::add(z.player_r, -detail::shl16(c.screen->cx)), -0x10000)) return;
    state_set(e.state, kStateNextStage);
    z.right_on[0] = 1;
    z.right_on[1] = 1;
    engine.music_fade_out(kFadeSpeed);
    engine.entity(1);
}

/** State_Next_Stage. Player 1 is parked: short of the last half screen he stops and looks up (and the
 * camera's top bound comes down to a screen above its bottom), in it he walks left. A sidekick on the ground moving
 * left at or behind player 1 brakes (three times its acceleration); once player 1 looks up, the sidekick stops and
 * looks up too when the fire entity is at or right of player 1 and not moving left. A sidekick flying in joins
 * player 1 when on screen and low enough. After 60 frames (again every 10 while a player is in the air, not looking
 * up or not parked, up to 210 frames over all), the act's entities are stored and Act 2 is loaded. */
template <class Engine>
inline void state_next_stage(FireEntity& e, const FireContext& c, Engine& engine) {
    FireZone& z = *c.zone;
    bool busy = false;
    engine.for_each_player([&](FirePlayer& p) {
        if (p.sidekick==0) {
            engine.park(p, true);
            if (p.x<detail::add(detail::add(z.player_r, -detail::shl16(c.screen->cx)), 0x10000)) {
                p.ground_speed = 0;
                p.vel_x = 0;
                p.direction = 0;
                p.input_left = 0;
                p.input_up = 1;
                z.camera_t = detail::add(z.camera_b, -c.screen->h);
            } else {
                p.input_left = 1;
                busy = true;
            }
            if (p.gravity==kGravityTrue) busy = true;
            if (p.anim!=kAnimLookUp) busy = true;
            else if (p.input_state==kInputParked) busy = false;
            return;
        }
        if (p.on_ground!=0&&p.ground_speed<0&&p.x<=engine.entity(0)->x)
            p.ground_speed = detail::add(p.ground_speed, detail::add(detail::add(p.acceleration, p.acceleration), p.acceleration));
        if (engine.entity(0)->input_up!=0) {
            const std::int32_t ex = detail::add(e.x, e.vel_x);
            if (ex>=engine.entity(0)->x&&e.vel_x>=0) {
                engine.park(p, false);
                p.ground_speed = 0;
                p.vel_x = 0;
                p.direction = 0;
                p.input_left = 0;
                p.input_up = 1;
            }
        }
        if (p.state==kPlayerFlyIn) {
            if (p.on_screen==0) return;
            busy = true;
            if (p.y<detail::add(c.screen->y, 0x20)) return;
            engine.arrive(p, *engine.entity(0));
            return;
        }
        if (e.on_screen==0) return;
        if (p.anim!=kAnimLookUp) busy = true;
        else p.direction = 0;
    });
    ++e.timer;
    ++c.st->timer;
    if (e.timer<60) return;
    if (busy&&c.st->timer<0xd2) {
        e.timer = 0x32;
        return;
    }
    engine.music_stop();
    FireGlobals& g = *c.globals;
    g.special = 2;
    g.aiz_flag = 1;
    engine.store_entities(kOffsetX, kOffsetY);
    g.field_b2cb0 = 1;
    g.starpost_id = c.starpost->id;
    g.starpost_x = c.starpost->pos_x;
    g.starpost_y = c.starpost->pos_y;
    g.starpost_dir = c.starpost->dir;
    g.minutes = c.minutes;
    g.seconds = c.seconds;
    g.centi = c.centi;
    engine.destroy(e);
    engine.api_628(1);
    engine.set_scene("Regular Stages", "Angel Island Zone 1");
    engine.next_scene();
    engine.load_scene();
}

}  // namespace s3k_aiz_fire
