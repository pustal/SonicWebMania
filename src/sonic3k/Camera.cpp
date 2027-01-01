// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include "EntityLayout.hpp"
#include "camera.hpp"

namespace s3k {

ObjectCamera *Camera = nullptr;

namespace {

namespace sc = s3k_camera;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kTarget = 0x70; // the target entity: a pointer
constexpr std::size_t kCenter = 0x7c;
constexpr std::uint32_t kScene4c33f0 = 0;
constexpr std::int32_t kScene4c3410  = 0;

void *GetTarget(const uint8 *e)
{
    void *target = nullptr;
    std::memcpy(&target, e + kTarget, sizeof(target));
    return target;
}
void SetTarget(uint8 *e, void *target) { std::memcpy(e + kTarget, &target, sizeof(target)); }

sc::CameraStatic LoadStatic()
{
    sc::CameraStatic st;
    st.class_id  = Camera->classID;
    st.max_x     = Camera->maxX;
    st.max_y     = Camera->maxY;
    st.default_x = Camera->defaultX;
    st.default_y = Camera->defaultY;
    return st;
}
void StoreStatic(const sc::CameraStatic &st)
{
    Camera->maxX     = st.max_x;
    Camera->maxY     = st.max_y;
    Camera->defaultX = st.default_x;
    Camera->defaultY = st.default_y;
}

sc::CameraZone LoadZone()
{
    sc::CameraZone z;
    if (!Zone)
        return z;
    z.timer = Zone->timer;
    for (int i = 0; i < 4; ++i) {
        z.camera_l[i] = Zone->cameraBoundsL[i];
        z.camera_r[i] = Zone->cameraBoundsR[i];
        z.camera_t[i] = Zone->cameraBoundsT[i];
        z.camera_b[i] = Zone->cameraBoundsB[i];
        z.player_l[i] = Zone->playerBoundsL[i];
        z.player_r[i] = Zone->playerBoundsR[i];
        z.player_t[i] = Zone->playerBoundsT[i];
        z.player_b[i] = Zone->playerBoundsB[i];
    }
    return z;
}
void StoreZone(const sc::CameraZone &z)
{
    if (!Zone)
        return;
    for (int i = 0; i < 4; ++i) {
        Zone->playerBoundsL[i] = z.player_l[i];
        Zone->playerBoundsR[i] = z.player_r[i];
        Zone->playerBoundsT[i] = z.player_t[i];
        Zone->playerBoundsB[i] = z.player_b[i];
    }
}

sc::CameraScreen LoadScreen(int32 i)
{
    const RSDKScreenInfo &info = ScreenInfo[i];
    sc::CameraScreen s;
    s.x  = info.position.x;
    s.y  = info.position.y;
    s.w  = info.size.x;
    s.h  = info.size.y;
    s.cx = info.center.x;
    s.cy = info.center.y;
    return s;
}
void StoreScreen(int32 i, const sc::CameraScreen &s)
{
    ScreenInfo[i].position.x = s.x;
    ScreenInfo[i].position.y = s.y;
}

/** The engine side of the core: the camera entity, its screen, the Zone and Camera statics. */
struct Glue {
    uint8 *e;
    sc::CameraScreen screen;
    sc::CameraZone zone = LoadZone();
    sc::CameraStatic st = LoadStatic();
    sc::CameraTarget target;

    explicit Glue(uint8 *entity) : e(entity) {}

    /** Loads the entity into @p c, with its target's fields. */
    void load_camera(sc::CameraEntity &c)
    {
        load(c, e);
        c.target = nullptr;
        if (const uint8 *t = static_cast<const uint8 *>(GetTarget(e))) {
            load(target, t);
            c.target = &target;
        }
    }
    void store_camera(const sc::CameraEntity &c) { store(c, e); }

