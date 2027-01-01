// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "SceneGlobals.hpp"
#include "hud.hpp"
#include "tornado_intro.hpp"

namespace s3k {

ObjectHUD *HUD = nullptr;

namespace {

namespace hd = s3k_hud;
using s3k_layout::host;

/** The static's fields, set up again by each static load. */
hd::HudStatic core;
/** The scene's and the globals' fields the HUD reads and writes. */
hd::HudScene scene;

hd::HudScene &Scene()
{
    scene.in_editor    = SceneInfo->inEditor;
    scene.screen_id    = SceneInfo->currentScreenID;
    scene.debug_mode   = SceneInfo->debugMode;
    scene.time_enabled = SceneInfo->timeEnabled;
    scene.ms           = SceneInfo->milliseconds;
    scene.seconds      = SceneInfo->seconds;
    scene.minutes      = SceneInfo->minutes;
    scene.game_mode    = 0;
    scene.ring_style   = 4;
    scene.hud_visible  = 1;
    scene.lives_visible = 1;
    scene.mode_3510    = 0;
    scene.options      = 0;
    scene.time_capped  = S3K_SceneGlobals().time_capped;
    scene.timer        = Zone ? Zone->timer : 0;
    scene.zone_draw_group = Zone ? Zone->drawGroups[6] : 0;
    scene.player_class = Player ? Player->classID : 0;
    scene.game_flag_39 = ActClear ? *ActClear_NoTimeBonus() : 0; // 59:59 or capped: the time blinks
    scene.input_global = 0;
    scene.life_icons   = 1;
    for (int i = 0; i < 4; ++i) {
        scene.screens[i].x      = ScreenInfo[i].position.x;
        scene.screens[i].y      = ScreenInfo[i].position.y;
        scene.screens[i].width  = ScreenInfo[i].size.x;
        scene.screens[i].height = ScreenInfo[i].size.y;
    }
    core.class_id = static_cast<std::uint16_t>(HUD->classID);
    return scene;
}

void PutScene()
{
    if (ActClear)
        *ActClear_NoTimeBonus() = scene.game_flag_39;
}

template <class T> void Get(T &v, const uint8 *e, std::size_t off) { std::memcpy(&v, e + host(off), sizeof(v)); }
template <class T> void Put(const T &v, uint8 *e, std::size_t off) { std::memcpy(e + host(off), &v, sizeof(v)); }

constexpr std::size_t kAnimators = 0x198;
Animator *AnimatorOf(uint8 *e, int which)
{
    return reinterpret_cast<Animator *>(e + kAnimators + 0x20 * which + 8 - offsetof(Animator, frameID));
}

/** The HUD's fields in and out of its entity, by their original offsets. */
template <class E, class F> void Fields(E &e, F f)
{
    f(e.active, 0x54);
    f(e.draw_group, 0x57);
    f(e.ink, 0x5c);
    f(e.visible, 0x5d);
    f(e.state, 0x60);
    f(e.score_x, 0x70), f(e.score_y, 0x74), f(e.time_x, 0x78), f(e.time_y, 0x7c);
    f(e.rings_x, 0x80), f(e.rings_y, 0x84), f(e.lives_x, 0x88), f(e.lives_y, 0x8c);
    f(e.life_frames, 0x90);
    f(e.lives, 0xa0);
    f(e.super_offset, 0xb4);
    for (int i = 0; i < 4; ++i)
        f(e.screen_states[i], 0xb8 + 0x10 * i);
    f(e.screen_score, 0xf8), f(e.screen_time, 0x118), f(e.screen_rings, 0x138), f(e.screen_lives, 0x158);
    f(e.screen_index, 0x188);
    f(e.time_flash, 0x18c);
    f(e.ring_flash, 0x190);
    f(e.hide_time, 0x194);
    f(e.hide_rings, 0x195);
    for (int i = 0; i < hd::kAnimatorCount; ++i) {
        f(e.frame[i], kAnimators + 0x20 * i + 8);
        f(e.anim[i], kAnimators + 0x20 * i + 0xc);
        f(e.frame_count[i], kAnimators + 0x20 * i + 0x16);
    }
    f(e.show_ms, 0x338);
}
void Load(hd::HudEntity &e, const uint8 *raw)
{
    Fields(e, [&](auto &v, std::size_t off) { Get(v, raw, off); });
}
void Store(const hd::HudEntity &e, uint8 *raw)
{
    Fields(e, [&](const auto &v, std::size_t off) { Put(v, raw, off); });
}

/** The engine side of the core: the HUD and the players it reads. */
struct Glue {
    uint8 *raw;
    hd::HudEntity self;
    hd::HudPlayer players[4]; // by slot, read when asked for
    hd::HudPlayer scratch;     // the iterator's current player

    explicit Glue(uint8 *e) : raw(e)
    {
        if (raw)
            Load(self, raw);
    }
    ~Glue()
    {
        if (raw)
            Store(self, raw);
    }

