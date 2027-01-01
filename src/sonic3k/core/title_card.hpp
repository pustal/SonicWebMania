// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include <cstring>

#include "player_state_air.hpp"

namespace s3k_title_card {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x1fc0e0;
constexpr std::uint64_t kStateMoveIn = 0x1fc2b0;
constexpr std::uint64_t kStateWait = 0x1fc7d0;
constexpr std::uint64_t kStateWaitFade = 0x1fc850;
constexpr std::uint64_t kStateMoveOut = 0x1fc410;
constexpr std::uint64_t kFadeIn = 0x188410;
constexpr std::uint64_t kFadeInBlack = 0x188460;
constexpr std::uint64_t kFadeOut = 0x1884f0;
constexpr std::uint64_t kFadeWait = 0x1885a0;
constexpr std::uint64_t kCameraFollowXY = 0x1c2280;   // Camera's State_FollowXY

// The animators (0x20 bytes each, the frame 8 bytes in).
enum Animator : int { kBanner = 0, kAct = 1, kFont = 2 };

/** RSDK's String: the characters, their count and the room. */
struct TcString {
    std::uint64_t chars = 0;
    std::uint16_t length = 0;
    std::uint16_t size = 0;
};

struct Part {
    std::int32_t x = 0, y = 0;
    std::int32_t target = 0;                   // +8: where it stops (the banner: its y)
    std::uint16_t delay = 0;
    std::int32_t speed = 0;
};

struct TitleCardEntity {
    std::int32_t x = 0, y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    TcString name;
    std::int32_t name_width = 0;
    std::uint8_t act_id = 0;
    Part banner, name_part, zone, act;
    std::int8_t wait_timer = 0;
    std::uint8_t out_timer = 0;
    std::uint8_t flags = 0;
    std::uint64_t fade = 0;
    std::int32_t banner_frame = 0;
    std::int32_t no_banner = 0;
};

struct TitleCardStatic {
    std::uint16_t class_id = 0;
    std::uint16_t field_2 = 0;
    std::uint16_t frames = 0;                  // +4: TitleCard.bin
    std::uint16_t field_6 = 0;
    TcString zone;                             // +8: "ZONE"
    std::uint32_t pad_14 = 0;
    TcString zoo;
    std::uint32_t pad_24 = 0;
    std::uint8_t rest[0x20]{};
};

struct FadeEntity {
    std::uint16_t class_id = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t speed_in = 0;
    std::int32_t wait = 0;
    std::int32_t speed_out = 0;
    std::int32_t color = 0;
    std::int32_t one_way = 0;
    std::int32_t event_only = 0;
    std::int32_t over_hud = 0;
    std::int32_t fade_out_black = 0;
    std::int32_t transition_scene = 0;
    std::int32_t offset_r = 0;
    std::int32_t offset_g = 0;
    std::int32_t offset_b = 0;
};

/** A player as the card's end sets it up again. */
struct TcPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t field_20c = 0;
    std::uint64_t camera = 0;
    std::uint16_t player_id = 0;
};

struct TcCamera {
    std::int32_t x = 0, y = 0;
    std::int32_t field_18 = 0, field_1c = 0;
    StateSlot state;
    std::uint64_t target = 0;
    std::int32_t field_e4 = 0;
    std::int32_t field_e8 = 0;
    std::int32_t field_f0 = 0;
    std::int32_t bound_l = 0;
};

