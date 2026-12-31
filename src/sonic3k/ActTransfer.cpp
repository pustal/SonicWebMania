// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"
#include "RawGlue.hpp"

#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "act_transfer.hpp"
#include "aiz_act2_start.hpp"
#include "aiz_fire_burn.hpp"

/** The engine's (cmake/Sonic3GamePatch.cmake): decodes an effect of a later scene ahead. */
void SWM_PreloadEffect(const char *filename);
void SWM_PreloadSpriteSheet(const char *filename);

namespace s3k {

ObjectS3K_AIZSetup *S3K_AIZSetup = nullptr;

SceneGlobals &S3K_SceneGlobals()
{
    static SceneGlobals globals;
    return globals;
}

namespace {

namespace at = s3k_act_transfer;
using s3k_layout::host;

// The kept entities: more than an engine entity (sizeof(EntityBase), not known here) each.
constexpr std::size_t kKeptStride = 0x1000;
std::vector<uint8> keptEntities;
uint8 *Kept(int index)
{
    if (keptEntities.empty())
        keptEntities.assign(at::kMaxStored * kKeptStride, 0);
    return keptEntities.data() + static_cast<std::size_t>(index) * kKeptStride;
}

void Report(const char *what)
{
    static std::set<const char *> reported;
    if (reported.insert(what).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] act transfer: %s is not reconstructed yet", what);
}

uint16 ClassOf(at::Kind kind)
{
    switch (kind) {
        case at::kPlayer: return Player ? Player->classID : static_cast<uint16>(TYPE_BLANK);
        case at::kShield: return Shield ? Shield->classID : static_cast<uint16>(TYPE_BLANK);
        case at::kInvincibleStars: return InvincibleStars ? InvincibleStars->classID : static_cast<uint16>(TYPE_BLANK);
        case at::kItemBox: return ItemBox ? ItemBox->classID : static_cast<uint16>(TYPE_BLANK);
        case at::kAnimals: return Animals ? Animals->classID : static_cast<uint16>(TYPE_BLANK);
        case at::kSignPost: return SignPost ? SignPost->classID : static_cast<uint16>(TYPE_BLANK);
        default: return TYPE_BLANK; // Capsule, SuperFlicky, SuperSparkle, ImageTrail: none here
    }
}

/** The engine side of the three routines, on views of the entities (EntityViews.hpp). */
struct Glue : EntityViews {
    // --- the store ---
    template <class F> void for_each_active(at::Kind kind, F f)
    {
        each(ClassOf(kind), true, [&](uint8 *b) {
            if constexpr (std::is_invocable_v<F, at::TrailEntity &>)
                return f(view<at::TrailEntity>(b));
            else
                return f(view<at::StoreEntity>(b));
        });
    }
    template <class E> std::uint16_t slot_of(E &e) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(raw(&e))); }
    template <class E> void copy_out(int index, E &e)
    {
        flush();
        RSDK.CopyEntity(Kept(index), raw(&e), false);
    }
    at::Position cameraPos;
    at::Position *camera_of(at::StoreEntity &e)
    {
        uint8 *camera = nullptr;
        std::memcpy(&camera, raw(&e) + 0x130, sizeof(camera));
        if (!camera)
            return nullptr;
        std::memcpy(&cameraPos.x, camera + host(0x8), sizeof(int32));
        std::memcpy(&cameraPos.y, camera + host(0xc), sizeof(int32));
        return &cameraPos;
    }
    at::LeadPlayer &lead() { return view<at::LeadPlayer>(reinterpret_cast<uint8 *>(RSDK.GetEntity(0))); }
    bool has_flicky() { return false; }
    std::int16_t flicky_4() { return 0; }

