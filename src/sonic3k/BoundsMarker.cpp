// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include "EntityLayout.hpp"
#include "bounds_marker.hpp"

namespace s3k {

ObjectBoundsMarker *BoundsMarker = nullptr;

namespace {

namespace sb = s3k_bounds;

template <class M, class F> void EachArray(M &m, F f)
{
    f(m.saved_death, 0xb4), f(m.saved_camera_t, 0xc4), f(m.saved_camera_b, 0xd4), f(m.saved_camera_l, 0xe4);
    f(m.saved_camera_r, 0xf4), f(m.saved_active_t, 0x104), f(m.saved_active_b, 0x114), f(m.saved_active_l, 0x124);
    f(m.saved_active_r, 0x134), f(m.restored, 0x144), f(m.locked_l, 0x154), f(m.locked_r, 0x164), f(m.applied, 0x178);
}

template <class T> void load(T &s, const uint8 *e) { s3k_layout::load(s, e); }
template <class T> void store(const T &s, uint8 *e) { s3k_layout::store(s, e); }
void load(sb::BoundsMarker &m, const uint8 *e)
{
    s3k_layout::load(m, e);
    EachArray(m, [&](auto &a, std::size_t at) { std::memcpy(a, e + at, sizeof(a)); });
}
void store(const sb::BoundsMarker &m, uint8 *e)
{
    s3k_layout::store(m, e);
    EachArray(m, [&](const auto &a, std::size_t at) { std::memcpy(e + at, a, sizeof(a)); });
}

constexpr std::size_t kCamera   = 0x130; // the player's camera: a pointer
constexpr std::int32_t kGameMode = 0;    // the scene's game mode (3: competition), a stand-in
constexpr int kMaxPlayers       = 16;

sb::BoundsZone LoadZone()
{
    sb::BoundsZone z;
    if (!Zone)
        return z;
    for (int i = 0; i < 4; ++i) {
        z.camera_l[i] = Zone->cameraBoundsL[i];
        z.camera_r[i] = Zone->cameraBoundsR[i];
        z.camera_t[i] = Zone->cameraBoundsT[i];
        z.camera_b[i] = Zone->cameraBoundsB[i];
        z.player_l[i] = Zone->playerBoundsL[i];
        z.player_r[i] = Zone->playerBoundsR[i];
        z.player_t[i] = Zone->playerBoundsT[i];
        z.player_b[i] = Zone->playerBoundsB[i];
        z.death[i]    = Zone->deathBoundary[i];
        z.active_l[i] = Zone->playerBoundActiveL[i];
        z.active_r[i] = Zone->playerBoundActiveR[i];
        z.active_t[i] = Zone->playerBoundActiveT[i];
        z.active_b[i] = Zone->playerBoundActiveB[i];
    }
    z.fg_layer   = Zone->fgLayer;
    z.draw_group = Zone->drawGroups[6];
    return z;
}
void StoreZone(const sb::BoundsZone &z)
{
    if (!Zone)
        return;
    for (int i = 0; i < 4; ++i) {
        Zone->cameraBoundsL[i]      = z.camera_l[i];
        Zone->cameraBoundsR[i]      = z.camera_r[i];
        Zone->cameraBoundsT[i]      = z.camera_t[i];
        Zone->cameraBoundsB[i]      = z.camera_b[i];
        Zone->playerBoundsL[i]      = z.player_l[i];
        Zone->playerBoundsR[i]      = z.player_r[i];
        Zone->playerBoundsT[i]      = z.player_t[i];
        Zone->playerBoundsB[i]      = z.player_b[i];
        Zone->deathBoundary[i]      = z.death[i];
        Zone->playerBoundActiveL[i] = z.active_l[i];
        Zone->playerBoundActiveR[i] = z.active_r[i];
        Zone->playerBoundActiveT[i] = z.active_t[i];
        Zone->playerBoundActiveB[i] = z.active_b[i];
    }
}

/** A player as the markers see it, with its camera. */
struct LoadedPlayer {
    uint8 *e      = nullptr;
    uint8 *camera = nullptr;
    uint16 slot   = 0;
    sb::BoundsPlayer p;
    sb::BoundsCamera cam;
};

/** The engine side of the core: the Zone static, the screens, the players with their cameras, and the
 *  marker being updated (any other marker is loaded and stored around its use). */
struct Glue {
    sb::BoundsZone zone = LoadZone();
    s3k_camera::CameraScreen screens[4];
    LoadedPlayer players[kMaxPlayers];
    int count = 0;
    sb::BoundsPlayer other; // player_at for a slot that holds no player
    uint8 *self;
    sb::BoundsMarker *selfMarker = nullptr;
    uint8 *current               = nullptr; // the marker entity a loop is on
    sb::BoundsMarker *currentMarker = nullptr;
    bool destroyed                  = false;

