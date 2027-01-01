// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "aiz_bridge.hpp"

namespace s3k {

ObjectFlipBridge *FlipBridge     = nullptr;
ObjectWaterfallLog *WaterfallLog = nullptr;

namespace {

namespace ab = s3k_aiz_bridge;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }

void Load(ab::FlipEntity &s, uint8 *e)
{
    load(s, e);
    std::memcpy(&s.hitbox, e + 0xa8, sizeof(s.hitbox));
}
void Store(const ab::FlipEntity &s, uint8 *e)
{
    store(s, e);
    std::memcpy(e + 0xa8, &s.hitbox, sizeof(s.hitbox));
}
void Load(ab::FallLogEntity &s, uint8 *e) { load(s, e); }
void Store(const ab::FallLogEntity &s, uint8 *e) { store(s, e); }

ab::BridgeContext Context()
{
    ab::BridgeContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    if (Zone) {
        c.zone_timer = Zone->timer;
        c.group      = Zone->drawGroups[2];
    }
    if (Water) {
        c.water       = true;
        c.water_level = Water->body.level;
    }
    return c;
}

/** The engine side of the core for one object: it is written to its entity before a call that reads it, and so are the
 * player and the other entity at hand. */
template <class T> struct Glue {
    uint8 *self;
    T &core;
    uint8 *player = nullptr; // the entity of the loop's player
    uint8 *other  = nullptr; // and of the loop's other entity
    T *otherCore  = nullptr;

    template <class F> auto on_self(F f)
    {
        Store(core, self);
        auto r = f();
        Load(core, self);
        return r;
    }
    void set_animation(uint16 frames, int anim, std::size_t animator, int frame)
    {
        on_self([&] {
            RSDK.SetSpriteAnimation(frames, static_cast<uint16>(anim), AnimatorAt(self, animator), true, frame);
            return 0;
        });
    }
    void set_animation(ab::FlipEntity &e, int frame) { set_animation(FlipBridge->aniFrames, e.animation, 0x80, frame); }
    void set_animation(ab::FallLogEntity &, int part, int anim, int frame)
    {
        set_animation(WaterfallLog->aniFrames, anim, 0xd0 + 0x40 * part, frame);
    }
    void process(std::size_t animator)
    {
        on_self([&] {
            RSDK.ProcessAnimation(AnimatorAt(self, animator));
            return 0;
        });
    }
    void process_animation(ab::FlipEntity &) { process(0x80); }
    void process_splash(ab::FallLogEntity &) { process(0x110); }
    ab::Box hitbox(ab::FlipEntity &) { return BoxOf(AnimatorAt(self, 0x80)); }
    static ab::Box BoxOf(Animator *animator)
    {
        const Hitbox *h = RSDK.GetHitbox(animator, 0);
        return h ? ab::Box{ h->left, h->top, h->right, h->bottom } : ab::Box{};
    }

    std::int32_t slot() { return static_cast<uint16>(RSDK.GetEntitySlot(self)); }
    bool on_screen(T &) { return on_self([&] { return RSDK.CheckOnScreen(self, &reinterpret_cast<Entity *>(self)->updateRange) != 0; }); }
    bool seen(std::int32_t x, std::int32_t y, std::int32_t rangeX, std::int32_t rangeY)
    {
        Vector2 at{ x, y }, range{ rangeX, rangeY };
        return RSDK.CheckPosOnScreen(&at, &range);
    }

    template <class F> void create(uint16 classID, std::int32_t x, std::int32_t y, F f)
    {
        uint8 *made = reinterpret_cast<uint8 *>(RSDK.CreateEntity(classID, reinterpret_cast<void *>(1), x, y));
        T e;
        Load(e, made);
        f(e);
        Store(e, made);
    }
    template <class F> void create_plank(std::int32_t x, std::int32_t y, F f) { create(FlipBridge->classID, x, y, f); }
    template <class F> void create_log(std::int32_t x, std::int32_t y, F f) { create(WaterfallLog->classID, x, y, f); }
    template <class F> void for_each(uint16 classID, F f)
    {
        void *entityPtr = nullptr;
        while (RSDK.GetAllEntities(classID, &entityPtr)) {
            other = reinterpret_cast<uint8 *>(entityPtr);
            if (other == self) // the core only looks for others
                continue;
            T e;
            Load(e, other);
            otherCore = &e;
            f(e);
            Store(e, other);
        }
        other     = nullptr;
        otherCore = nullptr;
    }
    template <class F> void for_each_bridge(F f)
    {
        f(core); // the plank itself sounds too
        for_each(FlipBridge->classID, f);
    }
    template <class F> void for_each_log(F f) { for_each(WaterfallLog->classID, f); }
    void reset(T &e)
    {
        uint8 *entity = &e == otherCore ? other : self;
        RSDK.ResetEntity(entity, TYPE_BLANK, nullptr);
        Load(e, entity);
    }
    void owner_center(std::int32_t slot, std::int32_t &x, std::int32_t &y)
    {
        const uint8 *owner = reinterpret_cast<const uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        std::memcpy(&x, owner + 0xb8, sizeof(x));
        std::memcpy(&y, owner + 0xbc, sizeof(y));
    }

    void play_turn(std::int32_t x, std::int32_t y) { PlaySfxAt(FlipBridge->sfxFlip, x, y); }
    void play_splash(std::int32_t x, std::int32_t y) { PlaySfxAt(WaterfallLog->sfxSplash, x, y); }

    template <class F> void for_each_player(F f)
    {
        void *entityPtr = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            player = reinterpret_cast<uint8 *>(entityPtr);
            ab::BridgePlayer p;
            load(p, player);
            f(p);
            store(p, player);
        }
    }
    bool check_platform(ab::BridgePlayer &p, ab::FlipEntity &e)
    {
        Hitbox box{ e.hitbox.left, e.hitbox.top, e.hitbox.right, e.hitbox.bottom };
        store(p, player);
        const bool on = on_self([&] { return Player_CheckCollisionPlatform(player, self, &box) != 0; });
        load(p, player);
        return on;
    }
    ab::Box player_hitbox(ab::BridgePlayer &) { return BoxOf(reinterpret_cast<Animator *>(player + kPlayerAnimator)); }

