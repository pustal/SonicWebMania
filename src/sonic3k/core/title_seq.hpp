// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include <cstring>

#include "player_state_air.hpp"

namespace s3k_title_seq {

using s3k_player::StateSlot;
using s3k_player::state_run;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x2f80c0, kStateFadeIn = 0x2f7e10, kStateWaitSega = 0x2f8bd0,
                        kStateFadeBG = 0x2f7d50, kStateAnimate = 0x2f79e0, kStateWaitActivate = 0x2f8a70,
                        kStateFlashToTitle = 0x2f8040, kStateNavigate = 0x2f83e0, kStateFadeOut = 0x2f7f30,
                        kStateFadeInEx = 0x2f7eb0, kStateWaitEx = 0x2f8b40, kStateFadeOutEx = 0x2f7f70;
constexpr std::uint64_t kDrawFade = 0x2f7610, kDrawFadeEx = 0x2f7640, kDrawFadeOutEx = 0x2f76c0, kDrawEx = 0x2f75b0,
                        kDrawFlash = 0x2f7740;
constexpr std::uint64_t kStateEmblem = 0x2f7360, kStateBannerSway = 0x2f7160, kStateBannerTMFade = 0x2f7330,
                        kStateTornado = 0x2f73d0;
constexpr float kMusicFade = 0.035f;
constexpr std::int32_t kExtraLogo = 0x1000;       // the scene's flag for the other logo
constexpr std::int32_t kFrameTime = 0xf00000;     // a picture of the intro is 240 px high
constexpr std::uint8_t kHiddenGroup = 16;         // a layer in this draw group is not drawn
constexpr int kPictures = 12;

/** The TitleSeq static, byte for byte. */
struct TitleSeqStatic {
    std::uint16_t class_id = 0, pad_2 = 0;
    std::uint16_t sfx_sega = 0xffff, sfx_button = 0xffff, sfx_fail = 0xffff, sfx_emerald = 0xffff;
    std::uint16_t sfx_ring = 0xffff, pad_e = 0;
    std::uint32_t colours[2][7] = {};
    std::int32_t timer = 0;
    std::uint16_t intro_layer = 0;
    std::uint8_t times[kPictures] = {8, 8, 5, 5, 5, 5, 7, 16, 12, 11, 10, 5};
    std::int8_t selection = 0;
    std::uint8_t blue_spheres = 0;
    std::uint8_t code_levels[8] = {1, 1, 2, 2, 1, 1, 1, 1};
    std::uint8_t code_flag[7] = {1, 1, 1, 2, 2, 2, 1};
    std::uint8_t code_logo[12] = {16, 16, 16, 16, 16, 16, 1, 2, 2, 2, 4, 8};
    std::uint8_t levels[12] = {}, flag[12] = {}, logo[12] = {};
    std::uint8_t levels_count = 0, flag_count = 0, logo_count = 0;
    std::uint8_t pad_9e[2] = {};
};
static_assert(sizeof(TitleSeqStatic)==0xa0, "the static must match the original layout");

/** The scene's globals the title uses. */
struct TitleGlobals {
    std::int32_t field_0 = 0, field_a28a4 = 0;
    std::int32_t flags_c2cb4 = 0;
    std::int32_t frame = 0;
    std::int32_t flags = 0;
    std::int32_t level_select = 0;
    std::int32_t game = 4;                        // +4 is Sonic 3 & Knuckles
    std::int32_t field_4c34c0 = 0;
    std::int32_t start = 0;                       // +1 starts the menu by itself
    std::int32_t field_4c3544 = 0;
    std::int32_t intro_seen = 0;
    std::int32_t session[6] = {};
};

struct Screen {
    std::int32_t x = 0, y = 0, width = 0, height = 0, center_x = 0, center_y = 0;
};

/** The buttons just pressed on any controller, and the stick's directions. */
struct Buttons {
    bool up = false, down = false, left = false, right = false, a = false, b = false, y = false, start = false;
    bool stick_up = false, stick_down = false, stick_left = false, stick_right = false;
};

struct Layer {
    std::uint8_t* draw_group = nullptr;
    std::int32_t* scroll_pos = nullptr;
};

/** The TitleSeq entity. */
struct TitleSeqEntity {
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw;
    std::int16_t timer = 0;
};
constexpr int kLogoPart = 0x80;           // its animator

struct TitleElementEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int16_t blink = 0;
    std::int32_t frame = 0;
    std::uint8_t type = 0;
    std::int32_t start_x = 0;
    std::int32_t start_y = 0;
    std::int32_t sway = 0;
    std::uint8_t sub = 0;
};
enum ElementType : std::uint8_t { kEmblem = 0, kBanner = 1, kTornado = 2, kCopyright = 3, kPressStart = 4, kOption = 5 };
constexpr int kElementPart = 0x78, kElementPart2 = 0x98, kElementPart3 = 0xb8;

