// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "camera.hpp"
#include "fire_breath.hpp"
#include "player_state_air.hpp"
#include "save_game.hpp"

namespace s3k_continue {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateStatic = 0x30b3f0;
constexpr std::uint64_t kStateIcon = 0x309e10;
constexpr std::uint64_t kStateCountdown = 0x309d30;
constexpr std::uint64_t kStateCharacter = 0x309870;
constexpr std::uint64_t kStateRoboSetUp = 0x219bf0;
constexpr std::uint64_t kStateRoboFlyBy = 0x2198e0;

constexpr float kMusicFadeSpeed = 0.0175f;
constexpr std::int32_t kRunFrames = 0x3c;      // the character runs this long, then the screen fades
constexpr std::uint16_t kAnimNumbers = 0x24;   // its frame 16 is an empty digit's
constexpr std::uint16_t kTurned = 0x31;        // the frame mark after which the character runs

namespace detail {
/** The whole pixels of a 16.16 position, which move without the rest (a 16-bit field of its own). */
inline std::int32_t add_pixels(std::int32_t v, std::int32_t pixels) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)+(static_cast<std::uint32_t>(pixels)<<16));
}
inline std::int32_t set_pixels(std::int32_t v, std::int32_t pixels) {
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(v)&0xffffu)|(static_cast<std::uint32_t>(pixels)<<16));
}
inline std::int16_t pixels(std::int32_t v) { return static_cast<std::int16_t>(v>>16); }
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
}  // namespace detail

// ---- EndingProp ------------------------------------------------------------------------------------------------

struct PropEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t continues = 0;
    std::int32_t alpha = 0;
    std::int32_t phase = 0;
    std::uint8_t active = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    std::uint8_t type = 0;
    std::uint8_t subtype = 0;
    std::int32_t parameter = 0;
    std::uint16_t anim = 0;
    std::int32_t frame = 0;
    std::int32_t scratch = 0;
    std::int32_t screen_coords = 0;
    StateSlot state;
    std::int32_t frame_id = 0;
    std::uint16_t anim_id = 0;
    std::int16_t anim_speed = 0;
    std::uint16_t frame_count = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t run_speed = 0;
    std::int32_t blend = 0;
    std::int32_t delay = 0;
};

struct PropStatic {
    std::uint16_t frames = 0xffff;
    std::int32_t go = 0;
};

/** What EndingProp reads and writes elsewhere. */
struct PropContext {
    PropStatic* st = nullptr;
    s3k_save::Slot* slot = nullptr;            // the save's slot in use
    bool in_editor = false;
    std::int32_t center_x = 0;
    std::int32_t press_a = 0, press_start = 0;
};

/** Engine: load_prop_frames() (3K_Ending/EndingProp.bin, by the zone's folder). */
template <class Engine>
inline void prop_stage_load(PropStatic& st, Engine& engine) {
    st.frames = engine.load_prop_frames();
    st.go = 0;
}

template <class Engine>
inline void prop_create(PropEntity& e, std::uintptr_t data, const PropContext& c, Engine& engine) {
    if (c.in_editor) return;
    if (data!=0) e.type = static_cast<std::uint8_t>(data);
    e.active = 4;
    e.visible = 1;
    e.range_x = e.range_y = 0x80*0x10000;
    e.alpha = 0x100;
    e.delay = 0;
    e.start_x = e.x;
    e.start_y = e.y;
    if (e.type==0) {
        e.blend = 0x100;
        state_set(e.state, kStateStatic);
        if (e.screen_coords!=0&&e.scratch==0x309) e.x = detail::set_pixels(e.x, c.center_x);
    } else if (e.type==6) {
        if (e.subtype==0) {
            state_set(e.state, kStateIcon);
            e.continues = c.slot->continues;
        } else if (e.subtype==1) {
            state_set(e.state, kStateCountdown);
        } else if (e.subtype==2) {
            state_set(e.state, kStateCharacter);
        }
        if (e.screen_coords!=0) {
            e.x = detail::set_pixels(e.x, c.center_x);
            e.scratch = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.scratch)*60u);   // seconds
        }
        e.active = 2;
    }
    engine.set_animation(e, e.anim, e.frame);
    const std::int32_t mark = engine.frame_mark(e);
    if (e.type==0&&mark>=0x30) {
        e.ink = 2;
        e.alpha = 0;
        if (mark==0x31) e.active = 0;
    }
}

template <class Engine>
inline void start_again(const PropContext& c, Engine& engine) {
    engine.set_scene("Regular Stages", "");
    engine.move_scene(c.slot->stage);
    engine.start_fade_out(8, 0);
    engine.music_fade_out(kMusicFadeSpeed);
}

