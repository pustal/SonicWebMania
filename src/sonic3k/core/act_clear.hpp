// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include <initializer_list>

#include "player_state_air.hpp"

namespace s3k_act_clear {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateMoveIn1 = 0x1bd0f0, kStateMoveIn2 = 0x1bd300, kStateMoveIn3 = 0x1bd350,
                        kStateWait1 = 0x1bd810, kStateCount = 0x1bcc00, kStateWait2 = 0x1bd870,
                        kStateWaitForSave = 0x1bd7f0, kStateEndEvent = 0x1bcd70, kStateRecover = 0x1bd4d0;
constexpr std::uint64_t kPlayerVictory = 0x1ec7a0, kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0,
                        kPlayerFlyTo = 0x1e89e0, kPlayerReturn = 0x1eb890, kPlayerHoldRespawn = 0x1ea790,
                        kPlayerGlideLeft = 0x1e9290, kPlayerGlideRight = 0x1e9930, kPlayerGlideDrop = 0x1e8fc0;
constexpr std::uint64_t kAnimalFlyOff = 0x1be940;

/** The results' animators: the lines (HUD animation 0), the digits (1), the leader's name (3), "GOT THROUGH" (4),
 * the act (5). A line's second word is drawn with one of its own. */
enum Part { kLine = 0xd0, kDigit = 0xf0, kName = 0x110, kThrough = 0x130, kAct = 0x150 };

struct ActClear {
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t recover_timer = 0;
    std::int32_t time_bonus = 0;
    std::int32_t ring_bonus = 0;
    std::int32_t cool_bonus = 0;
    std::int32_t total = 0;
    std::int32_t field_8c = 0;
    std::uint8_t show_cool = 0;
    std::int32_t name_x = 0, name_y = 0;
    std::int32_t through_x = 0, through_y = 0;
    std::int32_t time_x = 0, time_y = 0;
    std::int32_t ring_x = 0, ring_y = 0;
    std::int32_t cool_x = 0, cool_y = 0;
    std::int32_t total_x = 0, total_y = 0;
    std::uint64_t player = 0;
    std::int32_t line_frame = 0;
    std::uint16_t line_animation = 0;
    std::int32_t digit_frame = 0;
    std::int32_t name_frame = 0;
    std::uint16_t name_count = 0;
    std::int32_t through_frame = 0;
    std::int32_t act_frame = 0;
    std::uint8_t icon = 0;
    std::int32_t list_pos = 0;
};

struct ActClearStatic {
    std::uint16_t frames = 0;
    std::uint16_t sfx_add = 0;
    std::uint16_t sfx_total = 0;
    std::uint16_t sfx_event = 0;
    std::uint8_t saving = 0;
    std::int32_t next_act = 0;
    std::uint8_t ended = 0;
    std::uint8_t no_save = 0;
    std::uint8_t no_time_bonus = 0;
    std::uint8_t running = 0;
    std::uint8_t long_wait = 0;
    std::int32_t no_music = 0;
    std::int32_t no_victory = 0;
    std::int32_t victory = 0;
};

/** The player's part the victory pose sets. */
struct ClearPlayer {
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 0;
    StateSlot state;
    StateSlot slot_100;
    StateSlot slot_110;
    std::uint16_t anim_speed = 0;
    std::uint16_t frames = 0;
    std::int32_t character = 0;
    std::int32_t control_lock = 0;
    std::int32_t skidding = 0;
    std::int32_t field_2c4 = 0;
};

/** State_Victory's part. */
struct VictoryPlayer {
    std::int32_t on_ground = 0;
    std::uint16_t frames = 0;
    std::int32_t was_on_ground = 0;
};

/** What State_MoveInPt1 needs of player 1 and the sidekick. */
struct FollowPlayer {
    std::int32_t x = 0, y = 0;
    std::uint8_t active = 0;
    StateSlot state;
    std::int32_t sidekick = 0;
};

/** A player when the next act starts. */
struct NextPlayer {
    std::int32_t rings = 0;
    std::int32_t next_life = 0;
};

/** The Animals' part. */
struct ClearAnimal {
    std::uint8_t direction = 0;
    StateSlot state;
    std::int32_t behaviour = 0;
};

struct Context {
    ActClearStatic* st = nullptr;
    bool in_editor = false;
    std::uint16_t* list_pos = nullptr;
    std::uint8_t* centi = nullptr;
    std::uint8_t* seconds = nullptr;
    std::uint8_t* minutes = nullptr;
    std::int32_t debug_mode = 0;
    std::int32_t mode = 0;                // the scene's +0
    std::int32_t characters = 1;          // the scene's +4, the leader in the low byte
    std::int32_t* scene_c = nullptr;
    std::int32_t* act_mode = nullptr;
    std::int32_t* scene_c30b8 = nullptr;
    std::int32_t* cool_bonus = nullptr;   // +player 1's
    std::int32_t* cool_kept = nullptr;    // +the cool bonus was set
    std::uint8_t options = 0;
    std::int32_t characters_33f0 = 0;
    std::int32_t save_slot = -1;
    std::uint8_t draw_group = 0;
    std::int32_t act = 0;
    std::int32_t zone_18 = 0;
    StateSlot* zone_state = nullptr;
    std::int32_t* offscreen_timer = nullptr;
    std::uint16_t sfx_pose = 0;
    std::int32_t* music_250 = nullptr;
    std::int32_t screen_x = 0, screen_y = 0, screen_width = 0, screen_center = 0;
};

namespace detail {
constexpr std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
constexpr std::int32_t neg(std::int32_t a) { return static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(a)); }
constexpr std::int32_t shl(std::int32_t a, int n) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<n); }
constexpr std::int32_t px(std::int32_t a) { return shl(a, 16); }
}  // namespace detail

