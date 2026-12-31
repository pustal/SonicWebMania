// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

namespace s3k_hud {

enum Animator : int {
    kHud = 0,
    kNumbers = 1,
    kHyperNumbers = 2,
    kLifeIcon = 3,
    kLivesNumbers = 4,
    kIcon = 5,
    kMarker = 6,
    kButtonsBack = 7,
    kButton = 8,
    kButtonFrame = 9,
    kButton2 = 10,
    kButtonAnim = 11,
    kButton3 = 12,
    kAnimatorCount = 13,
};

constexpr std::uint64_t kPlayerStateGhost = 0x1e63a0;     // a state in which the prompt's button is dimmed
constexpr std::uint64_t kPlayerStateDeath = 0x1e7ac0;
constexpr std::uint64_t kPlayerStateDrown = 0x1e7f80;
constexpr std::uint64_t kPlayerStateDeathHold = 0x1e7bf0;

struct HudEntity {
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    std::uint64_t state = 0;
    std::int32_t score_x = 0, score_y = 0;
    std::int32_t time_x = 0, time_y = 0;
    std::int32_t rings_x = 0, rings_y = 0;
    std::int32_t lives_x = 0, lives_y = 0;
    std::int32_t life_frames[4]{};
    std::int32_t lives[4]{};
    std::int32_t super_offset = 0;
    std::uint64_t screen_states[4]{};
    std::int32_t screen_score[4][2]{};
    std::int32_t screen_time[4][2]{};
    std::int32_t screen_rings[4][2]{};
    std::int32_t screen_lives[4][2]{};
    std::int32_t screen_index = 0;
    std::int32_t time_flash = 0;
    std::int32_t ring_flash = 0;
    std::uint8_t hide_time = 0;
    std::uint8_t hide_rings = 0;
    std::int32_t frame[kAnimatorCount]{};      // the animators' +8
    std::int16_t anim[kAnimatorCount]{};
    std::uint16_t frame_count[kAnimatorCount]{};
    std::uint8_t show_ms = 0;
};

struct HudPlayer {
    std::int32_t x = 0, y = 0;
    std::uint16_t class_id = 0;
    std::int32_t rings = 0;
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t hyper_ring = 0;
    std::uint64_t state = 0;
    std::uint64_t camera = 0;
    std::uint16_t player_id = 0;
    std::int32_t character = 0;
    std::int32_t super_state = 0;
    std::uint8_t controller = 0;
    std::int32_t field_2c4 = 0;
    std::int32_t field_308 = 0;
};

/** The static (0x34 bytes). */
struct HudStatic {
    std::uint16_t class_id = 0;
    std::uint16_t field_2 = 0;
    std::uint16_t frames = 0;                  // +4: HUD.bin
    std::uint16_t button_frames = 0;           // +6: SuperButtons.bin
    std::uint16_t sfx_click = 0;
    std::uint16_t sfx_starpost = 0;
    std::uint8_t show_prompt = 0;
    std::int32_t marker_timer = 0;
    std::int32_t swap_timers[4]{};
};

struct HudScreen {
    std::int32_t x = 0, y = 0, width = 0, height = 0;
};

/** The scene, SceneInfo and the globals the HUD reads and writes. */
struct HudScene {
    bool in_editor = false;
    std::int32_t screen_id = 0;
    std::int32_t debug_mode = 0;
    std::int32_t time_enabled = 0;
    std::uint8_t ms = 0, seconds = 0, minutes = 0;
    std::int32_t game_mode = 0;                // scene +0
    std::uint8_t scene_4 = 0;                  // scene +4
    std::int32_t swap_queue = 0;
    std::int32_t field_4c33f0 = 0;
    std::int32_t ring_style = 0;
    std::int32_t competition = 0;
    std::int32_t lives_override = 0;
    std::int32_t hud_visible = 0;
    std::int32_t lives_visible = 0;
    std::int32_t mode_3510 = 0;
    std::int32_t field_4c3524 = 0;
    std::int32_t field_4c3528 = 0;
    std::int32_t options = 0;
    std::int32_t time_capped = 0;
    std::int32_t timer = 0;
    std::uint8_t zone_draw_group = 0;
    std::uint16_t player_class = 0;            // Player static +0 (0 without one)
    std::uint8_t game_flag_39 = 0;
    std::int32_t input_global = 0;             // *the device the prompt's buttons were drawn for
    std::uint8_t life_icons = 0;               // 0 shows the generic life icon
    HudScreen screens[4];
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t v, int s) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<s);
}
inline std::int32_t mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
/** The highest set bit's index, -1 for none. */
inline std::int32_t top_bit(std::int32_t v) {
    std::int32_t n = -1;
    while (v>0) v >>= 1, ++n;
    return n;
}