    // --- the restore ---
    at::RestoreEntity &entity(std::uint16_t slot) { return view<at::RestoreEntity>(reinterpret_cast<uint8 *>(RSDK.GetEntity(slot))); }
    at::RestoreEntity &create()
    {
        flush();
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(TYPE_BLANK, nullptr, 0, 0));
        return view<at::RestoreEntity>(e);
    }
    at::RestoreEntity &kept(int index) { return view<at::RestoreEntity>(Kept(index)); }
    void copy_player(at::RestoreEntity &e, at::RestoreEntity &s)
    {
        flush();
        uint8 *d = raw(&e), *b = raw(&s);
        std::memcpy(d, b, host(0x5f));
        static const std::size_t gaps[][2] = { { 0x60, 0xea }, { 0xf0, 0x209 }, { 0x20c, 0x27c }, { 0x280, 0x2a1 },
                                               { 0x2a4, 0x2fd }, { 0x300, 0x374 }, { 0x378, 0x3ba } };
        for (auto &g : gaps)
            std::memcpy(d + g[0], b + g[0], g[1] - g[0]);
        reload();
    }
    void copy_header(at::RestoreEntity &e, at::RestoreEntity &s)
    {
        flush();
        std::memcpy(raw(&e), raw(&s), host(0x5f));
        reload();
    }
    void copy_shield_body(at::RestoreEntity &e, at::RestoreEntity &s)
    {
        flush();
        std::memcpy(raw(&e) + 0x60, raw(&s) + 0x60, 0x25);
        std::memcpy(raw(&e) + 0x88, raw(&s) + 0x88, 0x40);
        reload();
    }
    void copy_entity(at::RestoreEntity &e, at::RestoreEntity &s)
    {
        flush();
        RSDK.CopyEntity(raw(&e), raw(&s), false);
        reload();
    }
    void set_animation(at::RestoreEntity &e, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        flush();
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(raw(&e) + kPlayerAnimator), force, frame);
        reload();
    }
    void set_shield_animation(at::RestoreEntity &e, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        flush();
        RSDK.SetSpriteAnimation(frames, anim, Shield_Animator(raw(&e), 0), force, frame);
        reload();
    }
    void shield_restore(at::RestoreEntity &e)
    {
        flush();
        Shield_Restore(raw(&e));
        reload();
    }
    void signpost_create(at::RestoreEntity &e, std::uint8_t type)
    {
        flush();
        SignPost_Setup(raw(&e), type);
        reload();
    }
    void itembox_create(at::RestoreEntity &e, std::int32_t type)
    {
        flush();
        ItemBox_Setup(raw(&e), type);
        reload();
    }
    void capsule_create(at::RestoreEntity &, std::int32_t *) { Report("Capsule"); }
    void capsule_1c5200(at::RestoreEntity &) {}
    void clear_kept(int bytes)
    {
        flush();
        if (bytes > 0)
            std::memset(Kept(0), 0, static_cast<std::size_t>(bytes));
        reload();
    }
    at::RestorePlayer &player(int slot) { return view<at::RestorePlayer>(reinterpret_cast<uint8 *>(RSDK.GetEntity(slot))); }
    at::RestoreCamera &camera(int slot) { return view<at::RestoreCamera>(reinterpret_cast<uint8 *>(RSDK.GetEntity(slot))); }
    void camera_hook(at::RestoreCamera &) {} // nothing
    template <class F> void for_each_player(F f)
    {
        each(Player->classID, false, [&](uint8 *b) {
            f(view<at::RestorePlayer>(b));
            return true;
        });
    }

    // --- the takeover ---
    void tile_layer_group(int layer, int group)
    {
        if (TileLayer *l = RSDK.GetTileLayer(static_cast<uint16>(layer)))
            l->drawGroup[0] = static_cast<uint8>(group);
    }
    void copy_palette(int srcBank, int srcIndex, int dstBank, int dstIndex, int count)
    {
        RSDK.CopyPalette(static_cast<uint8>(srcBank), static_cast<uint8>(srcIndex), static_cast<uint8>(dstBank),
                         static_cast<uint8>(dstIndex), static_cast<uint8>(count));
    }
    void setup_animation(std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, anim, &S3K_AIZSetup->aniTiles, force, frame);
    }
    void draw_ani_tiles(int tile) { RSDK.DrawDynamicAniTiles(&S3K_AIZSetup->aniTiles, static_cast<uint16>(tile)); }
    at::LeadPlayer *lead_entity() { return &lead(); }
    template <class F> void for_each_player_layers(F f)
    {
        each(Player->classID, false, [&](uint8 *b) {
            f(view<at::TakeoverLayers>(b));
            return true;
        });
    }
    void shield_restore_layers(at::TakeoverLayers &p)
    {
        flush();
        Shield_Restore(raw(&p));
        reload();
    }
    template <class F> void for_each_title_card(F f)
    {
        each(TitleCard ? TitleCard->classID : static_cast<uint16>(TYPE_BLANK), false, [&](uint8 *b) {
            f(b[0x84]);
            return true;
        });
    }
    template <class F> void for_each_looking_player(F f)
    {
        each(Player->classID, false, [&](uint8 *b) {
            f(view<at::TakeoverPlayer>(b));
            return true;
        });
    }
    void player_animation(at::TakeoverPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        flush();
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(raw(&p) + kPlayerAnimator), force, frame);
        reload();
    }
    struct Fire {
        s3k_player::StateSlot *state;
        std::uint8_t *active;
    };
    s3k_aiz_burn::BurnEntity blankFire;
    Fire create_fire(std::int32_t x, std::int32_t y)
    {
        flush();
        if (!S3K_AIZFire)
            return { &blankFire.state, &blankFire.active };
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(S3K_AIZFire->classID, nullptr, x, y));
        s3k_aiz_burn::BurnEntity &f = view<s3k_aiz_burn::BurnEntity>(e);
        return { &f.state, &f.active };
    }
};

