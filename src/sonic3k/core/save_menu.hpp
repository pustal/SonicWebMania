// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include <cstring>

#include "player_state_air.hpp"
#include "save_game.hpp"

namespace s3k_save_menu {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateMenuInit = 0x305640, kStateFadeIn = 0x305500, kStateNavigate = 0x305920,
                        kStateCursorMove = 0x305420, kStateGoToStage = 0x305570, kDrawFade = 0x305320;
constexpr std::uint64_t kStateSlotInit = 0x307450, kStateSlotIdle = 0x307d80, kStateSlotActive = 0x3078a0,
                        kStateNoSaveIdle = 0x307870, kStateNoSaveActive = 0x307640, kStateDeleteIdle = 0x307410,
                        kStateDeleteActive = 0x306f70, kStateDeleteFollow = 0x307290, kStateDeleteConfirm = 0x307090,
                        kStateDeleteGoHome = 0x3073c0;
constexpr float kMusicFade = 0.035f;
constexpr std::int32_t kFadeStart = 0x280, kSceneWidth = 0x430;
/** The scene's +4 for each choice of a slot: Sonic and Tails, Knuckles, Tails, Sonic, Amy, Amy and Tails. */
constexpr std::int32_t kPlayers[6] = {0x201, 4, 2, 1, 8, 0x208};
enum Type : std::uint8_t { kNoSave = 0, kSaveSlot = 1, kDelete = 2 };
/** The texts of the scenes' string list. */
enum Text { kTextTitle = 1, kTextNoSave = 2, kTextDelete = 3, kTextClear = 4, kTextZone = 5 };
// The parts of a slot (its animators), of the menu, and a part made for one draw.
constexpr int kBody = 0x70, kText = 0x90, kPlayer = 0xb0, kEggman = 0xd0, kIcon = 0xf0, kNumbers = 0x110,
              kPlayerIcon = 0x130;
constexpr int kMenuText = 0x88, kCursor = 0xa8;

struct MenuStatic {
    std::uint16_t class_id = 0, pad_2 = 0;
    std::uint16_t sfx_button = 0xffff, sfx_move = 0xffff, sfx_move_delete = 0xffff, sfx_start = 0xffff;
    std::uint8_t pad_c[4] = {};
    std::int32_t frame = 0;
    std::uint8_t deleting = 0;
    std::uint8_t leaving = 0, new_game = 0;
    std::uint8_t pad_17[3] = {};
    std::uint8_t locked = 0;
    std::uint8_t pad_1b = 0;
};
static_assert(sizeof(MenuStatic)==0x1c, "the static must match the original layout");

struct SlotStatic {
    std::uint16_t class_id = 0, pad_2 = 0;
    std::uint16_t sfx_button = 0, sfx_delete = 0;
    std::uint16_t frames = 0;
    std::uint16_t deleted = 0;
};

struct SetupStatic {
    std::uint16_t font_frames = 0;
    std::uint8_t load_state = 0, loaded = 0;
    std::uint8_t filter = 0;
};

struct SaveMenuEntity {
    std::int32_t vel_x = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw;
    std::int16_t fade = 0;
    std::int32_t cursor_frame = 0;
    std::int32_t scroll_x = 0;
    std::uint16_t selected = 0;
};

struct SaveSlotEntity {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t body_frame = 0;
    std::uint8_t body_loop = 0;
    std::int32_t player_frame = 0;
    std::int32_t eggman_frame = 0;
    std::uint16_t eggman_anim = 0;
    std::uint16_t eggman_count = 0;
    std::uint8_t eggman_loop = 0;
    std::int32_t icon_frame = 0;
    std::int32_t number_frame = 0;
    std::int32_t player_icon_frame = 0;
    std::int32_t start_x = 0;
    std::int32_t start_y = 0;
    std::uint8_t type = 0;
    std::int8_t slot_id = 0;
    std::uint8_t selected = 0;
    std::uint8_t at_end = 0;
    std::uint8_t zone = 0;
    std::uint16_t emeralds = 0;
    std::uint8_t lives = 0;
    std::uint8_t continues = 0;
    std::int8_t character = 0;
    std::uint8_t is_new = 0;
    std::uint8_t is_clear = 0;
};

/** The buttons, as pressed this frame, of the pad and of its stick. */
struct Pad {
    bool up = false, down = false, left = false, right = false, a = false, b = false, c = false, start = false;
    bool stick_up = false, stick_down = false, stick_left = false, stick_right = false;
};

struct Screen {
    std::int32_t x = 0, y = 0, width = 0, height = 0, center_x = 0, center_y = 0;
};

struct Context {
    MenuStatic* menu = nullptr;
    SlotStatic* slots = nullptr;
    SetupStatic* setup = nullptr;
    s3k_save::SaveRam* ram = nullptr;
    Screen* screen = nullptr;
    Pad pad;
    bool in_editor = false;
    std::int32_t medallions = 0, second = 0;
    std::int32_t amy = 0, mode_3510 = 0;
    std::int32_t quick_start = 0;
    std::int32_t* scene_slot = nullptr;
    std::int32_t* characters = nullptr;
    std::uint16_t* list_pos = nullptr;
    std::int32_t* background_frame = nullptr;
};

namespace detail {
/** the slot's timer counts down; the callback to run now. */
inline std::uint64_t state_step(StateSlot& s) {
    if (s.timer!=0) --s.timer;
    return s.callback;
}
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
/** @p v moved by @p px pixels. */
inline std::int32_t px(std::int32_t v, std::int32_t n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)+(static_cast<std::uint32_t>(n)<<16));
}
inline std::int32_t half(std::int32_t v, std::int32_t width) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)-(static_cast<std::uint32_t>(width)<<15));
}
/** The value with the pixels @p n and its own fraction. */
inline std::int32_t at_px(std::int32_t v, std::int32_t n) {
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(v)&0xffff)|(static_cast<std::uint32_t>(n)<<16));
}
inline std::int32_t players(std::int8_t choice) {return choice>=0&&choice<6 ? kPlayers[choice] : 0;}
inline std::int32_t last_choice(const Context& c) {return c.mode_3510!=0&&c.amy!=0 ? 5 : 3;}
inline std::int8_t choice_before(std::int8_t choice, const Context& c) {
    return static_cast<std::int8_t>(choice>0 ? choice-1 : last_choice(c));
}
inline std::int8_t choice_after(std::int8_t choice, const Context& c) {
    return static_cast<std::int8_t>(choice>=last_choice(c) ? 0 : choice+1);
}
inline bool blinks(const Context& c) {return ((c.menu->frame/16)&1)!=0;}
inline s3k_save::Slot& save_of(const Context& c, std::int32_t index) {
    return s3k_save::slot(*c.ram, index, c.medallions, c.second);
}
inline void scroll_screen(const SaveMenuEntity& e, const Context& c) {
    const std::int32_t right = kSceneWidth-c.screen->width, at = (e.scroll_x>>16)-c.screen->center_x;
    const std::int32_t x = right<at ? right : at;
    c.screen->x = x<0 ? 0 : x;
}
}  // namespace detail

