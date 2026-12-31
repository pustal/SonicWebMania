// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <deque>
#include <set>
#include <utility>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "fire_breath.hpp"

namespace s3k {

ObjectFireBreath *FireBreath = nullptr;

namespace {

namespace fb = s3k_fire_breath;
using s3k_layout::load;
using s3k_layout::store;

fb::FireBreathStatic fireStatic;

// Stand-ins for the scene's fields the other modes write.
std::uint8_t flag3505   = 0;
std::int32_t flagB2cb0  = 0;

void Report(const char *what)
{
    static std::set<const char *> reported;
    if (reported.insert(what).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] FireBreath: %s is not reconstructed yet", what);
}

Animator *AnimatorAt(uint8 *e) { return reinterpret_cast<Animator *>(e + 0x70 + 8 - offsetof(Animator, frameID)); }

fb::Context MakeContext()
{
    fb::Context c;
    c.st              = &fireStatic;
    c.screen.x        = ScreenInfo[0].position.x;
    c.screen.y        = ScreenInfo[0].position.y;
    c.screen.width    = ScreenInfo[0].size.x;
    c.screen.height   = ScreenInfo[0].size.y;
    c.screen.center_x = ScreenInfo[0].center.x;
    c.screen.center_y = ScreenInfo[0].center.y;
    c.zone_draw_group = Zone ? Zone->drawGroups[2] : 0;
    c.zone_layers     = Zone ? Zone->fgLayers : 0;
    c.camera_l        = Zone ? Zone->cameraBoundsL[0] : 0;
    c.camera_r        = Zone ? Zone->cameraBoundsR[0] : 0;
    c.zone_timer      = Zone ? Zone->timer : 0;
    static std::int32_t noZone18 = 0;
    static s3k_player::StateSlot noZoneState;
    c.zone_18         = Zone ? &Zone->field18 : &noZone18;
    c.zone_state      = Zone ? &Zone->actEnd : &noZoneState;
    c.players         = 1;
    c.mode_34f8       = 0; // the classic game
    c.flag_3505       = &flag3505;
    c.flag_b2cb0      = &flagB2cb0;
    c.time_enabled    = reinterpret_cast<std::int32_t *>(&SceneInfo->timeEnabled);
    c.list_pos        = &SceneInfo->listPos;
    c.draw_group      = SceneInfo->currentDrawGroup;
    c.in_editor       = SceneInfo->inEditor;
    c.act_clear       = ActClear_NextAct();
    c.has_aiz_setup   = S3K_AIZSetup != nullptr;
    c.debris_speeds   = fb::kDebrisSpeeds;
    c.home_low        = 0xfffc;
    return c;
}

/** The engine side, on views of the other entities (EntityViews.hpp). The entity being updated (a craft or a
 * piece) is kept apart (self) and written to its entity before the engine reads it. */
struct Glue : EntityViews {
    fb::Context *c      = nullptr;
    uint8 *selfRaw      = nullptr;
    fb::FireBreath *craft = nullptr; // self, when it is a craft
    fb::Piece *piece    = nullptr;   // self, when it is a piece
    bool gone           = false;
    std::deque<std::pair<uint8 *, fb::FireBreath>> parents; // the pieces' crafts, read only

    void sync()
    {
        flush();
        if (craft)
            store(*craft, selfRaw);
        if (piece)
            store(*piece, selfRaw);
    }
    template <class T> uint8 *raw_of(T &o)
    {
        if (static_cast<const void *>(&o) == craft || static_cast<const void *>(&o) == piece)
            return selfRaw;
        for (auto &p : parents)
            if (&p.second == static_cast<const void *>(&o))
                return p.first;
        return EntityViews::raw(&o);
    }
    void reread(fb::Piece &p)
    {
        std::memcpy(&p.frame, raw_of(p) + 0x78, sizeof(p.frame));
        std::memcpy(&p.frame_count, raw_of(p) + 0x86, sizeof(p.frame_count));
    }
    void reread(fb::FireBreath &) {}

    // Animations and drawing.
    template <class T> void set_animation(T &o, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        sync();
        RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(raw_of(o)), force, frame);
        reread(o);
    }
    void process_animation(fb::Piece &p)
    {
        sync();
        RSDK.ProcessAnimation(AnimatorAt(raw_of(p)));
        reread(p);
    }
    Animator local;
    void draw_body(fb::FireBreath &e)
    {
        Vector2 pos = { e.x, e.y };
        RSDK.DrawSprite(AnimatorAt(raw_of(e)), &pos, false);
    }
    void local_animation(std::uint16_t frames, std::uint16_t anim) { RSDK.SetSpriteAnimation(frames, anim, &local, true, 0); }
    void draw_local(std::int32_t frame, std::int32_t x, std::int32_t y)
    {
        local.frameID = frame;
        Vector2 pos   = { x, y };
        RSDK.DrawSprite(&local, &pos, false);
    }

