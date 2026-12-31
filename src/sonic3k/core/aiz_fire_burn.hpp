// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_aiz_burn {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateWait = 0x2b0fa0;
constexpr std::uint64_t kStateFireEnter = 0x2b06e0;
constexpr std::uint64_t kStateFireWait = 0x2b0a50;
constexpr std::uint64_t kStateFireUp = 0x2b0840;
constexpr std::uint64_t kStateFireOut = 0x2b0760;
constexpr std::uint64_t kStateBG = 0x2b0510;
constexpr std::uint64_t kStateMini = 0x2b0b10;
constexpr std::uint64_t kFireBreathFlyIn = 0x2705a0;   // FireBreath's first state
constexpr std::uint64_t kPlayerFlyIn = 0x1e89e0;
constexpr float kFadeSpeed = 0.0175f;
constexpr std::uint32_t kAct2Loop = 0x2739c;
constexpr const char* kAct2Music = "3K/AngelIsland1.ogg";

/** The fire entity's fields (entity 0xa8 bytes). */
struct BurnEntity {
    std::uint8_t active = 0;
    StateSlot state;
    std::int32_t vel_y = 0;
    std::int32_t angle = 0;
    std::int32_t timer = 0;
    std::int32_t height = 0;
    std::int32_t counter = 0;
};

/** The static. */
struct BurnStatic {
    std::uint16_t ani_frames = 0;
    std::int32_t timer = 0;
    std::uint8_t delays[9] = {};
    std::int32_t offsets[9][2] = {};
    std::int32_t speeds[9] = {};
    std::uint8_t frames[9] = {};
};

/** A Decoration: the burnt ones (animations 1, 2) shown or hidden, animation 6 switched by a frame. */
struct BurnDecoration {
    std::uint8_t visible = 0;
    std::int32_t frame = 0;
    std::uint16_t anim = 0;
};

struct BurnPlayer {
    std::uint64_t state = 0;
    std::uint16_t anim = 0;
    std::uint16_t frame_count = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t sidekick = 0;
    std::int32_t input_up = 0;
};

/** FireBreath as State_Wait makes it (entity 0x140). */
struct BurnBreath {
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t field_a4 = 0;
    std::uint8_t field_ac = 0;
    std::int32_t field_d4 = 0;
};

/** A piece of jungle (a Debris, entity 0x148). */
struct BurnPiece {
    std::int32_t x = 0;
    std::int32_t vel_x = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t field_44 = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    std::int32_t delay = 0;
};

/** A spark (an Explosion). */
struct BurnSpark {
    std::int16_t x_px = 0;
    std::int16_t y_px = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t field_84 = 0;
};

struct BurnZone {                      // the Zone static's part
    std::int32_t timer = 0;
    std::int32_t camera_r = 0;
    std::int32_t camera_t = 0;
    std::int32_t camera_b = 0;
    std::int32_t player_r = 0;
    std::int32_t player_t = 0;
    std::int32_t right_on = 0;
    std::uint16_t layer_242 = 0;
};

struct BurnSetup {                     // the S3K_AIZSetup static's part
    std::int32_t c9c = 0, ca8 = 0, cac = 0, cb0 = 0, cb4 = 0;
};

struct BurnGlobals {                   // the scene's globals
    std::int32_t stored = 0;
    std::int32_t special = 0;
    std::int32_t aiz_flag = 0;
    std::int32_t field_c3348 = 0;
};

struct BurnScreen { std::int32_t x = 0, y = 0, w = 0, h = 0; };

struct BurnContext {
    BurnStatic* st = nullptr;
    BurnZone* zone = nullptr;
    BurnSetup* setup = nullptr;        // null: no S3K_AIZSetup static
    BurnGlobals* globals = nullptr;
    const BurnScreen* screen = nullptr;
    std::uint16_t* list_pos = nullptr;
    std::int32_t* player_1218 = nullptr;
    std::uint8_t scene_4 = 0;
    std::uint16_t decoration_frames = 0;
    std::uint16_t breath_frames = 0;
    std::uint16_t fx_ani_frames = 0;
    std::uint16_t spark_sfx = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t a, int n) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << n); }
}  // namespace detail