template <class Engine>
inline void read_slot(SaveSlotEntity& e, const Context& c, Engine& eng) {
    const s3k_save::Slot& s = detail::save_of(c, e.slot_id);
    if (s.type==s3k_save::kNew) {
        e.at_end = 0;
        e.zone = 0;
        e.emeralds = 0;
        e.lives = 3;
        e.continues = 0;
        e.is_new = 1;
        e.is_clear = 0;
    } else if (s.type==s3k_save::kStarted||s.type==s3k_save::kFinished) {
        e.zone = static_cast<std::uint8_t>(s.zone);
        e.emeralds = static_cast<std::uint16_t>(s.emeralds);
        e.lives = static_cast<std::uint8_t>(s.lives);
        e.continues = static_cast<std::uint8_t>(s.continues);
        e.character = static_cast<std::int8_t>(s.character);
        e.is_new = 0;
        e.is_clear = s.type==s3k_save::kFinished;
        e.at_end = e.is_clear;
    }
    eng.scene_reset(s.triggers);
}

/** the slot's name and, while it is chosen, its picture. Engine: slot_text(e, text, tens, ones): the text of
 * the list as the slot's string, for a zone with its number in the last two characters (tens -1: left as it is), as
 * sprite frames of the font's animation 0; copy_palette(from bank, from index, to bank, to index, count). */
template <class Engine>
inline void show_slot(SaveSlotEntity& e, const Context& c, Engine& eng) {
    if (e.type!=kSaveSlot) return;
    std::uint8_t frame = static_cast<std::uint8_t>(e.zone+1);
    const bool end = e.is_clear!=0&&e.at_end!=0;
    if (end) eng.slot_text(e, kTextClear, -1, -1);
    else eng.slot_text(e, kTextZone, frame/10>0 ? frame/10 : -1, frame%10);
    if (e.selected!=0&&e.is_new==0) {
        if (end) {
            const s3k_save::Slot& s = detail::save_of(c, e.slot_id);
            if (s3k_save::emeralds(7, s)) {
                frame = c.amy!=0&&c.mode_3510!=0 ? 0x18 : 0x15;
            } else {
                frame = e.character==1 ? 0x13 : e.character==2 ? 0x11 : e.character==4||e.character==5 ? 0x16 : 0xf;
                if (s3k_save::emeralds(11, s)) ++frame;
            }
            e.icon_frame = frame;
            eng.copy_palette(4, static_cast<std::uint8_t>((frame+1)<<4), 0, 0xb0, 0x10);
        } else {
            e.icon_frame = frame;
            eng.copy_palette(2, static_cast<std::uint8_t>(e.zone<<4), 0, 0xb0, 0x10);
        }
    } else if (e.is_new!=0) {
        e.icon_frame = 0;
    }
}

