// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "aiz_rock_pile.hpp"
#include "debris.hpp"

namespace s3k {

ObjectAIZRockPile *AIZRockPile = nullptr;

namespace {

namespace rp = s3k_rock_pile;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kPileAnimator   = 0x98 + 8 - offsetof(Animator, frameID);
constexpr std::size_t kPieceAnimator  = 0x70 + 8 - offsetof(Animator, frameID);
constexpr std::size_t kShieldAnimation = 0x94;

Animator *PileAnimator(uint8 *e) { return reinterpret_cast<Animator *>(e + kPileAnimator); }

rp::RockPileContext Context()
{
    rp::RockPileContext c;
    c.in_editor = SceneInfo->inEditor == 1;
    if (Zone) {
        c.draw_group   = Zone->drawGroups[2];
        c.debris_group = Zone->drawGroups[3];
    }
    c.act        = Zone ? Zone->act : 0;
    c.ani_frames = AIZRockPile->aniFrames;
    c.sfx_break  = AIZRockPile->sfxBreak;
    c.sfx_push   = AIZRockPile->sfxPush;
    return c;
}

/** The engine side of the core: the players loaded as the loop reaches them (the box check runs on the entity);
 * the pieces written to their Debris entities once all are made, before the pile is reset. */
struct Glue {
    uint8 *self;
    Hitbox *hitbox;
    std::deque<std::pair<uint8 *, rp::RockPlayer>> players;
    std::deque<std::pair<uint8 *, rp::Piece>> pieces;
    bool broke = false;

    uint8 *entity_of(const rp::RockPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    template <class F> auto on_entity(rp::RockPlayer &p, F f)
    {
        uint8 *e = entity_of(p);
        store(p, e);
        auto r = f(e);
        load(p, e);
        return r;
    }
    void set_animation(std::uint16_t frames, std::uint16_t anim, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, anim, PileAnimator(self), true, frame);
    }
    void set_player_animation(rp::RockPlayer &p, std::uint16_t frames, std::uint16_t anim)
    {
        on_entity(p, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kPlayerAnimator), false, 0);
            return 0;
        });
    }
    rp::Piece &create_debris(std::int32_t x, std::int32_t y)
    {
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(Debris->classID, reinterpret_cast<void *>(2), x, y));
        pieces.emplace_back(e, rp::Piece());
        return pieces.back().second;
    }
    void set_debris_animation(rp::Piece &piece, std::uint16_t frames, std::uint16_t anim)
    {
        for (auto &k : pieces)
            if (&k.second == &piece)
                RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(k.first + kPieceAnimator), true, 0);
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void reset_self()
    {
        for (auto &k : pieces) {
            s3k_debris::DebrisEntity d;
            load(d, k.first);
            d.vel_x          = k.second.vel_x;
            d.vel_y          = k.second.vel_y;
            d.draw_group     = k.second.draw_group;
            d.update_range_x = k.second.update_range_x;
            d.update_range_y = k.second.update_range_y;
            d.gravity        = k.second.gravity;
            store(d, k.first);
        }
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        broke = true;
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            players.emplace_back(e, rp::RockPlayer());
            load(players.back().second, e);
            const bool go_on = f(players.back().second);
            store(players.back().second, e);
            if (!go_on) {
                RSDK.BreakForeachLoop();
                return;
            }
        }
    }
    int check_box(rp::RockPlayer &p)
    {
        return on_entity(p, [&](uint8 *e) { return static_cast<int>(Player_CheckCollisionBox(e, self, hitbox)); });
    }
    int shield_animation(rp::RockPlayer &p)
    {
        uint8 *e = entity_of(p);
        const uint16 slot = static_cast<uint16>(RSDK.GetEntitySlot(e) + 1);
        const uint8 *shield = reinterpret_cast<const uint8 *>(RSDK.GetEntity(slot));
        uint16 anim = 0;
        std::memcpy(&anim, shield + kShieldAnimation, sizeof(anim));
        return anim;
    }
    bool super_hammer(std::int32_t &, std::int32_t &) { return false; } // no SuperHammer class
};

void AIZRockPile_Update(void)
{
    // The core's position is the entity's, written back before the pile is reset.
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    rp::RockPileEntity self;
    load(self, e);
    Glue glue{ e, RSDK.GetHitbox(PileAnimator(e), 1), {}, {} };
    rp::update(self, Context(), glue);
    if (!glue.broke)
        store(self, e);
}

void AIZRockPile_LateUpdate(void) {}

void AIZRockPile_StaticUpdate(void) {}

void AIZRockPile_Draw(void)
{
    // the animator at the position.
    RSDK.DrawSprite(PileAnimator(reinterpret_cast<uint8 *>(SceneInfo->entity)), nullptr, false);
}

void AIZRockPile_Create(void *data)
{
    (void)data;
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    rp::RockPileEntity self;
    load(self, e);
    Glue glue{ e, nullptr, {}, {} };
    rp::create(self, Context(), glue);
    store(self, e);
}

void AIZRockPile_StageLoad(void)
{
    AIZRockPile->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/Platform.bin", SCOPE_STAGE);
    AIZRockPile->sfxBreak  = RSDK.GetSfx("Stage/LedgeBreak3.wav");
    AIZRockPile->sfxPush   = RSDK.GetSfx("Stage/Push.wav");
}

void AIZRockPile_Serialize(void)
{
    const uint8 id = static_cast<uint8>(AIZRockPile->classID);
    RSDK.SetEditableVar(VAR_INT32, "size", id, 0x6c);
    RSDK.SetEditableVar(VAR_BOOL, "smashTop", id, 0x60);
    RSDK.SetEditableVar(VAR_INT32, "pushable", id, 0x64);
    RSDK.SetEditableVar(VAR_BOOL, "smashSides", id, 0x68);
    RSDK.SetEditableVar(VAR_BOOL, "onlyKnux", id, 0x70);
    RSDK.SetEditableVar(VAR_BOOL, "onlyMighty", id, 0x74);
}

} // namespace

void AIZRockPile_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&AIZRockPile), "AIZRockPile", sizeof(EntityAIZRockPile),
                        sizeof(ObjectAIZRockPile), AIZRockPile_Update, AIZRockPile_LateUpdate,
                        AIZRockPile_StaticUpdate, AIZRockPile_Draw, AIZRockPile_Create, AIZRockPile_StageLoad,
                        nullptr, nullptr, AIZRockPile_Serialize, nullptr);
}

} // namespace s3k
