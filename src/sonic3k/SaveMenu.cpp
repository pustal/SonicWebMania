// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "save_menu.hpp"

namespace s3k {

ObjectS3K_MenuSetup *S3K_MenuSetup = nullptr;
ObjectS3K_SaveMenu *S3K_SaveMenu   = nullptr;
ObjectS3K_SaveSlot *S3K_SaveSlot   = nullptr;

namespace {

namespace sm = s3k_save_menu;

sm::MenuStatic menuStatic;
sm::SlotStatic slotStatic;
sm::SetupStatic setupStatic;
std::int32_t backgroundFrame = 0;

constexpr int kTexts = 6, kTextLength = 24;
struct Text {
    uint16 chars[kTextLength];
    uint16 length;
};
Text texts[kTexts];
struct Shown {
    uint16 chars[kTextLength];
    String string;
};
Shown shown[0x40]; // the menu in slot 0, the scene's own from 0x40 (RESERVE_ENTITY_COUNT) on in the others

Shown &ShownOf(const void *raw)
{
    const int32 slot = RSDK.GetEntitySlot(const_cast<void *>(raw));
    return shown[slot < RESERVE_ENTITY_COUNT ? 0 : 1 + (slot - RESERVE_ENTITY_COUNT) % 0x3f];
}

/** Lines 0 to 5 of the texts, each with its line end's first character, whose place a zone's number takes. */
void LoadTexts()
{
    static String list;
    list = {};
    std::memset(texts, 0, sizeof(texts));
    RSDK.LoadStringList(&list, "StringsEN.txt", 16);
    int line = 0;
    for (int32 i = 0; i < list.length && line < kTexts; ++i) {
        if (list.chars[i] == '\n')
            ++line;
        else if (texts[line].length < kTextLength)
            texts[line].chars[texts[line].length++] = list.chars[i];
    }
}

Animator *AnimatorAt(uint8 *e, int part) { return reinterpret_cast<Animator *>(e + part + 8 - offsetof(Animator, frameID)); }

sm::Context MakeContext(sm::Screen &screen)
{
    const RSDKControllerState &pad = ControllerInfo[CONT_ANY];
    const RSDKAnalogState &stick   = AnalogStickInfoL[CONT_ANY];
    screen          = { ScreenInfo->position.x, ScreenInfo->position.y, ScreenInfo->size.x, ScreenInfo->size.y, ScreenInfo->center.x, ScreenInfo->center.y };
    SceneGlobals &g = S3K_SceneGlobals();
    sm::Context c;
    c.menu             = &menuStatic;
    c.slots            = &slotStatic;
    c.setup            = &setupStatic;
    c.ram              = &SaveGame_Ram();
    c.screen           = &screen;
    c.in_editor        = SceneInfo->inEditor != 0;
    c.amy              = 1;
    c.mode_3510        = 1;
    c.scene_slot       = &g.scene_slot;
    c.characters       = &g.players;
    c.list_pos         = &SceneInfo->listPos;
    c.background_frame = &backgroundFrame;
    c.pad.up           = pad.keyUp.press != 0;
    c.pad.down         = pad.keyDown.press != 0;
    c.pad.left         = pad.keyLeft.press != 0;
    c.pad.right        = pad.keyRight.press != 0;
    c.pad.a            = pad.keyA.press != 0;
    c.pad.b            = pad.keyB.press != 0;
    c.pad.c            = pad.keyC.press != 0;
    c.pad.start        = pad.keyStart.press != 0;
    c.pad.stick_up     = stick.keyUp.press != 0;
    c.pad.stick_down   = stick.keyDown.press != 0;
    c.pad.stick_left   = stick.keyLeft.press != 0;
    c.pad.stick_right  = stick.keyRight.press != 0;
    return c;
}

/** The engine side, on views of the entities (EntityViews.hpp), the running one's too. */
struct Glue : EntityViews {
    int screen_count() { return RSDK.GetVideoSetting(VIDEOSETTING_SCREENCOUNT); }
    void set_screen_count(int count) { RSDK.SetVideoSetting(VIDEOSETTING_SCREENCOUNT, count); }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    int scene_id() { return SaveGame_SceneID(); }
    void make_menu() { RSDK.ResetEntitySlot(0, S3K_SaveMenu->classID, nullptr); }

