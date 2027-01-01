// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "debris.hpp"
#include "fire_breath.hpp"
#include "meramora.hpp"

namespace s3k {

ObjectMeramora *Meramora = nullptr;

namespace {

namespace mm = s3k_meramora;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }
Animator *Part(uint8 *e, int i) { return AnimatorAt(e, 0x148 + 0x20 * i); }

// The generated adapters skip the parts' arrays.
void Load(mm::MeramoraEntity &s, const uint8 *e)
{
    load(s, e);
    std::memcpy(s.part, e + 0x7c, sizeof(s.part));
    std::memcpy(s.vel, e + 0xbc, sizeof(s.vel));
    std::memcpy(s.part_direction, e + 0xfc, sizeof(s.part_direction));
    std::memcpy(s.angle, e + 0x11c, sizeof(s.angle));
}
void Store(const mm::MeramoraEntity &s, uint8 *e)
{
    store(s, e);
    std::memcpy(e + 0x7c, s.part, sizeof(s.part));
    std::memcpy(e + 0xbc, s.vel, sizeof(s.vel));
    std::memcpy(e + 0xfc, s.part_direction, sizeof(s.part_direction));
    std::memcpy(e + 0x11c, s.angle, sizeof(s.angle));
}

/** The engine side of the core: the Meramora is stored before and loaded after each engine call that reads it. */
struct Glue {
    uint8 *self;
    mm::MeramoraEntity &core;
    bool gone = false;

    template <class F> auto on_self(F f)
    {
        Store(core, self);
        auto r = f();
        Load(core, self);
        return r;
    }
    void set_animation(mm::MeramoraEntity &, int part, int animation, int frame)
    {
        RSDK.SetSpriteAnimation(Meramora->aniFrames, static_cast<uint16>(animation), Part(self, part), true, frame);
    }
    void extra_animator(mm::MeramoraEntity &, int i, int frame, int timer)
    {
        Animator *a = Part(self, mm::kParts + i);
        a->frameID  = frame;
        a->timer    = static_cast<int16>(timer);
    }
    void process_animation(mm::MeramoraEntity &, int part) { RSDK.ProcessAnimation(Part(self, part)); }
    void restart_animation(mm::MeramoraEntity &, int part)
    {
        Part(self, part)->frameID = 0;
        Part(self, part)->timer   = 0;
    }
    int sin1024(std::int32_t angle) { return RSDK.Sin1024(angle); }

    template <class F> void for_each_player(F f)
    {
        void *entityPtr = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *player = reinterpret_cast<uint8 *>(entityPtr);
            if (!f(player)) {
                RSDK.BreakForeachLoop();
                return;
            }
        }
    }
    static Hitbox BoxOf(const mm::Box &h) { return Hitbox{ h.left, h.top, h.right, h.bottom }; }
    bool badnik_touch(uint8 *player, mm::MeramoraEntity &, const mm::Box &h)
    {
        Hitbox box = BoxOf(h);
        return on_self([&] { return Player_CheckBadnikTouch(player, self, &box) != 0; });
    }
    bool badnik_break(uint8 *player, mm::MeramoraEntity &)
    {
        return on_self([&] { return Player_CheckBadnikBreak(player, self, 0) != 0; });
    }
    bool touch(uint8 *player, mm::MeramoraEntity &, const mm::Box &h)
    {
        Hitbox box = BoxOf(h);
        return on_self([&] { return Player_CheckCollisionTouch(player, self, &box) != 0; });
    }
    void hit(uint8 *player, mm::MeramoraEntity &e) { Player_CheckHit(player, e.x); }
    void create_piece(mm::MeramoraEntity &, int part, std::int32_t x, std::int32_t y, uint8 direction)
    {
        if (!Debris)
            return;
        uint8 *made = reinterpret_cast<uint8 *>(RSDK.CreateEntity(Debris->classID, reinterpret_cast<void *>(2), x, y));
        *AnimatorAt(made, 0x70) = *Part(self, part);
        s3k_fire_breath::Piece speed; // the static's speeds, mirrored facing left
        speed.direction = direction;
        s3k_fire_breath::debris_speed(speed, static_cast<uint8>(part - 1), s3k_fire_breath::kDebrisSpeeds);
        reinterpret_cast<Entity *>(made)->direction = direction;
        s3k_debris::DebrisEntity d;
        load(d, made);
        d.vel_x          = speed.vel_x;
        d.vel_y          = speed.vel_y;
        d.gravity        = 0x3800;
        d.update_range_x = 0x400000;
        d.update_range_y = 0x400000;
        d.blink          = 1;
        if (Zone)
            d.draw_group = Zone->drawGroups[2];
        store(d, made);
    }
    void reset(mm::MeramoraEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        reinterpret_cast<Entity *>(self)->active = ACTIVE_DISABLED;
        gone                                     = true;
    }

    bool on_screen(mm::MeramoraEntity &)
    {
        return on_self([&] { return RSDK.CheckOnScreen(self, nullptr) != 0; });
    }
    bool start_on_screen(mm::MeramoraEntity &e)
    {
        Vector2 at{ e.start_x, e.start_y }, range{ e.update_range_x, e.update_range_y };
        return RSDK.CheckPosOnScreen(&at, &range);
    }
    void draw(mm::MeramoraEntity &e, int part, std::int32_t x, std::int32_t y)
    {
        reinterpret_cast<Entity *>(self)->direction = e.direction;
        Vector2 at{ x, y };
        RSDK.DrawSprite(Part(self, part), &at, false);
    }
};

template <class F> void OnSelf(F f)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    mm::MeramoraEntity core;
    Load(core, e);
    Glue glue{ e, core };
    f(core, glue);
    if (!glue.gone)
        Store(core, e);
}

void Meramora_Update(void)
{
    OnSelf([](auto &e, auto &g) { mm::update(e, g); });
}
void Meramora_Draw(void)
{
    OnSelf([](auto &e, auto &g) { mm::draw(e, g); });
}
void Meramora_Create(void *)
{
    mm::MeramoraContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    if (Zone)
        c.draw_group = Zone->drawGroups[3];
    OnSelf([&](auto &e, auto &g) { mm::create(e, c, g); });
}
void Meramora_StageLoad(void) { Meramora->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/Meramora.bin", SCOPE_STAGE); }
void Meramora_Serialize(void)
{
    RSDK.SetEditableVar(VAR_UINT8, "direction", static_cast<uint8>(Meramora->classID), offsetof(Entity, direction));
}

} // namespace

void Meramora_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Meramora), "Meramora", sizeof(EntityMeramora), sizeof(ObjectMeramora),
                        Meramora_Update, nullptr, nullptr, Meramora_Draw, Meramora_Create, Meramora_StageLoad, nullptr, nullptr,
                        Meramora_Serialize, nullptr);
}

} // namespace s3k