struct Context {
    TitleSeqStatic* st = nullptr;
    TitleGlobals* scene = nullptr;
    Screen* screen = nullptr;
    Buttons pad;
    bool in_editor = false;
};

inline std::int32_t half(std::int32_t v) { return v/2; }   // towards 0

// ---- TitleSeq ----------------------------------------------------------------------------------------------------

inline void create(TitleSeqEntity& e) {
    e.active = 1;
    e.visible = 1;
    e.draw_group = 15;
    state_set(e.state, kStateInit);
    state_set(e.draw, kDrawFade);
}

/** Engine: stop_music, clear_results, screen_count, set_screen_count, get_sfx, create
 * (the TitleSeq entity), palette_entry(bank, index), layer_id(name). */
template <class Engine>
inline void stage_load(const Context& c, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    eng.stop_music();
    eng.clear_results();
    if (eng.screen_count()>1) eng.set_screen_count(1);
    st.sfx_sega = eng.get_sfx("Stage/Sega.wav");
    st.sfx_button = eng.get_sfx("Stage/Button.wav");
    st.sfx_fail = eng.get_sfx("Global/Fail.wav");
    st.sfx_emerald = eng.get_sfx("Stage/SuperEmerald.wav");
    st.sfx_ring = eng.get_sfx("Global/Ring.wav");
    eng.create();
    for (int i = 0; i<2; ++i)
        for (int k = 0; k<7; ++k) st.colours[i][k] = eng.palette_entry(1, static_cast<std::uint8_t>(k+16*i));
    st.intro_layer = eng.layer_id("Intro Animation");
    c.screen->x = 216-c.screen->center_x;
    c.screen->y = 120-c.screen->center_y;
    st.selection = -1;
    st.blue_spheres = 0;
    st.levels_count = st.flag_count = st.logo_count = 0;
    std::memset(st.levels, 0, 8);
    std::memset(st.flag, 0, 8);
    std::memset(st.logo, 0, 8);
    c.scene->field_4c34c0 = -1;
}

/** Engine: copy_palette(from bank, from, to bank, to, count), background() (the layer "BG Title"),
 * line(layer, i) (its scroll line i's position), sin1024. */
template <class Engine>
inline void static_update(const Context& c, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    const std::uint32_t t = static_cast<std::uint32_t>(st.timer);
    eng.copy_palette(1, static_cast<std::uint8_t>(2*(((t>>3)&7)+16)), 0, 237, 2);
    auto layer = eng.background();
    for (int i = 0; i<22; ++i) {
        const std::int32_t sine = eng.sin1024(static_cast<std::int32_t>((t+32u*static_cast<unsigned>(i))*6u))*64;
        eng.line(layer, i+1) = static_cast<std::int32_t>((static_cast<std::int64_t>(sine)*(i*0x4000))>>16);
    }
    st.timer = static_cast<std::int32_t>(t+1);
    c.scene->frame = static_cast<std::int32_t>(static_cast<std::uint32_t>(c.scene->frame)+1)&0x7fff;
}