    // The save.
    void clear_session() { SaveGame_ClearSession(); }
    void load_file();
    bool file_ready() { return SaveGame_Ready(); }
    void save_file() { SaveGame_Write(nullptr); }
    void save_and_load()
    {
        SaveGame_Write([](bool) { RSDK.LoadScene(); });
    }
    void scene_reset(const std::uint8_t *triggers)
    {
        SceneGlobals &g = S3K_SceneGlobals();
        std::memcpy(g.triggers, triggers, sizeof(g.triggers));
        g.field_c3348     = 0;
        g.transfer.mode   = 0;
        g.transfer.stored = 0;
    }
    int category_size() { return SaveGame_CategorySize(); }
    void category_scene(int i, const char *&folder, char &id) { SaveGame_CategoryScene(i, folder, id); }

    // The entities.
    template <class F> void for_each_slot(F f)
    {
        void *entity = nullptr;
        while (S3K_SaveSlot && RSDK.GetAllEntities(S3K_SaveSlot->classID, &entity)) {
            const bool go = f(view<sm::SaveSlotEntity>(reinterpret_cast<uint8 *>(entity)));
            flush();
            views.pop_back(); // not forget(): the running entity may be one of them and keeps its view
            holders.pop_back();
            reload();
            if (!go) {
                RSDK.BreakForeachLoop();
                break;
            }
        }
    }
    sm::SaveSlotEntity &slot_entity(int index) { return view<sm::SaveSlotEntity>(reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(index)))); }
    std::uint16_t entity_index(const sm::SaveSlotEntity &e) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(raw(&e))); }
    const sm::SaveMenuEntity &menu() { return view<sm::SaveMenuEntity>(reinterpret_cast<uint8 *>(RSDK.GetEntity(0))); }
    void set_animation(const void *e, int part, bool font, uint16 anim, bool force, int32 frame)
    {
        flush();
        RSDK.SetSpriteAnimation(font ? setupStatic.font_frames : slotStatic.frames, anim, AnimatorAt(raw(e), part), force, frame);
        reload();
    }
    template <class T> void set_animation(T &e, int part, bool font, int anim, bool force, int32 frame)
    {
        set_animation(static_cast<const void *>(&e), part, font, static_cast<uint16>(anim), force, frame);
    }
    void static_animation() { RSDK.SetSpriteAnimation(slotStatic.frames, 9, &S3K_SaveSlot->emptyAnimator, true, 0); }
    void animate(sm::SaveSlotEntity &e, int part)
    {
        flush();
        RSDK.ProcessAnimation(AnimatorAt(raw(&e), part));
        reload();
    }

    // The texts.
    void show(const void *e, int text, int tens, int ones, uint16 anim)
    {
        Shown &s      = ShownOf(raw(e));
        const Text &t = texts[text];
        std::memcpy(s.chars, t.chars, sizeof(s.chars));
        s.string = { s.chars, t.length, kTextLength };
        if (ones >= 0 && t.length >= 2) {
            if (tens >= 0)
                s.chars[t.length - 2] = static_cast<uint16>('0' + tens);
            s.chars[t.length - 1] = static_cast<uint16>('0' + ones);
        }
        RSDK.SetSpriteString(setupStatic.font_frames, anim, &s.string);
    }
    void slot_text(sm::SaveSlotEntity &e, int text, int tens, int ones) { show(&e, text, tens, ones, 0); }
    void menu_text(sm::SaveMenuEntity &e) { show(&e, sm::kTextTitle, -1, -1, 1); }
    std::int32_t width(const void *e, uint16 anim)
    {
        Shown &s = ShownOf(raw(e));
        return s.string.chars ? RSDK.GetStringWidth(setupStatic.font_frames, anim, &s.string, 0, s.string.length, 0) : 0;
    }
    void draw_string(const void *e, int part, int32 x, int32 y, bool screen)
    {
        flush();
        Shown &s   = ShownOf(raw(e));
        Vector2 at = { x, y };
        if (s.string.chars)
            RSDK.DrawText(AnimatorAt(raw(e), part), &at, &s.string, 0, s.string.length, ALIGN_LEFT, 0, nullptr, nullptr, screen);
    }
    std::int32_t menu_text_width(sm::SaveMenuEntity &e) { return width(&e, 1); }
    std::int32_t text_width(sm::SaveSlotEntity &e) { return width(&e, 0); }
    void draw_menu_text(sm::SaveMenuEntity &e, int32 x, int32 y) { draw_string(&e, sm::kMenuText, x, y, true); }
    void draw_text(sm::SaveSlotEntity &e, int32 x, int32 y) { draw_string(&e, sm::kText, x, y, false); }

    // The picture.
    void draw(Animator *animator, int32 x, int32 y)
    {
        Vector2 at = { x, y };
        RSDK.DrawSprite(animator, &at, false);
    }
    template <class T> void draw_part(T &e, int part, int32 x, int32 y)
    {
        flush();
        draw(AnimatorAt(raw(&e), part), x, y);
    }
    void draw_frame(uint16 anim, int32 frame, int32 x, int32 y)
    {
        flush();
        Animator animator = {};
        RSDK.SetSpriteAnimation(slotStatic.frames, anim, &animator, true, frame);
        draw(&animator, x, y);
    }
    void draw_empty(sm::SaveSlotEntity &, int32 x, int32 y)
    {
        flush();
        draw(&S3K_SaveSlot->emptyAnimator, x, y);
    }
    void draw_arrow(sm::SaveSlotEntity &, int32 x, int32 y) { draw_frame(2, 2, x, y); }
    void draw_emerald(sm::SaveSlotEntity &, int32 frame, int32 x, int32 y) { draw_frame(3, frame, x, y); }
    std::uint32_t colour(int index) { return RSDK.GetPaletteEntry(0, static_cast<uint8>(index)); }
    void draw_rect(int32 x, int32 y, int32 w, int32 h, std::uint32_t colour, int32 alpha, int32 ink) { RSDK.DrawRect(x, y, w, h, colour, alpha, ink, false); }
    void fill_screen(std::uint32_t colour, int32 r, int32 g, int32 b) { RSDK.FillScreen(colour, r, g, b); }
    void copy_palette(int from, int first, int to, int at, int count)
    {
        RSDK.CopyPalette(static_cast<uint8>(from), static_cast<uint8>(first), static_cast<uint8>(to), static_cast<uint8>(at), static_cast<uint8>(count));
    }
    void scroll_background(std::int16_t x, std::int16_t y)
    {
        TileLayer *layer = RSDK.GetTileLayer(RSDK.GetTileLayerID("BG"));
        if (!layer)
            return;
        const auto pixels = [](int32 &value, std::int16_t p) { value = static_cast<int32>((static_cast<uint32>(value) & 0xffff) | (static_cast<uint32>(p) << 16)); };
        pixels(layer->scrollPos, y);
        pixels(layer->scrollInfo[0].scrollPos, x);
    }

    // Sound and scenes.
    void play_track(int32 track, bool stop) { Music_PlayTrack(track, stop); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void set_scene(const char *category, const char *name) { RSDK.SetScene(category, name); }
    bool valid_scene() { return RSDK.CheckValidScene() != 0; }
    void load_scene() { RSDK.LoadScene(); }
    void play_intro() {}
};