/** The Zone static's part the restore reads and writes (screen 0's), written back after. */
struct ZoneLink {
    at::RestoreZone zone;
    ZoneLink()
    {
        zone.camera_l  = Zone->cameraBoundsL[0];
        zone.camera_r  = Zone->cameraBoundsR[0];
        zone.camera_t  = Zone->cameraBoundsT[0];
        zone.camera_b  = Zone->cameraBoundsB[0];
        zone.player_l  = Zone->playerBoundsL[0];
        zone.player_r  = Zone->playerBoundsR[0];
        zone.player_t  = Zone->playerBoundsT[0];
        zone.player_b  = Zone->playerBoundsB[0];
        zone.death     = Zone->deathBoundary[0];
        zone.right_on  = Zone->playerBoundActiveR[0];
        zone.field_224 = Zone->field224;
        zone.group_25e = Zone->drawGroups[2];
        zone.group_260 = Zone->drawGroups[4];
    }
    void write()
    {
        Zone->cameraBoundsL[0]      = zone.camera_l;
        Zone->cameraBoundsR[0]      = zone.camera_r;
        Zone->cameraBoundsT[0]      = zone.camera_t;
        Zone->cameraBoundsB[0]      = zone.camera_b;
        Zone->playerBoundsL[0]      = zone.player_l;
        Zone->playerBoundsR[0]      = zone.player_r;
        Zone->playerBoundsT[0]      = zone.player_t;
        Zone->playerBoundsB[0]      = zone.player_b;
        Zone->deathBoundary[0]      = zone.death;
        Zone->playerBoundActiveR[0] = zone.right_on;
        Zone->field224              = zone.field_224;
    }
};

at::RestoreContext Context(ZoneLink &link)
{
    at::RestoreContext c;
    c.player_class   = Player->classID;
    c.shield_class   = Shield ? Shield->classID : 0xffff;
    c.signpost_class = SignPost ? SignPost->classID : 0xffff;
    c.itembox_class  = ItemBox ? ItemBox->classID : 0xffff;
    c.capsule_class  = 0xffff; // no Capsule class here
    c.shield_frames  = Shield ? Shield->aniFrames : 0;
    c.zone           = &link.zone;
    static int32 noCamera[2];
    c.camera_max_x = Camera ? &Camera->maxX : &noCamera[0];
    c.camera_max_y = Camera ? &Camera->maxY : &noCamera[1];
    Player_SavedStats(&c.lives, &c.score, &c.shield);
    return c;
}

/** Angel Island Act 2 takes the players over. */
void AIZ2Takeover()
{
    SceneGlobals &g = S3K_SceneGlobals();
    ZoneLink link;
    at::RestoreContext c = Context(link);
    at::TakeoverState t;
    t.time[0]        = static_cast<std::uint8_t>(g.fire.minutes);
    t.time[1]        = static_cast<std::uint8_t>(g.fire.seconds);
    t.time[2]        = static_cast<std::uint8_t>(g.fire.centi);
    t.starpost_time  = StarPost_StoredTime();
    t.scene_minutes  = &SceneInfo->minutes;
    t.scene_seconds  = &SceneInfo->seconds;
    t.scene_centi    = &SceneInfo->milliseconds;
    t.starpost_stats = StarPost_Stats();
    t.setup_c9c      = &S3K_AIZSetup->c9c;
    t.zone_240       = Zone->fgLayers;
    t.fx_ani_frames  = FXAniTiles ? FXAniTiles->aniFrames : 0;
    Glue glue;
    at::aiz2_takeover(g.transfer, c, t, glue);
    glue.drop();
    link.write();
}