    void platform_create(ab::FallLogEntity &)
    {
        on_self([&] {
            Platform_CreateEntity(self);
            return 0;
        });
    }
};

/** @p f(core, glue) on the entity @p e. */
template <class T, class F> void On(uint8 *e, F f)
{
    T core;
    Load(core, e);
    Glue<T> glue{ e, core };
    f(core, glue);
    Store(core, e);
}
uint8 *Self() { return reinterpret_cast<uint8 *>(SceneInfo->entity); }

void FlipBridge_Update(void)
{
    On<ab::FlipEntity>(Self(), [](auto &e, auto &g) { ab::flip_update(e, Context(), g); });
}
void FlipBridge_Draw(void) { RSDK.DrawSprite(AnimatorAt(Self(), 0x80), nullptr, false); }
void FlipBridge_Create(void *data)
{
    On<ab::FlipEntity>(Self(), [&](auto &e, auto &g) {
        ab::flip_create(e, static_cast<int>(reinterpret_cast<std::intptr_t>(data)), FlipBridge->nextGroup, Context(), g);
    });
}
void FlipBridge_StageLoad(void)
{
    FlipBridge->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/FlipBridge.bin", SCOPE_STAGE);
    FlipBridge->sfxFlip   = RSDK.GetSfx("Stage/Flip.wav");
    FlipBridge->nextGroup = 1;
}
void FlipBridge_Serialize(void)
{
    const uint8 id = static_cast<uint8>(FlipBridge->classID);
    RSDK.SetEditableVar(VAR_INT8, "type", id, 0x60);
    RSDK.SetEditableVar(VAR_UINT8, "count", id, 0x61);
    RSDK.SetEditableVar(VAR_INT32, "aniID", id, 0x64);
    RSDK.SetEditableVar(VAR_INT32, "frequency", id, 0x68);
    RSDK.SetEditableVar(VAR_INT32, "frequencyOffset", id, 0x6c);
    RSDK.SetEditableVar(VAR_VECTOR2, "offset", id, 0x70);
    RSDK.SetEditableVar(VAR_INT32, "groupID", id, 0x78);
    RSDK.SetEditableVar(VAR_BOOL, "playSound", id, 0x7c);
}

void WaterfallLog_Update(void)
{
    uint8 *e = Self();
    Platform_UpdateEntity(e);
    On<ab::FallLogEntity>(e, [](auto &log, auto &g) { ab::fall_after_update(log, g); });
}
void WaterfallLog_Draw(void)
{
    uint8 *e = Self();
    ab::FallLogEntity log;
    Load(log, e);
    Vector2 at{ log.draw_x, log.draw_y };
    RSDK.DrawSprite(AnimatorAt(e, 0xd0), &at, false);
    RSDK.DrawSprite(AnimatorAt(e, 0x110), &at, false);
}
void WaterfallLog_Create(void *data)
{
    On<ab::FallLogEntity>(Self(), [&](auto &e, auto &g) {
        ab::fall_create(e, static_cast<int>(reinterpret_cast<std::intptr_t>(data)), WaterfallLog->id, Zone ? Zone->act : 0, Context(), g);
    });
}
void WaterfallLog_StageLoad(void)
{
    WaterfallLog->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/WaterfallLog.bin", SCOPE_STAGE);
    WaterfallLog->sfxSplash = RSDK.GetSfx("Stage/Splash3.wav");
    WaterfallLog->id        = 1;
}
void WaterfallLog_Serialize(void)
{
    const uint8 id = static_cast<uint8>(WaterfallLog->classID);
    RSDK.SetEditableVar(VAR_INT8, "type", id, 0x80);
    RSDK.SetEditableVar(VAR_INT32, "frequency", id, 0xf8);
    RSDK.SetEditableVar(VAR_VECTOR2, "fallSpeed", id, 0xfc);
    RSDK.SetEditableVar(VAR_VECTOR2, "gravity", id, 0x104);
    RSDK.SetEditableVar(VAR_INT32, "count", id, 0x10c);
    RSDK.SetEditableVar(VAR_BOOL, "fromSpawner", id, 0x134);
}

} // namespace

bool WaterfallLog_RunState(uint8 *log, std::uint64_t callback)
{
    bool ran = false;
    On<ab::FallLogEntity>(log, [&](auto &e, auto &g) { ran = ab::fall_state(callback, e, Context(), g); });
    return ran;
}

void AIZBridge_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&FlipBridge), "FlipBridge", sizeof(EntityFlipBridge), sizeof(ObjectFlipBridge),
                        FlipBridge_Update, nullptr, nullptr, FlipBridge_Draw, FlipBridge_Create, FlipBridge_StageLoad, nullptr,
                        nullptr, FlipBridge_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&WaterfallLog), "WaterfallLog", sizeof(EntityWaterfallLog),
                        sizeof(ObjectWaterfallLog), WaterfallLog_Update, nullptr, nullptr, WaterfallLog_Draw, WaterfallLog_Create,
                        WaterfallLog_StageLoad, nullptr, nullptr, WaterfallLog_Serialize, nullptr);
}

} // namespace s3k