/** Engine: load_frames(path), get_sfx(path). */
template <class Engine>
inline void stage_load(ActClearStatic& s, std::int32_t ring_style, Engine& eng) {
    s.frames = eng.load_frames(ring_style==0||ring_style==1 ? "S1_Global/HUD.bin" : ring_style==2 ? "S2_Global/HUD.bin"
                               : ring_style>=4&&ring_style<=6 ? "3K_Global/HUD.bin" : "Global/HUD.bin");
    s.sfx_add = eng.get_sfx("Global/ScoreAdd.wav");
    s.sfx_total = eng.get_sfx("Global/ScoreTotal.wav");
    s.sfx_event = eng.get_sfx("Special/Event.wav");
    s.running = 0;
    s.no_save = 0;
    s.no_music = 0;
    s.victory = 0;
}

inline void static_update(ActClearStatic& s) {
    if (s.victory!=0) s.victory = detail::add(s.victory, -1);
}

/** The time bonus by the scene's time; keep: the one there is (none given). */
inline std::int32_t time_bonus(const Context& c, std::int32_t keep) {
    const int s = *c.seconds;
    switch (*c.minutes) {
        case 0: return s<30 ? 50000 : s<45 ? 10000 : 5000;
        case 1: return s<30 ? 4000 : 3000;
        case 2: return 2000;
        case 3: return 1000;
        case 4: return 500;
        case 5: return 100;
        case 9: return (c.options&0x20)==0&&c.mode<2&&c.mode!=1&&c.debug_mode==0&&s==59 ? 100000 : keep;
        default: return keep;
    }
}

/** Engine: leader() player 1's entity as a number, leader_rings(), set_animation(e, part, frames, animation,
 * force, frame), name_count(e) the name animation's frames. */