void S3K_AIZSetup_Update(void) {}
void S3K_AIZSetup_LateUpdate(void) {}

void S3K_AIZSetup_StaticUpdate(void)
{
    if (S3K_AIZSetup->initDone) {
        AIZIntro_StaticUpdate();
        AIZSetup_CheckButtons(S3K_AIZSetup->buttonPressed, S3K_AIZSetup->sfxLargeWall);
        return;
    }
    Water_UsePalette(1);
    Music_UseAIZSpeed(); // As its StageLoad: the music with and after the speed shoes.
    SceneGlobals &g = S3K_SceneGlobals();
    if (g.fire.aiz_flag == 1) {
        if (TitleCard) {
            void *entityPtr = nullptr;
            while (RSDK.GetAllEntities(TitleCard->classID, &entityPtr))
                reinterpret_cast<uint8 *>(entityPtr)[0x84] = 0;
        }
        Music_SetTrack(0, s3k_aiz_burn::kAct2Music, s3k_aiz_burn::kAct2Loop);
        if (g.transfer.mode == 2)
            AIZ2Takeover();
    }
    AIZIntro_Start();
    AIZSetup_StartModifiers();
    AIZSetup_CheckButtons(S3K_AIZSetup->buttonPressed, S3K_AIZSetup->sfxLargeWall);
    S3K_AIZSetup->initDone = 1;
}

void S3K_AIZSetup_Draw(void) {}
void S3K_AIZSetup_Create(void *) {}
void S3K_AIZSetup_StageLoad(void)
{
    AIZIntro_StageLoad(); // before the next line: a stage starting over still has the flag of its last run
    S3K_AIZSetup->initDone      = 0;
    S3K_AIZSetup->buttonPressed = 0;
    S3K_AIZSetup->sfxLargeWall  = RSDK.GetSfx("Stage/LargeWall.wav");
    AIZEnd_SetTriggers();
    // a death in the burning jungle: back in Act 1 before its fire, with the time of its start. The original
    // also places the players at Act 1's last StarPost; the StarPosts' own stage load has done that from the save.
    SceneGlobals &g = S3K_SceneGlobals();
    if (g.field_c3348 == 4) {
        g.field_c3348 = 0;
        if (Zone && Zone->act == 0) {
            if (g.fire.starpost_id > 0) {
                uint8 *stored = StarPost_StoredTime();
                stored[0] = SceneInfo->minutes = static_cast<uint8>(g.fire.minutes);
                stored[1] = SceneInfo->seconds = static_cast<uint8>(g.fire.seconds);
                stored[2] = SceneInfo->milliseconds = static_cast<uint8>(g.fire.centi);
                g.fire.starpost_id = 0;
            }
            else {
                g.fire.starpost_id = -1;
            }
            g.fire.aiz_flag = 0;
        }
    }
    // Not the original's: Act 2 follows the fire without a pause, so what only it has is decoded with Act 1.
    if (RSDK.CheckSceneFolder("3K_AIZ1")) {
        for (const char *name : { "Airship", "BossHit", "BridgeExplode", "Button", "DBridgeOpen", "DBridgeStop", "Explosion3", "Flip", "LargeWall",
                                  "LedgeBreak3", "Shot", "Siren", "SmallFlame", "Splash3" })
            SWM_PreloadEffect((std::string("Stage/") + name + ".wav").c_str());
        SWM_PreloadSpriteSheet("3K_Eggman/Objects.gif");
    }
}

} // namespace

void ActTransfer_Restore(std::int32_t x, std::int32_t y, std::int32_t mode)
{
    ZoneLink link;
    at::RestoreContext c = Context(link);
    Glue glue;
    at::restore(S3K_SceneGlobals().transfer, c, x, y, mode, glue);
    glue.drop();
    link.write();
}
bool ActTransfer_Stored()
{
    const SceneGlobals &g = S3K_SceneGlobals();
    if (g.transfer.stored == 0)
        return false;
    // a StarPost passed. There are no SpecialRings yet, whose return counts too.
    for (int32 i = 0; i < Player->playerCount; ++i)
        if (StarPost_PostIDs()[i] > 0)
            return false;
    return true;
}