// --- S3K_MenuSetup ---

/** for the save menu's folder. Engine: screen_count(), set_screen_count(n), load_frames(path), scene_id():
 * the first character of the running scene's id, make_menu(): slot 0 becomes the S3K_SaveMenu, clear_session()
 *. */
template <class Engine>
inline void setup_stage_load(const Context& c, Engine& eng) {
    if (eng.screen_count()>1) eng.set_screen_count(1);
    c.setup->loaded = 0;
    c.setup->load_state = 0;
    c.setup->font_frames = eng.load_frames("3K_Menu/Fonts.bin");
    c.setup->filter = static_cast<std::uint8_t>(eng.scene_id()-'1');
    eng.make_menu();
    eng.clear_session();
}

/** Engine: load_file(): the file is asked for, its callback is file_loaded(); file_ready(): it is there. */
template <class Engine>
inline void setup_static_update(const Context& c, Engine& eng) {
    if (c.setup->load_state==0) {
        eng.load_file();
        ++c.setup->load_state;
    } else if (c.setup->load_state==1) {
        if (eng.file_ready()) ++c.setup->load_state;
    } else if (c.setup->load_state==2) {
        c.setup->loaded = 1;
    }
}

/** Engine: for_each_slot(f): every S3K_SaveSlot; f returns false to end the loop. */
template <class Engine>
inline void file_loaded(bool ok, const Context& c, Engine& eng) {
    if (!ok) return;
    eng.for_each_slot([&](SaveSlotEntity& e) {
        read_slot(e, c, eng);
        show_slot(e, c, eng);
        return true;
    });
}

// --- S3K_SaveMenu ---

/** Engine: menu_text(e): the title as the menu's string in the font's animation 1; set_animation(e, part,
 * font, anim, force, frame): of the slots' sprites, or of the font's. */
template <class Engine>
inline void menu_create(SaveMenuEntity& e, const Context& c, Engine& eng) {
    e.active = 1;
    e.visible = 1;
    e.draw_group = 0xf;
    e.draw_fx = 1;
    if (c.in_editor) return;
    state_set(e.state, kStateMenuInit);
    state_set(e.draw, kDrawFade);
    eng.menu_text(e);
    eng.set_animation(e, kMenuText, true, 1, false, 0);
    eng.set_animation(e, kCursor, false, 2, false, 0);
    e.fade = 0x200;
}

/** Engine: get_sfx(path). */
template <class Engine>
inline void menu_stage_load(const Context& c, Engine& eng) {
    c.menu->sfx_button = eng.get_sfx("Stage/Button.wav");
    c.menu->sfx_move = eng.get_sfx("Stage/SlotMachine.wav");
    c.menu->sfx_move_delete = eng.get_sfx("Stage/Bumper3.wav");
    c.menu->sfx_start = eng.get_sfx("Global/SpecialWarp.wav");
    c.menu->frame = 0;
    c.menu->leaving = 0;
    c.menu->new_game = 0;
}

/** Engine: scroll_background(x, y): the pixels of the layer BG's scroll and of its first line's. */
template <class Engine>
inline void menu_static_update(const Context& c, Engine& eng) {
    eng.scroll_background(static_cast<std::int16_t>(0xd8-c.screen->center_x),
                          static_cast<std::int16_t>(0x78-c.screen->center_y));
    if (c.setup->filter==0)
        eng.copy_palette(2, static_cast<std::uint8_t>((c.menu->frame%2+0xe)<<4), 0, 0xa0, 0x10);
    *c.background_frame = static_cast<std::int32_t>((static_cast<std::uint32_t>(*c.background_frame)+1)&0x7fff);
}

/** Engine: load_scene(), slot_entity(index): the S3K_SaveSlot in an entity slot, save_and_load(): the file
 * is written and then the scene loaded. */
template <class Engine>
inline void state_go_to_stage(SaveMenuEntity& e, const Context& c, Engine& eng) {
    e.fade = static_cast<std::int16_t>(e.fade+0x10);
    if (e.fade<kFadeStart) return;
    if (c.menu->new_game==0) {
        eng.load_scene();
        return;
    }
    s3k_save::Slot& s = detail::save_of(c, *c.scene_slot);
    SaveSlotEntity& slot = eng.slot_entity(e.selected);
    s.lives = 3;
    s.continues = 0;
    s.character = slot.character;
    s.type = s3k_save::kStarted;
    slot.is_new = 0;
    eng.save_and_load();
}

/** Engine: play_track(track, stop), set_scene(category, name), valid_scene(), for_each_slot(f),
 * entity_index(slot). */