template <class Engine>
inline void create(ActClear& e, const Context& c, Engine& eng) {
    using detail::px;
    if (c.in_editor) {
        e.icon = 1;
        return;
    }
    e.draw_group = c.draw_group;
    e.active = 2;
    if (e.icon>=1) {
        state_set(e.state, 0);
        return;
    }
    e.list_pos = *c.list_pos;
    c.st->running = 1;
    e.visible = 1;
    state_set(e.state, kStateMoveIn1);
    e.recover_timer = 0;
    e.field_8c = 0;
    e.player = eng.leader();
    if (c.st->no_time_bonus==0) e.time_bonus = time_bonus(c, e.time_bonus);
    e.ring_bonus = static_cast<std::int32_t>(static_cast<std::uint32_t>(eng.leader_rings())*100u);
    e.cool_bonus = *c.cool_bonus;
    *c.cool_kept = 0;
    // The positions from the screen's middle (16.16): the first two lines come from both sides, the bonuses from
    // the right. The cool bonus' line is above the screen.
    e.show_cool = 1;
    e.name_x = px(-272), e.name_y = px(64);
    e.through_x = px(400), e.through_y = px(84);
    e.time_x = px(516), e.time_y = px(121);
    e.ring_x = px(582), e.ring_y = px(137);
    e.cool_x = px(870);
    e.cool_y = static_cast<std::int32_t>((static_cast<std::uint32_t>(e.cool_y)&0xffffu)|0xff800000u);
    e.total_x = px(646), e.total_y = px(165);
    const std::uint16_t frames = c.st->frames;
    const std::uint8_t who = static_cast<std::uint8_t>(c.characters);
    eng.set_animation(e, kLine, frames, 0, true, 0);
    eng.set_animation(e, kDigit, frames, 1, true, 0);
    eng.set_animation(e, 0x170, frames, 0, true, 12);
    eng.set_animation(e, kName, frames, 3, true, who==2 ? 1 : who==4 ? 2 : who==8 ? 3 : who==0x10||who==0x20 ? 4 : 0);
    if (who==2&&(c.characters_33f0&0x10)!=0) e.name_frame = e.name_count-1;
    eng.set_animation(e, kThrough, frames, 4, true, 0);
    eng.set_animation(e, kAct, frames, 5, true, c.st->next_act>0 ? c.st->next_act-1 : c.act>=1);
    if (who==4) e.act_frame = detail::add(e.act_frame, 2);
}

/** a number, its last digit at x, 8 px a digit; digits 0: as many as it has. */
template <class Engine>
inline void draw_number(ActClear& e, std::int32_t& x, std::int32_t y, std::int32_t value, int digits, Engine& eng) {
    if (value<0) {
        for (; digits>0; --digits) {
            e.digit_frame = 0x10;
            eng.draw(e, kDigit, x, y);
            x = detail::add(x, -0x80000);
        }
        return;
    }
    if (digits==0)
        for (std::int32_t v = value; v>0; v /= 10) ++digits;
    if (digits==0) digits = 1;
    for (; digits>0; --digits, value /= 10) {
        e.digit_frame = value%10;
        eng.draw(e, kDigit, x, y);
        x = detail::add(x, -0x80000);
    }
}

template <class Engine>
inline void draw(ActClear& e, const Context& c, Engine& eng) {
    using detail::add;
    using detail::px;
    if (e.icon>=1) return eng.draw_icon();
    const std::uint8_t who = static_cast<std::uint8_t>(c.characters);
    std::int32_t cx = px(c.screen_center);
    const std::int32_t head = who==4 ? add(cx, px(16)) : cx;
    std::int32_t x = add(e.name_x, head);
    eng.draw(e, kName, x, e.name_y);
    e.through_frame = who==0x10||who==4 ? 2 : 0;
    eng.draw(e, kThrough, x, e.name_y);
    x = add(e.through_x, head);
    e.through_frame = who==4 ? 3 : 1;
    eng.draw(e, kThrough, x, e.through_y);
    eng.draw(e, kAct, x, e.through_y);
    cx = add(cx, px(6));
    // The bonuses' lines: the first word, the player's or the common second one, the number.
    const auto by_character = [&](int other, int tails, int knuckles, int amy) {
        const std::int32_t p = eng.leader_character();
        return p==2 ? tails : p==4 ? knuckles : p==8 ? amy : other;
    };
    const auto line = [&](std::int32_t lx, std::int32_t ly, int first, int second, std::int32_t value) {
        std::int32_t at = add(add(lx, px(-92)), cx);
        e.line_frame = first;
        eng.draw(e, kLine, at, ly);
        at = add(at, px(50));
        e.line_frame = second;
        eng.draw_word(e, e.line_animation, second, at, ly);
        e.line_frame = 10;
        at = add(at, px(137));
        draw_number(e, at, add(ly, px(11)), value, 0, eng);
    };
    line(e.time_x, e.time_y, 1, by_character(8, 0x15, 0x16, 0x17), e.time_bonus);
    line(e.ring_x, e.ring_y, 5, by_character(8, 0x15, 0x16, 0x17), e.ring_bonus);
    if (e.show_cool==1) line(e.cool_x, e.cool_y, 15, 8, e.cool_bonus);
    x = add(add(e.total_x, px(-72)), cx);
    e.line_frame = by_character(9, 0x18, 0x19, 0x1a);
    eng.draw_word(e, e.line_animation, e.line_frame, x, e.total_y);
    e.line_frame = 10;
    x = add(x, px(167));
    draw_number(e, x, add(e.total_y, px(11)), e.total, 0, eng);
}