    explicit Glue(uint8 *entity) : self(entity)
    {
        for (int32 i = 0; i < 4; ++i) {
            const RSDKScreenInfo &info = ScreenInfo[i];
            screens[i].x               = info.position.x;
            screens[i].y               = info.position.y;
            screens[i].w               = info.size.x;
            screens[i].h               = info.size.y;
            screens[i].cx              = info.center.x;
            screens[i].cy              = info.center.y;
        }
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetAllEntities(Player->classID, &entityPtr)) {
            if (count == kMaxPlayers)
                continue;
            LoadedPlayer &lp = players[count++];
            lp.e             = static_cast<uint8 *>(entityPtr);
            lp.slot          = static_cast<uint16>(RSDK.GetEntitySlot(entityPtr));
            load(lp.p, lp.e);
            std::memcpy(&lp.camera, lp.e + kCamera, sizeof(lp.camera));
            lp.p.camera = nullptr;
            if (lp.camera) {
                load(lp.cam, lp.camera);
                lp.p.camera = &lp.cam;
            }
        }
    }
    /** Stores the Zone and the cameras the markers changed. */
    void finish()
    {
        StoreZone(zone);
        for (int k = 0; k < count; ++k)
            if (players[k].camera)
                store(players[k].cam, players[k].camera);
    }
    /** The players in the first four slots (the Player static's count). */
    std::int32_t player_count() const
    {
        std::int32_t n = 0;
        for (int k = 0; k < count; ++k)
            n += players[k].slot < 4;
        return n;
    }

    uint8 *entity_of(const sb::BoundsMarker &m) const
    {
        if (&m == selfMarker)
            return self;
        return &m == currentMarker ? current : nullptr;
    }

    template <class F> void for_each_player(F f)
    {
        for (int k = 0; k < count; ++k)
            f(players[k].p);
    }
    template <class F> void for_each_marker(bool active, F f)
    {
        void *entityPtr = nullptr;
        while (active ? RSDK.GetActiveEntities(BoundsMarker->classID, &entityPtr) : RSDK.GetAllEntities(BoundsMarker->classID, &entityPtr)) {
            uint8 *e = static_cast<uint8 *>(entityPtr);
            if (e == self && selfMarker) {
                f(*selfMarker);
                continue;
            }
            sb::BoundsMarker m;
            load(m, e);
            uint8 *const outer = current;
            sb::BoundsMarker *const outerMarker = current ? currentMarker : nullptr;
            current       = e;
            currentMarker = &m;
            const bool wasDestroyed = destroyed;
            destroyed     = false;
            f(m);
            if (!destroyed)
                store(m, e);
            destroyed     = wasDestroyed;
            current       = outer;
            currentMarker = outerMarker;
        }
    }
    std::uint16_t slot_of(sb::BoundsPlayer &p)
    {
        for (int k = 0; k < count; ++k)
            if (&players[k].p == &p)
                return players[k].slot;
        return 0;
    }
    sb::BoundsPlayer *player_at(std::uint16_t slot)
    {
        for (int k = 0; k < count; ++k)
            if (players[k].slot == slot)
                return &players[k].p;
        // As the original: the fields of whatever entity is in the slot.
        load(other, static_cast<const uint8 *>(RSDK.GetEntity(slot)));
        other.camera = nullptr;
        return &other;
    }
    void check_on_screen(sb::BoundsMarker &m)
    {
        if (uint8 *e = entity_of(m))
            RSDK.CheckOnScreen(e, nullptr); // the original calls it and does not use the result
    }
    void destroy(sb::BoundsMarker &m)
    {
        if (uint8 *e = entity_of(m)) {
            RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
            destroyed = true;
        }
    }
    std::int32_t layer_width(std::uint16_t layer)
    {
        TileLayer *l = layer < LAYER_COUNT ? RSDK.GetTileLayer(layer) : nullptr;
        return l ? l->width : 0;
    }
    void run_state(sb::BoundsMarker &m, std::uint64_t callback)
    {
        const std::uint16_t playerClass = Player ? Player->classID : 0;
        switch (callback) {
            case sb::kStateInit: sb::state_init(m); break;
            case sb::kStateApply: sb::state_apply(m, zone, screens, playerClass, *this); break;
            case sb::kStateRestore: sb::state_restore(m, zone, screens, *this); break;
            default: break;
        }
    }
};

/** Runs @p f on the scene's entity as a marker, with the engine around it, and stores what changed. */
template <class F> void WithSelf(F f)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Glue glue(e);
    sb::BoundsMarker m;
    load(m, e);
    glue.selfMarker = &m;
    f(m, glue);
    if (!glue.destroyed)
        store(m, e);
    glue.finish();
}