template <class Engine>
inline void state_menu_init(SaveMenuEntity& e, const Context& c, Engine& eng) {
    if (c.setup->loaded==0) return;
    if (c.quick_start!=0) {
        if (c.mode_3510!=2) {
            s3k_save::Slot& s = detail::save_of(c, static_cast<std::int8_t>(*c.scene_slot));
            *c.characters = detail::players(static_cast<std::int8_t>(s.character));
            eng.set_scene("Regular Stages", "");
            *c.list_pos = static_cast<std::uint16_t>(*c.list_pos+s.stage);
            if (!eng.valid_scene()) {
                eng.set_scene("Regular Stages", "");
                s.stage = 0;
            }
        }
        state_set(e.state, kStateGoToStage);
        e.fade = kFadeStart;
        return;
    }
    state_set(e.state, kStateFadeIn);
    eng.for_each_slot([&](SaveSlotEntity& slot) {
        if (slot.type!=kSaveSlot||slot.slot_id!=0) return true;
        e.scroll_x = slot.x;
        e.selected = eng.entity_index(slot);
        slot.selected = 1;
        return false;
    });
    eng.play_track(0, true);
    detail::scroll_screen(e, c);
}

/** Engine: fill_screen(colour, r, g, b). */
template <class Engine>
inline void state_fade_in(SaveMenuEntity& e, Engine& eng) {
    e.fade = static_cast<std::int16_t>(e.fade-0x10);
    if (e.fade>0) return;
    state_set(e.state, kStateNavigate);
    state_set(e.draw, 0);
    eng.fill_screen(0, 0, 0, 0);
}

template <class Engine>
inline void state_cursor_move(SaveMenuEntity& e, const Context& c, Engine& eng) {
    SaveSlotEntity& slot = eng.slot_entity(e.selected);
    e.scroll_x = detail::add(e.scroll_x, e.vel_x);
    if ((e.vel_x>0&&e.scroll_x>=slot.start_x)||(e.vel_x<0&&e.scroll_x<=slot.start_x)) {
        e.scroll_x = slot.start_x;
        state_set(e.state, kStateNavigate);
        e.vel_x = 0;
        slot.selected = 1;
    }
    detail::scroll_screen(e, c);
}

/** Engine: music_fade_out(speed), play_sfx(id). */
template <class Engine>
inline void state_navigate(SaveMenuEntity& e, const Context& c, Engine& eng) {
    if (c.menu->leaving!=0) {
        state_set(e.state, kStateGoToStage);
        state_set(e.draw, kDrawFade);
        state_go_to_stage(e, c, eng);
        eng.music_fade_out(kMusicFade);
        return;
    }
    SaveSlotEntity& chosen = eng.slot_entity(e.selected);
    const bool left = c.pad.left||c.pad.stick_left, right = c.pad.right||c.pad.stick_right;
    if (c.menu->locked==0&&(left||right)) {
        std::uint16_t next = 0;
        std::int32_t next_x = 0;
        eng.for_each_slot([&](SaveSlotEntity& slot) {
            const bool nearer = next_x==0||(left ? slot.start_x>next_x : slot.start_x<next_x);
            const bool side = left ? slot.start_x<e.scroll_x : slot.start_x>e.scroll_x;
            // The sign cannot be taken to "no save".
            if (side&&nearer&&!(left&&c.menu->deleting!=0&&slot.type==kNoSave)) {
                next = eng.entity_index(slot);
                next_x = slot.x;
            }
            return true;
        });
        if (next!=0) {
            e.selected = next;
            chosen.selected = 0;
            e.vel_x = left ? -0x80000 : 0x80000;
            state_set(e.state, kStateCursorMove);
            eng.play_sfx(c.menu->deleting==1 ? c.menu->sfx_move_delete : c.menu->sfx_move);
        }
    }
    detail::scroll_screen(e, c);
}

template <class Engine>
inline void menu_update(SaveMenuEntity& e, const Context& c, Engine& eng) {
    const std::uint64_t state = detail::state_step(e.state);
    if (state==kStateMenuInit) state_menu_init(e, c, eng);
    else if (state==kStateFadeIn) state_fade_in(e, eng);
    else if (state==kStateNavigate) state_navigate(e, c, eng);
    else if (state==kStateCursorMove) state_cursor_move(e, c, eng);
    else if (state==kStateGoToStage) state_go_to_stage(e, c, eng);
    if (e.draw.callback==0) c.menu->frame = detail::add(c.menu->frame, 1);
}

/** Engine: menu_text_width(e), draw_menu_text(e, x, y) (on the screen), draw_part(e, part, x, y). */
template <class Engine>
inline void menu_draw(SaveMenuEntity& e, const Context& c, Engine& eng) {
    const std::int32_t y = detail::px(0, c.screen->height-0x14);
    eng.draw_menu_text(e, detail::half(detail::px(0, c.screen->center_x), eng.menu_text_width(e)), y);
    if (e.draw.callback==0&&((c.menu->frame/4)&1)!=0) {
        e.cursor_frame = eng.slot_entity(e.selected).type!=kSaveSlot;
        eng.draw_part(e, kCursor, e.scroll_x, detail::at_px(y, 0x68));
    }
    if (detail::state_step(e.draw)==kDrawFade) eng.fill_screen(0, e.fade, e.fade-0x80, e.fade-0x100);
}