template <class Engine>
inline void draw_at(HudEntity& e, int which, std::int32_t x, std::int32_t y, Engine& engine) {
    engine.draw_sprite(e, which, x, y, true);
}
}  // namespace detail

template <class Engine>
inline void draw_numbers(HudEntity& e, int which, std::int32_t& x, std::int32_t y, std::int32_t value,
                         std::int32_t digits, Engine& engine) {
    if (digits==0) {
        if (value>0) {
            for (std::int32_t v = value; v>0; v /= 10) ++digits;
        } else {
            digits = 1;
        }
    }
    if (digits<=0) return;
    std::int32_t mult = 1;
    for (std::int32_t i = 0; i<digits; ++i) {
        e.frame[which] = value/mult%10;
        detail::draw_at(e, which, x, y, engine);
        x = detail::add(x, -detail::shl(engine.frame_width(e, which, e.frame[which]), 16));
        mult = detail::mul(mult, 10);
    }
}

/** the static's initialiser. */
inline void static_init(HudStatic& s) {
    s = HudStatic{};
    s.frames = 0xffff;
    s.button_frames = 0xffff;
    s.sfx_click = 0xffff;
    s.sfx_starpost = 0xffff;
}

template <class Engine>
inline void update_buttons(HudEntity& e, const HudStatic& s, Engine& engine) {
    const struct { int which; int key; std::int32_t fallback; } buttons[3] = {
        {kButton, 0x68, 3}, {kButton3, 0x68, 3}, {kButton2, 0x80, 4}};
    for (const auto& b : buttons) {
        const std::int32_t type = engine.input_type();
        std::uint16_t anim;
        std::int32_t frame;
        if (type==1||static_cast<std::uint32_t>(type-9)<=3) {
            std::uint8_t controller = engine.player(0).controller;
            if (engine.device(controller)==-2) controller = 1;
            frame = engine.button_frame(engine.key_map(controller, b.key));
            anim = 1;
        } else {
            anim = static_cast<std::uint16_t>(type);
            frame = b.fallback;
        }
        engine.set_animation(e, b.which, s.button_frames, anim, true, frame);
    }
}

template <class Engine>
inline void create(HudEntity& e, const HudStatic& s, HudScene& c, Engine& engine) {
    if (c.in_editor) return;
    c.game_flag_39 = 0;
    e.active = 2;
    e.visible = 1;
    e.draw_group = c.zone_draw_group;
    e.score_x = 0x100000;
    e.score_y = 0x90000;
    e.time_x = e.score_x;
    e.time_y = detail::add(e.score_y, 0x100000);
    e.rings_x = e.score_x;
    e.rings_y = detail::add(e.time_y, 0x100000);
    e.lives_x = e.score_x;
    e.lives_y = detail::shl(detail::add(c.screens[0].height, -8), 16);
    e.super_offset = -0x200000;
    for (int i = 0; i<4; ++i) {
        e.screen_score[i][0] = e.score_x, e.screen_score[i][1] = e.score_y;
        e.screen_time[i][0] = e.time_x, e.screen_time[i][1] = e.time_y;
        e.screen_rings[i][0] = e.rings_x, e.screen_rings[i][1] = e.rings_y;
        e.screen_lives[i][0] = e.lives_x, e.screen_lives[i][1] = e.lives_y;
    }
    engine.set_animation(e, kHud, s.frames, 0, true, 0);
    engine.set_animation(e, kNumbers, s.frames, 1, true, 0);
    engine.set_animation(e, kHyperNumbers, s.frames, 9, true, 0);
    engine.set_animation(e, kLifeIcon, s.frames, 2, true, 0);
    engine.set_animation(e, kIcon, s.frames, 0xf, true, 0);
    const bool s3k = static_cast<std::uint32_t>(c.ring_style-4)<=2;
    engine.set_animation(e, kLivesNumbers, s.frames, s3k ? 0xe : 1, true, 0);
    engine.set_animation(e, kMarker, s.frames, c.game_mode==1 ? 0xd : 8, true, 0);
    engine.set_animation(e, kButtonsBack, s.button_frames, 0, true, 0);
    engine.set_animation(e, kButtonFrame, s.frames, 0xa, true, 2);
    engine.set_animation(e, kButtonAnim, s.frames, 0xa, true, 1);
    update_buttons(e, s, engine);
    engine.add_viewable("Show HUD", e);
}

template <class Engine>
inline void update(HudEntity& e, Engine& engine) {
    e.hide_time = 0;
    e.hide_rings = 0;
    if (e.anim[kButtonAnim]==0xb) engine.process_animation(e, kButtonAnim);
}

