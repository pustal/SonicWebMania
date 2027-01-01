// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "platform.hpp"

namespace s3k {

ObjectPlatform *Platform = nullptr;

namespace {

namespace pl = s3k_platform;

pl::PlatformStatic platformStatic;
uint16 slideSfx = 0xffff, breakSfx = 0xffff;

Animator *AnimatorOf(uint8 *e) { return reinterpret_cast<Animator *>(e + 0xd0 + 8 - offsetof(Animator, frameID)); }

void Load(pl::PlatformEntity &e, const uint8 *raw)
{
    s3k_layout::load(e, raw);
    std::memcpy(&e.hitbox, raw + 0xc8, sizeof(e.hitbox));
}

void Store(const pl::PlatformEntity &e, uint8 *raw)
{
    s3k_layout::store(e, raw);
    std::memcpy(raw + 0xc8, &e.hitbox, sizeof(e.hitbox));
}

pl::PlatformStatic &Static()
{
    platformStatic.class_id = Platform ? Platform->classID : 0;
    return platformStatic;
}

pl::PlatformContext Context()
{
    pl::PlatformContext c;
    if (Zone) {
        c.zone_25e   = Zone->drawGroups[2];
        c.zone_25f   = Zone->drawGroups[3];
        c.zone_260   = Zone->drawGroups[4];
        c.zone_timer = Zone->timer;
    }
    c.scene_4c34a8   = 1;
    c.floor_mode     = 0;
    c.in_editor      = SceneInfo->inEditor;
    c.entity_slot    = static_cast<std::uint16_t>(SceneInfo->entitySlot);
    c.scene_state    = static_cast<std::uint8_t>(SceneInfo->state);
    c.item_box_class = ItemBox ? ItemBox->classID : 0;
    c.spikes_class   = Spikes ? Spikes->classID : 0;
    return c;
}

struct PlayerRef {
    uint8 *raw;
    pl::PlatformPlayer f;
};

/** The engine side of the core: the platform is stored before each engine call that reads it and loaded after; a
 * player is loaded when the core meets it, stored and loaded around the engine's checks, stored at the end. */
struct Glue {
    uint8 *self;
    pl::PlatformEntity *core;
    pl::PlatformStatic *s;
    const pl::PlatformContext *c;
    pl::ChildEntity kids[4];
    uint8 *kidRaw[4] = {};
    int nkid = 0;

