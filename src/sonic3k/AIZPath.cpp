// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "aiz_path.hpp"
#include "player_input.hpp"

namespace s3k {

ObjectSwingRope *SwingRope   = nullptr;
ObjectBobbingLog *BobbingLog = nullptr;
ObjectForceSpin *ForceSpin   = nullptr;
ObjectFlingRamp *FlingRamp   = nullptr;

namespace {

namespace ap = s3k_aiz_path;
using s3k_layout::host;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }

// The vine's arrays, which the layout leaves to the caller.
void Load(ap::SwingEntity &s, uint8 *e)
{
    load(s, e);
    std::memcpy(s.cooldown, e + 0x64, sizeof(s.cooldown));
    std::memcpy(s.draw_groups, e + 0x7c, sizeof(s.draw_groups));
    std::memcpy(s.held, e + 0x100, sizeof(s.held));
}
void Store(const ap::SwingEntity &s, uint8 *e)
{
    store(s, e);
    std::memcpy(e + 0x64, s.cooldown, sizeof(s.cooldown));
    std::memcpy(e + 0x7c, s.draw_groups, sizeof(s.draw_groups));
    std::memcpy(e + 0x100, s.held, sizeof(s.held));
}
template <class T> void Load(T &s, uint8 *e) { load(s, e); }
template <class T> void Store(const T &s, uint8 *e) { store(s, e); }

ap::PathContext Context()
{
    ap::PathContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    if (Zone) {
        c.zone_timer = Zone->timer;
        c.group_low  = Zone->drawGroups[2];
        c.group_top  = Zone->drawGroups[6];
    }
    if (Player) {
        c.sfx_jump = Player->sfxJump;
        c.sfx_roll = Player->sfxRoll;
        c.sfx_grab = Player->sfxGrab;
    }
    return c;
}

ap::Box BoxOf(const Hitbox *h) { return h ? ap::Box{ h->left, h->top, h->right, h->bottom } : ap::Box{}; }

/** The engine side of the core for one object: it is written to its entity before a call that reads it, and so is the
 * player at hand. */
template <class T> struct Glue {
    uint8 *self;
    T &core;
    uint8 *player = nullptr; // the entity of the loop's player

    void set_animation(T &e, std::uint16_t frames, int anim, std::size_t animator)
    {
        Store(e, self);
        RSDK.SetSpriteAnimation(frames, static_cast<uint16>(anim), AnimatorAt(self, animator), true, 0);
        Load(e, self);
    }
    void set_animation(ap::SwingEntity &e, int part) { set_animation(e, SwingRope->aniFrames, part, 0xa0 + 0x20 * part); }
    void set_animation(ap::LogEntity &e) { set_animation(e, BobbingLog->aniFrames, 0, 0x78); }
    void set_animation(ap::SpinEntity &e) { set_animation(e, ForceSpin->aniFrames, 0, 0x68); }

    template <class F> bool for_each_player_until(F f)
    {
        void *entityPtr = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            player = reinterpret_cast<uint8 *>(entityPtr);
            ap::PathPlayer p;
            load(p, player);
            const bool go = f(p);
            store(p, player);
            if (!go) {
                RSDK.BreakForeachLoop();
                return false;
            }
        }
        return true;
    }
    template <class F> void for_each_player(F f)
    {
        for_each_player_until([&](ap::PathPlayer &p) {
            f(p);
            return true;
        });
    }
    /** @p f on the player's entity: written before, read again after. */
    template <class F> void on_player(ap::PathPlayer &p, F f)
    {
        Store(core, self);
        store(p, player);
        f();
        load(p, player);
    }

    std::int32_t sin512(std::int32_t a) { return RSDK.Sin512(a); }
    std::int32_t cos512(std::int32_t a) { return RSDK.Cos512(a); }
    std::int32_t sin256(std::int32_t a) { return RSDK.Sin256(a); }
    std::int32_t cos256(std::int32_t a) { return RSDK.Cos256(a); }