/** Straight to the title picture, behind a white flash. */
template <class Engine>
inline void to_title(TitleSeqEntity& e, const Context& c, Engine& eng) {
    state_set(e.state, kStateWaitActivate);
    state_set(e.draw, kDrawFlash);
    e.timer = 0xd40;
    *eng.layer(c.st->intro_layer).draw_group = kHiddenGroup;
    *eng.layer(0).draw_group = 0;
}

/** Faded out, the music too, then the scene that is set. */
template <class Engine>
inline void leave(TitleSeqEntity& e, Engine& eng) {
    state_set(e.state, kStateFadeOut);
    state_set(e.draw, kDrawFade);
    eng.music_fade_out(kMusicFade);
}

template <class Engine>
inline void state_init(TitleSeqEntity& e, const Context& c, Engine& eng) {
    TitleGlobals& s = *c.scene;
    eng.clear_session();
    s.field_a28a4 = -1;
    for (auto& v : s.session) v = 0;
    s.flags &= ~(0x2|0x20|0x40|0x80|0x100|0x400|0x800);
    s.flags_c2cb4 &= ~5;
    eng.scene_info_34();
    s.field_0 = 0;
    s.field_4c3544 = 0;
    eng.copy_palette(1, 0, 0, 128, 7);
    if (s.intro_seen!=0) {
        to_title(e, c, eng);
        eng.play_track(0, true);
        return;
    }
    if ((s.flags&kExtraLogo)==0) {
        state_set(e.state, kStateFadeIn);
    } else {
        eng.logo_animation(e, 5, true, 12);
        state_set(e.state, kStateFadeInEx);
        state_set(e.draw, kDrawFadeEx);
        s.flags &= ~kExtraLogo;
        *eng.layer(c.st->intro_layer).draw_group = kHiddenGroup;
        *eng.layer(0).draw_group = kHiddenGroup;
        eng.set_colour(0, 209, 0x000000);
    }
    e.timer = 0x200;
    s.intro_seen = 1;
}

inline void step(TitleSeqEntity& e, int by) { e.timer = static_cast<std::int16_t>(e.timer+by); }

/** Engine: play_sfx, fill(colour, r, g, b) (the screen). */
template <class Engine>
inline void state_fade_in(TitleSeqEntity& e, const Context& c, Engine& eng) {
    step(e, -16);
    if (e.timer>0) return;
    eng.play_sfx(c.st->sfx_sega);
    e.timer = 180;
    state_set(e.state, kStateWaitSega);
    state_set(e.draw, 0);
    eng.fill(0x000000, 0, 0, 0);
}

template <class Engine>
inline void state_fade_in_ex(TitleSeqEntity& e, Engine& eng) {
    step(e, -16);
    if (e.timer>0) return;
    e.timer = 180;
    state_set(e.state, kStateWaitEx);
    state_set(e.draw, kDrawEx);
    eng.fill(0x000000, 0, 0, 0);
}

/** The logo's wait is over: start pressed, or its time. */
inline bool wait_over(TitleSeqEntity& e, const Context& c) {
    if (c.pad.start) return true;
    step(e, -1);
    return e.timer<=0;
}

/** Engine: stop_sfx. */
template <class Engine>
inline void state_wait_ex(TitleSeqEntity& e, const Context& c, Engine& eng) {
    if (!wait_over(e, c)) return;
    eng.stop_sfx(c.st->sfx_sega);
    state_set(e.state, kStateFadeOutEx);
    state_set(e.draw, kDrawFadeOutEx);
    e.timer = 0;
}

template <class Engine>
inline void state_fade_out_ex(TitleSeqEntity& e, const Context& c, Engine& eng) {
    step(e, 16);
    if (e.timer<0x100) return;
    state_set(e.state, kStateFadeIn);
    state_set(e.draw, kDrawFade);
    *eng.layer(c.st->intro_layer).draw_group = 14;
    *eng.layer(0).draw_group = kHiddenGroup;
    eng.set_colour(0, 209, 0xe0e0e0);
    eng.fill(0x000000, 0, 0, 0);
}

