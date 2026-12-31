// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"
#include "RawGlue.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "animals.hpp"
#include "score_bonus.hpp"

namespace s3k {

ObjectAnimals *Animals       = nullptr;
ObjectScoreBonus *ScoreBonus = nullptr;

namespace {

namespace an = s3k_animals;
namespace sb = s3k_score_bonus;
using s3k_layout::host;
using s3k_layout::load;
using s3k_layout::store;

// The original static (class id, frames, the Platform and Bridge flags and the four tables of twelve types).
an::AnimalsStatic animalsStatic;
std::uint16_t scoreBonusFrames = 0;

Animator *AnimatorAt(uint8 *e, std::size_t frame) { return reinterpret_cast<Animator *>(e + frame - offsetof(Animator, frameID)); }

void LoadAnimal(an::AnimalEntity &a, const uint8 *e)
{
    load(a, e);
    std::memcpy(&a.hitbox, e + host(0xa0), sizeof(a.hitbox));
}

void StoreAnimal(const an::AnimalEntity &a, uint8 *e)
{
    store(a, e);
    std::memcpy(e + host(0xa0), &a.hitbox, sizeof(a.hitbox));
}

an::AnimalsStatic &Static()
{
    const std::uint16_t id = Animals ? Animals->classID : 0;
    animalsStatic.head[0]  = static_cast<std::uint8_t>(id);
    animalsStatic.head[1]  = static_cast<std::uint8_t>(id >> 8);
    return animalsStatic;
}

an::AnimalsContext Context()
{
    an::AnimalsContext c;
    c.floor_mode = 0;
    if (Zone) {
        c.zone_25e         = Zone->drawGroups[2];
        c.zone_25f         = Zone->drawGroups[3];
        c.collision_layers = Zone->fgLayers;
    }
    return c;
}

struct P1 {
    std::int32_t x, y;
};

/** The engine side of the animal: the core's entity is stored before and loaded after each engine call on it. */
struct Glue {
    uint8 *self;
    an::AnimalEntity *core;
    bool gone = false;
    P1 p1{};

    template <class F> auto on_self(F f)
    {
        StoreAnimal(*core, self);
        auto r = f();
        LoadAnimal(*core, self);
        return r;
    }
    void set_animation(an::AnimalEntity &, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] {
            RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(self, 0x88), force, frame);
            return 0;
        });
    }
    void process_animation(an::AnimalEntity &)
    {
        on_self([&] {
            RSDK.ProcessAnimation(AnimatorAt(self, 0x88));
            return 0;
        });
    }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.RandSeeded(lo, hi, &Zone->randSeed); }
    const P1 *player1()
    {
        const Entity *p = reinterpret_cast<const Entity *>(RSDK.GetEntity(0));
        p1              = { p->position.x, p->position.y };
        return &p1;
    }
    int player1_draw_group() { return reinterpret_cast<const Entity *>(RSDK.GetEntity(0))->drawGroup; }
    void entity_position(std::uint16_t slot, std::int32_t &x, std::int32_t &y)
    {
        const Entity *p = reinterpret_cast<const Entity *>(RSDK.GetEntity(slot));
        x = p->position.x, y = p->position.y;
    }
    std::int32_t sin512(std::int32_t angle) { return RSDK.Sin512(angle); }
    int tile(an::AnimalEntity &, std::uint8_t layers, std::uint8_t mode, std::uint8_t plane, std::int32_t xo, std::int32_t yo,
             bool set_pos)
    {
        return on_self([&] { return RSDK.ObjectTileCollision(self, layers, mode, plane, xo, yo, set_pos) ? 1 : 0; });
    }
    // The Platforms are not asked: the stage load leaves their check off.
    template <class F> void for_each_platform(F) {}
    const uint8 *bridge = nullptr; // the one f looks at
    template <class F> void for_each_bridge(F f)
    {
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(RawStatics[s3k_raw::kBridge]->classID, &entityPtr)) {
            bridge = static_cast<const uint8 *>(entityPtr);
            const s3k_raw::Ent b{ static_cast<uint8 *>(entityPtr) };
            an::AnimalBridge view;
            view.y      = b.i32(0xc);
            view.center = b.i32(0x70);
            view.depth  = b.i32(0x78);
            view.start  = b.i32(0x88);
            view.end    = b.i32(0x8c);
            if (f(view)) {
                RSDK.BreakForeachLoop();
                return;
            }
        }
    }
    an::Hitbox platform_hitbox(const an::AnimalPlatform &) { return {}; }
    int platform_box(an::AnimalPlatform &, const an::Hitbox &, an::AnimalEntity &) { return 0; }
    bool platform_touch(an::AnimalPlatform &, an::AnimalEntity &) { return false; }
    int bridge_touch(const an::AnimalBridge &, const an::Hitbox &h, an::AnimalEntity &a)
    {
        Hitbox box{ h.left, h.top, h.right, h.bottom }, own;
        std::memcpy(&own, &a.hitbox, sizeof(own));
        return on_self([&] { return RSDK.CheckObjectCollisionTouchBox(const_cast<uint8 *>(bridge), &box, self, &own) ? 1 : 0; });
    }
    void layer_scroll(std::uint16_t, int, std::int32_t) {}
    bool on_screen(const an::AnimalEntity &)
    {
        return on_self([&] { return RSDK.CheckOnScreen(self, nullptr) != 0; });
    }
    void reset(an::AnimalEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        gone = true;
    }
    void draw_sprite(const an::AnimalEntity &, std::uint8_t direction)
    {
        Entity *e            = reinterpret_cast<Entity *>(self);
        const uint8 previous = e->direction;
        e->direction         = direction;
        RSDK.DrawSprite(AnimatorAt(self, 0x88), nullptr, false);
        e->direction = previous;
    }
    void run_state(std::uint64_t) {} // a state of another object's: none in AIZ
};

