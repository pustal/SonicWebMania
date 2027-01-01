// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "continue_screen.hpp"

namespace s3k {

ObjectEndingProp *EndingProp           = nullptr;
ObjectS3K_EndingSetup *S3K_EndingSetup = nullptr;
ObjectUIText *UIText                   = nullptr;
ObjectEggRobo *EggRobo                 = nullptr;

namespace {

namespace co = s3k_continue;
using s3k_layout::host;

constexpr const char *kFolder  = "3K_Ending";
constexpr std::size_t kPropAnimator = 0x88, kTextAnimator = 0xa0; // the EggRobo's two: the core's parts
constexpr std::size_t kPropParameter = 0x64, kPropScratch = 0x70, kMarkerParameter = 0x1a0;
constexpr std::size_t kText = 0x60, kTag = 0x70;                  // UIText's strings
constexpr std::size_t kRoboID = 0xc2;

co::PropStatic propStatic;
co::TextStatic textStatic;
co::SetupStatic setupStatic;
uint16 roboFrames = static_cast<uint16>(-1);

bool Here() { return RSDK.CheckSceneFolder(kFolder) && SaveGame_SceneID() == '1' + co::kActContinue; }

co::PropContext MakeContext()
{
    const RSDKControllerState &pad = ControllerInfo[CONT_P1];
    co::PropContext c;
    c.st          = &propStatic;
    c.slot        = SaveGame_Slot();
    c.in_editor   = SceneInfo->inEditor != 0;
    c.center_x    = ScreenInfo->center.x;
    c.press_a     = pad.keyA.press;
    c.press_start = pad.keyStart.press;
    return c;
}

co::RoboZone MakeZone()
{
    co::RoboZone z;
    if (Zone) {
        z.group_low  = Zone->drawGroups[2];
        z.group_high = Zone->drawGroups[3];
        z.timer      = Zone->timer;
    }
    return z;
}

Animator *AnimatorAt(uint8 *e, std::size_t part) { return reinterpret_cast<Animator *>(e + part + 8 - offsetof(Animator, frameID)); }
String *StringAt(uint8 *e, std::size_t at) { return reinterpret_cast<String *>(e + at); }
int32 Int(const uint8 *e, std::size_t at)
{
    int32 v = 0;
    std::memcpy(&v, e + at, sizeof(v));
    return v;
}

/** All entities of a class, as bytes: with these @p f may use the views of the running one. */
template <class Object, class F> void Each(const Object *object, bool activeOnly, F f)
{
    if (!object)
        return;
    void *entity = nullptr;
    while (activeOnly ? RSDK.GetActiveEntities(object->classID, &entity) : RSDK.GetAllEntities(object->classID, &entity))
        f(static_cast<uint8 *>(entity));
}

struct Glue : EntityViews {
    template <class F> void on(const void *e, std::size_t part, F f)
    {
        flush();
        f(AnimatorAt(raw(e), part));
        reload();
    }
    void animation(const void *e, std::size_t part, uint16 frames, uint16 anim, bool force, int32 frame)
    {
        on(e, part, [&](Animator *a) { RSDK.SetSpriteAnimation(frames, anim, a, force, frame); });
    }
    void draw_at(const void *e, std::size_t part, int32 x, int32 y, bool onScreen)
    {
        Vector2 at = { x, y };
        on(e, part, [&](Animator *a) { RSDK.DrawSprite(a, &at, onScreen); });
    }