template <class Engine>
inline void state_static(PropEntity& e, Engine& engine) {
    if (e.delay>0) {
        --e.delay;
        return;
    }
    e.x = detail::add(e.x, e.vel_x);
    e.y = detail::add(e.y, e.vel_y);
    if (e.anim_speed!=0) engine.animate(e);
    if (e.scratch>0) {
        --e.scratch;
        e.phase = 1;
    }
    if (e.alpha<0x100) {
        e.alpha += 0x10;
        if (e.alpha>0x100) e.alpha = 0x100;
    }
    if (e.phase!=0&&e.scratch==0) {
        e.blend = detail::add(e.blend, -static_cast<std::int32_t>(e.subtype));
        if (e.blend<=0) {
            e.subtype = 0;
            e.phase = 0;
            e.blend = 0;
        }
    }
}

/** ten seconds. START or A spends a continue, which gives three lives; else the title comes. */
template <class Engine>
inline void state_countdown(PropEntity& e, const PropContext& c, Engine& engine) {
    if (e.phase==0) {
        e.scratch = detail::add(e.scratch, -1);
        if (e.scratch==0) e.phase = 1;
        if (c.press_start==0&&c.press_a==0) return;
        e.phase = 2;
        c.st->go = 1;
        s3k_save::Slot& slot = *c.slot;
        slot.continues = detail::add(slot.continues, -1);
        slot.lives = 3;
        if (slot.continues<=0) slot.continues = 0;
    } else if (e.phase==1) {
        engine.set_scene("Presentation & Menus", "Title Screen");
        engine.start_fade_out(8, 0);
        engine.music_fade_out(kMusicFadeSpeed);
        e.phase = 4;
    }
}

namespace detail {
template <class Engine>
inline void next_animation(PropEntity& e, Engine& engine) {
    engine.set_animation(e, static_cast<std::uint16_t>(e.anim_id+1), 0);
}

/** The character's last steps: once the turned frame comes it runs to the right. */
template <class Engine>
inline void run_off(PropEntity& e, bool leads, const PropContext& c, Engine& engine) {
    e.x = add_pixels(e.x, 6);
    e.phase = add(e.phase, 1);
    if (leads&&e.phase==kRunFrames) start_again(c, engine);
}

/** Amy gets up, winds up and is off. */
template <class Engine>
inline void run_amy(PropEntity& e, const PropContext& c, Engine& engine) {
    constexpr std::int32_t kWalk = 0x5f5c3, kMove = 0x90000, kGone = 0xeb5c3, kTop = 0x680000;
    if (e.phase==0) {
        next_animation(e, engine);
        ++e.phase;
    } else if (e.phase==1) {
        if (add(e.frame_id, 1)>=e.frame_count) e.phase = 2;
    } else if (e.phase==2) {
        const std::int32_t before = e.run_speed;
        std::int32_t speed = add(before, 0x2000);
        if (speed>kTop) speed = kTop;
        e.run_speed = speed;
        if (before==0||(before<kWalk&&speed>kWalk)) next_animation(e, engine);
        speed = e.run_speed;
        const std::uint32_t wide = static_cast<std::uint32_t>(speed)*(speed<kWalk ? 60u : 80u);
        const std::int32_t rate = static_cast<std::int32_t>(wide)/0x60000;
        e.anim_speed = static_cast<std::int16_t>(speed<kWalk ? rate+0x14 : rate);
        if (e.run_speed<kMove) return;
        e.x = add_pixels(e.x, 6);
        if (e.run_speed>=kGone) ++e.phase;
    } else if (e.phase==3) {
        start_again(c, engine);
        ++e.phase;
    }
}
}  // namespace detail

template <class Engine>
inline void state_character(PropEntity& e, const PropContext& c, Engine& engine) {
    engine.animate(e);
    if (c.st->go==0) return;
    switch (e.scratch) {
        case 0:
        case 1:
            if (e.phase==0) {
                detail::next_animation(e, engine);
                e.phase = 1;
            } else if (e.phase==1) {
                if (engine.frame_mark(e)==kTurned) e.phase = 2;
            } else {
                detail::run_off(e, e.scratch==0, c, engine);
            }
            break;
        case 2: e.x = detail::add_pixels(e.x, 6); break;
        case 3:
        case 4:
            if (e.phase==0) {
                if (e.scratch==4) engine.wake_robos(e.scratch);
                e.phase = 1;
            } else if (e.phase==1) {
                // Once for each that has passed: the animation starts again at the same frame.
                const auto off = [&] {
                    detail::next_animation(e, engine);
                    e.phase = 2;
                };
                if (e.scratch==3) {
                    engine.for_each_prop([&](std::int32_t x, std::int32_t scratch) {
                        if (scratch==2&&detail::pixels(x)>=detail::pixels(e.x)) off();
                    });
                } else {
                    engine.for_each_robo([&](std::int32_t x, std::uint8_t id) {
                        if (id==e.scratch&&detail::pixels(x)>=detail::pixels(e.x)+0x30) off();
                    });
                }
            } else if (e.phase==2) {
                if (engine.frame_mark(e)==kTurned) e.phase = 3;
            } else {
                detail::run_off(e, true, c, engine);
            }
            break;
        case 5: detail::run_amy(e, c, engine); break;
        default: break;
    }
}