void BoundsMarker_Update(void)
{
    WithSelf([](sb::BoundsMarker &m, Glue &glue) {
        const bool debug = Player && Player->debugFlag != 0;
        sb::update(m, glue.zone, glue.screens, debug, glue.player_count(), glue);
    });
}

void BoundsMarker_LateUpdate(void)
{
    WithSelf([](sb::BoundsMarker &m, Glue &glue) { sb::late_update(m, glue); });
}

void BoundsMarker_StaticUpdate(void) {}

void BoundsMarker_Draw(void) {}

void BoundsMarker_Create(void *data)
{
    (void)data;
    WithSelf([](sb::BoundsMarker &m, Glue &glue) { sb::create(m, glue.zone, glue.screens, SceneInfo->inEditor != 0, kGameMode, glue); });
}

void BoundsMarker_StageLoad(void) {}

void BoundsMarker_Serialize(void)
{
    const uint8 id = static_cast<uint8>(BoundsMarker->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x90);
    RSDK.SetEditableVar(VAR_UINT8, "alignFrom", id, 0x91);
    RSDK.SetEditableVar(VAR_INT32, "width", id, 0x94);
    RSDK.SetEditableVar(VAR_INT32, "offset", id, 0x98);
    RSDK.SetEditableVar(VAR_VECTOR2, "restoreSpd", id, 0x9c);
    RSDK.SetEditableVar(VAR_VECTOR2, "restoreAccel", id, 0x190);
    RSDK.SetEditableVar(VAR_UINT32, "lockLeft", id, 0xa4);
    RSDK.SetEditableVar(VAR_UINT32, "lockRight", id, 0xa8);
    RSDK.SetEditableVar(VAR_BOOL, "vsDisable", id, 0xac);
    RSDK.SetEditableVar(VAR_BOOL, "deactivated", id, 0xb0);
    RSDK.SetEditableVar(VAR_UINT8, "onExit", id, 0x18c);
    RSDK.SetEditableVar(VAR_INT32, "parameter", id, 0x1a0);
}

} // namespace

template <class F> static void OnMarker(uint8 *marker, F f)
{
    Glue glue(marker);
    sb::BoundsMarker m;
    load(m, marker);
    glue.selfMarker = &m;
    f(m, glue);
    store(m, marker);
    glue.finish();
}

void BoundsMarker_ReleaseLock(uint8 *marker, int side)
{
    OnMarker(marker, [&](sb::BoundsMarker &m, Glue &glue) { sb::release_lock(m, static_cast<uint8>(side), glue.zone, glue); });
}
void BoundsMarker_OpenLock(uint8 *marker, int side)
{
    OnMarker(marker, [&](sb::BoundsMarker &m, Glue &glue) { sb::open_lock(m, static_cast<uint8>(side), glue.zone, glue); });
}
void BoundsMarker_Apply(uint8 *marker, uint8 *player, bool camera)
{
    OnMarker(marker, [&](sb::BoundsMarker &m, Glue &glue) {
        sb::apply(m, *glue.player_at(static_cast<uint16>(RSDK.GetEntitySlot(player))), camera, glue.zone, glue.screens, Player ? Player->classID : 0, glue);
    });
}
void BoundsMarker_Restore(uint8 *marker, bool smooth)
{
    OnMarker(marker, [&](sb::BoundsMarker &m, Glue &glue) { sb::restore(m, smooth, glue.zone, glue); });
}

void BoundsMarker_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&BoundsMarker), "BoundsMarker", sizeof(EntityBoundsMarker), sizeof(ObjectBoundsMarker),
                        BoundsMarker_Update, BoundsMarker_LateUpdate, BoundsMarker_StaticUpdate, BoundsMarker_Draw, BoundsMarker_Create,
                        BoundsMarker_StageLoad, nullptr, nullptr, BoundsMarker_Serialize, nullptr);
}

} // namespace s3k
