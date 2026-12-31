// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"
#include "RawGlue.hpp"

#include <set>
#include <utility>
#include <vector>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "aiz_fire.hpp"
#include "aiz_fire_burn.hpp"

namespace s3k {

ObjectS3K_AIZFire *S3K_AIZFire = nullptr;

namespace {

namespace af = s3k_aiz_fire;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kFireAnimator = 0x70 + 8 - offsetof(Animator, frameID);

namespace ab = s3k_aiz_burn;

af::FireStatic fireStatic;
ab::BurnStatic burnStatic;

void Report(const char *what)
{
    static std::set<const char *> reported;
    if (reported.insert(what).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] S3K_AIZFire: %s is not reconstructed yet", what);
}

/** The engine side: entities loaded as the core reaches them and stored when the state ends. */
struct Glue {
    uint8 *self;
    std::vector<std::pair<uint8 *, af::FirePlayer>> players;
    std::vector<std::pair<uint8 *, af::FireMarker>> markers;
    af::FirePlayer blank;
    bool destroyed = false;

    af::FirePlayer *entity(int slot)
    {
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        for (auto &p : players)
            if (p.first == e)
                return &p.second;
        if (!e)
            return &blank;
        players.emplace_back(e, af::FirePlayer{});
        load(players.back().second, e);
        return &players.back().second;
    }
    template <class F> void for_each_marker(F f)
    {
        if (!BoundsMarker)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(BoundsMarker->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            markers.emplace_back(e, af::FireMarker{});
            load(markers.back().second, e);
            f(markers.back().second);
        }
    }
    template <class F> void for_each_player(F f)
    {
        void *entityPtr = nullptr;
        while (RSDK.GetAllEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            af::FirePlayer *fp = nullptr;
            for (auto &q : players)
                if (q.first == e)
                    fp = &q.second;
            if (!fp) {
                players.emplace_back(e, af::FirePlayer{});
                load(players.back().second, e);
                fp = &players.back().second;
            }
            f(*fp);
        }
    }
    void set_animation(std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(self + kFireAnimator), force, frame);
    }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void music_stop() { Music_Stop(); }
    void park(af::FirePlayer &p, bool save)
    {
        for (auto &q : players)
            if (&q.second == &p) {
                store(p, q.first);
                Player_DisableInputs(q.first, save);
                load(p, q.first);
            }
    }
    void arrive(af::FirePlayer &, af::FirePlayer &) { Report("a sidekick's arrival"); }
    void store_entities(std::int32_t x, std::int32_t y) { ActTransfer_Store(x, y); }
    void destroy(af::FireEntity &) { destroyed = true; }
    void api_628(int) {}
    void set_scene(const char *category, const char *name) { RSDK.SetScene(category, name); }
    void next_scene() { ++SceneInfo->listPos; }
    void load_scene() { RSDK.LoadScene(); }

    void finish()
    {
        for (auto &p : players)
            store(p.second, p.first);
        for (auto &m : markers)
            store(m.second, m.first);
    }
};

/** The Zone static's part and the screen, as the core reads them (written back after). */
struct ZoneLink {
    af::FireZone zone;
    af::FireScreen screen;
    ZoneLink()
    {
        zone.camera_r    = Zone->cameraBoundsR[0];
        zone.camera_t    = Zone->cameraBoundsT[0];
        zone.camera_b    = Zone->cameraBoundsB[0];
        zone.player_r    = Zone->playerBoundsR[0];
        zone.right_on[0] = Zone->playerBoundActiveR[0];
        zone.right_on[1] = Zone->playerBoundActiveR[1];
        screen.x  = ScreenInfo[0].position.x;
        screen.y  = ScreenInfo[0].position.y;
        screen.w  = ScreenInfo[0].size.x;
        screen.h  = ScreenInfo[0].size.y;
        screen.cx = ScreenInfo[0].center.x;
    }
    void write()
    {
        Zone->cameraBoundsR[0]      = zone.camera_r;
        Zone->cameraBoundsT[0]      = zone.camera_t;
        Zone->cameraBoundsB[0]      = zone.camera_b;
        Zone->playerBoundsR[0]      = zone.player_r;
        Zone->playerBoundActiveR[0] = zone.right_on[0];
        Zone->playerBoundActiveR[1] = zone.right_on[1];
    }
};

void Run(void (*state)(af::FireEntity &, const af::FireContext &, Glue &))
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    af::FireEntity self;
    load(self, e);
    ZoneLink link;
    af::FireStarPost starpost;
    StarPost_Checkpoint(&starpost.pos_x, &starpost.pos_y, &starpost.dir, &starpost.id);
    af::FireContext c;
    c.st          = &fireStatic;
    c.zone        = &link.zone;
    c.screen      = &link.screen;
    SceneGlobals &g = S3K_SceneGlobals();
    g.fire.special  = g.transfer.mode;
    c.globals     = &g.fire;
    c.starpost    = &starpost;
    c.player_class = Player->classID;
    c.setup_cb4   = S3K_AIZSetup ? S3K_AIZSetup->cb4 : 0;
    c.in_editor   = SceneInfo->inEditor == 1;
    c.minutes     = SceneInfo->minutes;
    c.seconds     = SceneInfo->seconds;
    c.centi       = SceneInfo->milliseconds;
    Glue glue{ e, {}, {}, {} };
    state(self, c, glue);
    link.write();
    g.transfer.mode = g.fire.special;
    glue.finish();
    if (glue.destroyed) {
        RSDK.ResetEntity(e, 0, nullptr);
        return;
    }
    store(self, e);
}

