// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "title_seq.hpp"

namespace s3k {

ObjectTitleSeq *TitleSeq         = nullptr;
ObjectTitleElement *TitleElement = nullptr;

namespace {

namespace ts = s3k_title_seq;

ts::TitleSeqStatic titleStatic;
ts::TitleGlobals titleGlobals; // the scene's globals: they outlive the scene (the logo comes once)
uint16 elementFrames = static_cast<uint16>(-1);

Animator *AnimatorAt(uint8 *e, int part) { return reinterpret_cast<Animator *>(e + part + 8 - offsetof(Animator, frameID)); }

ts::Context MakeContext(ts::Screen &screen)
{
    const RSDKControllerState &pad = ControllerInfo[CONT_ANY];
    const RSDKAnalogState &stick   = AnalogStickInfoL[CONT_ANY];
    screen          = { ScreenInfo->position.x, ScreenInfo->position.y, ScreenInfo->size.x, ScreenInfo->size.y, ScreenInfo->center.x, ScreenInfo->center.y };
    ts::Context c;
    c.st              = &titleStatic;
    c.scene           = &titleGlobals;
    c.screen          = &screen;
    c.in_editor       = SceneInfo->inEditor != 0;
    c.pad.up          = pad.keyUp.press != 0;
    c.pad.down        = pad.keyDown.press != 0;
    c.pad.left        = pad.keyLeft.press != 0;
    c.pad.right       = pad.keyRight.press != 0;
    c.pad.a           = pad.keyA.press != 0;
    c.pad.b           = pad.keyB.press != 0;
    c.pad.y           = pad.keyY.press != 0;
    c.pad.start       = pad.keyStart.press != 0;
    c.pad.stick_up    = stick.keyUp.press != 0;
    c.pad.stick_down  = stick.keyDown.press != 0;
    c.pad.stick_left  = stick.keyLeft.press != 0;
    c.pad.stick_right = stick.keyRight.press != 0;
    return c;
}

/** The engine side, on views of the entities (EntityViews.hpp), the running one's too. */
struct Glue : EntityViews {
    std::uint8_t noGroup = 0; // for a layer the scene does not have
    std::int32_t noScroll = 0;