/** Engine: for_each_active_player(f), player_animation(p, animation, force) at frame 0 (it sets the
 * animation's speed), park_input(p), run_state(p), update_player(p). */
template <class Engine>
inline void victory(const Context& c, Engine& eng) {
    if (c.st->no_victory!=0) return;
    eng.for_each_active_player([&](ClearPlayer& p) {
        if (p.state.callback==kPlayerFlyTo||p.state.callback==kPlayerReturn) return;
        p.skidding = 0;
        p.control_lock = 0;
        p.field_2c4 = 0;
        if (p.state.callback==kPlayerVictory) return;
        if (p.on_ground==1||p.state.callback==kPlayerGround) {
            p.vel_x = 0;
            p.vel_y = 0;
            p.ground_speed = 0;
            state_set(p.state, kPlayerVictory);
            state_set(p.slot_100, 0);
            state_set(p.slot_110, kPlayerVictory);
            if (c.zone_18!=0) eng.park_input(p);
            eng.player_animation(p, 0x1f, true);
            eng.run_state(p);
            eng.update_player(p);
            return;
        }
        switch (p.state.callback) {
            case kPlayerAir: case kPlayerGlideDrop: break;
            case kPlayerGlideLeft: case kPlayerGlideRight:
                p.vel_x /= 2;
                eng.player_animation(p, 0x48, true);
                state_set(p.state, kPlayerGlideDrop);
                break;
            default:
                eng.player_animation(p, 0xf, true);
                if (p.character!=2) p.anim_speed >>= 2;
                state_set(p.state, kPlayerAir);
                break;
        }
    });
    c.st->victory = 2;
}

/** the player's: the pose once it lands. Engine: stop_sfx(sfx), player_animation(p, animation, force). */
template <class Engine>
inline void state_victory(VictoryPlayer& p, const Context& c, Engine& eng) {
    if (p.on_ground==0||p.was_on_ground==0) return;
    eng.stop_sfx(c.sfx_pose);
    eng.player_animation(p, 0x1f, false);
}

/** the bonuses' lines to their places; in State_MoveInPt3 the jingle and State_WaitPt1. Engine:
 * play_track(track, stop). */
template <class Engine>
inline void state_move_in3(ActClear& e, const Context& c, Engine& eng) {
    constexpr std::int32_t kPlace = -10*0x10000, kStep = -0x100000;
    const auto move = [](std::int32_t& x) {
        if (x>kPlace) x = detail::add(x, kStep);
        if (x>kPlace) return false;
        x = kPlace;
        return true;
    };
    move(e.time_x);
    move(e.ring_x);
    move(e.cool_x);
    if (move(e.total_x)&&e.state.callback==kStateMoveIn3) {
        if (c.st->no_music==0) eng.play_track(6, true);
        state_set(e.state, kStateWait1);
    }
    victory(c, eng);
}