/** StaticLoad. */
inline void static_load(BurnStatic& s) {
    s = BurnStatic{};
    s.ani_frames = 0xffff;
    const std::uint8_t delays[9] = {0xf0, 0xf0, 0xf0, 0x96, 0x96, 0x96, 0, 0, 0};
    const std::int32_t offsets[9][2] = {{-0x200000, 0x2900000}, {-0x680000, 0x2900000}, {-0xb00000, 0x2900000},
                                        {-0x100000, 0x29c0000}, {-0x580000, 0x29c0000}, {-0xa00000, 0x29c0000},
                                        {-0x80000, 0x2a80000},  {-0x500000, 0x2a80000}, {-0x980000, 0x2a80000}};
    const std::int32_t speeds[9] = {0x20000, 0x20000, 0x20000, 0x18000, 0x18000, 0x18000, 0x10000, 0x10000, 0x10000};
    const std::uint8_t frames[9] = {0, 0, 0, 1, 1, 1, 2, 2, 2};
    for (int k = 0; k<9; ++k) {
        s.delays[k] = delays[k];
        s.offsets[k][0] = offsets[k][0];
        s.offsets[k][1] = offsets[k][1];
        s.speeds[k] = speeds[k];
        s.frames[k] = frames[k];
    }
}

/** the wall's waves. */
template <class Engine>
inline void wall(BurnEntity& e, Engine& eng) {
    ++e.counter;
    std::int32_t a;
    if (e.counter==6) {
        e.counter = 0;
        eng.layer_scroll_add(3, 0x600000);
        a = detail::sub(e.angle, 0x180);
    } else {
        a = e.angle;
    }
    a &= 0x1ff;
    e.angle = a;
    std::uint8_t angle = static_cast<std::uint8_t>(a);
    for (int line = 0; line<8; ++line) {
        const std::int32_t v = detail::add(e.height, detail::shl(eng.sin(angle), 10));
        eng.layer_line_scroll(3, line, v);
        angle = static_cast<std::uint8_t>(angle+0x40);
    }
    e.angle = detail::add(e.angle, 8);
}

/** a spark somewhere on the screen. */
template <class Engine>
inline void sparks(const BurnContext& c, Engine& eng) {
    const BurnScreen& s = *c.screen;
    BurnSpark& p = eng.create_spark(detail::shl(s.x, 16), detail::shl(s.y, 16));
    p.x_px = static_cast<std::int16_t>(p.x_px+eng.rand(0, detail::add(s.w, 1)));
    p.y_px = static_cast<std::int16_t>(p.y_px+eng.rand(0, detail::add(s.h, 1)));
    p.draw_group = 8;
    p.field_84 = 2;
    if (c.zone->timer%3==0) {
        eng.stop_sfx(c.spark_sfx);
        eng.play_sfx(c.spark_sfx, 0, 0xff);
    }
}

/** State_Wait. */
template <class Engine>
inline void state_wait(BurnEntity& e, const BurnContext& c, Engine& eng) {
    BurnZone& z = *c.zone;
    if (e.timer==0) {
        if (c.setup) {
            c.setup->ca8 = 4;
            c.setup->cac = 0;
            c.setup->cb0 = 0;
        }
        eng.for_each_decoration([&](BurnDecoration& d) {
            if (static_cast<std::uint16_t>(d.anim-1)<=1) d.visible = 0;
            else if (d.anim==6) eng.decoration_animation(d, c.decoration_frames, 6, true, d.frame-1);
        });
        if (c.scene_4==4) {
            const std::int32_t v = (static_cast<std::int32_t>(eng.layer_ysize(2))<<4)/3;
            eng.layer_scroll_px_add(2, static_cast<std::int16_t>(v));
        }
        eng.layer_draw_group(2, 0);
        eng.layer_draw_group(z.layer_242, 0x10);
        c.globals->aiz_flag = 1;
        eng.for_each_player([&](BurnPlayer& p) {
            if (p.anim==3) eng.player_animation(p, p.ani_frames, 3, true, static_cast<std::int32_t>(p.frame_count)-1);
        });
        *c.list_pos = static_cast<std::uint16_t>(*c.list_pos-1);
        c.setup->cb4 = 0;   // not checked for null here
        c.globals->field_c3348 = 4;
        c.globals->special = 0;
        c.globals->stored = 0;
    }
    if (e.timer<=1) {
        if (c.scene_4==4) eng.copy_palette(4, 0xa0, 0, 0xa0, 0x20);
        eng.for_each_player([&](BurnPlayer& p) {
            if (p.sidekick==0||p.state==kPlayerFlyIn) return;
            if (e.timer==1) {
                *c.player_1218 = 0xf0;
                eng.sidekick_offscreen(p);
            }
            eng.park(p, true);
            p.input_up = 1;
        });
    }
    ++e.timer;
    if (e.timer==0x1e) {
        eng.music_play_track(3, true);
        BurnBreath& b = eng.create_breath(detail::shl(z.camera_r-0x30, 16), detail::shl(c.screen->y-0x40, 16));
        b.field_d4 = 1;
        b.field_a4 = detail::shl(z.camera_b-0x74, 16);
        b.field_ac = 0xff;
        b.visible = 1;
        state_set(b.state, kFireBreathFlyIn);
        for (int k = 8; k>=0; --k) {
            BurnPiece& p = eng.create_piece(detail::add(detail::shl(c.screen->x, 16), c.st->offsets[k][0]),
                                            c.st->offsets[k][1]);
            eng.piece_animation(p, c.breath_frames, 10, true, c.st->frames[k]);
            p.vel_x = c.st->speeds[k];
            p.delay = c.st->delays[k];
            p.draw_group = 1;
            p.field_44 = 1;
            p.range_x = detail::add(p.range_x, p.range_x);
            p.range_y = detail::add(p.range_y, p.range_y);
            state_set(p.state, kStateMini);
        }
    } else if (e.timer==0x8c) {
        z.right_on = 1;
        eng.for_each_player([&](BurnPlayer& p) { eng.restore_input(p); });
    } else if (e.timer>=0x140) {
        e.timer = 0;
        e.vel_y = 0x40000;
        eng.layer_draw_group(3, 0xd);
        state_set(e.state, kStateFireEnter);
    }
}