    template <class F> auto on_self(F f)
    {
        Store(*core, self);
        auto r = f();
        Load(*core, self);
        return r;
    }
    void set_animation(pl::PlatformEntity &, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] {
            RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self), force, frame);
            return 0;
        });
    }
    int frame_char(pl::PlatformEntity &) { return on_self([&] { return static_cast<int>(RSDK.GetFrameID(AnimatorOf(self))); }); }
    const pl::Hitbox *animation_hitbox(pl::PlatformEntity &, int id)
    {
        static_assert(sizeof(pl::Hitbox) == sizeof(Hitbox), "the hitboxes must match the engine's");
        return on_self([&] { return reinterpret_cast<const pl::Hitbox *>(RSDK.GetHitbox(AnimatorOf(self), static_cast<uint8>(id))); });
    }
    bool get_hitbox(pl::PlatformEntity &e, int id, pl::Hitbox &out)
    {
        const pl::Hitbox *h = animation_hitbox(e, id);
        if (h)
            out = *h;
        return h != nullptr;
    }
    int sin1024(int a) { return RSDK.Sin1024(a); }
    int cos1024(int a) { return RSDK.Cos1024(a); }
    int sin256(int a) { return RSDK.Sin256(a); }
    int cos256(int a) { return RSDK.Cos256(a); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    bool ceiling(pl::PlatformEntity &, std::int32_t y)
    {
        return on_self([&] { return RSDK.ObjectTileCollision(self, Zone ? Zone->fgLayers : 0, CMODE_ROOF, 0, 0, y, true) != 0; });
    }
    // The turning column's player: the slots, the animator and its hitbox 0 straight in the entity.
    void set_player_state(PlayerRef &p, int slot, std::uint64_t callback)
    {
        pl::StateSlot s;
        std::memcpy(&s.callback, p.raw + slot, 8);
        std::memcpy(&s.timer, p.raw + slot + 8, 4);
        std::memcpy(&s.priority, p.raw + slot + 0xf, 1);
        pl::state_set(s, callback, 0);
        std::memcpy(p.raw + slot, &s.callback, 8);
        std::memcpy(p.raw + slot + 8, &s.timer, 4);
        std::memcpy(p.raw + slot + 0xf, &s.priority, 1);
        if (slot == pl::kSlotState)
            p.f.state = s.callback;
    }
    static Animator *PlayerAnimator(PlayerRef &p) { return reinterpret_cast<Animator *>(p.raw + 0x138 + 8 - offsetof(Animator, frameID)); }
    std::int32_t player_foot(PlayerRef &p)
    {
        s3k_layout::store(p.f, p.raw);
        const Hitbox *h = RSDK.GetHitbox(PlayerAnimator(p), 0);
        return h ? h->bottom : 0;
    }
    void set_player_animation(PlayerRef &p, std::uint16_t anim, std::int32_t frame)
    {
        uint16 frames = 0;
        std::memcpy(&frames, p.raw + 0x190, 2);
        s3k_layout::store(p.f, p.raw);
        RSDK.SetSpriteAnimation(frames, anim, PlayerAnimator(p), false, frame);
        s3k_layout::load(p.f, p.raw);
    }
    void jump(PlayerRef &p)
    {
        s3k_layout::store(p.f, p.raw);
        Player_JumpStart(p.raw);
        s3k_layout::load(p.f, p.raw);
    }
    int slot_of(const pl::PlatformEntity &) { return RSDK.GetEntitySlot(self); }
    pl::ChildEntity &child(int slot)
    {
        const int i  = nkid < 4 ? nkid++ : 3;
        kidRaw[i]    = reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        s3k_layout::load(kids[i], kidRaw[i]);
        return kids[i];
    }
    void child_done(pl::ChildEntity &k)
    {
        const int i = static_cast<int>(&k - kids);
        s3k_layout::store(k, kidRaw[i]);
        if (nkid > 0 && i == nkid - 1)
            --nkid;
    }
    void hold_item_box(pl::ChildEntity &k, pl::PlatformEntity &)
    {
        const std::uint64_t parent = reinterpret_cast<std::uintptr_t>(self);
        std::memcpy(kidRaw[&k - kids] + 0x128, &parent, sizeof(parent));
    }
    bool screen_wrap() { return false; } // a ScreenWrap in Competition
    void draw_hook(std::uint64_t) {}
    bool same_section(PlayerRef &, pl::PlatformEntity &) { return true; } // only Competition divides the players
    void swing_parts(pl::PlatformEntity &, int frame)
    {
        on_self([&] {
            ICZ_SwingParts(self, frame);
            return 0;
        });
    }
    bool launch_base_1() { return RSDK.CheckSceneFolder("3K_LBZ1"); }
    bool sfx_playing(std::uint16_t sfx) { return RSDK.IsSfxPlaying(sfx); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void process_animation(pl::PlatformEntity &)
    {
        on_self([&] {
            RSDK.ProcessAnimation(AnimatorOf(self));
            return 0;
        });
    }
    void draw_sprite(pl::PlatformEntity &, std::int32_t x, std::int32_t y)
    {
        Store(*core, self);
        Vector2 pos{ x, y };
        RSDK.DrawSprite(AnimatorOf(self), &pos, false);
    }
    void draw_rect(int x, int y, int w, int h, int color, int alpha, int ink, int screen)
    {
        RSDK.DrawRect(x, y, w, h, color, alpha, ink, screen);
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            PlayerRef p{ reinterpret_cast<uint8 *>(entityPtr), {} };
            s3k_layout::load(p.f, p.raw);
            f(p);
            s3k_layout::store(p.f, p.raw);
        }
    }
    pl::PlatformPlayer &fields(PlayerRef &p) { return p.f; }
    std::uint32_t player_slot(PlayerRef &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(p.raw)); }
    int check_platform(PlayerRef &p, pl::PlatformEntity &, const pl::Hitbox *h)
    {
        if (!h)
            return 0;
        Hitbox box = { h->left, h->top, h->right, h->bottom };
        s3k_layout::store(p.f, p.raw);
        const int r = on_self([&] { return Player_CheckCollisionPlatform(p.raw, self, &box) ? 1 : 0; });
        s3k_layout::load(p.f, p.raw);
        return r;
    }
    int check_box(PlayerRef &p, pl::PlatformEntity &, const pl::Hitbox *h)
    {
        if (!h)
            return 0;
        Hitbox box = { h->left, h->top, h->right, h->bottom };
        s3k_layout::store(p.f, p.raw);
        const int r = on_self([&] { return Player_CheckCollisionBox(p.raw, self, &box); });
        s3k_layout::load(p.f, p.raw);
        return r;
    }
    bool hit(PlayerRef &p, pl::PlatformEntity &e)
    {
        s3k_layout::store(p.f, p.raw);
        const std::int32_t x = e.x;
        const bool r         = on_self([&] { return Player_CheckHit(p.raw, x) != 0; });
        s3k_layout::load(p.f, p.raw);
        return r;
    }
    void move_player(PlayerRef &p, std::int32_t dx, std::int32_t dy)
    {
        p.f.x = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.f.x) + static_cast<std::uint32_t>(dx));
        p.f.y = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.f.y) + static_cast<std::uint32_t>(dy));
    }
    void run_state(pl::PlatformEntity &e, std::uint64_t cb)
    {
        switch (cb) {
            case pl::kStateFixed: pl::state_fixed(e, *this); break;
            case pl::kStateLinear: pl::state_linear(e, *c, *this); break;
            case pl::kCollisionPlatform: pl::collision_platform(e, *s, *c, *this); break;
            case pl::kStateCircular: pl::state_circular(e, *c, *this); break;
            case pl::kStateType5: pl::state_controlled(e); break;
            case pl::kCollisionSolid: pl::collision_solid(e, *s, *c, *this); break;
            case pl::kCollisionHurtBottom: pl::collision_hurt_bottom(e, *s, *c, *this); break;
            case pl::kCollisionHurtSides: pl::collision_hurt_sides(e, *s, *c, *this); break;
            case pl::kCollisionTurn: pl::collision_turn(e, *s, *c, *this); break;
            case pl::kStateType18: pl::state_across(e); break;
            case pl::kStateType10:
                if (e.chain_dir == 0)
                    pl::state_come_out(e, *s, *this);
                break;
            case pl::kStateType17: pl::state_wait_stood(e); break;
            case pl::kStateRise: pl::state_rise(e, *this); break;
            default:
                on_self([&] {
                    return WaterfallLog_RunState(self, cb) || AIZIntro_RunState(self, cb) || MGZ_RunPlatform(self, cb) || CNZ_RunPlatform(self, cb)
                           || ICZ_RunPlatform(self, cb) || LBZ_RunPlatform(self, cb);
                });
                break;
        }
    }
};