    // The scene's start.
    void stop_music() { Music_Stop(); }
    void clear_results() {}
    int screen_count() { return RSDK.GetVideoSetting(VIDEOSETTING_SCREENCOUNT); }
    void set_screen_count(int count) { RSDK.SetVideoSetting(VIDEOSETTING_SCREENCOUNT, count); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    void create() { RSDK.CreateEntity(TitleSeq->classID, nullptr, 0, 0); }
    std::uint32_t palette_entry(uint8 bank, uint8 index) { return RSDK.GetPaletteEntry(bank, index); }
    std::uint16_t layer_id(const char *name) { return RSDK.GetTileLayerID(name); }
    void clear_session() { SaveGame_ClearSession(); }
    void scene_info_34() { SceneInfo->debugMode = false; }

    // The picture.
    void copy_palette(int from, int first, int to, int at, int count)
    {
        RSDK.CopyPalette(static_cast<uint8>(from), static_cast<uint8>(first), static_cast<uint8>(to), static_cast<uint8>(at), static_cast<uint8>(count));
    }
    TileLayer *background() { return RSDK.GetTileLayer(RSDK.GetTileLayerID("BG Title")); }
    std::int32_t &line(TileLayer *l, int i) { return l ? l->scrollInfo[i].scrollPos : noScroll; }
    std::int32_t sin1024(std::int32_t angle) { return RSDK.Sin1024(angle); }
    ts::Layer layer(uint16 id)
    {
        TileLayer *l = RSDK.GetTileLayer(id);
        return l ? ts::Layer{ &l->drawGroup[0], &l->scrollPos } : ts::Layer{ &noGroup, &noScroll };
    }
    void set_colour(int bank, int index, uint32 colour) { RSDK.SetPaletteEntry(static_cast<uint8>(bank), static_cast<uint8>(index), colour); }
    void fill(uint32 colour, int32 r, int32 g, int32 b) { RSDK.FillScreen(colour, r, g, b); }
    void blend_colours(int bank, std::uint32_t *a, std::uint32_t *b, int32 amount, int32 first, int32 count)
    {
        RSDK.BlendColors(static_cast<uint8>(bank), a, b, amount, first, count);
    }

    // Sound and scenes.
    void play_track(int32 track, bool stop) { Music_PlayTrack(track, stop); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void set_scene(const char *name) { RSDK.SetScene("Presentation & Menus", name); }
    void load_scene() { RSDK.LoadScene(); }

    // The entities.
    void on_animator(const void *e, int part, uint16 frames, uint16 anim, bool force, int32 frame)
    {
        flush();
        RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(raw(e), part), force, frame);
        reload();
    }
    void logo_animation(ts::TitleSeqEntity &e, uint16 anim, bool force, int32 frame) { on_animator(&e, ts::kLogoPart, elementFrames, anim, force, frame); }
    void set_animation(ts::TitleElementEntity &e, int part, uint16 anim, bool force, int32 frame) { on_animator(&e, part, elementFrames, anim, force, frame); }
    void animate(ts::TitleElementEntity &e, int part)
    {
        flush();
        RSDK.ProcessAnimation(AnimatorAt(raw(&e), part));
        reload();
    }
    void draw_logo(ts::TitleSeqEntity &e, int32 x, int32 y)
    {
        flush();
        Vector2 at = { x, y };
        RSDK.DrawSprite(AnimatorAt(raw(&e), ts::kLogoPart), &at, true);
    }
    void draw_part(ts::TitleElementEntity &e, int part, int32 x, int32 y)
    {
        flush();
        Vector2 at = { x, y };
        RSDK.DrawSprite(AnimatorAt(raw(&e), part), &at, false);
    }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    void set_frame(uint16 frames, uint16 anim, int32 frame, int16 x, int16 y, int16 width, int16 height, int16 pivotX, int16 pivotY)
    {
        if (SpriteFrame *f = RSDK.GetFrame(frames, anim, frame)) {
            f->sprX   = x;
            f->sprY   = y;
            f->width  = width;
            f->height = height;
            f->pivotX = pivotX;
            f->pivotY = pivotY;
        }
    }
    template <class F> void for_each_element(F f)
    {
        void *entity = nullptr;
        while (TitleElement && RSDK.GetAllEntities(TitleElement->classID, &entity)) {
            f(view<ts::TitleElementEntity>(reinterpret_cast<uint8 *>(entity)));
            flush();
            views.pop_back(); // not forget(): the running element is one of them and keeps its view
            holders.pop_back();
            reload();
        }
    }
    ts::TitleSeqEntity *title_seq()
    {
        void *entity = nullptr;
        if (!RSDK.GetAllEntities(TitleSeq->classID, &entity))
            return nullptr;
        RSDK.BreakForeachLoop();
        return &view<ts::TitleSeqEntity>(reinterpret_cast<uint8 *>(entity));
    }
    template <class T> void run_state(T &, std::uint64_t state)
    {
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] TitleSeq: state 0x%llx is not reconstructed yet", static_cast<unsigned long long>(state));
    }
};

uint8 *SelfRaw() { return reinterpret_cast<uint8 *>(SceneInfo->entity); }

void TitleSeq_Update(void)
{
    Glue glue;
    ts::Screen screen;
    const ts::Context c        = MakeContext(screen);
    ts::TitleSeqEntity &self = glue.view<ts::TitleSeqEntity>(SelfRaw());
    if (self.state.callback == ts::kStateNavigate && titleStatic.selection > 0 && !c.pad.up && !c.pad.down && !c.pad.stick_up
        && !c.pad.stick_down && (c.pad.start || c.pad.a)) {
        glue.play_sfx(titleStatic.sfx_fail); // not there yet: stay on the menu
    }
    else {
        ts::update(self, c, glue);
    }
    glue.drop();
}

void TitleSeq_StaticUpdate(void)
{
    Glue glue;
    ts::Screen screen;
    ts::static_update(MakeContext(screen), glue);
}

void TitleSeq_Draw(void)
{
    Glue glue;
    ts::Screen screen;
    const ts::Context c = MakeContext(screen);
    ts::draw(glue.view<ts::TitleSeqEntity>(SelfRaw()), c, glue);
    glue.drop();
}

void TitleSeq_Create(void *)
{
    Glue glue;
    ts::create(glue.view<ts::TitleSeqEntity>(SelfRaw()));
    glue.drop();
}

void TitleSeq_StageLoad(void)
{
    titleStatic = {};
    Glue glue;
    ts::Screen screen;
    ts::stage_load(MakeContext(screen), glue);
    ScreenInfo->position.x = screen.x;
    ScreenInfo->position.y = screen.y;
}

template <class F> void OnElement(F f)
{
    Glue glue;
    ts::Screen screen;
    const ts::Context c = MakeContext(screen);
    f(glue.view<ts::TitleElementEntity>(SelfRaw()), c, glue);
    glue.drop();
}

void TitleElement_Update(void) { OnElement([](auto &e, auto &c, auto &g) { ts::element_update(e, c, g); }); }
void TitleElement_Draw(void) { OnElement([](auto &e, auto &c, auto &g) { ts::element_draw(e, c, g); }); }
void TitleElement_Create(void *) { OnElement([](auto &e, auto &c, auto &g) { ts::element_create(e, c, g); }); }

void TitleElement_StageLoad(void)
{
    Glue glue;
    std::uint16_t frames = 0;
    ts::element_stage_load(titleGlobals, frames, glue);
    elementFrames = frames;
}

void TitleElement_Serialize(void)
{
    const uint8 id = static_cast<uint8>(TitleElement->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0xd8);
    RSDK.SetEditableVar(VAR_UINT8, "sub", id, 0xe8);
}

} // namespace

void TitleSeq_Register()
{
    titleGlobals = {}; // the game starts with the SEGA logo
    RSDK.RegisterObject(reinterpret_cast<void **>(&TitleSeq), "TitleSeq", sizeof(EntityTitleSeq), sizeof(ObjectTitleSeq), TitleSeq_Update,
                        nullptr, TitleSeq_StaticUpdate, TitleSeq_Draw, TitleSeq_Create, TitleSeq_StageLoad, nullptr, nullptr, nullptr,
                        nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&TitleElement), "TitleElement", sizeof(EntityTitleElement), sizeof(ObjectTitleElement),
                        TitleElement_Update, nullptr, nullptr, TitleElement_Draw, TitleElement_Create, TitleElement_StageLoad, nullptr,
                        nullptr, TitleElement_Serialize, nullptr);
}

} // namespace s3k
