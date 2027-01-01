// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <deque>

#include "EntityLayout.hpp"
#include "explosion.hpp"

namespace s3k {

ObjectExplosion *Explosion = nullptr;

namespace {

namespace ex = s3k_explosion;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorOf(uint8 *e) { return reinterpret_cast<Animator *>(e + 0x60 + 8 - offsetof(Animator, frameID)); }

ex::ExplosionStatic LoadStatic()
{
    ex::ExplosionStatic s;
    s.frames        = Explosion->aniFrames;
    s.hitbox        = { Explosion->hitboxHurt.left, Explosion->hitboxHurt.top, Explosion->hitboxHurt.right,
                        Explosion->hitboxHurt.bottom };
    s.sfx_explosion = Explosion->sfxExplosion;
    s.sfx_destroy   = Explosion->sfxDestroy;
    s.sound_timer   = Explosion->soundTimer;
    std::memcpy(s.chain, Explosion->chainOffsets, sizeof(s.chain));
    return s;
}

void StoreStatic(const ex::ExplosionStatic &s)
{
    Explosion->aniFrames    = s.frames;
    Explosion->hitboxHurt   = { s.hitbox.left, s.hitbox.top, s.hitbox.right, s.hitbox.bottom };
    Explosion->sfxExplosion = s.sfx_explosion;
    Explosion->sfxDestroy   = s.sfx_destroy;
    Explosion->soundTimer   = s.sound_timer;
    std::memcpy(Explosion->chainOffsets, s.chain, sizeof(s.chain));
}

ex::ExplosionContext Context()
{
    ex::ExplosionContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    c.class_id  = Explosion->classID;
    if (Zone) {
        c.draw_group_low  = Zone->drawGroups[2];
        c.draw_group_high = Zone->drawGroups[3];
    }
    c.screen_x   = ScreenInfo->position.x;
    c.screen_y   = ScreenInfo->position.y;
    c.ring_style = 4;
    return c;
}

/** The engine side of the core: the explosion (stored before and loaded after each engine call on it), the
 * explosions it makes (stored when the update ends) and the players it burns. */
struct Glue {
    uint8 *self;
    ex::ExplosionEntity *core;
    bool gone = false;
    std::deque<std::pair<uint8 *, ex::ExplosionEntity>> made;
    ex::ExplosionParent parent_;
    std::deque<std::pair<uint8 *, ex::ExplosionPlayer>> players;

    ~Glue()
    {
        for (auto &k : made)
            store(k.second, k.first);
    }
    // The animator is the engine's: the core's copy of it is reloaded after each call.
    template <class F> void on_self(F f)
    {
        store(*core, self);
        f();
        load(*core, self);
    }
    void set_animation(ex::ExplosionEntity &, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] { RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self), force, frame); });
    }
    void process_animation(ex::ExplosionEntity &) { on_self([&] { RSDK.ProcessAnimation(AnimatorOf(self)); }); }
    std::int32_t frame_id(ex::ExplosionEntity &) { return RSDK.GetFrameID(AnimatorOf(self)); }
    void draw_sprite(ex::ExplosionEntity &) { RSDK.DrawSprite(AnimatorOf(self), nullptr, false); }
    void reset_self(ex::ExplosionEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        gone = true;
    }
    ex::ExplosionEntity &create(std::uint16_t cls, std::int64_t data, std::int32_t x, std::int32_t y)
    {
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(static_cast<std::intptr_t>(data)), x, y));
        made.emplace_back(e, ex::ExplosionEntity());
        load(made.back().second, e);
        return made.back().second;
    }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.RandSeeded(lo, hi, &Zone->randSeed); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    ex::ExplosionParent *parent(std::uint64_t address)
    {
        const uint8 *p = reinterpret_cast<const uint8 *>(static_cast<std::uintptr_t>(address));
        load(parent_, p);
        return &parent_;
    }
    void anchor(std::uint64_t address, std::int32_t &x, std::int32_t &y)
    {
        const Vector2 *v = reinterpret_cast<const Vector2 *>(static_cast<std::uintptr_t>(address));
        x = v->x, y = v->y;
    }
    uint8 *entity_of(const ex::ExplosionPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            players.emplace_back(e, ex::ExplosionPlayer());
            load(players.back().second, e);
            f(players.back().second);
            store(players.back().second, e);
        }
    }
    int touch(ex::ExplosionPlayer &p, ex::ExplosionEntity &e, const ex::Hitbox &h)
    {
        store(e, self); // the check reads the explosion's moved position
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return Player_CheckCollisionTouch(entity_of(p), self, &box) ? 1 : 0;
    }
    void hurt(ex::ExplosionPlayer &p)
    {
        uint8 *e = entity_of(p);
        store(p, e);
        Player_Hurt(e, false);
        load(p, e);
    }
};