// --- The fire in the burning jungle (aiz_fire_burn.hpp) ---

Animator *PieceAnimator(uint8 *e) { return reinterpret_cast<Animator *>(e + 0x70 + 8 - offsetof(Animator, frameID)); }

TileLayer *Layer(int id) { return RSDK.GetTileLayer(static_cast<uint16>(id)); }

/** The engine side of the fire's states, on views of the entities (EntityViews.hpp). */
struct BurnGlue : EntityViews {
    ab::BurnBreath blankBreath;
    ab::BurnPiece blankPiece;
    ab::BurnSpark blankSpark;

    uint8 *decoration = nullptr;   // the one the loop is at
    static Animator *DecorationAnimator(uint8 *e) { return reinterpret_cast<Animator *>(e + 0x68 - offsetof(Animator, frameID)); }
    template <class F> void for_each_decoration(F f)
    {
        each(RawGlue::id(s3k_raw::kDecoration), false, [&](uint8 *b) {
            const s3k_raw::Ent e{ b };
            ab::BurnDecoration d;
            d.visible  = e.u8(0x5d);
            d.frame    = DecorationAnimator(b)->frameID;
            d.anim     = static_cast<uint16>(DecorationAnimator(b)->animationID);
            decoration = b;
            f(d);
            e.u8(0x5d) = d.visible;
            return true;
        });
    }
    void decoration_animation(ab::BurnDecoration &, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, anim, DecorationAnimator(decoration), force, frame);
    }
    template <class F> void for_each_player(F f)
    {
        each(Player->classID, false, [&](uint8 *b) {
            f(view<ab::BurnPlayer>(b));
            return true;
        });
    }
    void player_animation(ab::BurnPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        flush();
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(raw(&p) + kPlayerAnimator), force, frame);
        reload();
    }
    std::uint16_t layer_ysize(int id) { return Layer(id) ? Layer(id)->height : 0; }
    std::uint16_t layer_xsize(int id) { return Layer(id) ? Layer(id)->width : 0; }
    void layer_scroll_px_add(int id, std::int16_t px)
    {
        if (TileLayer *l = Layer(id))
            l->scrollPos = static_cast<int32>(static_cast<uint32>(l->scrollPos) + (static_cast<uint32>(static_cast<uint16>(px)) << 16));
    }
    void layer_draw_group(int id, int group)
    {
        if (TileLayer *l = Layer(id))
            l->drawGroup[0] = static_cast<uint8>(group);
    }
    void layer_scroll_add(int id, std::int32_t d)
    {
        if (TileLayer *l = Layer(id))
            l->scrollPos = static_cast<int32>(static_cast<uint32>(l->scrollPos) + static_cast<uint32>(d));
    }
    void layer_line_scroll(int id, int line, std::int32_t v)
    {
        if (TileLayer *l = Layer(id))
            l->scrollInfo[line].scrollPos = v;
    }
    void copy_palette(int srcBank, int srcIndex, int dstBank, int dstIndex, int count)
    {
        RSDK.CopyPalette(static_cast<uint8>(srcBank), static_cast<uint8>(srcIndex), static_cast<uint8>(dstBank),
                         static_cast<uint8>(dstIndex), static_cast<uint8>(count));
    }
    void setup_animation(std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        if (S3K_AIZSetup)
            RSDK.SetSpriteAnimation(frames, anim, &S3K_AIZSetup->aniTiles, force, frame);
    }
    void draw_ani_tiles(int tile)
    {
        if (S3K_AIZSetup)
            RSDK.DrawDynamicAniTiles(&S3K_AIZSetup->aniTiles, static_cast<uint16>(tile));
    }
    void park(ab::BurnPlayer &p, bool save)
    {
        flush();
        Player_DisableInputs(raw(&p), save);
        reload();
    }
    void sidekick_offscreen(ab::BurnPlayer &p)
    {
        flush();
        Player_SidekickOffscreen(raw(&p));
        reload();
    }
    void restore_input(ab::BurnPlayer &p)
    {
        flush();
        Player_RestoreInputs(raw(&p));
        reload();
    }
    void music_play_track(int track, bool stop) { Music_PlayTrack(track, stop); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void music_set_track(int track, const char *path, std::uint32_t loop) { Music_SetTrack(track, path, loop); }
    void music_play_now() { Music_RestoreNow(); }
    ab::BurnBreath &create_breath(std::int32_t x, std::int32_t y)
    {
        return made(FireBreath ? FireBreath->classID : static_cast<uint16>(TYPE_BLANK), 0, x, y, blankBreath);
    }
    template <class T> T &made(uint16 cls, std::intptr_t data, std::int32_t x, std::int32_t y, T &blank)
    {
        flush();
        if (cls == TYPE_BLANK)
            return blank;
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(data), x, y));
        return view<T>(e);
    }
    ab::BurnPiece &create_piece(std::int32_t x, std::int32_t y) { return made(Debris ? Debris->classID : static_cast<uint16>(TYPE_BLANK), 3, x, y, blankPiece); }
    void piece_animation(ab::BurnPiece &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        if (uint8 *e = raw(&p)) {
            flush();
            RSDK.SetSpriteAnimation(frames, anim, PieceAnimator(e), force, frame);
            reload();
        }
    }
    ab::BurnSpark &create_spark(std::int32_t x, std::int32_t y) { return made(Explosion ? Explosion->classID : static_cast<uint16>(TYPE_BLANK), 2, x, y, blankSpark); }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.RandSeeded(lo, hi, &Zone->randSeed); }
    std::int32_t sin(std::uint8_t angle) { return RSDK.Sin512(angle); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void play_sfx(std::uint16_t sfx, int loop, int priority) { RSDK.PlaySfx(sfx, loop, priority); }
    bool destroyed = false;
    void destroy_piece(ab::BurnPiece &p)
    {
        uint8 *e = raw(&p);
        flush();
        forget(e);
        RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
        destroyed = true;
    }
};

