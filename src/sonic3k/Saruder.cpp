// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "saruder.hpp"

namespace s3k {

ObjectSaruder *Saruder = nullptr;

namespace {

namespace sa = s3k_saruder;

sa::SaruderStatic saruderStatic;
Animator staticAnimators[3];

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }

Animator *AnimatorOf(uint8 *self, sa::Animator a)
{
    switch (a) {
        case sa::kStaticArm: return &staticAnimators[0];
        case sa::kStaticHands: return &staticAnimators[1];
        case sa::kStaticCoconut: return &staticAnimators[2];
        default: return AnimatorAt(self, a);
    }
}

void Load(sa::SaruderEntity &e, const uint8 *raw)
{
    s3k_layout::load(e, raw);
    for (int i = 0; i < 4; ++i) {
        s3k_layout::detail::load_slot(e.arm_state[i], raw + 0x80 + 0x10 * i);
        std::memcpy(&e.angle[i], raw + 0xc0 + 4 * i, 4);
        std::memcpy(&e.arm_dir[i], raw + 0xd0 + 4 * i, 4);
        std::memcpy(&e.delay[i], raw + 0xe0 + 4 * i, 4);
    }
}

void Store(const sa::SaruderEntity &e, uint8 *raw)
{
    s3k_layout::store(e, raw);
    for (int i = 0; i < 4; ++i) {
        s3k_layout::detail::store_slot(e.arm_state[i], raw + 0x80 + 0x10 * i);
        std::memcpy(raw + 0xc0 + 4 * i, &e.angle[i], 4);
        std::memcpy(raw + 0xd0 + 4 * i, &e.arm_dir[i], 4);
        std::memcpy(raw + 0xe0 + 4 * i, &e.delay[i], 4);
    }
}

sa::SaruderStatic &Static()
{
    saruderStatic.class_id = Saruder ? Saruder->classID : 0;
    return saruderStatic;
}

sa::SaruderContext Context()
{
    sa::SaruderContext c;
    if (Zone) {
        c.zone_25e = Zone->drawGroups[2];
        c.zone_25f = Zone->drawGroups[3];
    }
    c.debris_class = Debris ? Debris->classID : 0;
    return c;
}

struct PlayerRef {
    uint8 *raw;
};
struct Pos {
    std::int32_t x, y;
};

std::int32_t Dist(std::int32_t a, std::int32_t b)
{
    const std::int32_t d = static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
    return d >= 0 ? d : static_cast<std::int32_t>(static_cast<std::uint32_t>(b) - static_cast<std::uint32_t>(a));
}

/** The engine side of the core: the Saruder is stored before each engine call on it (while it is still a Saruder)
 * and loaded after (a break leaves a blank entity, which the core then sees). A coconut or Debris it makes is
 * loaded, changed and stored at the end. */
struct Glue {
    uint8 *self;
    sa::SaruderEntity *core;
    uint8 *cocoRaw = nullptr;
    sa::SaruderEntity coco {};
    uint8 *debrisRaw = nullptr;
    sa::SaruderDebris debris {};