constexpr std::uint64_t kStateMoveOut = 0x1cfb80;

/** the HUD leaves to the left as the game is over (game_over.hpp): 8 px a frame, each part when the one
 * before is more than 32 px ahead; past -80 px with the lives it is no longer active (the competition's stays). */
inline void state_move_out(HudEntity& e, const HudScene& c) {
    const bool vs = c.game_mode==3;
    std::int32_t& score = vs ? e.screen_score[e.screen_index][0] : e.score_x;
    std::int32_t& time = vs ? e.screen_time[e.screen_index][0] : e.time_x;
    std::int32_t& rings = vs ? e.screen_rings[e.screen_index][0] : e.rings_x;
    std::int32_t& lives = vs ? e.screen_lives[e.screen_index][0] : e.lives_x;
    constexpr std::int32_t kStep = 8*0x10000, kGap = 32*0x10000;
    score -= kStep;
    if (time-score>kGap) time -= kStep;
    if (rings-time>kGap) rings -= kStep;
    if (lives-rings>kGap) lives -= kStep;
    if (lives<-80*0x10000&&!vs) e.active = 0;
}

template <class Engine>
inline void late_update(HudEntity& e, const HudStatic& s, const HudScene& c, Engine& engine) {
    if (c.game_mode==3) {
        e.screen_index = 0;
        while (e.screen_index<engine.screen_count()) {
            if (e.screen_states[e.screen_index]!=0) engine.run_state(e, e.screen_index);
            ++e.screen_index;
        }
    } else if (e.state!=0) {
        engine.run_state(e, -1);
    }
    const auto follow = [&] {
        if (c.input_global==0||c.input_global==3||c.input_global==0xff) update_buttons(e, s, engine);
        if (e.super_offset<0x180000) e.super_offset = detail::add(e.super_offset, 0x80000);
    };
    if (c.game_mode<2) {
        const HudPlayer& p0 = engine.player(0);
        const std::int32_t emeralds = engine.save_emeralds();
        if (c.time_enabled==1&&p0.rings>=50&&p0.super_state<2&&emeralds==0x7f) {
            follow();
        } else if (e.super_offset>-0x200000) {
            e.super_offset = detail::add(e.super_offset, -0x80000);
        }
    } else if (c.game_mode==2) {
        if (s.show_prompt!=0) {
            follow();
        } else if (e.super_offset>-0x400000) {
            e.super_offset = detail::add(e.super_offset, -0x80000);
        }
    }
}

template <class Engine>
inline void stage_load(HudStatic& s, const HudScene& c, Engine& engine) {
    const char* hud = "Global/HUD.bin";
    const char* buttons = "Global/SuperButtons.bin";
    if (c.ring_style>=0) {
        if (c.ring_style<=1) hud = "S1_Global/HUD.bin", buttons = "S1_Global/SuperButtons.bin";
        else if (c.ring_style==2) hud = "S2_Global/HUD.bin", buttons = "S2_Global/SuperButtons.bin";
        else if (static_cast<std::uint32_t>(c.ring_style-4)<=2) hud = "3K_Global/HUD.bin", buttons = "3K_Global/SuperButtons.bin";
    }
    s.frames = engine.load_frames(hud);
    engine.load_frames(buttons);   // as the original: not kept (+6 stays)
    s.sfx_click = engine.get_sfx("Stage/Click.wav");
    s.sfx_starpost = engine.get_sfx("Global/StarPost.wav");
    s.show_prompt = 0;
}

namespace detail {
/** Draw's hex digits of the debug position: four, 8 px each. */
template <class Engine>
inline void draw_hex(HudEntity& e, std::int32_t& x, std::int32_t y, std::int32_t value, Engine& engine) {
    std::int32_t d = 1;
    for (int i = 0; i<4; ++i) {
        e.frame[kNumbers] = value/d&0xf;
        draw_at(e, kNumbers, x, y, engine);
        x = add(x, -0x80000);
        d = shl(d, 4);
    }
}
/** The digits of the time: @p count of them (each its width back). */
template <class Engine>
inline void draw_digits(HudEntity& e, std::int32_t& x, std::int32_t y, std::int32_t value, int count,
                        Engine& engine) {
    std::int32_t d = 1;
    for (int i = 0; i<count; ++i) {
        e.frame[kNumbers] = value/d%10;
        draw_at(e, kNumbers, x, y, engine);
        x = add(x, -shl(engine.frame_width(e, kNumbers, e.frame[kNumbers]), 16));
        d = mul(d, 10);
    }
}
}  // namespace detail