/** The Zone static's part, the S3K_AIZSetup static's and the scene's globals as the fire reads them. */
struct BurnLink {
    ab::BurnZone zone;
    ab::BurnSetup setup;
    ab::BurnGlobals globals;
    ab::BurnScreen screen;
    BurnLink()
    {
        zone.timer     = Zone->timer;
        zone.camera_r  = Zone->cameraBoundsR[0];
        zone.camera_t  = Zone->cameraBoundsT[0];
        zone.camera_b  = Zone->cameraBoundsB[0];
        zone.player_r  = Zone->playerBoundsR[0];
        zone.player_t  = Zone->playerBoundsT[0];
        zone.right_on  = Zone->playerBoundActiveR[0];
        zone.layer_242 = Zone->fgLayer; // FG Low
        if (S3K_AIZSetup) {
            setup.c9c = S3K_AIZSetup->c9c;
            setup.ca8 = S3K_AIZSetup->ca8;
            setup.cac = S3K_AIZSetup->cac;
            setup.cb0 = S3K_AIZSetup->cb0;
            setup.cb4 = S3K_AIZSetup->cb4;
        }
        SceneGlobals &g     = S3K_SceneGlobals();
        globals.stored      = g.transfer.stored;
        globals.special     = g.transfer.mode;
        globals.aiz_flag    = g.fire.aiz_flag;
        globals.field_c3348 = g.field_c3348;
        screen.x = ScreenInfo[0].position.x;
        screen.y = ScreenInfo[0].position.y;
        screen.w = ScreenInfo[0].size.x;
        screen.h = ScreenInfo[0].size.y;
    }
    void write()
    {
        Zone->cameraBoundsR[0]      = zone.camera_r;
        Zone->cameraBoundsT[0]      = zone.camera_t;
        Zone->playerBoundsR[0]      = zone.player_r;
        Zone->playerBoundsT[0]      = zone.player_t;
        Zone->playerBoundActiveR[0] = zone.right_on;
        if (S3K_AIZSetup) {
            S3K_AIZSetup->c9c = setup.c9c;
            S3K_AIZSetup->ca8 = setup.ca8;
            S3K_AIZSetup->cac = setup.cac;
            S3K_AIZSetup->cb0 = setup.cb0;
            S3K_AIZSetup->cb4 = setup.cb4;
        }
        SceneGlobals &g       = S3K_SceneGlobals();
        g.transfer.stored     = globals.stored;
        g.transfer.mode       = globals.special;
        g.fire.aiz_flag       = globals.aiz_flag;
        g.field_c3348         = globals.field_c3348;
    }
};