    ~Glue()
    {
        if (cocoRaw)
            Store(coco, cocoRaw);
        if (debrisRaw)
            s3k_layout::store(debris, debrisRaw);
    }
    bool alive() const { return Saruder && reinterpret_cast<Entity *>(self)->classID == Saruder->classID; }
    template <class F> auto on_self(F f)
    {
        const bool was = alive(); // not yet while CreateEntity runs Create (it sets the class after)
        if (was)
            Store(*core, self);
        auto r = f();
        if (was)
            Load(*core, self);
        return r;
    }
    void set_animation(sa::SaruderEntity &, sa::Animator a, std::uint16_t frames, std::uint16_t anim, bool force,
                       std::int32_t frame)
    {
        on_self([&] {
            RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self, a), force, frame);
            return 0;
        });
    }
    void process_animation(sa::SaruderEntity &)
    {
        on_self([&] {
            RSDK.ProcessAnimation(AnimatorAt(self, sa::kBody));
            return 0;
        });
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            PlayerRef p{ reinterpret_cast<uint8 *>(entityPtr) };
            f(p);
        }
    }
    int badnik_touch(PlayerRef &p, sa::SaruderEntity &, const sa::Hitbox &h)
    {
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return on_self([&] { return Player_CheckBadnikTouch(p.raw, self, &box) ? 1 : 0; });
    }
    int badnik_break(PlayerRef &p, sa::SaruderEntity &, std::int32_t destroy)
    {
        return on_self([&] { return Player_CheckBadnikBreak(p.raw, self, destroy) ? 1 : 0; });
    }
    int player_touch(PlayerRef &p, sa::SaruderEntity &, const sa::Hitbox &h)
    {
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return on_self([&] { return Player_CheckCollisionTouch(p.raw, self, &box) ? 1 : 0; });
    }
    void projectile_hurt(PlayerRef &p, sa::SaruderEntity &)
    {
        on_self([&] { return Player_ProjectileHurt(p.raw, self); });
    }
    void reset_slot(std::int32_t slot) { RSDK.ResetEntity(RSDK.GetEntity(static_cast<uint16>(slot)), TYPE_BLANK, nullptr); }
    void reset(sa::SaruderEntity &) { RSDK.ResetEntity(self, TYPE_BLANK, nullptr); }
    // the player nearest to it (the sum of the distances along x and y; the first of equals), else slot 0.
    Pos nearest_player(const sa::SaruderEntity &e)
    {
        const Entity *first = reinterpret_cast<const Entity *>(RSDK.GetEntity(0));
        Pos best{ first->position.x, first->position.y };
        std::int32_t least = 0x7fffffff;
        for_each_player([&](PlayerRef &p) {
            const Entity *pe = reinterpret_cast<const Entity *>(p.raw);
            const std::int32_t d = static_cast<std::int32_t>(static_cast<std::uint32_t>(Dist(pe->position.x, e.x))
                                                             + static_cast<std::uint32_t>(Dist(pe->position.y, e.y)));
            if (d < least) {
                best = { pe->position.x, pe->position.y };
                least = d;
            }
        });
        return best;
    }
    int rand(int min, int max) { return RSDK.Rand(min, max); }
    int sin256(int a) { return RSDK.Sin256(a); }
    int cos256(int a) { return RSDK.Cos256(a); }
    int on_screen(const sa::SaruderEntity &)
    {
        return on_self([&] { return RSDK.CheckOnScreen(self, nullptr) ? 1 : 0; });
    }
    int pos_on_screen(const sa::SaruderEntity &e)
    {
        Vector2 start{ e.start_x, e.start_y }, range{ e.update_range_x, e.update_range_y };
        return RSDK.CheckPosOnScreen(&start, &range) ? 1 : 0;
    }
    sa::SaruderEntity &create_coconut(std::uint16_t cls, std::int32_t x, std::int32_t y)
    {
        if (cocoRaw)
            Store(coco, cocoRaw);
        cocoRaw = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(1), x, y));
        Load(coco, cocoRaw);
        return coco;
    }
    sa::SaruderDebris &create_debris(std::uint16_t cls, std::int32_t x, std::int32_t y)
    {
        if (debrisRaw)
            s3k_layout::store(debris, debrisRaw);
        debrisRaw = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(3), x, y));
        s3k_layout::load(debris, debrisRaw);
        return debris;
    }
    void set_debris_animation(sa::SaruderDebris &, std::uint16_t frames, std::uint16_t anim)
    {
        RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(debrisRaw, 0x70), true, 0);
    }
    std::int32_t slot_of(const sa::SaruderEntity &) { return RSDK.GetEntitySlot(self); }
    std::int32_t slot_of_debris(const sa::SaruderDebris &) { return RSDK.GetEntitySlot(debrisRaw); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void draw(sa::Animator a, bool hasPos, std::int32_t x, std::int32_t y)
    {
        Vector2 pos{ x, y };
        RSDK.DrawSprite(AnimatorOf(self, a), hasPos ? &pos : nullptr, false);
    }
    void run_state(sa::SaruderEntity &, std::uint64_t) {}
};

void Saruder_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sa::SaruderEntity self;
    Load(self, e);
    {
        Glue glue{ e, &self };
        sa::update(self, Static(), Context(), glue);
        if (glue.alive())
            Store(self, e);
    }
}

void Saruder_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sa::SaruderEntity self;
    Load(self, e);
    Glue glue{ e, &self };
    sa::draw(self, glue);
    Store(self, e);
}

void Saruder_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sa::SaruderEntity self;
    Load(self, e);
    Glue glue{ e, &self };
    sa::create(self, data != nullptr, Static(), Context(), glue);
    Store(self, e);
}

struct LoadGlue {
    std::uint16_t load_zone_frames(const char *) { return RSDK.LoadSpriteAnimation("3K_AIZ/Saruder.bin", SCOPE_STAGE); }
    void set_static_animation(sa::Animator a, std::uint16_t frames, std::uint16_t anim)
    {
        RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(nullptr, a), true, 0);
    }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    void debug_add(std::uint16_t) {}
    void badnik_class(std::uint16_t, int, int, int) {}
};

void Saruder_StageLoad(void)
{
    LoadGlue glue;
    sa::stage_load(Static(), glue);
}

void Saruder_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Saruder->classID);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, offsetof(Entity, direction));
    RSDK.SetEditableVar(VAR_INT32, "nummoves", id, 0x108);
}

void Saruder_StaticLoad(void *)
{
    sa::static_init(saruderStatic);
    std::memset(staticAnimators, 0, sizeof(staticAnimators));
}

} // namespace

void Saruder_DebrisFollow(uint8 *debris)
{
    sa::SaruderDebris d;
    s3k_layout::load(d, debris);
    sa::SaruderEntity parent;
    Load(parent, reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(d.link))));
    sa::debris_follow(d, parent);
    s3k_layout::store(d, debris);
}

void Saruder_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Saruder), "Saruder", sizeof(EntitySaruder), sizeof(ObjectSaruder),
                        Saruder_Update, nullptr, nullptr, Saruder_Draw, Saruder_Create, Saruder_StageLoad, nullptr, nullptr,
                        Saruder_Serialize, Saruder_StaticLoad);
}

} // namespace s3k