template <class Engine>
inline void state_wait_sega(TitleSeqEntity& e, const Context& c, Engine& eng) {
    if (!wait_over(e, c)) return;
    eng.stop_sfx(c.st->sfx_sega);
    state_set(e.state, kStateFadeBG);
    e.timer = 0x100;
}

inline void add_wrap(std::int32_t& v, std::int32_t by) {
    v = static_cast<std::int32_t>(static_cast<std::uint32_t>(v)+static_cast<std::uint32_t>(by));
}

/** Engine: blend_colours(bank, a, b, amount, first, count). */
template <class Engine>
inline void state_fade_bg(TitleSeqEntity& e, const Context& c, Engine& eng) {
    step(e, -16);
    eng.blend_colours(0, c.st->colours[0], c.st->colours[1], 0x100-e.timer, 128, 7);
    if (e.timer>0) return;
    eng.play_track(0, true);
    state_set(e.state, kStateAnimate);
    add_wrap(*eng.layer(c.st->intro_layer).scroll_pos, kFrameTime);
    e.timer = c.st->times[0];
}

/** The buttons pressed this frame as the codes have them. */
inline std::uint8_t code_buttons(const Buttons& p, bool last) {
    return static_cast<std::uint8_t>((p.up||p.stick_up ? 1 : 0)|(p.down||p.stick_down ? 2 : 0)|
                                     (p.left||p.stick_left ? 4 : 0)|(p.right||p.stick_right ? 8 : 0)|(last ? 16 : 0));
}

/** A code's next button: a wrong one starts it over. True with its last one. */
template <int N>
inline bool code_step(const std::uint8_t (&code)[N], std::uint8_t (&typed)[12], std::uint8_t& count, std::uint8_t button) {
    if (count>=N) return false;
    typed[count++] = button;
    if (std::memcmp(code, typed, count)!=0) {
        std::memset(typed, 0, sizeof(typed));
        count = 0;
        return false;
    }
    return count==N;
}

template <class Engine>
inline void code_for_levels(const Context& c, std::uint8_t button, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    if (!code_step(st.code_levels, st.levels, st.levels_count, button)) return;
    eng.play_sfx(st.sfx_ring);
    c.scene->level_select = 1;
}

template <class Engine>
inline void code_for_logo(TitleSeqEntity& e, const Context& c, std::uint8_t button, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    if (!code_step(st.code_logo, st.logo, st.logo_count, button)) return;
    eng.play_sfx(st.sfx_ring);
    c.scene->flags ^= kExtraLogo;
    leave(e, eng);
}

template <class Engine>
inline void state_animate(TitleSeqEntity& e, const Context& c, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    if (c.pad.start) {
        to_title(e, c, eng);
        return;
    }
    int picture = (e.timer>>8)&15;
    std::int8_t left = static_cast<std::int8_t>(e.timer-1);
    if (left<=0) {
        if (++picture==kPictures) {
            to_title(e, c, eng);
            st.levels_count = 0;
            std::memset(st.levels, 0, 8);
            return;
        }
        add_wrap(*eng.layer(st.intro_layer).scroll_pos, kFrameTime);
        left = static_cast<std::int8_t>(st.times[picture]);
    }
    e.timer = static_cast<std::int16_t>((picture<<8)|left);
    if (c.scene->level_select==1) return;
    const std::uint8_t button = code_buttons(c.pad, c.pad.y);
    if (button==0) return;
    code_for_levels(c, button, eng);
    code_for_logo(e, c, button, eng);
}

/** Engine: for_each_element (all TitleElements). */
template <class Engine>
inline void state_wait_activate(TitleSeqEntity& e, Engine& eng) {
    step(e, -0x40);
    if (e.timer>0x200) return;
    eng.for_each_element([](TitleElementEntity& t) {
        if (t.type<=kCopyright&&t.type!=kTornado) t.active = 2;
    });
    state_set(e.state, kStateFlashToTitle);
}