template <class Engine>
inline void prop_update(PropEntity& e, const PropContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case kStateStatic: state_static(e, engine); break;
        case kStateIcon: engine.animate(e); break;
        case kStateCountdown: state_countdown(e, c, engine); break;
        case kStateCharacter: state_character(e, c, engine); break;
        default: break;
    }
}

template <class Engine>
inline void prop_draw(PropEntity& e, Engine& engine) {
    if (e.type!=6||e.subtype>1) {
        engine.draw(e, e.x, e.y, e.screen_coords!=0);
        return;
    }
    if (e.subtype==0) {   // one icon fewer than there are continues: the character on the screen is the last one
        const std::int32_t count = e.continues<10 ? e.continues : 10;
        const std::int32_t width = engine.frame_width(e);
        std::int32_t x = detail::add_pixels(e.x, -(width*(count-2)/2));
        for (std::int32_t i = 1; i<count; ++i) {
            engine.draw(e, x, e.y, e.screen_coords!=0);
            x = detail::add_pixels(x, width);
        }
        return;
    }
    std::int32_t x = e.x, y = e.y;
    const std::int32_t seconds = e.scratch/60;
    if (seconds<0) {
        for (int i = 0; i<2; ++i) {
            engine.draw_number(16, x, y);
            x = detail::add_pixels(x, -8);
        }
        return;
    }
    std::int32_t part = 1;
    for (int i = 0; i<2; ++i, part *= 10) {
        const std::int32_t digit = seconds/part%10;
        y = detail::add_pixels(y, engine.number_height(digit)/2+1);
        engine.draw_number(digit, x, y);
        x = detail::add_pixels(x, -8);
        y = detail::add_pixels(y, -1-engine.number_height(digit)/2);
    }
}

// ---- UIText ----------------------------------------------------------------------------------------------------

struct TextEntity {
    std::int32_t x = 0, y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::uint16_t length = 0;
    std::uint16_t list_id = 0;
    std::int32_t align = 0;
    std::int32_t highlighted = 0;
    std::uint16_t anim_id = 0;
};

struct TextStatic {
    std::uint16_t frames = 0xffff;
    std::int32_t on_screen = 0;
    std::uint8_t draw_group = 0;
};

inline void text_stage_load(TextStatic& st, std::int32_t act) {
    st.on_screen = 1;
    st.draw_group = act==0 ? 0x10 : 2;
}

template <class Engine>
inline void text_create(TextEntity& e, const TextStatic& st, bool in_editor, Engine& engine) {
    engine.set_animation(e, e.list_id);
    if (in_editor) return;
    e.active = 2;
    e.visible = 1;
    e.draw_group = st.draw_group;
    if (!engine.has_text(e)) engine.set_text(e, "UNTITLED");
    engine.prepare_text(e, e.list_id);
}

template <class Engine>
inline void text_update(TextEntity& e, Engine& engine) {
    if (e.anim_id!=e.list_id+e.highlighted) engine.set_animation(e, static_cast<std::uint16_t>(e.list_id+e.highlighted));
}

template <class Engine>
inline void text_draw(TextEntity& e, const TextStatic& st, Engine& engine) {
    std::int32_t x = e.x;
    const std::int32_t width = engine.text_width(e, e.list_id, e.length);
    if (e.align==1) x = detail::add(x, -static_cast<std::int32_t>(static_cast<std::uint32_t>(width)<<15));
    else if (e.align==2) x = detail::add(x, -static_cast<std::int32_t>(static_cast<std::uint32_t>(width)<<16));
    engine.draw_text(e, x, e.y, st.on_screen!=0);
}

// ---- S3K_EndingSetup -------------------------------------------------------------------------------------------

constexpr std::int32_t kActContinue = 3;

struct SetupStatic {
    std::int32_t character = 0;
    std::int32_t started = 0;
};

template <class Engine>
inline void setup_stage_load(SetupStatic& st, TextStatic& text, Engine& engine) {
    engine.copy_palette(3, 0xd0, 0, 0xd0, 0x10);
    text.frames = engine.load_text_frames();
    engine.copy_palette(5, 0xa0, 0, 0xa0, 0x20);
    st.character = 0;
    st.started = 0;
}

/** Whose place for the characters played (scene +4), 0 for none. */
inline std::int32_t place_of(std::int32_t characters) {
    switch (characters&0xff) {
        case 1: return (characters&~0xff)!=0 ? 1 : 2;
        case 2: return 3;
        case 4: return 4;
        case 8: return 5;
        default: return 0;
    }
}