// --- S3K_SaveSlot ---

template <class Engine>
inline void slot_create(SaveSlotEntity& e, const Context& c, Engine& eng) {
    e.active = 1;
    e.visible = 1;
    e.draw_group = 2;
    e.draw_fx = 1;
    e.start_x = e.x;
    e.start_y = e.y;
    const s3k_save::Slot& s = detail::save_of(c, e.slot_id);
    if (e.type==kNoSave) {
        eng.set_animation(e, kBody, false, 1, false, 0);
        e.alpha = 0x80;
        eng.set_animation(e, kPlayer, false, 4, false, 0);
    } else if (e.type==kSaveSlot) {
        eng.set_animation(e, kBody, false, 0, false, 0);
        e.alpha = 0x80;
        eng.set_animation(e, kPlayer, false, 4, false, 0);
        eng.set_animation(e, kIcon, false, 0xa, false, 0);
        eng.set_animation(e, kPlayerIcon, false, 5, false, 0);
        e.emeralds = static_cast<std::uint16_t>(s.emeralds);
        e.lives = static_cast<std::uint8_t>(s.lives);
        e.continues = static_cast<std::uint8_t>(s.continues);
    } else if (e.type==kDelete) {
        eng.set_animation(e, kBody, false, 1, false, 0);
        e.alpha = 0x80;
        eng.set_animation(e, kPlayer, false, 6, false, 0);
        eng.set_animation(e, kEggman, false, 7, false, 0);
    }
    state_set(e.state, kStateSlotInit);
}

template <class Engine>
inline void slot_stage_load(const Context& c, Engine& eng) {
    c.slots->frames = eng.load_frames("3K_Menu/SaveMenu.bin");
    c.slots->sfx_button = eng.get_sfx("Global/StarPost.wav");
    c.slots->sfx_delete = eng.get_sfx("Special/Event.wav");
    eng.static_animation();
}

template <class Engine>
inline void state_slot_init(SaveSlotEntity& e, const Context& c, Engine& eng) {
    if (c.quick_start!=0) {
        e.type = 0xff;
        state_set(e.state, 0);
    } else if (e.type==kNoSave) {
        eng.slot_text(e, kTextNoSave, -1, -1);
        eng.set_animation(e, kText, true, 0, false, 0);
        state_set(e.state, kStateNoSaveIdle);
    } else if (e.type==kDelete) {
        eng.slot_text(e, kTextDelete, -1, -1);
        eng.set_animation(e, kText, true, 0, false, 0);
        state_set(e.state, kStateDeleteIdle);
    } else if (e.type==kSaveSlot) {
        eng.set_animation(e, kText, true, 0, false, 0);
        eng.set_animation(e, kNumbers, true, 2, false, 0);
        state_set(e.state, kStateSlotIdle);
        read_slot(e, c, eng);
        show_slot(e, c, eng);
    }
}

/** the sign turned back to its face. */
template <class Engine>
inline void turn_sign(SaveSlotEntity& e, Engine& eng) {
    if (e.eggman_anim==8) {
        eng.animate(e, kEggman);
        if (e.eggman_frame==e.eggman_loop) eng.set_animation(e, kEggman, false, 7, true, 2);
    } else if (e.eggman_frame!=e.body_loop) {
        eng.animate(e, kEggman);
    }
}

namespace detail {
template <class Engine>
inline void leave_to_title(SaveSlotEntity& e, const Context& c, Engine& eng) {
    eng.set_scene("Presentation & Menus", "Title Screen");
    c.menu->leaving = 1;
    state_set(e.state, 0);
}
inline void put_sign_down(SaveSlotEntity& e, const Context& c) {
    state_set(e.state, kStateDeleteGoHome);
    c.menu->locked = 0;
    c.menu->deleting = 0;
}
}  // namespace detail

template <class Engine>
inline void state_delete_active(SaveSlotEntity& e, const Context& c, Engine& eng) {
    if (e.selected==0) {
        state_set(e.state, kStateDeleteIdle);
        eng.set_animation(e, kPlayer, false, 6, true, 0);
    } else if (c.pad.start||c.pad.a) {
        state_set(e.state, kStateDeleteFollow);
        c.menu->deleting = 1;
        eng.play_sfx(c.slots->sfx_button);
    } else if (c.pad.b) {
        detail::leave_to_title(e, c, eng);
    }
    turn_sign(e, eng);
}