void Glue::load_file()
{
    SaveGame_Load([](bool ok) {
        if (!S3K_SaveSlot) // the scene is gone
            return;
        Glue glue;
        sm::Screen screen;
        sm::file_loaded(ok, MakeContext(screen), glue);
        glue.drop();
    });
}

template <class T, class F> void OnSelf(F f)
{
    Glue glue;
    sm::Screen screen;
    const sm::Context c = MakeContext(screen);
    f(glue.view<T>(reinterpret_cast<uint8 *>(SceneInfo->entity)), c, glue);
    glue.drop();
    ScreenInfo->position.x = screen.x;
}
template <class F> void OnStatic(F f)
{
    Glue glue;
    sm::Screen screen;
    const sm::Context c = MakeContext(screen);
    f(c, glue);
}

void MenuSetup_StageLoad(void)
{
    LoadTexts();
    OnStatic([](auto &c, auto &g) { sm::setup_stage_load(c, g); });
}
void MenuSetup_StaticUpdate(void) { OnStatic([](auto &c, auto &g) { sm::setup_static_update(c, g); }); }

void SaveMenu_Update(void) { OnSelf<sm::SaveMenuEntity>([](auto &e, auto &c, auto &g) { sm::menu_update(e, c, g); }); }
void SaveMenu_Draw(void) { OnSelf<sm::SaveMenuEntity>([](auto &e, auto &c, auto &g) { sm::menu_draw(e, c, g); }); }
void SaveMenu_Create(void *) { OnSelf<sm::SaveMenuEntity>([](auto &e, auto &c, auto &g) { sm::menu_create(e, c, g); }); }
void SaveMenu_StageLoad(void)
{
    menuStatic          = {};
    menuStatic.class_id = S3K_SaveMenu->classID;
    OnStatic([](auto &c, auto &g) { sm::menu_stage_load(c, g); });
}
void SaveMenu_StaticUpdate(void) { OnStatic([](auto &c, auto &g) { sm::menu_static_update(c, g); }); }