template <class Engine>
inline void draw(HudEntity& e, HudStatic& s, HudScene& c, Engine& engine) {
    using detail::add;
    using detail::shl;
    if (c.hud_visible==0) return;
    if (c.mode_3510==4) {
        c.field_4c3524 = 1;
        return;
    }
    HudPlayer& player = engine.player(static_cast<std::uint16_t>(c.screen_id));
    if (c.mode_3510==2) {
        c.field_4c3524 = 1;
    } else {
        std::int32_t score_x, score_y, time_x, time_y, rings_x, rings_y;
        if (c.game_mode!=3) {
            score_x = e.score_x, score_y = e.score_y, time_x = e.time_x, time_y = e.time_y;
            rings_x = e.rings_x, rings_y = e.rings_y;
            if (s.marker_timer>0) {
                engine.process_animation(e, kMarker);
                engine.draw_sprite(e, kMarker, player.x, player.y, false);
                --s.marker_timer;
            }
        } else {
            const int i = c.screen_id;
            score_x = e.screen_score[i][0], score_y = e.screen_score[i][1];
            time_x = e.screen_time[i][0], time_y = e.screen_time[i][1];
            rings_x = e.screen_rings[i][0], rings_y = e.screen_rings[i][1];
            if (c.competition!=0) {
                engine.for_each_player(c.player_class, [&](HudPlayer& other) {
                    if (&other==&player) return;
                    e.frame[kMarker] = other.player_id;
                    engine.draw_sprite(e, kMarker, other.x, other.y, false);
                });
            }
        }
        const std::int32_t super_offset = e.super_offset;
        e.ring_flash = player.rings==0 ? (c.timer>>3)&1 : 0;
        const bool late = c.minutes==9&&c.game_mode<2&&(c.options&0x20)==0;
        e.time_flash = (late||c.game_flag_39==1) ? (c.timer>>3)&1 : 0;

        // The score.
        e.frame[kHud] = 0;
        detail::draw_at(e, kHud, score_x, score_y, engine);
        std::int32_t x = add(score_x, 0x630000);
        draw_numbers(e, kNumbers, x, add(score_y, 0xb0000), player.score, 0, engine);

        // The time.
        e.frame[kHud] = add(e.time_flash, 1);
        detail::draw_at(e, kHud, time_x, time_y, engine);
        if (e.hide_time==0||(c.timer&8)!=0) {
            e.frame[kHud] = e.show_ms!=0 ? 0xc : 0x14;
            detail::draw_at(e, kHud, time_x, time_y, engine);
            const std::int32_t y = add(shl(engine.frame_height(e, kNumbers, 0), 16), time_y);
            if (e.show_ms!=0) {
                x = add(time_x, 0x630000);
                detail::draw_digits(e, x, y, c.ms, 2, engine);
                x = add(x, -0x80000);
            } else {
                x = add(time_x, 0x4b0000);
            }
            if (c.minutes>9||c.time_capped!=0) {
                detail::draw_digits(e, x, y, 59, 2, engine);
                x = add(x, -0x80000);
                e.frame[kNumbers] = 9;
                detail::draw_at(e, kNumbers, x, y, engine);
                x = add(x, -shl(engine.frame_width(e, kNumbers, e.frame[kNumbers]), 16));
            } else {
                detail::draw_digits(e, x, y, c.seconds, 2, engine);
                x = add(x, -0x80000);
                if (c.minutes>9&&(c.options&0x20)!=0) {
                    detail::draw_digits(e, x, y, c.minutes, 2, engine);
                } else {
                    detail::draw_digits(e, x, y, c.minutes, 1, engine);
                }
            }
        }

        // The rings.
        e.frame[kHud] = add(e.ring_flash, 3);
        detail::draw_at(e, kHud, rings_x, rings_y, engine);
        if (e.hide_rings==0||(c.timer&8)!=0) {
            x = add(rings_x, e.show_ms!=0 ? 0x630000 : 0x4b0000);
            const std::int32_t y = add(shl(engine.frame_height(e, kNumbers, 0), 16), rings_y);
            if (player.hyper_ring==1) {
                draw_numbers(e, kHyperNumbers, x, y, player.rings, 0, engine);
                x = add(x, -0x40000);
                e.frame[kHyperNumbers] = 10;
                detail::draw_at(e, kHyperNumbers, x, y, engine);
            } else {
                draw_numbers(e, kNumbers, x, y, player.rings, 0, engine);
            }
        }

        if (c.debug_mode!=0) {
            if (player.camera!=0) {
                const HudScreen& sc = c.screens[engine.camera_screen(player.camera)];
                std::int32_t y = 0x180000;
                x = shl(add(sc.width, -0x10), 16);
                detail::draw_hex(e, x, y, sc.y, engine);
                x = add(x, -0x90000);
                detail::draw_hex(e, x, y, sc.x, engine);
                x = shl(add(sc.width, -0x10), 16);
                y = add(y, 0x100000);
                detail::draw_hex(e, x, y, static_cast<std::int16_t>(player.y>>16), engine);
                x = add(x, -0x90000);
                detail::draw_hex(e, x, y, static_cast<std::int16_t>(player.x>>16), engine);
            }
        } else if (!(super_offset>-0x400000&&c.game_mode==2)&&super_offset>-0x200000) {
            x = add(shl(c.screens[c.screen_id].width, 16), -super_offset);
            engine.draw_sprite(e, kButtonsBack, x, 0x140000, true);
            x = add(x, -0x140000);
            const std::int32_t can = engine.can_super();
            const bool ok = can!=0;   // without the callback (-1) the button is lit
            if (player.state!=kPlayerStateGhost&&player.field_2c4==1&&ok) {
                engine.draw_sprite(e, kButton, x, 0x140000, true);
            } else {
                e.ink = 1;
                engine.draw_sprite(e, kButton, x, 0x140000, true);
                e.ink = 0;
            }
        }
    }

    // The lives.
    if (c.lives_visible==0) return;
    std::int32_t x = e.lives_x;
    const std::int32_t y = e.lives_y;
    std::int32_t count, icon;
    if ((c.options&0x40)!=0) {
        count = c.lives_override;
        icon = e.frame_count[kLifeIcon]-1;
        e.frame[kLifeIcon] = icon;
        e.frame[kIcon] = icon;
    } else {
        count = e.lives[player.player_id];
        icon = detail::top_bit(player.character);
        e.frame[kLifeIcon] = icon;
        e.frame[kIcon] = icon;
        if (c.scene_4==2&&(c.field_4c33f0&0x10)!=0) e.frame[kIcon] = e.frame_count[kIcon]-1;
    }
    if (c.life_icons==0) {
        icon = e.frame_count[kLifeIcon]-2;
        e.frame[kLifeIcon] = icon;
    }
    if (icon>=0) {
        e.life_frames[player.player_id] = icon;
        e.lives[player.player_id] = player.lives;
    } else {
        e.frame[kLifeIcon] = e.life_frames[player.player_id];
        --count;
    }
    engine.draw_sprite(e, kLifeIcon, x, y, true);
    if (c.game_mode==1) {
        for (std::int32_t& t : s.swap_timers) if (t>0) --t;
        x = add(x, 0x140000);
        const HudPlayer& sidekick = engine.player(1);
        if (sidekick.class_id==0) return;
        std::int32_t f = detail::top_bit(sidekick.character);
        e.frame[kLifeIcon] = f;
        if (f>=0&&(s.swap_timers[0]&4)==0) {
            const bool dying = sidekick.state==kPlayerStateDeath||sidekick.state==kPlayerStateDrown
                ||sidekick.state==kPlayerStateDeathHold;
            if (!dying||sidekick.field_308==0) engine.draw_sprite(e, kLifeIcon, x, y, true);
        }
        x = add(x, 0x140000);
        engine.set_animation(e, kLifeIcon, s.frames, 0xc, true, 0);
        for (int i = 0; i<3; ++i) {
            f = detail::top_bit((c.swap_queue>>(8*i))&0xff);
            e.frame[kLifeIcon] = f;
            if (f>=0&&(s.swap_timers[1+i]&4)==0) engine.draw_sprite(e, kLifeIcon, x, y, true);
            x = add(x, 0x100000);
        }
        engine.set_animation(e, kLifeIcon, s.frames, 2, true, 0);
        return;
    }
    if (static_cast<std::uint32_t>(c.ring_style-4)<=2) {
        engine.draw_sprite(e, kIcon, x, y, true);
        e.frame[kHud] = 0xe;
        if (c.field_4c3528!=0) {
            x = 0xe0000;
            detail::draw_at(e, kHud, x, y, engine);
            x = 0x3a0000;
        } else {
            detail::draw_at(e, kHud, x, y, engine);
            x = add(x, 0x290000);
        }
        draw_numbers(e, kLivesNumbers, x, y, count, 0, engine);
    } else {
        e.frame[kHud] = 0xe;
        detail::draw_at(e, kHud, x, y, engine);
        x = add(x, 0x300000);
        if (player.lives<10) x = add(x, -0x80000);
        draw_numbers(e, kNumbers, x, y, count, 0, engine);
    }
}

}  // namespace s3k_hud