template <class Engine>
inline void setup_static_update(SetupStatic& st, std::int32_t characters, std::int32_t center_x, Engine& engine) {
    if (st.started!=0) return;
    engine.hide_players();
    engine.for_each_text([&](TextEntity& text, bool is_continue) {
        text.draw_group = 1;
        if (!is_continue) return;
        text.x = detail::set_pixels(text.x, center_x);
        if (const std::int32_t place = place_of(characters); place!=0) st.character = place;
        if (st.character==0) return;
        engine.for_each_marker([&](std::int32_t x, std::int32_t parameter) {
            if (parameter!=st.character) return;
            engine.for_each_camera([&](s3k_camera::CameraEntity& camera, s3k_camera::CameraScreen& screen) {
                camera.bound_l = detail::pixels(x)-center_x;
                camera.bound_t = 0;
                s3k_camera::update_screen(camera, screen);
            });
        });
        engine.for_each_prop_active([&](std::int32_t parameter, std::uint8_t& active) {
            active = parameter<=0||parameter==st.character ? 2 : 0;
        });
    });
    st.started = 1;
}

// ---- EggRobo ---------------------------------------------------------------------------------------------------

struct RoboEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t timer = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t body_frame = 0;
    std::int32_t legs_frame = 0;
    std::int16_t box_left = 0, box_top = 0;
    std::int16_t box_right = 0, box_bottom = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::uint8_t start_direction = 0;
    std::uint8_t type = 0;
    std::uint8_t id = 0;
    std::int32_t hover = 0;
    std::uint8_t hover_up = 0;
    std::int32_t body_y = 0;
    std::int32_t shown_y = 0;
};

struct RoboZone {
    std::uint8_t group_low = 0, group_high = 0;
    std::int32_t timer = 0;
};

inline void robo_create(RoboEntity& e, std::uintptr_t data, const RoboZone& zone) {
    e.active = 4;
    e.range_x = e.range_y = 0x40*0x10000;
    e.visible = 1;
    e.draw_fx = 1;
    e.draw_group = zone.group_low;
    e.type = static_cast<std::uint8_t>((data!=0 ? data : e.type)&0xf);
    state_set(e.state, kStateRoboSetUp);
    e.start_x = e.x;
    e.start_y = e.y;
    e.start_direction = e.direction;
}

template <class Engine>
inline void state_robo_set_up(RoboEntity& e, const RoboZone& zone, Engine& engine) {
    e.active = 2;
    if (e.type!=4) return;
    e.range_x = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.range_x)<<4);
    e.range_y = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.range_y)<<4);
    engine.set_animation(e, 0x70, 0);
    engine.set_animation(e, 0x90, 1);
    state_set(e.state, kStateRoboFlyBy);
    e.box_left = e.box_top = -16;
    e.box_right = e.box_bottom = 16;
    e.draw_group = zone.group_high;
    e.draw_fx = 1;
    e.x = e.start_x;
    e.y = e.start_y;
    e.hover = 0xc000;
    e.hover_up = e.hover_up==0;
    e.timer = 0;
    e.vel_y = detail::set_pixels(e.vel_y, 1);
    e.vel_x = detail::set_pixels(e.vel_x, 6);
}

template <class Engine>
inline void robo_update(RoboEntity& e, const RoboZone& zone, Engine& engine) {
    const bool flies = e.state.callback==kStateRoboFlyBy;
    if (flies) {
        e.shown_y = e.body_y;
        e.body_y = e.y;
    }
    if (e.state.timer!=0) --e.state.timer;
    if (flies) {
        s3k_fire_breath::hover(e.hover, e.hover_up, 0xc000, 0x1000);
        e.vel_y = e.hover;
        e.x = detail::add(e.x, e.vel_x);
        e.y = detail::add(e.y, e.vel_y);
        ++e.timer;
        e.legs_frame = e.vel_y<0 ? 2 : e.vel_y<0x2000 ? 1 : 0;
    } else if (e.state.callback==kStateRoboSetUp) {
        state_robo_set_up(e, zone, engine);
    }
    if (engine.on_screen(e)||engine.start_on_screen(e)) return;
    e.x = e.start_x;
    e.y = e.start_y;
    e.direction = e.start_direction;
    robo_create(e, 0, zone);
    e.timer = 0;
}

template <class Engine>
inline void robo_draw(RoboEntity& e, const RoboZone& zone, Engine& engine) {
    engine.draw(e, 0x90, e.x, e.y);
    e.body_frame = 2;
    engine.draw(e, 0x70, e.x, e.shown_y!=0 ? e.shown_y : e.y);
    e.body_frame = zone.timer&1;
    engine.draw(e, 0x70, e.x, e.y);
}

}  // namespace s3k_continue