/** Engine: follow(slot) the Player entity of slot 0 or 1, or null; sidekick_offscreen(p). */
template <class Engine>
inline void state_move_in1(ActClear& e, const Context& c, Engine& eng) {
    if (e.through_x>0) e.through_x = detail::add(e.through_x, -0x100000);
    if (e.name_x<0) e.name_x = detail::add(e.name_x, 0x100000);
    int there = 0;
    if (e.name_x>=0) {
        e.name_x = 0;
        ++there;
    }
    if (e.through_x<=0) {
        e.through_x = 0;
        ++there;
    }
    if (e.timer==0&&c.zone_18!=0) {
        FollowPlayer* lead = eng.follow(0);
        FollowPlayer* p = eng.follow(1);
        if (p!=nullptr&&p->sidekick!=0&&p->state.callback!=kPlayerFlyTo&&p->state.callback!=kPlayerReturn) {
            std::int32_t apart = detail::add(p->y, detail::neg(lead->y));
            if (apart<0) apart = detail::neg(apart);
            if (p->x>detail::px(detail::add(c.screen_x, c.screen_width))&&apart<=0x100000) {
                *c.offscreen_timer = -0xe10;
            } else {
                *c.offscreen_timer = 0xf0;
                eng.sidekick_offscreen(*p);
                const std::uint64_t s = p->state.callback;
                if (s==kPlayerFlyTo||s==kPlayerReturn||s==kPlayerHoldRespawn) {
                    p->active = 2;
                    p->y = detail::px(detail::add(c.screen_y, -0x10));
                }
            }
        }
    }
    e.timer = detail::add(e.timer, 1);
    if (there==2) {
        e.timer = 0;
        state_set(e.state, kStateMoveIn2);
    }
    state_move_in3(e, c, eng);
    victory(c, eng);
}

template <class Engine>
inline void state_move_in2(ActClear& e, const Context& c, Engine& eng) {
    e.timer = detail::add(e.timer, 1);
    if (e.timer==1) {
        e.timer = 0;
        state_set(e.state, kStateMoveIn3);
    }
    state_move_in3(e, c, eng);
    victory(c, eng);
}

template <class Engine>
inline void state_wait1(ActClear& e, const Context& c, Engine& eng) {
    e.timer = detail::add(e.timer, 1);
    if ((c.st->long_wait==0&&e.timer==0x122)||e.timer==0x186) {
        e.timer = 0;
        state_set(e.state, kStateCount);
    }
    victory(c, eng);
}

template <class Engine>
inline void state_count(ActClear& e, const Context& c, Engine& eng) {
    for (std::int32_t* bonus : {&e.time_bonus, &e.ring_bonus, &e.cool_bonus}) {
        if (*bonus<=0) continue;
        e.total = detail::add(e.total, 100);
        *bonus = detail::add(*bonus, -100);
        eng.give_score(e.player, 100);
    }
    if (eng.skip_pressed(e.player)) {
        const std::int32_t rest = detail::add(detail::add(e.time_bonus, e.cool_bonus), e.ring_bonus);
        eng.give_score(e.player, rest);
        e.total = detail::add(e.total, rest);
        e.time_bonus = e.ring_bonus = e.cool_bonus = 0;
    }
    if (detail::add(detail::add(e.time_bonus, e.cool_bonus), e.ring_bonus)>0) {
        e.timer = detail::add(e.timer, 1);
        if (e.timer==2) {
            e.timer = 0;
            eng.play_sfx(c.st->sfx_add);
        }
    } else {
        e.timer = 0;
        state_set(e.state, kStateWait2);
        eng.play_sfx(c.st->sfx_total);
    }
    *c.music_250 = -1;
    victory(c, eng);
}

/** Engine: fade_out(speed, colour). */
template <class Engine>
inline void go_on(ActClear& e, const Context& c, Engine& eng) {
    if (c.st->next_act>0) {
        e.timer = 0;
        state_set(e.state, kStateEndEvent);
    } else if (c.zone_state->callback!=0) {
        state_set(e.state, kStateEndEvent);
    } else {
        state_set(e.state, 0);
        eng.fade_out(10, 0);
    }
}