template <class Engine>
inline void state_flash_to_title(TitleSeqEntity& e, Engine& eng) {
    step(e, -0x40);
    if (e.timer>0) return;
    state_set(e.state, kStateNavigate);
    state_set(e.draw, 0);
    e.active = 0;   // until the banner hangs still
    eng.fill(0xffffff, 0, 0, 0);
}

/** The menu's last entry. */
inline std::int8_t last_entry(const Context& c) {
    if (c.scene->level_select!=0) return 4;
    return c.st->blue_spheres!=0 ? 3 : 1;
}

/** Engine: set_scene(name) (in "Presentation & Menus"). */
template <class Engine>
inline void state_navigate(TitleSeqEntity& e, const Context& c, Engine& eng) {
    TitleSeqStatic& st = *c.st;
    const Buttons& p = c.pad;
    if (st.selection==-1) {   // "press start"
        if (c.scene->start==1||p.start||p.a) {
            st.selection = 0;
            eng.play_sfx(st.sfx_emerald);
            st.levels_count = st.flag_count = st.logo_count = 0;
            std::memset(st.levels, 0, 8);
            std::memset(st.flag, 0, 8);
            std::memset(st.logo, 0, 8);
            return;
        }
        if (p.b) return;
        const std::uint8_t button = code_buttons(p, false);
        if (button==0) return;
        code_for_levels(c, button, eng);
        if (code_step(st.code_flag, st.flag, st.flag_count, button)) {
            eng.play_sfx(st.sfx_ring);
            c.scene->flags ^= 0x10;
        }
        code_for_logo(e, c, button, eng);
        return;
    }
    if (p.up||p.stick_up) {
        st.selection = static_cast<std::int8_t>(st.selection-1);
        if (st.blue_spheres==0&&st.selection==3) st.selection = 1;
        if (st.selection<0) st.selection = last_entry(c);
        eng.play_sfx(st.sfx_button);
        return;
    }
    if (p.down||p.stick_down) {
        st.selection = static_cast<std::int8_t>(st.selection+1);
        if (st.blue_spheres==0&&st.selection==2) st.selection = 4;
        if (st.selection>last_entry(c)) st.selection = 0;
        eng.play_sfx(st.sfx_button);
        return;
    }
    if (p.start||p.a) {
        static const char* const kScenes[5] = {"Menu Main", "Menu Comp", "New Blue Spheres Title", "Blue Spheres Title",
                                               "Level Select"};
        if (st.selection<0||st.selection>4) return;
        eng.set_scene(kScenes[st.selection]);
        leave(e, eng);
        return;
    }
    if (p.b) st.selection = -1;
}

/** Engine: load_scene. */
template <class Engine>
inline void state_fade_out(TitleSeqEntity& e, Engine& eng) {
    step(e, 16);
    if (e.timer>=0x280) eng.load_scene();
}

template <class Engine>
inline void update(TitleSeqEntity& e, const Context& c, Engine& eng) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateInit: state_init(e, c, eng); break;
        case kStateFadeIn: state_fade_in(e, c, eng); break;
        case kStateFadeInEx: state_fade_in_ex(e, eng); break;
        case kStateWaitEx: state_wait_ex(e, c, eng); break;
        case kStateFadeOutEx: state_fade_out_ex(e, c, eng); break;
        case kStateWaitSega: state_wait_sega(e, c, eng); break;
        case kStateFadeBG: state_fade_bg(e, c, eng); break;
        case kStateAnimate: state_animate(e, c, eng); break;
        case kStateWaitActivate: state_wait_activate(e, eng); break;
        case kStateFlashToTitle: state_flash_to_title(e, eng); break;
        case kStateNavigate: state_navigate(e, c, eng); break;
        case kStateFadeOut: state_fade_out(e, eng); break;
        default: eng.run_state(e, e.state.callback); break;
    }
}