void RunUpdate(uint8 *e)
{
    pl::PlatformEntity self;
    Load(self, e);
    const pl::PlatformContext c = Context();
    Glue glue{ e, &self, &Static(), &c, {} };
    pl::update(self, *glue.s, c, glue);
    Store(self, e);
}

void Platform_Update(void) { RunUpdate(reinterpret_cast<uint8 *>(SceneInfo->entity)); }

void Platform_StaticUpdate(void)
{
    const pl::PlatformContext c = Context();
    Glue glue{ nullptr, nullptr, &Static(), &c, {} };
    pl::static_update(*glue.s, c, glue);
}

void Platform_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    pl::PlatformEntity self;
    Load(self, e);
    const pl::PlatformContext c = Context();
    Glue glue{ e, &self, &Static(), &c, {} };
    pl::draw(self, *glue.s, c, glue);
    Store(self, e);
}

void RunCreate(uint8 *e)
{
    pl::PlatformEntity self;
    Load(self, e);
    const pl::PlatformContext c = Context();
    Glue glue{ e, &self, &Static(), &c, {} };
    pl::create(self, *glue.s, c, glue);
    Store(self, e);
}

void Platform_Create(void *) { RunCreate(reinterpret_cast<uint8 *>(SceneInfo->entity)); }

void Platform_StageLoad(void)
{
    pl::PlatformStatic &s = Static();
    s.frames              = ZoneSprites("Platform.bin");
    s.chain_start         = 0x40;
    RSDK.GetSfx("Stage/Clacker.wav");
    RSDK.GetSfx("Stage/Clang.wav");
    RSDK.GetSfx("Global/Push.wav");
    s.sfx_arrive = RSDK.GetSfx("Stage/Clack3.wav");
    RSDK.GetSfx("Stage/Extend.wav");
    RSDK.GetSfx("Stage/Retract.wav");
    s.sfx_pulley = RSDK.GetSfx("Stage/Pulley.wav");
    slideSfx = RSDK.GetSfx("Stage/Impact4.wav");
    RSDK.GetSfx("Stage/Impact5.wav");
    breakSfx = RSDK.GetSfx(RSDK.CheckSceneFolder("3K_ICZ1") || RSDK.CheckSceneFolder("3K_ICZ2") || RSDK.CheckSceneFolder("BR5_3K_ICZ2")
                               ? "3K_ICZ/Freeze.wav"
                               : "Stage/Whack.wav");
}

