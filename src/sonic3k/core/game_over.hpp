// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"
#include "save_game.hpp"
#include "starpost.hpp"

namespace s3k_game_over {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateMoveIn = 0x1ccec0;
constexpr std::uint64_t kStateWaitComp = 0x1cda30;
constexpr std::uint64_t kStateWait = 0x1cd6f0;
constexpr std::uint64_t kHudStateMoveOut = 0x1cfb80;

constexpr std::uint16_t kAnimGameOver = 6;   // in HUD.bin; its frames 0 and 1 are the two words
constexpr std::uint16_t kAnimTimeOver = 7;
constexpr std::int32_t kSlideFrames = 0x78;
constexpr std::int32_t kWaitFrames = 0x1a4;  // seven seconds
constexpr std::int32_t kTrackGameOver = 8;
constexpr float kMusicFadeSpeed = 0.05f;
constexpr std::uint8_t kTimeLimit = 10;      // minutes

struct GameOverEntity {
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t player_id = 0;
    std::int32_t left_x = 0, left_y = 0;
    std::int32_t right_x = 0, right_y = 0;
    std::int32_t letters[16] = {};
    std::int32_t frame = 0;
    std::uint16_t anim = 0;
};

struct GameOverStatic {
    std::int32_t mask = 0;
    std::uint16_t frames = 0xffff;
};

/** What the object reads and writes elsewhere. */
struct Context {
    GameOverStatic* st = nullptr;
    std::int32_t game_mode = 0;                // scene +0
    std::int32_t ring_style = 4;
    std::int32_t mode_3510 = 0;
    std::uint8_t options = 0;
    bool in_editor = false;
    std::uint8_t minutes = 0;
    std::int32_t screen_id = 0;
    std::uint16_t list_pos = 0;
    std::int32_t width = 0, center_x = 0, center_y = 0;
    std::uint8_t zone_draw_group = 0;
    std::int32_t time_over = 0;
    std::int32_t press = 0;                    // the pad's A, B, C, X and START (their press fields or-ed)