    ap::Box player_hitbox(ap::PathPlayer &p)
    {
        store(p, player);
        return BoxOf(RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kPlayerAnimator), 0));
    }
    void set_player_animation(ap::PathPlayer &p, std::uint16_t anim, bool force)
    {
        on_player(p, [&] {
            uint16 frames = 0;
            std::memcpy(&frames, player + 0x190, sizeof(frames));
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(player + kPlayerAnimator), force, 0);
        });
    }
    int touch_box(T &, ap::Box b, ap::PathPlayer &p, ap::Box q)
    {
        int result = 0;
        Hitbox own{ b.left, b.top, b.right, b.bottom }, other{ q.left, q.top, q.right, q.bottom };
        on_player(p, [&] { result = RSDK.CheckObjectCollisionTouchBox(self, &own, player, &other) ? 1 : 0; });
        return result;
    }
    int touch(ap::PathPlayer &p, T &, ap::Box b)
    {
        int result = 0;
        Hitbox own{ b.left, b.top, b.right, b.bottom };
        on_player(p, [&] { result = Player_CheckCollisionTouch(player, self, &own) ? 1 : 0; });
        return result;
    }
    int box(ap::PathPlayer &p, T &, ap::Box b)
    {
        int result = 0;
        Hitbox own{ b.left, b.top, b.right, b.bottom };
        on_player(p, [&] { result = Player_CheckCollisionBox(player, self, &own); });
        return result;
    }
    void check_hit(ap::PathPlayer &p, T &e)
    {
        on_player(p, [&] { Player_CheckHit(player, e.x); });
    }
    bool valid(ap::PathPlayer &p)
    {
        store(p, player);
        s3k_player_input::InputPlayer input;
        load(input, player);
        s3k_player_input::InputContext context;
        context.player_class = Player->classID;
        return s3k_player_input::can_act(input, context);
    }
    void camera_late_update(ap::PathPlayer &p)
    {
        void *camera = nullptr;
        std::memcpy(&camera, player + 0x130, sizeof(camera));
        if (camera)
            on_player(p, [&] { Camera_LateUpdateEntity(camera); });
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    bool folder(const char *name) { return RSDK.CheckSceneFolder(name); }

    bool on_screen(T &e)
    {
        Store(e, self);
        return RSDK.CheckOnScreen(self, &reinterpret_cast<Entity *>(self)->updateRange);
    }
    bool start_on_screen(ap::LogEntity &e)
    {
        Vector2 at{ e.start_x, e.start_y }, range{ e.update_range_x, e.update_range_y };
        return RSDK.CheckPosOnScreen(&at, &range);
    }
    bool strong_water()
    {
        bool found = false;
        void *entityPtr = nullptr;
        while (Water && RSDK.GetActiveEntities(Water->classID, &entityPtr))
            found |= reinterpret_cast<uint8 *>(entityPtr)[0x80] == 6; // the type
        return found;
    }

    // The vine's handle.
    void handle_sprite(uint8 *debris) { RSDK.SetSpriteAnimation(SwingRope->aniFrames, 1, AnimatorAt(debris, 0x70), true, 0); }
    std::int32_t make_handle(ap::SwingEntity &e)
    {
        if (!Debris)
            return 0;
        Store(e, self);
        Entity *d = reinterpret_cast<Entity *>(RSDK.CreateEntity(Debris->classID, reinterpret_cast<void *>(3), e.x, e.y));
        uint8 *raw = reinterpret_cast<uint8 *>(d);
        d->isPermanent = true;
        const std::int32_t slot = static_cast<uint16>(RSDK.GetEntitySlot(self));
        std::memcpy(raw + host(0x38), &slot, sizeof(slot));
        handle_sprite(raw);
        d->drawGroup = static_cast<uint8>(e.draw_group + 2);
        d->active = ACTIVE_NORMAL;
        d->updateRange.x = d->updateRange.y = -1;
        s3k_player::StateSlot state;
        s3k_layout::detail::load_slot(state, raw + 0x60);
        s3k_player::state_set(state, ap::kDebrisHandle, 0);
        s3k_layout::detail::store_slot(state, raw + 0x60);
        return static_cast<uint16>(RSDK.GetEntitySlot(d));
    }
    void move_handle(std::int32_t slot, std::int32_t x, std::int32_t y, bool visible)
    {
        Entity *d = reinterpret_cast<Entity *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        d->position.x = x;
        d->position.y = y;
        d->visible = visible;
    }
    void reset_handle(std::int32_t slot) { RSDK.ResetEntity(RSDK.GetEntity(static_cast<uint16>(slot)), TYPE_BLANK, nullptr); }
    void draw(ap::SwingEntity &e, int part, bool at)
    {
        Store(e, self);
        Vector2 pos{ e.drawn_x, e.drawn_y };
        RSDK.DrawSprite(AnimatorAt(self, 0xa0 + 0x20 * part), at ? &pos : nullptr, false);
    }
};

/** @p f(core, glue) on the entity @p e. */
template <class T, class F> void OnSelf(F f)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    T core;
    Load(core, e);
    Glue<T> glue{ e, core };
    f(core, glue);
    Store(core, e);
}