/** The scene, SceneInfo, ScreenInfo and the statics the card and the fade read and write. */
struct TcScene {
    std::int32_t in_editor = 0;
    std::int32_t time_enabled = 0;
    std::int32_t scene_18 = 0;
    std::int32_t ring_style = 0;
    std::int32_t card_mode = 0;
    std::int32_t act_reset = 0;
    std::int32_t mode_3510 = 0;
    std::int32_t screen_x = 0;
    std::int32_t screen_width = 0;
    std::int32_t screen_height = 0;
    bool has_zone = false;                     // the Zone static exists
    std::uint8_t zone_draw_group = 0;
    std::int32_t zone_18 = 0;
    std::int32_t zone_224 = 0;
    std::uint16_t fg_layer = 0;
    std::int32_t camera_bounds_l[4]{};
    std::int32_t camera_bounds_r[4]{};
    std::int32_t player_bounds_l[4]{};
    std::int32_t player_bounds_r[4]{};
    std::int32_t bound_active_l[4]{};
    std::int32_t bound_active_r[4]{};
    std::uint16_t player_class = 0;            // Player static +0 (0 without one)
    std::uint16_t fade_class = 0;              // FXFade static +0
    std::int32_t camera_static_4 = 0;          // Camera static +4
    std::int32_t camera_static_8 = 0;          // Camera static +8
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t v, int s) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<s);
}
inline float bits(std::uint32_t v) {
    float f;
    std::memcpy(&f, &v, 4);
    return f;
}
/** cvttss2si: truncated, 0x80000000 out of range. */
inline std::int32_t trunc(float v) {
    if (!(v>=-2147483648.0f&&v<2147483648.0f)) return INT32_MIN;
    return static_cast<std::int32_t>(v);
}
/** (int)((float)v * f) in single precision. */
inline std::int32_t scale(std::int32_t v, std::uint32_t f) {
    const volatile float product = static_cast<float>(v)*bits(f);
    return trunc(product);
}
constexpr std::uint32_t kHalf16 = 0x47000000;     // 32768.0: pixels to 16.16, halved
constexpr std::uint32_t kEleventh = 0x3dba2e8c;
constexpr std::uint32_t kSlide = 0x454ccccd;      // 3276.8: a twentieth of a pixel (16.16) per pixel of width
}  // namespace detail

// ---------------------------------------------------------------------------------------------------------
// FXFade
// ---------------------------------------------------------------------------------------------------------

template <class Engine>
inline void fade_create(FadeEntity& e, std::uint64_t data, const TcScene& c, Engine& engine) {
    if (c.in_editor==1) return;
    e.visible = 1;
    e.active = 2;
    if (engine.check_scene_folder("Menu")) e.draw_group = 14;
    else if (!c.has_zone) e.draw_group = 15;
    else e.draw_group = static_cast<std::uint8_t>(c.zone_draw_group-(e.over_hud==0 ? 1 : 0));
    if (e.speed_in==0) e.speed_in = 0x20;
    if (e.speed_out==0) e.speed_out = 0x20;
    if (e.color==0) e.color = static_cast<std::int32_t>(data);
    if (e.event_only==0) {
        state_set(e.state, e.timer>0 ? kFadeOut : kFadeIn);
        e.offset_g = 0x80;
        e.transition_scene = 0;
        e.offset_r = 0;
        e.offset_b = 0x100;
    }
}

template <class Engine>
inline void fade_draw(const FadeEntity& e, Engine& engine) {
    engine.fill_screen(e.color, detail::add(e.timer, -e.offset_r), detail::add(e.timer, -e.offset_g),
                       detail::add(e.timer, -e.offset_b));
}

template <class Engine>
inline void fade_in(FadeEntity& e, Engine& engine) {
    if (e.timer>0) {
        e.timer = detail::add(e.timer, -e.speed_in);
    } else if (e.one_way!=0) {
        state_set(e.state, 0);
    } else {
        engine.reset_fade(e);
    }
}

/** State_FadeInBlack: the colour's highest channel left down by the speed in (not below 0), until black. */
inline void fade_in_black(FadeEntity& e) {
    const std::uint32_t color = static_cast<std::uint32_t>(e.color);
    std::int32_t r = static_cast<std::int32_t>(color>>16);
    std::int32_t g = static_cast<std::int32_t>((color>>8)&0xff);
    std::int32_t b = static_cast<std::int32_t>(color&0xff);
    if (r!=0) {
        r = detail::add(r, -e.speed_in);
        if (r<0) r = 0;
    } else if (g!=0) {
        g = detail::add(g, -e.speed_in);
        if (g<0) g = 0;
    } else if (b!=0) {
        b = detail::add(b, -e.speed_in);
        if (b<0) b = 0;
    } else {
        state_set(e.state, 0);
        return;
    }
    e.color = detail::add(detail::add(b, detail::shl(g, 8)), detail::shl(r, 16));
}

template <class Engine>
inline void fade_out(FadeEntity& e, Engine& engine) {
    if (e.timer<0x200) {
        e.timer = detail::add(e.speed_out, e.timer);
        return;
    }
    if (e.one_way!=0) {
        state_set(e.state, 0);
        if (e.transition_scene!=0) engine.load_scene();
    } else if (e.wait>0) {
        state_set(e.state, kFadeWait);
    } else {
        state_set(e.state, e.fade_out_black==1 ? kFadeInBlack : kFadeIn);
    }
}

