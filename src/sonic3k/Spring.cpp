// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "spring.hpp"

namespace s3k {

ObjectSpring *Spring = nullptr;

namespace {

namespace sp = s3k_spring;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kSpringAnimator = 0x88 + 8 - offsetof(Animator, frameID);

Animator *SpringAnimator(uint8 *e) { return reinterpret_cast<Animator *>(e + kSpringAnimator); }

sp::SpringContext Context()
{
    sp::SpringContext c;
    c.in_editor = SceneInfo->inEditor == 1;
    if (Zone) {
        c.draw_group_low  = Zone->drawGroups[2];
        c.draw_group_high = Zone->drawGroups[3];
    }
    c.floor_mode  = 0;
    c.tile_mode   = 1;
    c.sfx_spring  = Spring->sfxSpring;
    c.screen_wrap = false; // a ScreenWrap in Competition
    return c;
}

/** The engine side of the core: the players, loaded as the loop reaches them; the checks run on the entities, so
 * the player is stored before and loaded after, the spring's animator on the entity's. */
struct SpringGlue {
    uint8 *self;
    sp::SpringEntity *spring;
    std::deque<std::pair<uint8 *, sp::SpringPlayer>> players;

    uint8 *entity_of(const sp::SpringPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    template <class F> auto on_entity(sp::SpringPlayer &p, F f)
    {
        uint8 *e = entity_of(p);
        store(p, e);
        auto r = f(e);
        load(p, e);
        return r;
    }
    void set_animation(std::uint16_t frames, std::uint16_t anim)
    {
        store(*spring, self);
        RSDK.SetSpriteAnimation(frames, anim, SpringAnimator(self), true, 0);
        load(*spring, self);
    }
    void process_animation(sp::SpringEntity &e)
    {
        store(e, self);
        RSDK.ProcessAnimation(SpringAnimator(self));
        load(e, self);
    }
    void set_player_animation(sp::SpringPlayer &p, std::uint16_t frames, std::uint16_t anim)
    {
        on_entity(p, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kPlayerAnimator), true, 0);
            return 0;
        });
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            players.emplace_back(e, sp::SpringPlayer());
            load(players.back().second, e);
            f(players.back().second);
            store(players.back().second, e);
        }
    }
    Hitbox box(const sp::Hitbox &h) { return { h.left, h.top, h.right, h.bottom }; }
    int check_box(sp::SpringPlayer &p, const sp::Hitbox &h)
    {
        Hitbox b = box(h);
        return on_entity(p, [&](uint8 *e) { return static_cast<int>(Player_CheckCollisionBox(e, self, &b)); });
    }
    bool check_platform(sp::SpringPlayer &p, const sp::Hitbox &h)
    {
        Hitbox b = box(h);
        return on_entity(p, [&](uint8 *e) { return Player_CheckCollisionPlatform(e, self, &b) != 0; });
    }
    bool check_touch(sp::SpringPlayer &p, const sp::Hitbox &h)
    {
        Hitbox b = box(h);
        return on_entity(p, [&](uint8 *e) { return Player_CheckCollisionTouch(e, self, &b) != 0; });
    }
};

void Spring_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sp::SpringEntity self;
    load(self, e);
    SpringGlue glue{ e, &self, {} };
    sp::update(self, Context(), glue);
    store(self, e);
}

void Spring_LateUpdate(void) {}

void Spring_StaticUpdate(void) {}

void Spring_Draw(void)
{
    // the animator at the position.
    RSDK.DrawSprite(SpringAnimator(reinterpret_cast<uint8 *>(SceneInfo->entity)), nullptr, false);
}

void Spring_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sp::SpringEntity self;
    load(self, e);
    SpringGlue glue{ e, &self, {} };
    sp::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), Spring->aniFrames, Context(),
               glue);
    store(self, e);
}

void Spring_StageLoad(void)
{
    Spring->aniFrames = RSDK.LoadSpriteAnimation("3K_Global/Springs.bin", SCOPE_STAGE);
    Spring->sfxSpring = RSDK.GetSfx("Global/Spring3.wav");
}

void Spring_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Spring->classID);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x70);
    RSDK.SetEditableVar(VAR_INT32, "flipFlag", id, 0x74);
    RSDK.SetEditableVar(VAR_BOOL, "onGround", id, offsetof(EntitySpring, onGround));
    RSDK.SetEditableVar(VAR_UINT8, "planeFilter", id, 0x78);
    RSDK.SetEditableVar(VAR_BOOL, "twirl", id, 0x7c);
    RSDK.SetEditableVar(VAR_UINT8, "swap", id, 0x80);
    RSDK.SetEditableVar(VAR_BOOL, "passThrough", id, 0xb0);
    RSDK.SetEditableVar(VAR_INT16, "velOverride", id, 0xb4);
}

} // namespace

void Spring_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Spring), "Spring", sizeof(EntitySpring), sizeof(ObjectSpring),
                        Spring_Update, Spring_LateUpdate, Spring_StaticUpdate, Spring_Draw, Spring_Create,
                        Spring_StageLoad, nullptr, nullptr, Spring_Serialize, nullptr);
}

} // namespace s3k