void RunBurn(void (*state)(ab::BurnEntity &, const ab::BurnContext &, BurnGlue &))
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ab::BurnEntity self;
    load(self, e);
    BurnLink link;
    ab::BurnContext c;
    c.st          = &burnStatic;
    c.zone        = &link.zone;
    c.setup       = S3K_AIZSetup ? &link.setup : nullptr;
    c.globals     = &link.globals;
    c.screen      = &link.screen;
    c.list_pos    = &SceneInfo->listPos;
    c.player_1218 = &Player->offscreenTimer;
    c.scene_4     = 1;
    c.decoration_frames = RawGlue().st(s3k_raw::kDecoration).u16(4);
    c.breath_frames     = fireStatic.ani_frames;
    c.fx_ani_frames     = FXAniTiles ? FXAniTiles->aniFrames : 0;
    c.spark_sfx         = Explosion ? Explosion->sfxExplosion : 0;
    BurnGlue glue;
    state(self, c, glue);
    glue.drop();
    link.write();
    store(self, e);
}

} // namespace

bool S3K_AIZFire_PieceMini(uint8 *debris)
{
    ab::BurnScreen screen;
    screen.x = ScreenInfo[0].position.x;
    screen.y = ScreenInfo[0].position.y;
    screen.w = ScreenInfo[0].size.x;
    screen.h = ScreenInfo[0].size.y;
    BurnGlue glue;
    ab::state_mini(glue.view<ab::BurnPiece>(debris), screen, glue);
    glue.drop();
    return glue.destroyed;
}

namespace {

void S3K_AIZFire_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    af::FireEntity self;
    load(self, e);
    switch (self.state.callback) {
        case af::kStateInit: Run(af::state_init<Glue>); break;
        case af::kStateEnterArena: Run(af::state_enter_arena<Glue>); break;
        case af::kStateNextStage: Run(af::state_next_stage<Glue>); break;
        case ab::kStateWait: RunBurn(ab::state_wait<BurnGlue>); break;
        case ab::kStateFireEnter: RunBurn(ab::state_fire_enter<BurnGlue>); break;
        case ab::kStateFireWait: RunBurn(ab::state_fire_wait<BurnGlue>); break;
        case ab::kStateFireUp: RunBurn(ab::state_fire_up<BurnGlue>); break;
        case ab::kStateFireOut: RunBurn(ab::state_fire_out<BurnGlue>); break;
        case ab::kStateBG: break; // nothing
        default: break;
    }
}

void S3K_AIZFire_LateUpdate(void) {}
void S3K_AIZFire_StaticUpdate(void) {}
void S3K_AIZFire_Draw(void) {} // nothing

void S3K_AIZFire_Create(void *data)
{
    (void)data;
    Run(af::create<Glue>);
}

void S3K_AIZFire_StageLoad(void)
{
    fireStatic.ani_frames = RSDK.LoadSpriteAnimation("3K_AIZ/FireBreath.bin", SCOPE_STAGE);
    fireStatic.timer      = 0;
}

void S3K_AIZFire_StaticLoad(void *)
{
    // the static cleared, its sprite none, the pieces' tables.
    fireStatic = af::FireStatic{};
    ab::static_load(burnStatic);
    fireStatic.ani_frames = burnStatic.ani_frames;
}

} // namespace

void S3K_AIZFire_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&S3K_AIZFire), "S3K_AIZFire", sizeof(EntityS3K_AIZFire),
                        sizeof(ObjectS3K_AIZFire), S3K_AIZFire_Update, S3K_AIZFire_LateUpdate, S3K_AIZFire_StaticUpdate,
                        S3K_AIZFire_Draw, S3K_AIZFire_Create, S3K_AIZFire_StageLoad, nullptr, nullptr, nullptr,
                        S3K_AIZFire_StaticLoad);
}

} // namespace s3k