void SaveSlot_Update(void) { OnSelf<sm::SaveSlotEntity>([](auto &e, auto &c, auto &g) { sm::slot_update(e, c, g); }); }
void SaveSlot_Draw(void) { OnSelf<sm::SaveSlotEntity>([](auto &e, auto &c, auto &g) { sm::slot_draw(e, c, g); }); }
void SaveSlot_Create(void *) { OnSelf<sm::SaveSlotEntity>([](auto &e, auto &c, auto &g) { sm::slot_create(e, c, g); }); }
void SaveSlot_StageLoad(void)
{
    slotStatic          = {};
    slotStatic.class_id = S3K_SaveSlot->classID;
    OnStatic([](auto &c, auto &g) { sm::slot_stage_load(c, g); });
}
void SaveSlot_StaticUpdate(void) { RSDK.ProcessAnimation(&S3K_SaveSlot->emptyAnimator); }
void SaveSlot_Serialize(void)
{
    const uint8 id = static_cast<uint8>(S3K_SaveSlot->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x16c);
    RSDK.SetEditableVar(VAR_INT8, "slotID", id, 0x16d);
}

} // namespace

void S3K_SaveMenu_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_MenuSetup), "S3K_MenuSetup", sizeof(EntityS3K_MenuSetup), sizeof(ObjectS3K_MenuSetup),
                        nullptr, nullptr, MenuSetup_StaticUpdate, nullptr, nullptr, MenuSetup_StageLoad, nullptr, nullptr, nullptr, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_SaveMenu), "S3K_SaveMenu", sizeof(EntityS3K_SaveMenu), sizeof(ObjectS3K_SaveMenu),
                        SaveMenu_Update, nullptr, SaveMenu_StaticUpdate, SaveMenu_Draw, SaveMenu_Create, SaveMenu_StageLoad, nullptr, nullptr,
                        nullptr, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_SaveSlot), "S3K_SaveSlot", sizeof(EntityS3K_SaveSlot), sizeof(ObjectS3K_SaveSlot),
                        SaveSlot_Update, nullptr, SaveSlot_StaticUpdate, SaveSlot_Draw, SaveSlot_Create, SaveSlot_StageLoad, nullptr, nullptr,
                        SaveSlot_Serialize, nullptr);
}

} // namespace s3k