    template <class F> void on_self(F f)
    {
        Store(self, raw);
        f();
        Load(self, raw);
    }
    static void ReadPlayer(hd::HudPlayer &p, const uint8 *e)
    {
        p = {};
        Get(p.x, e, 0x8), Get(p.y, e, 0xc);
        Get(p.class_id, e, 0x3e);
        Get(p.rings, e, 0xd0), Get(p.lives, e, 0xd4), Get(p.score, e, 0xd8), Get(p.hyper_ring, e, 0xe4);
        Get(p.state, e, 0xf0);
        Get(p.camera, e, 0x130);
        Get(p.player_id, e, 0x196);
        Get(p.character, e, 0x1a8);
        Get(p.super_state, e, 0x1f4);
        Get(p.controller, e, 0x2a0);
        Get(p.field_2c4, e, 0x2c4);
        Get(p.field_308, e, 0x308);
    }

    void set_animation(hd::HudEntity &, int which, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] { RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(raw, which), force, frame); });
    }
    void process_animation(hd::HudEntity &, int which)
    {
        on_self([&] { RSDK.ProcessAnimation(AnimatorOf(raw, which)); });
    }
    void draw_sprite(hd::HudEntity &, int which, std::int32_t x, std::int32_t y, bool screen_relative)
    {
        on_self([&] {
            Vector2 at = { x, y };
            RSDK.DrawSprite(AnimatorOf(raw, which), &at, screen_relative);
        });
    }
    // The original reads the animator's frame list (its +0); the game side reaches the frames through GetFrame,
    // with HUD.bin, which every animator measured here uses (the numbers, the hyper numbers, the lives).
    std::int16_t frame_width(hd::HudEntity &, int which, std::int32_t frame)
    {
        SpriteFrame *f = RSDK.GetFrame(core.frames, AnimatorOf(raw, which)->animationID, frame);
        return f ? f->width : 0;
    }
    std::int16_t frame_height(hd::HudEntity &, int which, std::int32_t frame)
    {
        SpriteFrame *f = RSDK.GetFrame(core.frames, AnimatorOf(raw, which)->animationID, frame);
        return f ? f->height : 0;
    }
    hd::HudPlayer &player(std::uint16_t slot)
    {
        ReadPlayer(players[slot & 3], static_cast<const uint8 *>(RSDK.GetEntity(slot)));
        return players[slot & 3];
    }
    template <class F> void for_each_player(std::uint16_t classID, F f)
    {
        void *entity = nullptr;
        while (classID && RSDK.GetActiveEntities(classID, &entity)) {
            const uint16 slot = static_cast<uint16>(RSDK.GetEntitySlot(entity));
            // The core tells the drawn player from the others by its address: the slot's struct for that one.
            hd::HudPlayer &p = slot < 4 ? players[slot] : scratch;
            ReadPlayer(p, static_cast<const uint8 *>(entity));
            f(p);
        }
    }
    std::int32_t camera_screen(std::uint64_t camera)
    {
        std::int32_t screen = 0;
        std::memcpy(&screen, reinterpret_cast<const uint8 *>(static_cast<uintptr_t>(camera)) + 0x78, sizeof(screen));
        return screen & 3;
    }
    std::int32_t can_super() { return -1; }
    std::int32_t screen_count() { return RSDK.GetVideoSetting(VIDEOSETTING_SCREENCOUNT); }
    void run_state(hd::HudEntity &e, int)
    {
        if (e.state == hd::kStateMoveOut)
            hd::state_move_out(e, scene);
        else if (e.state == s3k_intro::kHudMoveIn)
            on_self([&] { s3k_intro::hud_move_in({ raw }); });
    }
    std::int32_t save_emeralds() { return SaveGame_Slot()->emeralds; }
    std::int32_t input_type() { return 0; }     // Stand-in: the keyboard.
    std::int32_t device(std::uint8_t) { return 0; }
    std::int32_t key_map(std::uint8_t, int) { return 0; }
    std::uint8_t button_frame(std::int32_t) { return 0; }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    void add_viewable(const char *name, hd::HudEntity &)
    {
        RSDK.AddViewableVariable(name, raw + host(0x5d), VIEWVAR_BOOL, false, true);
    }
};

uint8 *SelfRaw() { return reinterpret_cast<uint8 *>(SceneInfo->entity); }

void HUD_Update(void)
{
    Glue glue(SelfRaw());
    hd::update(glue.self, glue);
}

void HUD_LateUpdate(void)
{
    Glue glue(SelfRaw());
    hd::late_update(glue.self, core, Scene(), glue);
}

void HUD_Draw(void)
{
    {
        Glue glue(SelfRaw());
        hd::draw(glue.self, core, Scene(), glue);
    }
    PutScene();
}

void HUD_Create(void *)
{
    {
        Glue glue(SelfRaw());
        hd::create(glue.self, core, Scene(), glue);
    }
    PutScene();
}

void HUD_StageLoad(void)
{
    Glue glue(nullptr); // no entity: only the static and the loads
    hd::stage_load(core, Scene(), glue);
}

void HUD_StaticLoad(void *)
{
    hd::static_init(core);
}

} // namespace

void HUD_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&HUD), "HUD", sizeof(EntityHUD), sizeof(ObjectHUD), HUD_Update,
                        HUD_LateUpdate, nullptr, HUD_Draw, HUD_Create, HUD_StageLoad, nullptr, nullptr, nullptr, HUD_StaticLoad);
}

} // namespace s3k