void Explosion_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ex::ExplosionEntity self;
    load(self, e);
    ex::ExplosionStatic s = LoadStatic();
    {
        Glue glue{ e, &self, false, {}, {}, {} };
        ex::update(self, s, Context(), glue);
        if (!glue.gone)
            store(self, e);
    }
    StoreStatic(s);
}

void Explosion_LateUpdate(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ex::ExplosionEntity self;
    load(self, e);
    const ex::ExplosionStatic s = LoadStatic();
    Glue glue{ e, &self, false, {}, {}, {} };
    ex::late_update(self, s, glue);
    if (!glue.gone)
        store(self, e);
}

void Explosion_StaticUpdate(void)
{
    ex::ExplosionStatic s = LoadStatic();
    ex::static_update(s);
    StoreStatic(s);
}

void Explosion_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ex::ExplosionEntity self;
    load(self, e);
    Glue glue{ e, &self, false, {}, {}, {} };
    ex::draw(self, glue);
}

void Explosion_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ex::ExplosionEntity self;
    load(self, e);
    const ex::ExplosionStatic s = LoadStatic();
    Glue glue{ e, &self, false, {}, {}, {} };
    ex::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), s, Context(), glue);
    store(self, e);
}

/** The engine side of the stage load: the sprites, sounds and the hurting hitbox. */
struct LoadGlue {
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    ex::Hitbox hitbox(std::uint16_t frames)
    {
        Animator a;
        std::memset(&a, 0, sizeof(a));
        RSDK.SetSpriteAnimation(frames, 2, &a, true, 0);
        const Hitbox *h = RSDK.GetHitbox(&a, 0);
        return h ? ex::Hitbox{ h->left, h->top, h->right, h->bottom } : ex::Hitbox{};
    }
};

void Explosion_StageLoad(void)
{
    ex::ExplosionStatic s = LoadStatic();
    LoadGlue glue;
    ex::stage_load(s, Context(), glue);
    StoreStatic(s);
}

void Explosion_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Explosion->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x84);
    RSDK.SetEditableVar(VAR_UINT8, "drawGroup", id, offsetof(Entity, drawGroup));
    RSDK.SetEditableVar(VAR_INT16, "timer", id, 0xaa);
    RSDK.SetEditableVar(VAR_INT32, "parameter", id, 0xb4);
    RSDK.SetEditableVar(VAR_INT32, "aniID", id, 0xb8);
    RSDK.SetEditableVar(VAR_INT32, "soundID", id, 0xbc);
}

void Explosion_StaticLoad(void *object)
{
    // the static's initial values (the class id kept).
    ObjectExplosion *o = reinterpret_cast<ObjectExplosion *>(object);
    ex::ExplosionStatic s;
    ex::static_load(s);
    o->aniFrames    = s.frames;
    o->hitboxHurt   = { s.hitbox.left, s.hitbox.top, s.hitbox.right, s.hitbox.bottom };
    o->sfxExplosion = s.sfx_explosion;
    o->sfxDestroy   = s.sfx_destroy;
    o->soundTimer   = s.sound_timer;
    std::memcpy(o->chainOffsets, s.chain, sizeof(s.chain));
}

} // namespace

bool32 Player_FireHurt(uint8 *player, void *entity)
{
    struct HurtGlue {
        uint8 *player;
        void hurt(ex::ExplosionPlayer &p)
        {
            store(p, player);
            Player_Hurt(player, false);
            load(p, player);
        }
    } glue{ player };
    ex::ExplosionPlayer p;
    load(p, player);
    ex::ExplosionEntity e;
    std::memcpy(&e.x, reinterpret_cast<uint8 *>(entity) + s3k_layout::host(0x8), sizeof(e.x));
    const bool hurt = ex::fire_hurt(p, e, glue);
    store(p, player);
    return hurt ? 1 : 0;
}

void Explosion_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Explosion), "Explosion", sizeof(EntityExplosion), sizeof(ObjectExplosion),
                        Explosion_Update, Explosion_LateUpdate, Explosion_StaticUpdate, Explosion_Draw, Explosion_Create,
                        Explosion_StageLoad, nullptr, nullptr, Explosion_Serialize, Explosion_StaticLoad);
}

} // namespace s3k