/** State_Fire_Enter. */
template <class Engine>
inline void state_fire_enter(BurnEntity& e, const BurnContext& c, Engine& eng) {
    if (e.vel_y>0x10000) e.vel_y -= 0x2000;
    e.height = detail::add(e.height, e.vel_y);
    if (e.height>=0x780000) {
        e.vel_y = 0;
        eng.music_fade_out(kFadeSpeed);
        state_set(e.state, kStateFireWait);
    }
    wall(e, eng);
    sparks(c, eng);
}

/** State_Fire_Wait. */
template <class Engine>
inline void state_fire_wait(BurnEntity& e, const BurnContext& c, Engine& eng) {
    ++e.timer;
    if (e.timer>=0x3c) {
        e.timer = 0;
        state_set(e.state, kStateFireUp);
    }
    wall(e, eng);
    sparks(c, eng);
}

/** State_Fire_Up. */
template <class Engine>
inline void state_fire_up(BurnEntity& e, const BurnContext& c, Engine& eng) {
    if (e.vel_y<0x80000) e.vel_y += 0x2000;
    e.height = detail::add(e.height, e.vel_y);
    if (e.height>=0x4000000) {
        eng.layer_draw_group(2, 0x10);
        eng.layer_draw_group(4, 1);
        eng.layer_draw_group(c.zone->layer_242, 1);
        eng.copy_palette(3, 0x80, 0, 0x80, 0x40);
        eng.setup_animation(c.fx_ani_frames, 7, false, 0);
        eng.draw_ani_tiles(0x2ec);
        if (c.setup) {
            c.setup->c9c = 0;
            c.setup->cac = 1;
            c.setup->cb0 = 1;
        }
        e.vel_y = 0x80000;
        state_set(e.state, kStateFireOut);
        eng.for_each_decoration([&](BurnDecoration& d) {
            if (static_cast<std::uint16_t>(d.anim-1)<=1) d.visible = 1;
            else if (d.anim==6) eng.decoration_animation(d, c.decoration_frames, 6, true, d.frame+1);
        });
    }
    wall(e, eng);
}

/** State_Fire_Out. */
template <class Engine>
inline void state_fire_out(BurnEntity& e, const BurnContext& c, Engine& eng) {
    e.height = detail::add(e.height, e.vel_y);
    if (e.height>=0x6000000) {
        BurnZone& z = *c.zone;
        eng.layer_draw_group(3, 0x10);
        const std::int32_t right = static_cast<std::int32_t>(eng.layer_xsize(4))<<4;
        z.camera_r = right;
        z.player_r = detail::shl(right, 16);
        z.camera_t = 0;
        z.player_t = 0;
        eng.music_set_track(0, kAct2Music, kAct2Loop);
        eng.music_play_now();
        state_set(e.state, kStateBG);
        e.active = 2;
    }
    wall(e, eng);
}

/** State_Mini, a piece of jungle (a Debris). */
template <class Engine>
inline void state_mini(BurnPiece& p, const BurnScreen& s, Engine& eng) {
    if (p.delay>0) {
        --p.delay;
        return;
    }
    p.x = detail::add(p.x, p.vel_x);
    if (p.x>=detail::shl(detail::add(detail::add(s.w, 0x20), s.x), 16)) eng.destroy_piece(p);
}

}  // namespace s3k_aiz_burn