void Animals_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    an::AnimalEntity self;
    LoadAnimal(self, e);
    Glue glue{ e, &self };
    an::update(self, Static(), Context(), glue);
    if (!glue.gone)
        StoreAnimal(self, e);
}

void Animals_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    an::AnimalEntity self;
    LoadAnimal(self, e);
    Glue glue{ e, &self };
    an::draw(self, Context(), glue);
}

void Animals_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    an::AnimalEntity self;
    LoadAnimal(self, e);
    Glue glue{ e, &self };
    // The data points at the type + 1 (Player_CheckBadnikBreak's animal).
    an::create(self, static_cast<const std::int32_t *>(data), Static(), Context(), glue);
    StoreAnimal(self, e);
}

struct LoadGlue {
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    bool has_platforms() { return false; } // the Platform static
    bool has_bridges() { return RawStatics[s3k_raw::kBridge] != nullptr; }   // the Bridge static
    void editable(int, const char *name, std::uint8_t id, int offset) { RSDK.SetEditableVar(VAR_ENUM, name, id, offset); }
};

void Animals_StageLoad(void)
{
    LoadGlue glue;
    an::stage_load(Static(), glue);
}

void Animals_Serialize(void)
{
    LoadGlue glue;
    an::serialize(Static(), glue);
}

void Animals_StaticLoad(void *) { an::static_init(animalsStatic); }

// ScoreBonus.
sb::ScoreBonusContext BonusContext()
{
    sb::ScoreBonusContext c;
    c.in_editor = SceneInfo->inEditor;
    if (Zone)
        c.zone_25e = Zone->drawGroups[2];
    c.mode_3510  = 0;
    c.ring_style = 4;
    return c;
}

struct BonusGlue {
    uint8 *self;
    bool gone = false;
    void set_animation(sb::ScoreBonusEntity &, std::uint16_t anim, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(scoreBonusFrames, anim, AnimatorAt(self, 0x70), force, frame);
    }
    void reset(sb::ScoreBonusEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        gone = true;
    }
};

void ScoreBonus_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sb::ScoreBonusEntity self;
    load(self, e);
    BonusGlue glue{ e };
    sb::update(self, BonusContext(), glue);
    if (!glue.gone)
        store(self, e);
}

void ScoreBonus_Draw(void) { RSDK.DrawSprite(AnimatorAt(reinterpret_cast<uint8 *>(SceneInfo->entity), 0x70), nullptr, false); }

void ScoreBonus_Create(void *)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sb::ScoreBonusEntity self;
    load(self, e);
    BonusGlue glue{ e };
    sb::create(self, BonusContext(), glue);
    store(self, e);
}

void ScoreBonus_StageLoad(void)
{
    if (const char *path = sb::sprites(4))
        scoreBonusFrames = RSDK.LoadSpriteAnimation(path, SCOPE_STAGE);
}

void ScoreBonus_StaticLoad(void *) { scoreBonusFrames = 0; } // the static cleared

} // namespace

uint8 *Animals_StaticFields() { return reinterpret_cast<uint8 *>(&Static()); }

void Animals_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Animals), "Animals", sizeof(EntityAnimals), sizeof(ObjectAnimals), Animals_Update,
                        nullptr, nullptr, Animals_Draw, Animals_Create, Animals_StageLoad, nullptr, nullptr, Animals_Serialize,
                        Animals_StaticLoad);
    RSDK.RegisterObject(reinterpret_cast<void **>(&ScoreBonus), "ScoreBonus", sizeof(EntityScoreBonus), sizeof(ObjectScoreBonus),
                        ScoreBonus_Update, nullptr, nullptr, ScoreBonus_Draw, ScoreBonus_Create, ScoreBonus_StageLoad, nullptr,
                        nullptr, nullptr, ScoreBonus_StaticLoad);
}

} // namespace s3k