/** State_Wait: the wait counted down, then fading in. */
inline void fade_wait(FadeEntity& e) {
    --e.wait;
    if (e.wait<=0) state_set(e.state, e.fade_out_black==1 ? kFadeInBlack : kFadeIn);
}

template <class Engine>
inline void fade_update(FadeEntity& e, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kFadeIn: fade_in(e, engine); break;
        case kFadeInBlack: fade_in_black(e); break;
        case kFadeOut: fade_out(e, engine); break;
        case kFadeWait: fade_wait(e); break;
        default: engine.run_state(e.state.callback); break;
    }
}

/** the fade's static: no class, the editor's frames 0xffff. */
struct FadeStatic {
    std::uint16_t class_id = 0;
    std::uint16_t field_2 = 0;
    std::uint16_t frames = 0;
};
inline void fade_static_init(FadeStatic& s) {
    s = FadeStatic{};
    s.frames = 0xffff;
}

template <class Engine>
inline void fade_serialize(const FadeStatic& s, Engine& engine) {
    const std::uint8_t id = static_cast<std::uint8_t>(s.class_id);
    engine.editable(5, "timer", id, 0x70);
    engine.editable(5, "speedIn", id, 0x74);
    engine.editable(5, "wait", id, 0x78);
    engine.editable(5, "speedOut", id, 0x7c);
    engine.editable(0xb, "color", id, 0x80);
    engine.editable(7, "oneWay", id, 0x84);
    engine.editable(7, "eventOnly", id, 0x88);
    engine.editable(7, "overHUD", id, 0x8c);
    engine.editable(7, "fadeOutBlack", id, 0x90);
}

// ---------------------------------------------------------------------------------------------------------
// TitleCard
// ---------------------------------------------------------------------------------------------------------

/** the static cleared, the frames 0xffff. */
inline void static_init(TitleCardStatic& s) {
    s = TitleCardStatic{};
    s.frames = 0xffff;
}

template <class Engine>
inline void stage_load(TitleCardStatic& s, Engine& engine) {
    s.frames = engine.load_frames("3K_Global/TitleCard.bin");
    s.zone = engine.init_string("ZONE", 0);
    s.pad_14 = 0;
    s.zoo = engine.init_string("ZOO", 0);
    s.pad_24 = 0;
    engine.set_sprite_string(s.frames, 1, s.zone);
    engine.set_sprite_string(s.frames, 1, s.zoo);
}

template <class Engine>
inline void serialize(const TitleCardStatic& s, Engine& engine) {
    const std::uint8_t id = static_cast<std::uint8_t>(s.class_id);
    engine.editable(8, "strName", id, 0x70);
    engine.editable(0, "actID", id, 0x84);
    engine.editable(7, "noBanner", id, 0x148);
}

template <class Engine>
inline void create(TitleCardEntity& e, const TitleCardStatic& s, TcScene& c, Engine& engine) {
    using detail::add;
    if (c.card_mode==2) {
        engine.reset_self(e);
        return;
    }
    e.active = 1;
    e.visible = 1;
    e.draw_group = static_cast<std::uint8_t>(c.zone_draw_group+1);
    if (c.in_editor!=0) {
        engine.set_animation(e, kBanner, s.frames, 0, false, 3);
        return;
    }
    if (e.name.chars==0) e.name = engine.init_string("UNTITLED", 0x100);
    engine.set_sprite_string(s.frames, 1, e.name);
    e.name_width = engine.string_width(s.frames, 1, e.name, 0, e.name.length, 0);
    const std::int32_t dx = detail::scale(add(c.screen_width, -0x140), detail::kHalf16);
    const std::int32_t dy = detail::scale(add(c.screen_height, -0xe0), detail::kHalf16);
    const std::int32_t right = add(dx, 0x1200000);
    e.banner.x = add(dx, 0x600000);
    e.banner.target = add(dy, 0xb00000);
    e.banner.speed = detail::scale(e.banner.target, detail::kEleventh);
    e.banner.y = add(detail::mul(add(0x100000, -e.banner.speed), 0xb), dy);
    e.banner.delay = 1;
    const std::int32_t slide = detail::scale(c.screen_width, detail::kSlide);
    e.name_part.y = add(dy, 0x780000);
    e.name_part.x = add(dx, detail::mul(add(slide, detail::mul(add(slide, 0x120000), 4)), 4));
    e.name_part.target = right;
    e.name_part.delay = 3;
    e.name_part.speed = slide;
    if (e.no_banner!=0) e.name_part.target = detail::shl(add(c.screen_width/2, e.name_width/2), 16);
    e.zone.x = add(dx, detail::mul(detail::mul(add(slide, 0xc0000), 3), 8));
    e.zone.y = add(dy, 0x980000);
    e.zone.delay = 5;
    e.zone.target = right;
    e.zone.speed = slide;
    e.act.y = add(dy, 0xa00000);
    e.act.x = add(add(detail::mul(slide, 0x1c), 0xe80000), dx);
    e.act.target = add(dx, 0xe80000);
    e.act.delay = 7;
    e.act.speed = slide;
    e.wait_timer = 0x5a;
    if (c.mode_3510==2||c.mode_3510==4) {
        c.time_enabled = 1;
        engine.reset_self(e);
    } else {
        state_set(e.state, kStateInit);
    }
}