void Platform_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Platform->classID);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x80);
    RSDK.SetEditableVar(VAR_VECTOR2, "amplitude", id, 0x84);
    RSDK.SetEditableVar(VAR_INT32, "speed", id, 0x8c);
    RSDK.SetEditableVar(VAR_BOOL, "hasTension", id, 0x90);
    RSDK.SetEditableVar(VAR_INT8, "frameID", id, 0x94);
    RSDK.SetEditableVar(VAR_UINT8, "collision", id, 0x95);
    RSDK.SetEditableVar(VAR_VECTOR2, "tileOrigin", id, 0x98);
    RSDK.SetEditableVar(VAR_INT32, "childCount", id, 0xf0);
    RSDK.SetEditableVar(VAR_INT32, "angle", id, offsetof(Entity, angle));
    RSDK.SetEditableVar(VAR_UINT8, "chainDir", id, 0xf4);
}

void Platform_StaticLoad(void *)
{
    platformStatic        = pl::PlatformStatic{};
    platformStatic.frames = 0xffff;
}

} // namespace

void Platform_UpdateEntity(uint8 *platform) { RunUpdate(platform); }
void Platform_CreateEntity(uint8 *platform) { RunCreate(platform); }
void Platform_PlayerStands(uint8 *platform, uint8 *player, int slot, int before)
{
    pl::PlatformEntity self;
    Load(self, platform);
    const pl::PlatformContext c = Context();
    Glue glue{ platform, &self, &Static(), &c, {} };
    PlayerRef p{ player, {} };
    s3k_layout::load(p.f, p.raw);
    pl::handle_stood(self, p, static_cast<std::uint32_t>(slot & 3), static_cast<std::uint8_t>(before), *glue.s, glue);
    s3k_layout::store(p.f, p.raw);
    Store(self, platform);
}
int32 *Platform_Stood(int player, int axis) { return axis == 0 ? &Static().stood_x[player & 3] : &Static().stood_y[player & 3]; }
uint16 Platform_Frames() { return Static().frames; }
uint16 Platform_SlideSfx() { return slideSfx; }
uint16 Platform_BreakSfx() { return breakSfx; }
uint16 Platform_PulleySfx() { return static_cast<uint16>(Static().sfx_pulley); }

void Platform_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Platform), "Platform", sizeof(EntityPlatform), sizeof(ObjectPlatform),
                        Platform_Update, nullptr, Platform_StaticUpdate, Platform_Draw, Platform_Create, Platform_StageLoad,
                        nullptr, nullptr, Platform_Serialize, Platform_StaticLoad);
}

} // namespace s3k