    // The stage load.
    std::uint16_t zone_sprite(const char *) { return RSDK.LoadSpriteAnimation("3K_AIZ/FireBreath.bin", SCOPE_STAGE); }
    std::uint16_t sfx(const char *name) { return RSDK.GetSfx(name); }
    void badnik_class(std::uint16_t, int, int, int) {}

    // The entity loops.
    template <class F> void crafts(bool activeOnly, F f)
    {
        each(FireBreath->classID, activeOnly, [&](uint8 *b) {
            if (b == selfRaw && craft) {
                f(*craft);
                return true;
            }
            f(view<fb::FireBreath>(b));
            return true;
        });
    }
    template <class F> void for_each_fire_breath(F f) { crafts(false, f); }
    template <class F> void for_each_active_fire_breath(F f) { crafts(true, f); }
    template <class F> void players(bool activeOnly, F f)
    {
        sync();
        each(Player->classID, activeOnly, [&](uint8 *b) {
            f(view<fb::Player>(b));
            return true;
        });
    }
    template <class F> void for_each_active_player(F f) { players(true, f); }
    template <class F> void for_each_player(F f) { players(false, f); }
    template <class F> void for_each_debris(F f)
    {
        each(Debris ? Debris->classID : static_cast<uint16>(TYPE_BLANK), false, [&](uint8 *b) {
            f(view<fb::Piece>(b));
            return true;
        });
    }
    template <class F> void for_each_marker(F f)
    {
        each(BoundsMarker ? BoundsMarker->classID : static_cast<uint16>(TYPE_BLANK), true, [&](uint8 *b) {
            f(view<fb::Marker>(b));
            return true;
        });
    }
    template <class T> std::uint16_t entity_slot(T &o) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(raw_of(o))); }
    void add_draw_list(std::uint8_t group, std::uint16_t slot) { RSDK.AddDrawListRef(group, slot); }

    // New entities.
    fb::Spawner blankSpawner;
    fb::Piece blankPiece;
    fb::Spawner &create_explosion(int type, std::int32_t x, std::int32_t y)
    {
        sync();
        if (!Explosion)
            return blankSpawner = fb::Spawner{};
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(Explosion->classID, reinterpret_cast<void *>(static_cast<intptr_t>(type)), x, y));
        return view<fb::Spawner>(e);
    }
    fb::Piece &create_debris(int data, std::int32_t x, std::int32_t y)
    {
        sync();
        if (!Debris)
            return blankPiece = fb::Piece{};
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(Debris->classID, reinterpret_cast<void *>(static_cast<intptr_t>(data)), x, y));
        return view<fb::Piece>(e);
    }

    // The players.
    void palette(int bank, int index, std::uint32_t colour) { RSDK.SetPaletteEntry(static_cast<uint8>(bank), static_cast<uint8>(index), colour); }
    template <class T> bool touch_box(fb::Player &p, T &e, fb::Hitbox h, bool badnik)
    {
        sync();
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        uint8 *pl  = EntityViews::raw(&p);
        return (badnik ? Player_CheckBadnikTouch(pl, raw_of(e), &box) : Player_CheckCollisionTouch(pl, raw_of(e), &box)) != 0;
    }
    bool badnik_touch(fb::Player &p, fb::FireBreath &e, fb::Hitbox h) { return touch_box(p, e, h, true); }
    template <class T> bool touch(fb::Player &p, T &e, fb::Hitbox h) { return touch_box(p, e, h, false); }
    bool boss_hit(fb::Player &p, fb::FireBreath &e)
    {
        sync();
        const bool hit = Player_CheckBossHit(EntityViews::raw(&p), raw_of(e)) != 0;
        reload();
        return hit;
    }
    void check_hit(fb::Player &p, fb::Piece &e)
    {
        sync();
        Player_CheckHit(EntityViews::raw(&p), e.x);
        reload();
    }
    template <class T> void fire_hurt(fb::Player &p, T &e)
    {
        sync();
        Player_FireHurt(EntityViews::raw(&p), raw_of(e));
        reload();
    }
    fb::Player &leader() { return view<fb::Player>(reinterpret_cast<uint8 *>(RSDK.GetEntity(0))); }
    void give_score(fb::Player &p, int score)
    {
        sync();
        Player_GiveScore(EntityViews::raw(&p), score);
        reload();
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void music(int track, float speed) { Music_TransitionTrack(track, speed); }

    // Resets, the screen and the rest.
    template <class T> void reset(T &o)
    {
        uint8 *e = raw_of(o);
        sync();
        if (e == selfRaw) {
            // The entity itself: its memory cleared, as ResetEntity does; nothing more is written to it.
            RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
            o    = T{};
            gone = true;
            return;
        }
        forget(e);
        RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
    }
    bool on_screen(fb::FireBreath &e)
    {
        sync();
        Entity *s = reinterpret_cast<Entity *>(raw_of(e));
        return RSDK.CheckOnScreen(s, &s->updateRange) != 0;
    }
    template <class T> std::uint64_t raw(T &o) { return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(raw_of(o))); }
    fb::FireBreath *parent(fb::Piece &p)
    {
        uint8 *e = reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(p.parent));
        if (!e)
            return nullptr;
        for (auto &q : parents)
            if (q.first == e)
                return &q.second;
        parents.emplace_back(e, fb::FireBreath{});
        load(parents.back().second, e);
        return &parents.back().second;
    }
    void release_lock(fb::Marker &, int) { Report("the BoundsMarkers' release"); }
    void signpost_drop(std::int32_t x)
    {
        sync();
        SignPost_Drop(x);
    }
    void set_scene(const char *category, const char *name) { RSDK.SetScene(category, name); }
    bool tile_collision(fb::Piece &p, int layers, int mode, int plane, std::int32_t xo, std::int32_t yo, bool set)
    {
        sync();
        return RSDK.ObjectTileCollision(raw_of(p), static_cast<uint16>(layers), static_cast<uint8>(mode),
                                        static_cast<uint8>(plane), xo, yo, set) != 0;
    }

    // Update's states.
    void run_state(fb::FireBreath &e, std::uint64_t state)
    {
        if (!gone)
            fb::run(e, state, *c, *this);
    }
    void run_hatch(fb::FireBreath &e, std::uint64_t state)
    {
        if (!gone)
            fb::run_hatch(e, state, *c, *this);
    }
};