/** Engine: menu(): the S3K_SaveMenu in slot 0. */
template <class Engine>
inline void state_delete_follow(SaveSlotEntity& e, const Context& c, Engine& eng) {
    const SaveMenuEntity& menu = eng.menu();
    eng.animate(e, kPlayer);
    eng.animate(e, kEggman);
    e.x = menu.scroll_x;
    if (c.pad.start||c.pad.a||c.pad.c) {
        if (eng.slot_entity(menu.selected).is_new==0) {
            eng.play_sfx(c.slots->sfx_button);
            state_set(e.state, kStateDeleteConfirm);
            e.player_frame = 0;
            c.menu->locked = 1;
            return;
        }
    } else if (!c.pad.b) {
        return;
    }
    detail::put_sign_down(e, c);
}

/** Engine: save_file(). */
template <class Engine>
inline void state_delete_confirm(SaveSlotEntity& e, const Context& c, Engine& eng) {
    if (e.eggman_anim==7) {
        eng.animate(e, kEggman);
        if (e.eggman_frame==e.eggman_count-1) eng.set_animation(e, kEggman, false, 8, false, 0);
        return;
    }
    if (e.eggman_frame!=1) {
        eng.animate(e, kEggman);
        return;
    }
    const SaveMenuEntity& menu = eng.menu();
    if (c.pad.left||c.pad.stick_left) {
        SaveSlotEntity& slot = eng.slot_entity(menu.selected);
        s3k_save::clear(detail::save_of(c, slot.slot_id));
        eng.save_file();
        c.slots->deleted = eng.entity_index(slot);
        read_slot(slot, c, eng);
        if (c.amy==0&&(slot.character==4||slot.character==5)) slot.character = 0;
        show_slot(slot, c, eng);
        eng.play_sfx(c.slots->sfx_delete);
    } else if (!c.pad.right&&!c.pad.stick_right) {
        return;
    }
    detail::put_sign_down(e, c);
}

template <class Engine>
inline void state_delete_go_home(SaveSlotEntity& e, Engine& eng) {
    turn_sign(e, eng);
    e.x = detail::px(e.x, 8);
    if (e.x<=e.start_x) return;
    e.x = e.start_x;
    state_set(e.state, kStateDeleteIdle);
}

/** Engine: play_intro(): AIZSetup's +4 is cleared (the intro runs). */
template <class Engine>
inline void state_no_save_active(SaveSlotEntity& e, const Context& c, Engine& eng) {
    if (e.selected==0) {
        state_set(e.state, kStateNoSaveIdle);
        return;
    }
    if (c.pad.up||c.pad.stick_up) {
        e.character = detail::choice_before(e.character, c);
        eng.play_sfx(c.menu->sfx_button);
    } else if (c.pad.down||c.pad.stick_down) {
        e.character = detail::choice_after(e.character, c);
        eng.play_sfx(c.menu->sfx_button);
    } else if (c.pad.start||c.pad.a) {
        eng.play_sfx(c.menu->sfx_start);
        eng.set_scene("Regular Stages", "");
        *c.characters = detail::players(e.character);
        *c.scene_slot = -1;
        c.menu->leaving = 1;
        eng.play_intro();
        state_set(e.state, 0);
    } else if (c.pad.b) {
        detail::leave_to_title(e, c, eng);
    }
}

/** Engine as s3k_save::list_pos(). */
template <class Engine>
inline void state_slot_active(SaveSlotEntity& e, const Context& c, Engine& eng) {
    eng.animate(e, kIcon);
    if (e.selected==0) {
        state_set(e.state, kStateSlotIdle);
        if (e.is_clear!=0) {
            e.at_end = 1;
            show_slot(e, c, eng);
        }
        return;
    }
    s3k_save::Slot& s = detail::save_of(c, e.slot_id);
    if (c.menu->deleting!=0) return;
    const bool up = c.pad.up||c.pad.stick_up, down = c.pad.down||c.pad.stick_down;
    if (up||down) {
        if (e.is_new!=0) {
            e.character = up ? detail::choice_before(e.character, c) : detail::choice_after(e.character, c);
        } else if (e.is_clear!=0) {
            // From the end: up starts at the first zone, down at the last one.
            if (up) {
                if (e.at_end!=0) {
                    e.at_end = 0;
                    e.zone = 0;
                } else {
                    ++e.zone;
                }
                if (static_cast<std::int8_t>(e.zone)>s.zone) e.zone = 0;
            } else {
                if (e.at_end!=0) {
                    e.at_end = 0;
                    e.zone = static_cast<std::uint8_t>(s.zone);
                } else {
                    --e.zone;
                }
                if (static_cast<std::int8_t>(e.zone)<0) e.zone = static_cast<std::uint8_t>(s.zone);
            }
        } else {
            return;
        }
        show_slot(e, c, eng);
        eng.play_sfx(c.menu->sfx_button);
        return;
    }
    if ((c.pad.start||c.pad.a)&&e.at_end==0) {
        if (c.amy==0&&(e.character==4||e.character==5)) return;
        eng.play_sfx(c.menu->sfx_start);
        *c.characters = detail::players(e.character);
        *c.scene_slot = e.slot_id;
        eng.set_scene("Regular Stages", "");
        if (e.is_new!=0) {
            c.menu->leaving = 1;
            c.menu->new_game = 1;
            eng.play_intro();
        } else {
            if (e.is_clear!=0) {
                const std::uint16_t stage = static_cast<std::uint16_t>(s3k_save::list_pos(e.zone, 0, eng));
                *c.list_pos = static_cast<std::uint16_t>(*c.list_pos+stage);
                s.stage = stage;
                s.aiz_flag = 0;
                std::memset(s.zone_data, 0, sizeof(s.zone_data));
                if (e.character==1&&e.zone==0xb) ++*c.list_pos;   // Knuckles' Sky Sanctuary
                s.post_id = 0;
                s.field_e0 = 0;
            } else {
                *c.list_pos = static_cast<std::uint16_t>(*c.list_pos+s.stage);
                if (!eng.valid_scene()) {
                    eng.set_scene("Regular Stages", "");
                    s.stage = 0;
                }
            }
            c.menu->leaving = 1;
            c.menu->new_game = 0;
        }
        state_set(e.state, 0);
    } else if (c.pad.b) {
        detail::leave_to_title(e, c, eng);
        c.menu->new_game = 0;
    }
}