/** Engine: draw_logo(e, x, y) (its animator on the screen). */
template <class Engine>
inline void draw(TitleSeqEntity& e, const Context& c, Engine& eng) {
    if (e.draw.timer!=0) --e.draw.timer;
    const std::uint64_t d = e.draw.callback;
    const std::int32_t t = e.timer;
    if (d==kDrawFadeEx||d==kDrawFadeOutEx||d==kDrawEx)
        eng.draw_logo(e, c.screen->center_x*65536, c.screen->center_y*65536);
    if (d==kDrawFade||d==kDrawFadeEx) eng.fill(0x000000, t, t-0x80, t-0x100);
    else if (d==kDrawFadeOutEx) eng.fill(0x000000, t, t, t);
    else if (d==kDrawFlash) eng.fill(0xffffff, t, t-0x80, t-0x100);
}

// ---- TitleElement ------------------------------------------------------------------------------------------------

/** with the other logo's flag set its frame shows another part of the sheet. Engine: load_frames,
 * set_frame(frames, animation, frame, x, y, width, height, pivot x, pivot y). */
template <class Engine>
inline void element_stage_load(const TitleGlobals& s, std::uint16_t& frames, Engine& eng) {
    frames = eng.load_frames("3K_Title/Emblem.bin");
    if ((s.flags&kExtraLogo)!=0) eng.set_frame(frames, 5, 12, 209, 193, 285, 76, -142, -38);
}

/** Engine: set_animation(e, part, animation, force, frame). */
template <class Engine>
inline void element_create(TitleElementEntity& e, const Context& c, Engine& eng) {
    e.active = 0;
    e.visible = 1;
    e.draw_group = 4;
    e.start_x = e.x;
    e.start_y = e.y;
    if (c.in_editor) return;
    switch (e.type) {
        case kEmblem:
            eng.set_animation(e, kElementPart, 0, false, 0);
            eng.set_animation(e, kElementPart2, 2, false, 0);
            eng.set_animation(e, kElementPart3, 1, false, 0);
            state_set(e.state, kStateEmblem);
            break;
        case kBanner:
            eng.set_animation(e, kElementPart, 3, false, 0);
            state_set(e.state, kStateBannerSway);
            e.vel_y = 0x40000;
            e.sway = -96*65536;
            break;
        case kTornado:
            eng.set_animation(e, kElementPart, 4, false, 0);
            --e.draw_group;
            state_set(e.state, kStateTornado);
            e.draw_fx = 1;
            e.x = static_cast<std::int32_t>((static_cast<std::uint32_t>(c.screen->x-24)<<16)|(static_cast<std::uint32_t>(e.x)&0xffff));
            break;
        case kCopyright: eng.set_animation(e, kElementPart, 5, true, 0); break;
        case kPressStart: eng.set_animation(e, kElementPart, 5, true, 1); break;
        case kOption: eng.set_animation(e, kElementPart, 5, true, 2*e.sub+2); break;
        default: break;
    }
}

/** Engine: animate(e, part). */
template <class Engine>
inline void state_emblem(TitleElementEntity& e, const Context& c, Engine& eng) {
    if (c.scene->game==4&&(e.start_y>>16)-(e.y>>16)<16) e.y -= 0x10000;
    eng.animate(e, kElementPart2);
    eng.animate(e, kElementPart3);
}

/** the banner drops in and swings into its place, then the rest and the menu appear. Engine:
 * for_each_element, title_seq() (the first TitleSeq, or null). */