    void run_state(sc::CameraEntity &c, std::uint64_t callback)
    {
        switch (callback) {
            case sc::kStateCenter: sc::state_center(c, screen); break;
            case sc::kStateFollowX: sc::state_follow_x(c, screen, zone, st); break;
            case sc::kStateFollowXY: sc::state_follow_xy(c, screen, zone, st); break;
            case sc::kStateFollowY: sc::state_follow_y(c, screen, zone, st); break;
            case sc::kStateMapView: {
                // Controller 1's held directions and A.
                const RSDKControllerState &pad = ControllerInfo[1];
                sc::CameraInput in;
                in.up    = pad.keyUp.down;
                in.down  = pad.keyDown.down;
                in.left  = pad.keyLeft.down;
                in.right = pad.keyRight.down;
                in.a     = pad.keyA.down;
                sc::state_map_view(c, screen, zone, in);
                break;
            }
            default: break;
        }
    }
    void add_camera(sc::CameraEntity &, std::int32_t x, std::int32_t y)
    {
        RSDK.AddCamera(reinterpret_cast<Vector2 *>(e + kCenter), x, y, false);
    }
    std::int32_t screen_count() { return RSDK.GetVideoSetting(VIDEOSETTING_SCREENCOUNT); }
    void reset_entity_slot(std::uint16_t slot, std::uint16_t classID, std::int32_t data)
    {
        RSDK.ResetEntitySlot(slot, classID, reinterpret_cast<void *>(static_cast<intptr_t>(data)));
    }
};

int32 RawScreen(const uint8 *e)
{
    int32 screen = 0;
    std::memcpy(&screen, e + 0x78, sizeof(screen));
    return screen;
}
int32 ScreenOf(const uint8 *e)
{
    const int32 screen = RawScreen(e);
    return screen >= 0 && screen < 4 ? screen : 0;
}

void Camera_Update(void) {}

void Camera_LateUpdate(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Glue glue(e);
    const int32 i = ScreenOf(e);
    glue.screen   = LoadScreen(i);
    sc::CameraEntity c;
    glue.load_camera(c);
    sc::late_update(c, glue.screen, glue);
    glue.store_camera(c);
    StoreScreen(i, glue.screen);
    StoreZone(glue.zone);
    StoreStatic(glue.st);
}

void Camera_StaticUpdate(void)
{
    sc::CameraStatic st = LoadStatic();
    sc::static_update(st, kScene4c33f0);
    StoreStatic(st);
}

void Camera_Draw(void) {}

void Camera_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Glue glue(e);
    sc::CameraScreen screens[4];
    for (int32 i = 0; i < 4; ++i)
        screens[i] = LoadScreen(i);
    sc::CameraEntity c;
    glue.load_camera(c);
    sc::create(c, static_cast<std::int32_t>(reinterpret_cast<intptr_t>(data)), screens, glue.zone, glue.st, SceneInfo->inEditor != 0,
               kScene4c3410, Player != nullptr, Player ? Player->classID : 0, glue);
    glue.store_camera(c);
    StoreStatic(glue.st);
}

void Camera_StageLoad(void)
{
    Glue glue(nullptr);
    sc::stage_load(glue.st, kScene4c33f0, glue);
    StoreStatic(glue.st);
}

void Camera_Serialize(void) {}

} // namespace

void Camera_LateUpdateEntity(void *camera)
{
    // An object running the camera's LateUpdate on a player's camera at once (as ZipRope's LateUpdate does).
    Entity *entity    = SceneInfo->entity;
    SceneInfo->entity = static_cast<Entity *>(camera);
    Camera_LateUpdate();
    SceneInfo->entity = entity;
}

void Camera_FollowNow(void *camera)
{
    uint8 *e = static_cast<uint8 *>(camera);
    Glue glue(e);
    glue.screen = LoadScreen(ScreenOf(e));
    sc::CameraEntity c;
    glue.load_camera(c);
    sc::update_screen_zone(c, glue.screen, glue.zone);
    glue.store_camera(c);
    StoreScreen(ScreenOf(e), glue.screen);
}

void Camera_HorizontalBounds(void *camera)
{
    uint8 *e = static_cast<uint8 *>(camera);
    Glue glue(e);
    glue.screen = LoadScreen(ScreenOf(e));
    sc::CameraEntity c;
    glue.load_camera(c);
    sc::handle_h_bounds(c, glue.screen, glue.zone);
    glue.store_camera(c);
    StoreZone(glue.zone);
}

EntityCamera *Camera_SetTargetEntity(int32 screen, void *target)
{
    // The first camera of the screen (all entities, as the original's loop).
    EntityCamera *camera = nullptr;
    while (RSDK.GetAllEntities(Camera->classID, reinterpret_cast<void **>(&camera))) {
        uint8 *e = reinterpret_cast<uint8 *>(camera);
        if (RawScreen(e) != screen)
            continue;
        sc::CameraEntity c;
        load(c, e);
        sc::CameraTarget t;
        load(t, static_cast<const uint8 *>(target));
        sc::set_target(c, &t);
        store(c, e);
        SetTarget(e, target);
        RSDK.BreakForeachLoop();
        return camera;
    }
    return nullptr;
}

void Camera_ShakeScreen(int32 screen, int32 x, int32 y, int32 periodX, int32 periodY)
{
    // The first active camera of the screen.
    EntityCamera *camera = nullptr;
    while (RSDK.GetActiveEntities(Camera->classID, reinterpret_cast<void **>(&camera))) {
        uint8 *e = reinterpret_cast<uint8 *>(camera);
        if (RawScreen(e) != screen)
            continue;
        sc::CameraEntity c;
        load(c, e);
        sc::shake(c, x, y, periodX, periodY);
        store(c, e);
        RSDK.BreakForeachLoop();
        return;
    }
}

void Camera_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Camera), "Camera", sizeof(EntityCamera), sizeof(ObjectCamera), Camera_Update,
                        Camera_LateUpdate, Camera_StaticUpdate, Camera_Draw, Camera_Create, Camera_StageLoad, nullptr, nullptr,
                        Camera_Serialize, nullptr);
}

} // namespace s3k