template <class Engine>
inline void slot_update(SaveSlotEntity& e, const Context& c, Engine& eng) {
    const std::uint64_t state = detail::state_step(e.state);
    if (state==kStateSlotInit) state_slot_init(e, c, eng);
    else if (state==kStateNoSaveIdle) {
        if (e.selected!=0) state_set(e.state, kStateNoSaveActive);
    } else if (state==kStateNoSaveActive) state_no_save_active(e, c, eng);
    else if (state==kStateSlotIdle) {
        eng.animate(e, kIcon);
        if (e.selected!=0) {
            state_set(e.state, kStateSlotActive);
            show_slot(e, c, eng);
        }
    } else if (state==kStateSlotActive) state_slot_active(e, c, eng);
    else if (state==kStateDeleteIdle) {
        if (e.selected!=0) state_set(e.state, kStateDeleteActive);
        turn_sign(e, eng);
    } else if (state==kStateDeleteActive) state_delete_active(e, c, eng);
    else if (state==kStateDeleteFollow) state_delete_follow(e, c, eng);
    else if (state==kStateDeleteConfirm) state_delete_confirm(e, c, eng);
    else if (state==kStateDeleteGoHome) state_delete_go_home(e, eng);
}

/** the characters: Tails 9 px right of a partner 9 px left. */
template <class Engine>
inline void draw_players(SaveSlotEntity& e, std::int32_t x, std::int32_t y, Engine& eng) {
    const auto one = [&](std::int32_t frame, std::int32_t at) {
        e.player_frame = frame;
        eng.draw_part(e, kPlayer, at, y);
    };
    switch (e.character) {
    case 0:
        e.direction |= 1;
        one(1, detail::px(x, 9));
        one(0, detail::px(x, -9));
        e.direction &= 0xfe;
        break;
    case 1: one(2, x); break;
    case 2: one(1, x); break;
    case 3:
        e.direction |= 1;
        one(0, x);
        e.direction &= 0xfe;
        break;
    case 4: one(3, x); break;
    case 5:
        one(1, detail::px(x, 9));
        one(3, detail::px(x, -9));
        break;
    default: break;
    }
}

/** the lives, and below them the continues. */
template <class Engine>
inline void draw_lives(SaveSlotEntity& e, std::int32_t x, std::int32_t y, Engine& eng) {
    const std::int32_t icon = e.character==1 ? 2 : e.character==2 ? 1 : e.character==4||e.character==5 ? 3 : 0;
    const auto line = [&](std::int32_t frame, std::uint8_t count, std::int32_t at) {
        e.player_icon_frame = frame;
        eng.draw_part(e, kPlayerIcon, x, at);
        e.number_frame = 10;   // the cross
        eng.draw_part(e, kNumbers, detail::px(x, 11), at);
        e.number_frame = count/10;
        if (count>=10) eng.draw_part(e, kNumbers, detail::px(x, 19), at);
        e.number_frame = count%10;
        eng.draw_part(e, kNumbers, detail::px(x, 27), at);
    };
    line(icon, e.lives, y);
    line(icon+4, e.continues, detail::px(y, 0x18));
}

/** a framed box of @p w by @p h pixels around (@p x, @p y) with a shadow @p out pixels off. Engine:
 * colour(index): the first bank's entry; draw_rect(x, y, w, h, colour, alpha, ink). */