    // EndingProp.
    std::uint16_t load_prop_frames() { return RSDK.LoadSpriteAnimation("3K_Ending/EndingProp.bin", SCOPE_STAGE); }
    void set_animation(co::PropEntity &e, uint16 anim, int32 frame) { animation(&e, kPropAnimator, propStatic.frames, anim, true, frame); }
    int32 frame_mark(co::PropEntity &e)
    {
        int32 mark = 0;
        on(&e, kPropAnimator, [&](Animator *a) { mark = static_cast<int16>(RSDK.GetFrameID(a)); });
        return mark;
    }
    void animate(co::PropEntity &e)
    {
        on(&e, kPropAnimator, [](Animator *a) { RSDK.ProcessAnimation(a); });
    }
    void set_scene(const char *category, const char *scene) { RSDK.SetScene(category, scene); }
    void move_scene(int32 count) { SceneInfo->listPos = static_cast<uint16>(SceneInfo->listPos + count); }
    void start_fade_out(int32 speed, int32 colour) { Zone_StartFadeOut(speed, colour); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    template <class F> void for_each_prop(F f)
    {
        flush();
        Each(EndingProp, true, [&](uint8 *e) { f(Int(e, host(0x8)), Int(e, kPropScratch)); });
    }
    void wake_robos(int32 id)
    {
        Each(EggRobo, false, [&](uint8 *e) {
            if (e[kRoboID] == id)
                e[host(0x54)] = ACTIVE_NORMAL;
        });
    }
    template <class F> void for_each_robo(F f)
    {
        Each(EggRobo, false, [&](uint8 *e) { f(Int(e, host(0x8)), e[kRoboID]); });
    }
    void draw(co::PropEntity &e, int32 x, int32 y, bool onScreen) { draw_at(&e, kPropAnimator, x, y, onScreen); }
    void draw_number(int32 frame, int32 x, int32 y)
    {
        Animator number;
        std::memset(&number, 0, sizeof(number));
        RSDK.SetSpriteAnimation(propStatic.frames, co::kAnimNumbers, &number, true, frame);
        Vector2 at = { x, y };
        RSDK.DrawSprite(&number, &at, true);
    }
    int32 number_height(int32 frame)
    {
        const SpriteFrame *f = RSDK.GetFrame(propStatic.frames, co::kAnimNumbers, frame);
        return f ? f->height : 0;
    }
    int32 frame_width(co::PropEntity &e)
    {
        const SpriteFrame *f = RSDK.GetFrame(propStatic.frames, e.anim_id, e.frame_id);
        return f ? f->width : 0;
    }

    // UIText.
    void set_animation(co::TextEntity &e, uint16 anim) { animation(&e, kTextAnimator, textStatic.frames, anim, true, 0); }
    String *text_of(co::TextEntity &e) { return StringAt(raw(&e), kText); }
    bool has_text(co::TextEntity &e) { return text_of(e)->chars != nullptr; }
    void set_text(co::TextEntity &e, const char *text) { RSDK.InitString(text_of(e), text, 0); }
    void prepare_text(co::TextEntity &e, uint16 list) { RSDK.SetSpriteString(textStatic.frames, list, text_of(e)); }
    int32 text_width(co::TextEntity &e, uint16 list, int32 length) { return RSDK.GetStringWidth(textStatic.frames, list, text_of(e), 0, length, 0); }
    void draw_text(co::TextEntity &e, int32 x, int32 y, bool onScreen)
    {
        Vector2 at = { x, y };
        on(&e, kTextAnimator, [&](Animator *a) { RSDK.DrawText(a, &at, text_of(e), 0, 0, 0, 0, nullptr, nullptr, onScreen); });
    }

    // S3K_EndingSetup.
    void copy_palette(int32 from, int32 first, int32 to, int32 at, int32 count)
    {
        RSDK.CopyPalette(static_cast<uint8>(from), static_cast<uint8>(first), static_cast<uint8>(to), static_cast<uint8>(at), static_cast<uint8>(count));
    }
    std::uint16_t load_text_frames() { return RSDK.LoadSpriteAnimation("3K_Ending/Text.bin", SCOPE_STAGE); }
    void hide_players()
    {
        Each(Player, false, [](uint8 *e) { e[host(0x54)] = ACTIVE_NEVER; });
    }
    template <class F> void for_each_text(F f)
    {
        String wanted;
        std::memset(&wanted, 0, sizeof(wanted));
        RSDK.InitString(&wanted, "continue", 0x100);
        Each(UIText, false, [&](uint8 *e) {
            co::TextEntity text;
            s3k_layout::load(text, e);
            f(text, RSDK.CompareStrings(StringAt(e, kTag), &wanted, false) != 0);
            s3k_layout::store(text, e);
        });
    }
    template <class F> void for_each_marker(F f)
    {
        Each(BoundsMarker, false, [&](uint8 *e) { f(Int(e, host(0x8)), Int(e, kMarkerParameter)); });
    }
    template <class F> void for_each_camera(F f)
    {
        Each(Camera, false, [&](uint8 *e) {
            s3k_camera::CameraEntity camera;
            s3k_layout::load(camera, e);
            const int32 i          = camera.screen >= 0 && camera.screen < 4 ? camera.screen : 0;
            RSDKScreenInfo &screen = ScreenInfo[i];
            s3k_camera::CameraScreen s;
            s.x = screen.position.x, s.y = screen.position.y;
            s.w = screen.size.x, s.h = screen.size.y;
            s.cx = screen.center.x, s.cy = screen.center.y;
            f(camera, s);
            screen.position.x = s.x;
            screen.position.y = s.y;
            s3k_layout::store(camera, e);
        });
    }
    template <class F> void for_each_prop_active(F f)
    {
        Each(EndingProp, false, [&](uint8 *e) { f(Int(e, kPropParameter), e[host(0x54)]); });
    }

    // EggRobo.
    void set_animation(co::RoboEntity &e, int32 part, uint16 anim) { animation(&e, static_cast<std::size_t>(part), roboFrames, anim, false, 0); }
    void draw(co::RoboEntity &e, int32 part, int32 x, int32 y) { draw_at(&e, static_cast<std::size_t>(part), x, y, false); }
    bool on_screen(co::RoboEntity &e)
    {
        flush();
        return RSDK.CheckOnScreen(raw(&e), nullptr) != 0;
    }
    bool start_on_screen(co::RoboEntity &e)
    {
        Vector2 at = { e.start_x, e.start_y }, range = { e.range_x, e.range_y };
        return RSDK.CheckPosOnScreen(&at, &range) != 0;
    }
};

template <class T, class F> void OnSelf(F f)
{
    Glue glue;
    f(glue.view<T>(reinterpret_cast<uint8 *>(SceneInfo->entity)), glue);
    glue.drop();
}

void EndingProp_Update(void)
{
    OnSelf<co::PropEntity>([](auto &e, auto &g) { co::prop_update(e, MakeContext(), g); });
}
void EndingProp_Draw(void)
{
    OnSelf<co::PropEntity>([](auto &e, auto &g) { co::prop_draw(e, g); });
}
void EndingProp_Create(void *data)
{
    OnSelf<co::PropEntity>([data](auto &e, auto &g) { co::prop_create(e, reinterpret_cast<std::uintptr_t>(data), MakeContext(), g); });
}
void EndingProp_StageLoad(void)
{
    Glue glue;
    co::prop_stage_load(propStatic, glue);
}
void EndingProp_Serialize(void)
{
    const uint8 id = static_cast<uint8>(EndingProp->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x60);
    RSDK.SetEditableVar(VAR_UINT8, "subtype", id, 0x61);
    RSDK.SetEditableVar(VAR_INT32, "parameter", id, 0x64);
    RSDK.SetEditableVar(VAR_INT32, "aniID", id, 0x68);
    RSDK.SetEditableVar(VAR_INT32, "frameID", id, 0x6c);
    RSDK.SetEditableVar(VAR_UINT8, "drawGroup", id, static_cast<int32>(host(0x57)));
    RSDK.SetEditableVar(VAR_INT32, "scratch", id, 0x70);
    RSDK.SetEditableVar(VAR_BOOL, "screenCoords", id, 0x74);
}

void S3K_EndingSetup_StageLoad(void)
{
    Glue glue;
    if (Here())
        co::setup_stage_load(setupStatic, textStatic, glue);
}
void S3K_EndingSetup_StaticUpdate(void)
{
    Glue glue;
    if (Here())
        co::setup_static_update(setupStatic, S3K_SceneGlobals().players, ScreenInfo->center.x, glue);
}

void UIText_Update(void)
{
    OnSelf<co::TextEntity>([](auto &e, auto &g) { co::text_update(e, g); });
}
void UIText_Draw(void)
{
    OnSelf<co::TextEntity>([](auto &e, auto &g) {
        e.length = static_cast<std::uint16_t>(g.text_of(e)->length);
        co::text_draw(e, textStatic, g);
    });
}
void UIText_Create(void *)
{
    OnSelf<co::TextEntity>([](auto &e, auto &g) { co::text_create(e, textStatic, SceneInfo->inEditor != 0, g); });
}
void UIText_StageLoad(void)
{
    textStatic.on_screen  = 0;
    textStatic.draw_group = 2;
    if (Here())
        co::text_stage_load(textStatic, co::kActContinue);
}
void UIText_Serialize(void)
{
    const uint8 id = static_cast<uint8>(UIText->classID);
    RSDK.SetEditableVar(VAR_STRING, "text", id, kText);
    RSDK.SetEditableVar(VAR_STRING, "tag", id, kTag);
    RSDK.SetEditableVar(VAR_BOOL, "selectable", id, 0x80);
    RSDK.SetEditableVar(VAR_INT32, "listID", id, 0x84);
    RSDK.SetEditableVar(VAR_INT32, "align", id, 0x88);
    RSDK.SetEditableVar(VAR_INT32, "data0", id, 0x8c);
    RSDK.SetEditableVar(VAR_INT32, "data1", id, 0x90);
    RSDK.SetEditableVar(VAR_INT32, "data2", id, 0x94);
    RSDK.SetEditableVar(VAR_INT32, "data3", id, 0x98);
    RSDK.SetEditableVar(VAR_BOOL, "highlighted", id, 0x9c);
}

void EggRobo_Update(void)
{
    OnSelf<co::RoboEntity>([](auto &e, auto &g) { co::robo_update(e, MakeZone(), g); });
}
void EggRobo_Draw(void)
{
    OnSelf<co::RoboEntity>([](auto &e, auto &g) { co::robo_draw(e, MakeZone(), g); });
}
void EggRobo_Create(void *data)
{
    OnSelf<co::RoboEntity>([data](auto &e, auto &) { co::robo_create(e, reinterpret_cast<std::uintptr_t>(data), MakeZone()); });
}
void EggRobo_StageLoad(void) { roboFrames = RSDK.LoadSpriteAnimation("3K_Ending/EggRobo.bin", SCOPE_STAGE); }
void EggRobo_Serialize(void)
{
    const uint8 id = static_cast<uint8>(EggRobo->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0xc1);
    RSDK.SetEditableVar(VAR_UINT8, "id", id, kRoboID);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, static_cast<int32>(host(0x56)));
}

} // namespace

void ContinueScreen_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&UIText), "UIText", sizeof(EntityUIText), sizeof(ObjectUIText), UIText_Update, nullptr, nullptr,
                        UIText_Draw, UIText_Create, UIText_StageLoad, nullptr, nullptr, UIText_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&EggRobo), "EggRobo", sizeof(EntityEggRobo), sizeof(ObjectEggRobo), EggRobo_Update, nullptr,
                        nullptr, EggRobo_Draw, EggRobo_Create, EggRobo_StageLoad, nullptr, nullptr, EggRobo_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_EndingSetup), "S3K_EndingSetup", sizeof(EntityS3K_EndingSetup), sizeof(ObjectS3K_EndingSetup),
                        nullptr, nullptr, S3K_EndingSetup_StaticUpdate, nullptr, nullptr, S3K_EndingSetup_StageLoad, nullptr, nullptr, nullptr, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&EndingProp), "EndingProp", sizeof(EntityEndingProp), sizeof(ObjectEndingProp), EndingProp_Update,
                        nullptr, nullptr, EndingProp_Draw, EndingProp_Create, EndingProp_StageLoad, nullptr, nullptr, EndingProp_Serialize, nullptr);
}

} // namespace s3k