void SwingRope_Update(void)
{
    OnSelf<ap::SwingEntity>([](auto &e, auto &g) { ap::swing_update(e, Context(), g); });
}
void SwingRope_LateUpdate(void)
{
    OnSelf<ap::SwingEntity>([](auto &e, auto &g) { ap::swing_late_update(e, g); });
}
void SwingRope_Draw(void)
{
    OnSelf<ap::SwingEntity>([](auto &e, auto &g) { ap::swing_draw(e, g); });
}
void SwingRope_Create(void *)
{
    OnSelf<ap::SwingEntity>([](auto &e, auto &g) { ap::swing_create(e, Context(), g); });
}
void SwingRope_StageLoad(void) { SwingRope->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/SwingRope.bin", SCOPE_STAGE); }
void SwingRope_Serialize(void)
{
    const uint8 id = static_cast<uint8>(SwingRope->classID);
    RSDK.SetEditableVar(VAR_UINT8, "ropeSize", id, 0x60);
    RSDK.SetEditableVar(VAR_INT32, "angleOffset", id, 0x8c);
}

void BobbingLog_Update(void)
{
    OnSelf<ap::LogEntity>([](auto &e, auto &g) {
        ap::LogStatic s;
        for (int i = 0; i < 3; ++i)
            s.boxes[i] = BoxOf(&BobbingLog->hitboxes[i]);
        ap::log_update(e, s, g);
    });
}
void BobbingLog_Create(void *)
{
    OnSelf<ap::LogEntity>([](auto &e, auto &g) { ap::log_create(e, Context(), g); });
}
void BobbingLog_Draw(void) { RSDK.DrawSprite(AnimatorAt(reinterpret_cast<uint8 *>(SceneInfo->entity), 0x78), nullptr, false); }
void BobbingLog_StageLoad(void)
{
    BobbingLog->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/BobbingLog.bin", SCOPE_STAGE);
    Animator animator{};
    RSDK.SetSpriteAnimation(BobbingLog->aniFrames, 0, &animator, true, 0);
    for (int i = 0; i < 3; ++i) {
        const Hitbox *h = RSDK.GetHitbox(&animator, static_cast<uint8>(i));
        BobbingLog->hitboxes[i] = h ? *h : Hitbox{};
    }
}

void ForceSpin_Update(void)
{
    OnSelf<ap::SpinEntity>([](auto &e, auto &g) { ap::spin_update(e, Context(), g); });
}
void ForceSpin_Create(void *)
{
    OnSelf<ap::SpinEntity>([](auto &e, auto &g) { ap::spin_create(e, Context(), g); });
}
void ForceSpin_StageLoad(void) { ForceSpin->aniFrames = RSDK.LoadSpriteAnimation("3K_Global/PlaneSwitch.bin", SCOPE_STAGE); }
void ForceSpin_Serialize(void)
{
    const uint8 id = static_cast<uint8>(ForceSpin->classID);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, static_cast<int32>(host(0x56)));
    RSDK.SetEditableVar(VAR_INT32, "size", id, 0x60);
    RSDK.SetEditableVar(VAR_INT32, "angle", id, static_cast<int32>(host(0x28)));
}

void FlingRamp_Update(void)
{
    OnSelf<ap::RampEntity>([](auto &e, auto &g) { ap::ramp_update(e, Context(), g); });
}
void FlingRamp_Create(void *)
{
    OnSelf<ap::RampEntity>([](auto &e, auto &) { ap::ramp_create(e, Context()); });
}
void FlingRamp_Serialize(void)
{
    RSDK.SetEditableVar(VAR_UINT8, "direction", static_cast<uint8>(FlingRamp->classID), static_cast<int32>(host(0x56)));
}

void Nothing(void) {}

} // namespace

bool SwingRope_RunHandle(uint8 *debris)
{
    std::int32_t slot = 0;
    std::memcpy(&slot, debris + host(0x38), sizeof(slot));
    uint8 *rope = reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
    struct Handle {
        Glue<ap::SwingEntity> glue;
        uint8 *debris;
        void handle_animation(ap::HandleEntity &h)
        {
            store(h, debris);
            glue.handle_sprite(debris);
            load(h, debris);
        }
        bool on_screen(ap::SwingEntity &e) { return glue.on_screen(e); }
        void end_handle(ap::HandleEntity &h)
        {
            store(h, debris);
            reinterpret_cast<Entity *>(debris)->isPermanent = false;
            RSDK.ResetEntity(debris, TYPE_BLANK, nullptr);
        }
    };
    ap::SwingEntity core;
    Load(core, rope);
    ap::HandleEntity h;
    load(h, debris);
    Handle handle{ Glue<ap::SwingEntity>{ rope, core }, debris };
    const bool stays = ap::handle_state(h, core, handle);
    Store(core, rope);
    if (stays)
        store(h, debris);
    return !stays;
}

void AIZPath_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&SwingRope), "SwingRope", sizeof(EntitySwingRope), sizeof(ObjectSwingRope),
                        SwingRope_Update, SwingRope_LateUpdate, Nothing, SwingRope_Draw, SwingRope_Create, SwingRope_StageLoad,
                        nullptr, nullptr, SwingRope_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&BobbingLog), "BobbingLog", sizeof(EntityBobbingLog), sizeof(ObjectBobbingLog),
                        BobbingLog_Update, Nothing, Nothing, BobbingLog_Draw, BobbingLog_Create, BobbingLog_StageLoad, nullptr,
                        nullptr, Nothing, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&ForceSpin), "ForceSpin", sizeof(EntityForceSpin), sizeof(ObjectForceSpin),
                        ForceSpin_Update, Nothing, Nothing, Nothing, ForceSpin_Create, ForceSpin_StageLoad, nullptr, nullptr,
                        ForceSpin_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&FlingRamp), "FlingRamp", sizeof(EntityFlingRamp), sizeof(ObjectFlingRamp),
                        FlingRamp_Update, Nothing, Nothing, Nothing, FlingRamp_Create, Nothing, nullptr, nullptr,
                        FlingRamp_Serialize, nullptr);
}

} // namespace s3k