template <class Engine>
inline void draw_panel(std::int32_t x, std::int32_t y, std::int32_t w, std::int32_t h, std::int32_t out, bool lit, Engine& eng) {
    using detail::px;
    const std::uint32_t face = eng.colour(lit ? 0x8c : 0x8d), edge = eng.colour(0x8e), shadow = eng.colour(0x8f);
    const std::int32_t left = detail::half(x, w), top = detail::half(y, h);
    const std::int32_t width = px(0, w), height = px(0, h), line = px(0, 3), thin = px(0, 2);
    const auto box = [&](std::int32_t bx, std::int32_t by, std::int32_t bw, std::int32_t bh, std::uint32_t colour, bool dim) {
        eng.draw_rect(bx, by, bw, bh, colour, dim ? 0x80 : 0xff, dim ? 2 : 0);
    };
    const std::int32_t sx = px(left, out), sy = px(top, out);
    box(sx, sy, px(width, 1), line, shadow, true);
    box(sx, px(sy, h-2), px(width, 1), line, shadow, true);
    box(sx, px(sy, 3), line, px(height, -5), shadow, true);
    box(px(sx, w-2), px(sy, 3), line, px(height, -5), shadow, true);
    box(left, top, width, line, edge, false);
    box(left, top, line, height, edge, false);
    box(left, px(top, h-2), width, line, edge, false);
    box(px(left, w-2), top, line, px(height, 1), edge, false);
    box(left, top, width, thin, face, false);
    box(left, top, thin, height, face, false);
    box(left, px(top, h-2), width, thin, face, false);
    box(px(left, w-2), top, thin, height, face, false);
}

namespace detail {
/** The slot's name, centred; @p shift moves the text only. */
template <class Engine>
inline void draw_name(SaveSlotEntity& e, std::int32_t x, std::int32_t y, std::int32_t shift, Engine& eng) {
    eng.draw_text(e, px(half(x, eng.text_width(e)), shift), y);
}
/** The two arrows, 60 px apart. Engine: draw_arrow(e, x, y): frame 2 of the slots' animation 2. */
template <class Engine>
inline void draw_arrows(SaveSlotEntity& e, std::int32_t x, std::int32_t y, Engine& eng) {
    eng.draw_arrow(e, x, y);
    e.direction |= 2;
    eng.draw_arrow(e, x, px(y, 0x3c));
    e.direction &= 0xfd;
}
}  // namespace detail

/** Engine: text_width(e), draw_text(e, x, y), draw_empty(e, x, y): the static's animator, draw_emerald(e,
 * frame, x, y): animation 3 of the slots' sprites. */
template <class Engine>
inline void slot_draw(SaveSlotEntity& e, const Context& c, Engine& eng) {
    using detail::px;
    if (e.type==kNoSave) {
        draw_panel(e.x, e.y, 0x49, 0x52, 5, false, eng);
        draw_players(e, e.x, e.y, eng);
        if (e.selected!=0&&c.menu->deleting==0&&detail::blinks(c)) detail::draw_arrows(e, e.x, px(e.y, -0x1e), eng);
        detail::draw_name(e, e.x, px(e.y, 0x30), 5, eng);
    } else if (e.type==kDelete) {
        draw_panel(e.start_x, e.start_y, 0x49, 0x52, 5, false, eng);
        eng.draw_part(e, kPlayer, e.x, e.y);
        eng.draw_part(e, kEggman, e.x, e.y);
        detail::draw_name(e, e.start_x, px(e.start_y, 0x30), 0, eng);
    } else if (e.type==kSaveSlot) {
        e.ink = 2;
        e.body_frame = 1;
        eng.draw_part(e, kBody, e.x, e.y);
        e.ink = 0;
        e.body_frame = 0;
        eng.draw_part(e, kBody, e.x, e.y);
        if (e.is_new!=0) {
            eng.draw_part(e, kIcon, e.x, e.y);
        } else {
            if (e.selected!=0) eng.draw_part(e, kIcon, e.x, e.y);
            else eng.draw_empty(e, e.x, e.y);
            detail::draw_name(e, e.x, px(e.y, -4), 0, eng);
            if (c.medallions==0) draw_lives(e, px(e.x, -10), px(e.y, 0x40), eng);
        }
        const std::int32_t row = px(e.y, c.medallions==0 ? 0x1c : 0x28);
        for (int i = 0; i<7; ++i) {
            const bool low = ((e.emeralds>>i)&1)!=0, high = ((e.emeralds>>(i+8))&1)!=0;
            if (low||high) eng.draw_emerald(e, low&&high ? i+7 : i, e.x, px(row, 0x15));
        }
        draw_players(e, e.x, row, eng);
        if (e.selected==0||(e.is_new==0&&e.is_clear==0)||c.menu->deleting!=0||!detail::blinks(c)) return;
        const std::int32_t arrow = e.is_new==0 ? 0x18 : c.medallions==0 ? 0x5a : 0x66;
        detail::draw_arrows(e, e.x, detail::at_px(e.y, arrow), eng);
    }
}

}  // namespace s3k_save_menu