    s3k_save::Slot* slot = nullptr;            // the save's slot in use
    s3k_starpost::StarPostStatic* posts = nullptr;
    std::int32_t* kept_post = nullptr;
    std::int32_t* kept_time[3] = {};
    std::int32_t* time_capped = nullptr;
    std::int32_t* field_c3354 = nullptr;
    std::int32_t* aiz_flag = nullptr;
    std::int32_t* characters = nullptr;        // scene +4
    std::int32_t* character_queue = nullptr;
    std::int32_t* character_flags = nullptr;
};

template <class Engine>
inline void stage_load(const Context& c, Engine& engine) {
    const std::int32_t style = c.ring_style;
    const char* path = "Global/HUD.bin";
    if (style==0||style==1) path = "S1_Global/HUD.bin";
    else if (style==2) path = "S2_Global/HUD.bin";
    else if (style>=4&&style<=6) path = "3K_Global/HUD.bin";
    c.st->frames = engine.load_frames(path);
    c.st->mask = 0;
}

template <class Engine>
inline void create(GameOverEntity& e, bool time_over, const Context& c, Engine& engine) {
    if (c.in_editor) return;
    e.active = 1;
    e.visible = 1;
    engine.set_animation(e, c.st->frames, time_over ? kAnimTimeOver : kAnimGameOver, true, time_over ? 1 : 0);
    constexpr std::int32_t kLetters[8] = {-72, -55, -38, -21, 12, 29, 46, 63};
    for (std::int32_t i = 0; i<8; ++i) e.letters[2*i] = kLetters[i]*0x10000;
    e.left_x = 0;
    e.left_y = c.center_y*0x10000;
    e.right_x = c.width*0x10000;
    e.right_y = c.center_y*0x10000;
    e.draw_group = c.zone_draw_group;
    state_set(e.state, kStateMoveIn);
    engine.for_each_hud([](std::uint8_t& active, StateSlot& state) {
        active = 1;
        state_set(state, kHudStateMoveOut);
    });
}

template <class Engine>
inline void draw(GameOverEntity& e, const Context& c, Engine& engine) {
    if (c.game_mode==3&&c.screen_id!=e.player_id) return;
    e.frame = 0;
    engine.draw(e, e.left_x, e.left_y);
    e.frame = 1;
    engine.draw(e, e.right_x, e.right_y);
}

/** from now on the time shows 9:59 and does not run out again. Engine: save_cap() (the save's file
 * written, when it is there). */
template <class Engine>
inline void cap_time(const Context& c, Engine& engine) {
    if (c.mode_3510!=0||*c.time_capped!=0) return;
    c.slot->minutes = kTimeLimit;
    c.slot->seconds = 0;
    *c.time_capped = 1;
    engine.save_cap();
}

template <class Engine>
inline void restart_time(s3k_save::Slot& slot, const Context& c, Engine& engine) {
    slot.minutes = 0;
    slot.seconds = 0;
    const bool capped = slot.post_id!=0||engine.check_folder("3K_LRZB")||engine.check_folder("3K_DEZB");
    if (capped) {
        slot.minutes = kTimeLimit;
        slot.seconds = 0;
    }
    c.posts->stored_ms = 0;
    c.posts->stored_seconds = 0;
    c.posts->stored_minutes = capped ? kTimeLimit : 0;
    *c.kept_time[0] = capped ? kTimeLimit : 0;
    *c.kept_time[1] = 0;
    *c.kept_time[2] = 0;
    if (capped) cap_time(c, engine);
}

template <class Engine>
inline void state_move_in(GameOverEntity& e, const Context& c, Engine& engine) {
    const std::int32_t center = c.center_x*0x10000;
    e.left_x += 16*0x10000;
    if (e.left_x>=center) e.left_x = center;
    e.right_x -= 16*0x10000;
    if (e.right_x<=center) e.right_x = center;
    if (e.timer==0&&c.game_mode!=3) {
        engine.api_618();
        engine.clear_music_stack();
        engine.play_track(kTrackGameOver, true);
    }
    if (++e.timer!=kSlideFrames) return;
    e.timer = 0;
    state_set(e.state, c.game_mode==3||c.time_over==1 ? kStateWaitComp : kStateWait);
}

namespace detail {
/** Mode 1 (a team of characters): the game goes on with the one that is left. */
inline void lone_character(const Context& c, s3k_save::Slot& slot) {
    *c.characters &= 0xff;
    slot.characters = *c.characters;
    std::int32_t bit = -1;
    for (std::int32_t v = *c.characters; v>0; v >>= 1) ++bit;
    if (bit>=0) {
        *c.character_flags = 1<<bit;
        slot.character_flags = static_cast<std::uint8_t>(1<<bit);
    }
    slot.character_queue = *c.character_queue;
}
}  // namespace detail

template <class Engine>
inline void state_wait(GameOverEntity& e, const Context& c, Engine& engine) {
    ++e.timer;
    if (c.press==1&&e.timer<kWaitFrames) e.timer = kWaitFrames;
    if (e.timer!=kWaitFrames) return;
    engine.clear_music_stack();
    engine.music_fade_out(kMusicFadeSpeed);
    if (c.game_mode!=3) {
        s3k_save::Slot& slot = *c.slot;
        if (e.anim==kAnimGameOver) {
            if (*c.time_capped==1||c.minutes>=kTimeLimit) restart_time(slot, c, engine);
            *c.time_capped = 0;
            *c.kept_post = -1;
            if ((c.options&0x20)==0) *c.kept_time[0] = *c.kept_time[1] = *c.kept_time[2] = 0;
            c.field_c3354[0] = c.field_c3354[1] = 0;
            *c.aiz_flag = 0;
            const char* scene = "Title Screen";
            if (c.game_mode<2) {
                const bool go_on = slot.continues>0;
                slot.lives = 1;
                if (go_on) {
                    slot.list_pos = c.list_pos;
                    slot.score = 0;
                    slot.next_life = 0;
                    scene = "Continue";
                }
                if (c.game_mode==1) detail::lone_character(c, slot);
                engine.set_scene("Presentation & Menus", scene);
                if (!go_on) engine.save_file();
            } else {
                engine.set_scene("Presentation & Menus", scene);
            }
        } else {
            restart_time(slot, c, engine);
            for (std::int32_t& v : c.posts->stats) v = 0;
        }
    }
    engine.start_fade_out(10, 0);
}

/** the state runner behind it. */
template <class Engine>
inline void update(GameOverEntity& e, const Context& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case kStateMoveIn: state_move_in(e, c, engine); break;
        case kStateWaitComp: state_set(e.state, kStateWait); break;
        case kStateWait: state_wait(e, c, engine); break;
        default: break;
    }
}

/** SceneInfo's clock and the Zone's and ActClear's fields the limit writes. */
struct LimitScene {
    std::int32_t time_enabled = 0;
    std::uint8_t ms = 0, seconds = 0, minutes = 0;
    std::uint8_t options = 0;
    std::int32_t time_capped = 0;
    std::int32_t time_over = 0;
    std::uint8_t no_time_bonus = 0;
};

template <class Engine>
inline void time_limit(LimitScene& s, Engine& engine) {
    if (s.time_enabled!=0&&s.time_capped==0&&s.minutes>=kTimeLimit&&(s.options&0x20)==0) {
        s.minutes = kTimeLimit;
        s.seconds = 0;
        s.ms = 0;
        s.time_enabled = 0;
        engine.hurt_sound();
        engine.for_each_player([](std::int32_t sidekick, std::uint8_t& death_type) {
            if (sidekick==0) death_type = 1;
        });
        s.time_over = 1;
        engine.run_time_over();
    }
    if (engine.has_act_clear()) s.no_time_bonus = (s.minutes==59&&s.seconds==59)||s.time_capped!=0 ? 1 : 0;
}

}  // namespace s3k_game_over