template <class Engine>
inline void draw(TitleCardEntity& e, const TitleCardStatic& s, Engine& engine) {
    if (e.no_banner==0) {
        engine.draw_rect(detail::add(static_cast<std::int16_t>(static_cast<std::uint32_t>(e.banner.x)>>16), -0x20), 0,
                         0x40, static_cast<std::int16_t>(static_cast<std::uint32_t>(e.banner.y)>>16), 0xe00000, 0xff, 0,
                         true);
        engine.draw_sprite(e, kBanner, e.banner.x, e.banner.y, true);
    }
    if (static_cast<std::uint8_t>(e.act_id-2)>2) engine.draw_sprite(e, kAct, e.act.x, e.act.y, true);
    engine.string_width(s.frames, 1, e.name, 0, e.name.length, 0);
    engine.draw_text(e, kFont, e.name_part.x, e.name_part.y, 0, 0, e.name.length, 2, 0, true);
    if (e.act_id<3) engine.draw_text(e, kFont, e.zone.x, e.zone.y, 1, 0, s.zone.length, 2, 0, true);
    else if (e.act_id>=4) engine.draw_text(e, kFont, e.zone.x, e.zone.y, 2, 0, s.zoo.length, 2, 0, true);
}

template <class Engine>
inline void state_init(TitleCardEntity& e, const TitleCardStatic& s, const TcScene& c, Engine& engine) {
    engine.set_animation(e, kBanner, s.frames, 0, false, 0);
    if (c.ring_style==5) e.banner_frame = 0;
    else if (c.ring_style==6) e.banner_frame = 1;
    else e.banner_frame = 2;
    engine.set_animation(e, kFont, s.frames, 1, false, 0);
    if (c.act_reset!=0&&e.act_id==1) e.act_id = 0;
    engine.set_animation(e, kAct, s.frames, 2, false, e.act_id>=5 ? e.act_id-5 : e.act_id);
    engine.stat(0x3ee);
    state_set(e.state, kStateMoveIn);
    if (c.card_mode!=0) {
        e.fade = 0;
        return;
    }
    const std::uint64_t ptr = engine.create_fade(c.fade_class, e.x, e.y);
    FadeEntity& fade = engine.fade(ptr);
    state_set(fade.state, 0);
    fade.timer = 0x200;
    fade.speed_in = 0x20;
    fade.draw_group = c.zone_draw_group;
    fade.active = 1;
    e.fade = ptr;
    engine.set_engine_state(2);
}

/** State_MoveIn: with all four parts in place State_Wait; else the banner drops by its speed while its
 * pixel row is above its target (16.16, as the original compares) and stops there, the others move left by
 * theirs to their targets. */
inline void state_move_in(TitleCardEntity& e) {
    if (e.flags==0xf) {
        state_set(e.state, kStateWait);
        return;
    }
    if ((e.flags&1)==0&&static_cast<std::int16_t>(static_cast<std::uint32_t>(e.banner.y)>>16)<e.banner.target) {
        const std::int32_t y = detail::add(e.banner.y, e.banner.speed);
        if (y>=e.banner.target) {
            e.banner.y = e.banner.target;
            e.flags |= 1;
        } else {
            e.banner.y = y;
        }
    }
    Part* parts[3] = {&e.name_part, &e.zone, &e.act};
    for (int i = 0; i<3; ++i) {
        Part& p = *parts[i];
        const std::uint8_t bit = static_cast<std::uint8_t>(2<<i);
        if ((e.flags&bit)!=0||p.x<=p.target) continue;
        const std::int32_t x = detail::add(p.x, -p.speed);
        if (x<=p.target) {
            p.x = p.target;
            e.flags |= bit;
        } else {
            p.x = x;
        }
    }
}