template <class Engine>
inline void state_banner_sway(TitleElementEntity& e, const Context& c, Engine& eng) {
    const std::uint8_t before = e.direction;
    add_wrap(e.sway, e.vel_y);
    const std::int32_t at = e.sway>>16;
    if (at==0&&(e.vel_y&~0xff)==-0x5b00) {
        state_set(e.state, kStateBannerTMFade);
        eng.for_each_element([](TitleElementEntity& t) {
            if (t.type==kTornado||t.type==kPressStart||t.type==kOption) t.active = 2;
        });
        if (TitleSeqEntity* seq = eng.title_seq()) seq->active = 2;
    } else {
        if (at<0) {
            e.direction &= 0xfd;
            add_wrap(e.vel_y, 0x4000);
        } else {
            e.direction |= 2;
            add_wrap(e.vel_y, -0x4000);
        }
        if (before!=e.direction) e.vel_y = half(e.vel_y);
    }
    e.y = static_cast<std::int32_t>((c.scene->game==4 ? 98u : 120u)*65536u-static_cast<std::uint32_t>(e.sway));
}

inline void state_banner_tm_fade(TitleElementEntity& e) {
    e.alpha += 16;
    if (e.alpha>=0x100) state_set(e.state, 0);
}

/** across the screen to the right, back lower, and again. */
template <class Engine>
inline void state_tornado(TitleElementEntity& e, const Context& c, Engine& eng) {
    int height = -1;
    if ((e.direction&1)==0) {
        add_wrap(e.x, 0x10000);
        if ((e.x>>16)>=c.screen->x+c.screen->width+128) {
            e.direction |= 1;
            height = 88;
        }
    } else {
        add_wrap(e.x, -0x10000);
        if ((e.x>>16)<=c.screen->x-128) {
            e.direction &= 0xfe;
            height = 72;
        }
    }
    if (height>=0) e.y = (height<<16)|(e.y&0xffff);
    eng.animate(e, kElementPart);
}

template <class Engine>
inline void element_update(TitleElementEntity& e, const Context& c, Engine& eng) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateEmblem: state_emblem(e, c, eng); break;
        case kStateBannerSway: state_banner_sway(e, c, eng); break;
        case kStateBannerTMFade: state_banner_tm_fade(e); break;
        case kStateTornado: state_tornado(e, c, eng); break;
        default: eng.run_state(e, e.state.callback); break;
    }
}

/** Engine: draw_part(e, part, x, y) (in the scene). */
template <class Engine>
inline void element_draw(TitleElementEntity& e, const Context& c, Engine& eng) {
    const std::int8_t selection = c.st->selection;
    switch (e.type) {
        case kEmblem:
            eng.draw_part(e, kElementPart, e.x, e.y);
            eng.draw_part(e, kElementPart2, e.x, e.y);
            eng.draw_part(e, kElementPart3, e.x, e.y);
            return;
        case kBanner:
            e.frame = 0;
            eng.draw_part(e, kElementPart, e.x, e.y);
            if (c.scene->game==4) {
                e.frame = 2;
                eng.draw_part(e, kElementPart, e.x, e.y);
            }
            if (e.state.callback==kStateBannerSway) return;
            e.frame = 1;   // the trademark sign fades in
            if (e.alpha<0x100) e.ink = 2;
            eng.draw_part(e, kElementPart, e.x, e.y);
            e.ink = 0;
            return;
        case kCopyright:
            e.x = static_cast<std::int32_t>((static_cast<std::uint32_t>(c.screen->x+c.screen->width-16)<<16)|(static_cast<std::uint32_t>(e.x)&0xffff));
            e.y = static_cast<std::int32_t>((static_cast<std::uint32_t>(c.screen->y+c.screen->height-12)<<16)|(static_cast<std::uint32_t>(e.y)&0xffff));
            break;
        case kPressStart:
            if (selection!=-1) return;
            e.blink = static_cast<std::int16_t>(e.blink+1);
            if (((e.blink/32)&1)!=0) return;
            eng.draw_part(e, kElementPart, e.x-0x40000, e.y);
            return;
        case kOption:   // two entries at a time
            if (selection==-1||selection/2!=e.sub/2) return;
            e.frame = 2*e.sub+2+(selection==e.sub ? 1 : 0);
            break;
        default: break;
    }
    eng.draw_part(e, kElementPart, e.x, e.y);
}

}  // namespace s3k_title_seq