void ActTransfer_Store(std::int32_t x, std::int32_t y)
{
    SceneGlobals &g = S3K_SceneGlobals();
    at::StoreScreen screen;
    screen.x = ScreenInfo[0].position.x;
    screen.y = ScreenInfo[0].position.y;
    screen.w = ScreenInfo[0].size.x;
    screen.h = ScreenInfo[0].size.y;
    Glue glue;
    at::store(g.transfer, x, y, Zone ? Zone->timer : 0, screen, glue);
    glue.drop();
}

namespace {

namespace a2 = s3k_aiz_act2;

/** The engine side of Act 2's start. */
struct StartGlue : EntityViews {
    struct Slot {
        uint8 *camera;
        a2::StateSlot state;
    };
    std::vector<std::unique_ptr<Slot>> cameras;
    a2::StartCard card;
    const char *cardName = "";

    ~StartGlue()
    {
        for (auto &s : cameras) {
            std::memcpy(s->camera + 0x60, &s->state.callback, sizeof(s->state.callback));
            std::memcpy(s->camera + 0x68, &s->state.timer, sizeof(s->state.timer));
        }
    }
    template <class F> void for_each_active_marker(F f)
    {
        each(BoundsMarker ? BoundsMarker->classID : static_cast<uint16>(TYPE_BLANK), true, [&](uint8 *b) {
            f(view<a2::StartMarker>(b));
            return true;
        });
    }
    template <class F> void for_each_player(F f)
    {
        // Called inside the markers' loop, whose view stays: no each() here, as it ends the views.
        for (uint16 slot = 0; slot < kPlayerCount; ++slot)
            if (reinterpret_cast<const Entity *>(RSDK.GetEntity(slot))->classID == Player->classID)
                f();
    }
    template <class F> void for_each_active_player(F f)
    {
        each(Player->classID, true, [&](uint8 *b) {
            f(view<a2::StartPlayer>(b));
            return true;
        });
    }
    void restore_input(a2::StartPlayer &p)
    {
        flush();
        Player_RestoreInputs(raw(&p));
        reload();
    }
    a2::StateSlot &camera_state(std::uint64_t camera)
    {
        cameras.push_back(std::make_unique<Slot>());
        cameras.back()->camera = reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(camera));
        return cameras.back()->state;
    }
    std::int32_t layer_height()
    {
        const TileLayer *layer = Zone ? RSDK.GetTileLayer(Zone->fgLayer) : nullptr;
        return layer ? layer->height : 0;
    }
    a2::StartCard &create_card() { return card; }
    void name_card(a2::StartCard &, const char *name) { cardName = name; }
    void card_create(a2::StartCard &) {} // with its state, below
    void card_state(a2::StartCard &c) { TitleCard_Start(cardName, c.act_id); }
    void set_track(int track, const char *path, std::uint32_t loop) { Music_SetTrack(track, path, loop); }
    void play_track(int track, bool stop) { Music_PlayTrack(track, stop); }
};

} // namespace

void S3K_AIZAct2Start()
{
    SceneGlobals &g = S3K_SceneGlobals();
    a2::Context c;
    c.next_act     = ActClear_NextAct();
    c.results      = ActClear_Running();
    c.checkpoint   = StarPost_PostIDs();
    c.camera_t     = Zone->cameraBoundsT;
    c.camera_b     = Zone->cameraBoundsB;
    c.player_b     = Zone->playerBoundsB;
    c.set_bounds   = &g.transfer.stored;
    c.card_mode    = &g.transfer.mode;
    c.act_reset    = &g.act_reset;
    c.act_transfer = &g.fire.aiz_flag;
    c.music_258    = Music_RestartTrack();
    StartGlue glue;
    a2::act2_start(c, glue);
    glue.drop();
}

void S3K_AIZSetup_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_AIZSetup), "S3K_AIZSetup", sizeof(EntityS3K_AIZSetup),
                        sizeof(ObjectS3K_AIZSetup), S3K_AIZSetup_Update, S3K_AIZSetup_LateUpdate,
                        S3K_AIZSetup_StaticUpdate, S3K_AIZSetup_Draw, S3K_AIZSetup_Create, S3K_AIZSetup_StageLoad,
                        nullptr, nullptr, nullptr, nullptr);
}

} // namespace s3k