template <class Engine>
inline void state_wait(TitleCardEntity& e, Engine& engine) {
    if (e.wait_timer>0) {
        --e.wait_timer;
        return;
    }
    if (e.fade!=0) state_set(engine.fade(e.fade).state, kFadeIn);
    state_set(e.state, kStateWaitFade);
    engine.set_engine_state(1);
}

/** State_WaitFade: State_MoveOut once the fade is gone (its class 0). */
template <class Engine>
inline void state_wait_fade(TitleCardEntity& e, Engine& engine) {
    if (e.fade!=0&&engine.fade(e.fade).class_id!=0) return;
    state_set(e.state, kStateMoveOut);
}

template <class Engine>
inline void state_move_out(TitleCardEntity& e, TcScene& c, Engine& engine) {
    using detail::add;
    if (e.flags!=0) {
        ++e.out_timer;
        if ((e.flags&1)!=0&&e.out_timer>=e.banner.delay) {
            e.banner.y = add(e.banner.y, detail::mul(-e.banner.speed, 2));
            if (static_cast<std::int16_t>(static_cast<std::uint32_t>(e.banner.y)>>16)<0) e.flags &= 0xfe;
        }
        Part* parts[3] = {&e.name_part, &e.zone, &e.act};
        for (int i = 0; i<3; ++i) {
            Part& p = *parts[i];
            const std::uint8_t bit = static_cast<std::uint8_t>(2<<i);
            if ((e.flags&bit)==0||e.out_timer<p.delay) continue;
            p.x = add(p.x, detail::mul(p.speed, 2));
            const std::int32_t edge = i<2 ? add(c.screen_width, e.name_width) : c.screen_width;
            if (static_cast<std::int16_t>(static_cast<std::uint32_t>(p.x)>>16)>edge) e.flags &= static_cast<std::uint8_t>(~bit);
        }
        return;
    }
    c.time_enabled = 1;
    engine.reset_self(e);
    if (c.scene_18==0) return;
    int count = 0;
    engine.for_each_player(c.player_class, [&](TcPlayer& player) {
        if (player.field_20c==0) player.camera = engine.camera_in_slot(60);
        const std::uint64_t cam = player.camera;
        if (count==0&&cam!=0) {
            TcCamera& camera = engine.camera(cam);
            state_set(camera.state, kCameraFollowXY);
            camera.field_e8 = camera.field_f0;
            camera.target = engine.player_pointer(player);
            camera.field_e4 = 0;
            camera.field_18 = 0, camera.field_1c = 0;
            camera.x = player.x;
            camera.y = player.y;
            c.camera_static_4 = 0x100000;
            c.camera_static_8 = 0x100000;
        }
        const std::uint16_t id = player.player_id;
        c.camera_bounds_l[id] = c.screen_x;
        c.player_bounds_l[id] = detail::shl(c.camera_bounds_l[id], 16);
        if (cam!=0) engine.camera(cam).bound_l = c.camera_bounds_l[id];
        const std::uint16_t width = engine.layer_width(c.fg_layer);
        ++count;
        c.camera_bounds_r[id] = width<<4;
        c.player_bounds_r[id] = detail::shl(c.camera_bounds_r[id], 16);
        c.bound_active_l[id] = 1;
        c.bound_active_r[id] = 1;
    });
    c.scene_18 = 0;
    c.card_mode = 0;
    c.zone_224 = 0;
    c.zone_18 = 0;
}

template <class Engine>
inline void update(TitleCardEntity& e, const TitleCardStatic& s, TcScene& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateInit: state_init(e, s, c, engine); break;
        case kStateMoveIn: state_move_in(e); break;
        case kStateWait: state_wait(e, engine); break;
        case kStateWaitFade: state_wait_fade(e, engine); break;
        case kStateMoveOut: state_move_out(e, c, engine); break;
        default: engine.run_state(e.state.callback); break;
    }
}

}  // namespace s3k_title_card