template <class Engine>
inline void state_wait2(ActClear& e, const Context& c, Engine& eng) {
    e.timer = detail::add(e.timer, 1);
    if (e.timer!=0x78) return;
    e.timer = 0;
    *c.scene_c = 0;
    const bool save = c.save_slot!=-1&&c.st->no_save==0;
    if (c.st->next_act>0) {
        eng.save_stats();
        eng.clear_kept();
        eng.reset_star_posts();
        eng.store_save();
        if (save) {
            c.st->saving = 1;
            eng.save_game();
        }
    } else if (c.mode==3) {
        eng.set_scene("Presentation & Menus", "Menu Main");
    } else {
        *c.scene_c30b8 = 1;
        eng.save_stats();
        eng.clear_kept();
        eng.reset_star_posts();
        if (c.act>0) eng.clear_save_e0();
        eng.store_save();
        if (save) {
            const std::int32_t id = eng.scene_id();
            if (eng.in_level_list()) eng.mark_cleared(id);
            c.st->saving = 1;
            eng.save_game();
        }
        ++*c.list_pos;
        if (!eng.valid_scene()) eng.set_scene("Presentation & Menus", "Title Screen");
    }
    if (c.st->saving!=0) state_set(e.state, kStateWaitForSave);
    else go_on(e, c, eng);
}

template <class Engine>
inline void state_wait_for_save(ActClear& e, const Context& c, Engine& eng) {
    if (c.st->saving==0) go_on(e, c, eng);
}

/** Engine: for_each_player(f), reset_stats(p),
 * for_each_active_animal(f), run_zone_state(callback) the Zone's act end, reset(e). */
template <class Engine>
inline void state_end_event(ActClear& e, const Context& c, Engine& eng) {
    constexpr std::int32_t kOut = 0x200000;
    e.timer = detail::add(e.timer, 1);
    e.name_x = detail::add(e.name_x, -kOut);
    if (e.timer>=3) e.through_x = detail::add(e.through_x, kOut);
    if (e.timer>=5) e.time_x = detail::add(e.time_x, kOut);
    if (e.timer>=7) e.ring_x = detail::add(e.ring_x, kOut);
    if (e.timer>=9) {
        e.cool_x = detail::add(e.cool_x, kOut);
        e.total_x = detail::add(e.total_x, kOut);
    }
    if (e.total_x<=detail::px(512)) return;
    const auto run_act_end = [&] {   // the state runner, then the slot emptied
        if (c.zone_state->timer!=0) --c.zone_state->timer;
        if (c.zone_state->callback!=0) eng.run_zone_state(c.zone_state->callback);
        state_set(*c.zone_state, 0);
    };
    const auto animals = [&] {
        eng.for_each_active_animal([](ClearAnimal& a) {
            if (a.behaviour==1) {
                a.behaviour = 0;
                a.direction = 1;
            } else if (a.behaviour==4) {
                state_set(a.state, kAnimalFlyOff);
            }
        });
    };
    if (c.st->next_act>0) {
        c.st->ended = 1;
        c.st->next_act = 0;
        *c.centi = 0;
        *c.seconds = 0;
        *c.minutes = 0;
        eng.for_each_player([&](NextPlayer& p) {
            p.rings = 0;
            p.next_life = 100;
            eng.reset_stats(p);
        });
        animals();
        run_act_end();
    } else if (c.zone_state->callback!=0) {
        animals();
        if (c.zone_18!=0) {
            e.timer = 0;
            state_set(e.state, kStateRecover);
        } else {
            run_act_end();
            *c.act_mode = 1;
        }
    }
    if (e.state.callback!=kStateRecover) eng.reset(e);
}

template <class Engine>
inline void update(ActClear& e, const Context& c, Engine& eng) {
    if (e.icon>=1) {
        e.visible = eng.icon_visible() ? 1 : 0;
        return;
    }
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateMoveIn1: state_move_in1(e, c, eng); break;
        case kStateMoveIn2: state_move_in2(e, c, eng); break;
        case kStateMoveIn3: state_move_in3(e, c, eng); break;
        case kStateWait1: state_wait1(e, c, eng); break;
        case kStateCount: state_count(e, c, eng); break;
        case kStateWait2: state_wait2(e, c, eng); break;
        case kStateWaitForSave: state_wait_for_save(e, c, eng); break;
        case kStateEndEvent: state_end_event(e, c, eng); break;
        default: eng.run_state(e, e.state.callback); break;
    }
}

}  // namespace s3k_act_clear