template <class F> void RunCraft(F f)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    fb::FireBreath self;
    load(self, e);
    fb::Context c = MakeContext();
    Glue glue;
    glue.c       = &c;
    glue.selfRaw = e;
    glue.craft   = &self;
    f(self, c, glue);
    glue.drop();
    if (!glue.gone)
        store(self, e);
}

void FireBreath_Update(void)
{
    RunCraft([](fb::FireBreath &self, fb::Context &, Glue &glue) { fb::update(self, glue); });
}

void FireBreath_LateUpdate(void) {}

void FireBreath_StaticUpdate(void)
{
    fb::Context c = MakeContext();
    Glue glue;
    glue.c = &c;
    fb::static_update(glue);
    glue.drop();
}

void FireBreath_Draw(void)
{
    RunCraft([](fb::FireBreath &self, fb::Context &c, Glue &glue) { fb::draw(self, c, glue); });
}

void FireBreath_Create(void *)
{
    RunCraft([](fb::FireBreath &self, fb::Context &c, Glue &glue) { fb::create(self, c, glue); });
}

void FireBreath_StageLoad(void)
{
    fb::Context c = MakeContext();
    Glue glue;
    glue.c = &c;
    fireStatic.class_id = FireBreath->classID;
    fb::stage_load(fireStatic, glue);
}

void FireBreath_StaticLoad(void *)
{
    fb::static_load(fireStatic);
}

} // namespace

bool FireBreath_RunPiece(uint8 *debris, std::uint64_t state, bool *handled)
{
    *handled = false;
    switch (state) {
        case fb::kBombFlyUp:
        case fb::kBombWait:
        case fb::kBombFallDown:
        case fb::kBombExplosionWait:
        case fb::kBombExplosion:
        case fb::kBombFlash:
        case fb::kFireMain: break;
        default: return false;
    }
    *handled = true;
    fb::Piece self;
    load(self, debris);
    fb::Context c = MakeContext();
    Glue glue;
    glue.c       = &c;
    glue.selfRaw = debris;
    glue.piece   = &self;
    fb::run_piece(self, state, c, glue);
    glue.drop();
    if (glue.gone)
        return true;
    store(self, debris);
    return false;
}

void FireBreath_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&FireBreath), "FireBreath", sizeof(EntityFireBreath),
                        sizeof(ObjectFireBreath), FireBreath_Update, FireBreath_LateUpdate, FireBreath_StaticUpdate,
                        FireBreath_Draw, FireBreath_Create, FireBreath_StageLoad, nullptr, nullptr, nullptr,
                        FireBreath_StaticLoad);
}

} // namespace s3k
