// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "tulippon.hpp"

namespace s3k {

ObjectTulippon *Tulippon = nullptr;

namespace {

namespace tu = s3k_tulippon;
using s3k_layout::load;
using s3k_layout::store;

tu::TulipponStatic tulipponStatic;

Animator *AnimatorOf(uint8 *e) { return reinterpret_cast<Animator *>(e + 0x80 - offsetof(Animator, frameID)); }

tu::TulipponStatic &Static()
{
    tulipponStatic.class_id = Tulippon ? Tulippon->classID : 0;
    return tulipponStatic;
}

tu::TulipponContext Context()
{
    tu::TulipponContext c;
    if (Zone)
        c.zone_25e = Zone->drawGroups[2];
    return c;
}

struct PlayerRef {
    uint8 *raw;
};

/** The engine side of the core: the Tulippon is stored before and loaded after each engine call on it, while it is
 * still a Tulippon (a break resets it). A ball it makes is loaded, changed and stored at the end. */
struct Glue {
    uint8 *self;
    tu::TulipponEntity *core;
    uint8 *ballRaw = nullptr;
    tu::TulipponEntity ball {};

    ~Glue()
    {
        if (ballRaw)
            store(ball, ballRaw);
    }
    bool alive() const { return Tulippon && reinterpret_cast<Entity *>(self)->classID == Tulippon->classID; }
    template <class F> auto on_self(F f)
    {
        if (alive())
            store(*core, self);
        auto r = f();
        if (alive())
            load(*core, self);
        return r;
    }
    void set_animation(tu::TulipponEntity &, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] {
            RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self), force, frame);
            return 0;
        });
    }
    void process_animation(tu::TulipponEntity &)
    {
        on_self([&] {
            RSDK.ProcessAnimation(AnimatorOf(self));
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
    int badnik_touch(PlayerRef &p, tu::TulipponEntity &, const tu::Hitbox &h)
    {
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return on_self([&] { return Player_CheckBadnikTouch(p.raw, self, &box) ? 1 : 0; });
    }
    void badnik_break(PlayerRef &p, tu::TulipponEntity &, std::int32_t destroy)
    {
        on_self([&] { return Player_CheckBadnikBreak(p.raw, self, destroy); });
    }
    int player_touch(PlayerRef &p, tu::TulipponEntity &, const tu::Hitbox &h)
    {
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return on_self([&] { return Player_CheckCollisionTouch(p.raw, self, &box) ? 1 : 0; });
    }
    void projectile_hurt(PlayerRef &p, tu::TulipponEntity &)
    {
        on_self([&] { return Player_ProjectileHurt(p.raw, self); });
    }
    int on_screen(const tu::TulipponEntity &)
    {
        return on_self([&] { return RSDK.CheckOnScreen(self, nullptr) ? 1 : 0; });
    }
    tu::TulipponEntity &create_ball(std::uint16_t cls, std::int32_t x, std::int32_t y)
    {
        if (ballRaw)
            store(ball, ballRaw);
        ballRaw = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(1), x, y));
        load(ball, ballRaw);
        return ball;
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void reset(tu::TulipponEntity &) { RSDK.ResetEntity(self, TYPE_BLANK, nullptr); }
    void draw_sprite(const tu::TulipponEntity &) { RSDK.DrawSprite(AnimatorOf(self), nullptr, false); }
    void run_state(std::uint64_t) {}
};

void Tulippon_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    tu::TulipponEntity self;
    load(self, e);
    {
        Glue glue{ e, &self, nullptr, {} };
        tu::update(self, Static(), Context(), glue);
        if (glue.alive())
            store(self, e);
    }
}

void Tulippon_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    tu::TulipponEntity self;
    load(self, e);
    Glue glue{ e, &self, nullptr, {} };
    tu::draw(self, glue);
}

void Tulippon_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    tu::TulipponEntity self;
    load(self, e);
    Glue glue{ e, &self, nullptr, {} };
    tu::create(self, data != nullptr, Static(), Context(), glue);
    store(self, e);
}

struct LoadGlue {
    std::uint16_t load_zone_frames(const char *) { return RSDK.LoadSpriteAnimation("3K_AIZ/Tulippon.bin", SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    void debug_add(std::uint16_t) {}
    void badnik_class(std::uint16_t, int, int, int) {}
};

void Tulippon_StageLoad(void)
{
    LoadGlue glue;
    tu::stage_load(Static(), glue);
}

void Tulippon_Serialize(void) {}

void Tulippon_StaticLoad(void *) { tu::static_init(tulipponStatic); }

} // namespace

void Tulippon_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Tulippon), "Tulippon", sizeof(EntityTulippon), sizeof(ObjectTulippon),
                        Tulippon_Update, nullptr, nullptr, Tulippon_Draw, Tulippon_Create, Tulippon_StageLoad, nullptr, nullptr,
                        Tulippon_Serialize, Tulippon_StaticLoad);
}

} // namespace s3k
