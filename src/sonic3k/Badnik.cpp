// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "player_badnik_break.hpp"
#include "player_boss_hit.hpp"
#include "player_projectile.hpp"

namespace s3k {

namespace {

namespace bd = s3k_player_badnik;
using s3k_layout::host;

template <class T> void Get(T &v, const uint8 *e, std::size_t off) { std::memcpy(&v, e + host(off), sizeof(v)); }
template <class T> void Put(const T &v, uint8 *e, std::size_t off) { std::memcpy(e + host(off), &v, sizeof(v)); }

void LoadBody(s3k_object_collision::ObjectEntity &b, const uint8 *e)
{
    Get(b.x, e, 0x8);
    Get(b.y, e, 0xc);
    Get(b.vx, e, 0x18);
    Get(b.vy, e, 0x1c);
    Get(b.angle, e, 0x28);
    Get(b.ground_vel, e, 0x34);
    Get(b.tile_collisions, e, 0x48);
    Get(b.on_ground, e, 0x50);
    Get(b.direction, e, 0x56);
    Get(b.collision_mode, e, 0x5a);
}

void LoadEntity(bd::Entity &b, const uint8 *e)
{
    LoadBody(b.body, e);
    b.class_id = reinterpret_cast<const Entity *>(e)->classID;
    Get(b.field_54, e, 0x54);
    Get(b.state_60, e, 0x60);
    Get(b.state_68, e, 0x68);
}

Animator *PlayerAnimator(uint8 *player) { return reinterpret_cast<Animator *>(player + kPlayerAnimator); }

void LoadPlayer(bd::Player &p, uint8 *e)
{
    LoadEntity(p.e, e);
    p.animation = static_cast<std::uint16_t>(PlayerAnimator(e)->animationID);
    Get(p.player_id, e, 0x196);
    std::memcpy(&p.hitbox_override, e + 0x198, sizeof(p.hitbox_override));
    Get(p.character_id, e, 0x1a8);
    Get(p.halve_insta, e, 0x1e8);
    Get(p.hyper, e, 0x3a4);
    Get(p.is_ghost, e, 0x304);
}

void LoadBreakPlayer(bd::BreakPlayer &p, uint8 *e)
{
    Get(p.x, e, 0x8);
    Get(p.y, e, 0xc);
    Get(p.vx, e, 0x18);
    Get(p.vy, e, 0x1c);
    Get(p.score, e, 0xd8);
    Get(p.next_life_score, e, 0xe0);
    Get(p.state, e, 0xf0);
    p.animation = static_cast<std::uint16_t>(PlayerAnimator(e)->animationID);
    Get(p.character_id, e, 0x1a8);
    Get(p.invincible_timer, e, 0x1c4);
    Get(p.blink_timer, e, 0x1cc);
    Get(p.sidekick, e, 0x20c);
    Get(p.combo, e, 0x210);
    Get(p.field_368, e, 0x368);
    Get(p.stat_390, e, 0x390);
    Get(p.stat_394, e, 0x394);
    Get(p.stat_398, e, 0x398);
    Get(p.hyper, e, 0x3a4);
}

/** What the break changes of a player: its speeds, score, next-life score, combo and counts. */
void StoreBreakPlayer(const bd::BreakPlayer &p, uint8 *e)
{
    Put(p.vx, e, 0x18);
    Put(p.vy, e, 0x1c);
    Put(p.score, e, 0xd8);
    Put(p.next_life_score, e, 0xe0);
    Put(p.combo, e, 0x210);
    Put(p.stat_390, e, 0x390);
    Put(p.stat_394, e, 0x394);
    Put(p.stat_398, e, 0x398);
}

bd::Context TouchContext()
{
    bd::Context c;
    c.player_count = kPlayerCount;
    c.shield_class = Shield ? Shield->classID : 0;
    c.insta_hitbox = { -24, -24, 24, 24 };
    static bd::Hitbox zero;
    c.default_hitbox = &zero;
    return c;
}

/** The engine side of the touch: entities looked up are loaded once. */
struct TouchGlue {
    std::deque<std::pair<uint8 *, bd::Entity>> entities;
    const bd::Entity *player_e = nullptr;
    uint8 *player_raw          = nullptr;

    bd::Entity *entity(uint8 *e)
    {
        for (auto &k : entities)
            if (k.first == e)
                return &k.second;
        entities.emplace_back(e, bd::Entity());
        LoadEntity(entities.back().second, e);
        return &entities.back().second;
    }
    uint8 *raw(const bd::Entity &b)
    {
        if (&b == player_e)
            return player_raw;
        for (auto &k : entities)
            if (&k.second == &b)
                return k.first;
        return nullptr;
    }
    bool on_screen(const bd::Entity &b)
    {
        Vector2 pos   = { b.body.x, b.body.y };
        Vector2 range = { 0, 0 };
        return RSDK.CheckPosOnScreen(&pos, &range) != 0;
    }
    // The hammer and super flicky classes are not in the engine: their iterations find nothing.
    bool next(std::uint16_t, bd::Entity *&) { return false; }
    void break_loop() {}
    bd::Hitbox *get_hitbox(const bd::Entity &owner, std::uint8_t id)
    {
        uint8 *e = raw(owner);
        Hitbox *h = e ? RSDK.GetHitbox(PlayerAnimator(e), id) : nullptr;
        return reinterpret_cast<bd::Hitbox *>(h);
    }
    std::uint16_t entity_slot(const bd::Entity &b) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(raw(b))); }
    bd::Entity *get_entity(std::uint16_t slot) { return entity(reinterpret_cast<uint8 *>(RSDK.GetEntity(slot))); }
};
static_assert(sizeof(bd::Hitbox) == sizeof(Hitbox), "the hitboxes must match");

/** The engine side of the break, besides the touch's. */
struct BreakGlue : TouchGlue {
    std::deque<std::pair<uint8 *, bd::BreakPlayer>> players;
    std::deque<std::pair<uint8 *, bd::Spawn>> spawns;

    ~BreakGlue()
    {
        for (auto &k : spawns) {
            Put(k.second.draw_group, k.first, 0x57);
            std::memcpy(k.first + 0x70, &k.second.field_70, sizeof(k.second.field_70));
        }
        for (auto &k : players)
            StoreBreakPlayer(k.second, k.first);
    }
    bd::BreakPlayer &player(uint8 *e)
    {
        for (auto &k : players)
            if (k.first == e)
                return k.second;
        players.emplace_back(e, bd::BreakPlayer());
        LoadBreakPlayer(players.back().second, e);
        return players.back().second;
    }
    uint8 *raw_player(const bd::BreakPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.Rand(lo, hi); }
    bd::Spawn *create_entity(std::uint16_t cls, const void *data, std::int32_t x, std::int32_t y)
    {
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, const_cast<void *>(data), x, y));
        spawns.emplace_back(e, bd::Spawn());
        Get(spawns.back().second.draw_group, e, 0x57);
        std::memcpy(&spawns.back().second.field_70, e + 0x70, sizeof(spawns.back().second.field_70));
        return &spawns.back().second;
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    bd::BreakPlayer *leader() { return &player(reinterpret_cast<uint8 *>(RSDK.GetEntity(0))); }
    std::uint16_t find_class() { return RSDK.FindObject("Cyclone"); }
    std::deque<bd::Entity *> resets;
    void reset_entity(bd::Entity &b)
    {
        RSDK.ResetEntity(raw(b), TYPE_BLANK, nullptr);
        resets.push_back(&b);
    }
    bool has_achievement() { return false; }
    void achievement(std::int32_t) {}
    void give_life(bd::BreakPlayer &p)
    {
        uint8 *e = raw_player(p);
        StoreBreakPlayer(p, e);
        Ring_GiveLife(e);
        LoadBreakPlayer(p, e);
    }
    void hurt(bd::BreakPlayer &p, bool force_kill)
    {
        uint8 *e = raw_player(p);
        StoreBreakPlayer(p, e);
        Player_Hurt(e, force_kill);
        LoadBreakPlayer(p, e);
    }
};

/** The two kinds of the zone's animals: Hydrocity's, Marble Garden's and Carnival Night's are in the Animals' static (HCZ.cpp, MGZ.cpp, CNZ.cpp, ICZ.cpp, LBZ.cpp), Angel Island's here. */
const std::int32_t *ZoneAnimals()
{
    static const std::int32_t angelIsland[2] = { 0, 5 };
    const bool own = RSDK.CheckSceneFolder("3K_HCZ1") || RSDK.CheckSceneFolder("3K_HCZ2") || RSDK.CheckSceneFolder("3K_MGZ")
                     || RSDK.CheckSceneFolder("3K_CNZ") || RSDK.CheckSceneFolder("3K_ICZ1") || RSDK.CheckSceneFolder("3K_ICZ2")
                     || RSDK.CheckSceneFolder("3K_LBZ1") || RSDK.CheckSceneFolder("3K_LBZ2");
    return own && Animals ? reinterpret_cast<const std::int32_t *>(Animals_StaticFields() + 8) : angelIsland;
}

} // namespace

bool32 Object_CheckTouch(const void *self, const Hitbox *hitbox, const void *other, const Hitbox *otherHitbox)
{
    s3k_object_collision::ObjectEntity a, b;
    LoadBody(a, static_cast<const uint8 *>(self));
    LoadBody(b, static_cast<const uint8 *>(other));
    using Box = s3k_object_collision::Hitbox;
    return s3k_object_collision::check_touch(&a, reinterpret_cast<const Box *>(hitbox), &b, reinterpret_cast<const Box *>(otherHitbox));
}

bool32 Player_CheckBadnikTouch(uint8 *player, void *badnik, Hitbox *hitbox)
{
    TouchGlue glue;
    bd::Player p;
    LoadPlayer(p, player);
    glue.player_e   = &p.e; // the player's own entity, for its animator's hitboxes
    glue.player_raw = player;
    bd::Context c = TouchContext();
    bd::Entity *b = glue.entity(reinterpret_cast<uint8 *>(badnik));
    const bd::Hitbox *h = reinterpret_cast<const bd::Hitbox *>(hitbox);
    return bd::check_badnik_touch(p, *b, h, c, glue) ? 1 : 0;
}

bool32 Player_CheckBadnikBreak(uint8 *player, void *badnik, int32 destroy)
{
    BreakGlue glue;
    bd::BreakContext bc;
    bc.touch           = TouchContext();
    bc.animal_class    = Animals ? Animals->classID : 0;
    bc.animal_types    = ZoneAnimals();
    bc.explosion_class = Explosion ? Explosion->classID : 0;
    bc.sfx_explosion   = Explosion ? Explosion->sfxDestroy : 0;
    bc.sfx_hammer      = 0;
    bc.score_class     = ScoreBonus ? ScoreBonus->classID : 0;
    bc.draw_group      = Zone ? Zone->drawGroups[3] : 0;
    static std::int32_t flag352c = 0;
    bc.flag_352c = &flag352c;
    bd::BreakPlayer &p = glue.player(player);
    bd::Entity *b      = glue.entity(reinterpret_cast<uint8 *>(badnik));
    const bool broken = bd::check_badnik_break(p, *b, destroy, bc, glue);
    for (bd::Entity *r : glue.resets)
        Put(r->field_54, glue.raw(*r), 0x54);
    return broken ? 1 : 0;
}

bool32 Player_CheckBossHit(uint8 *player, void *boss)
{
    struct BossGlue : TouchGlue {
        uint8 *player = nullptr;
        bd::BossPlayer *p = nullptr;
        void hurt(bd::BossPlayer &q)
        {
            s3k_layout::store(q, player);
            Player_Hurt(player, false);
            s3k_layout::load(q, player);
        }
        void set_animation(bd::BossPlayer &q, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
        {
            s3k_layout::store(q, player);
            RSDK.SetSpriteAnimation(frames, anim, PlayerAnimator(player), force, frame);
            s3k_layout::load(q, player);
        }
    } glue;
    bd::BossPlayer p;
    s3k_layout::load(p, player);
    glue.player = player;
    glue.p      = &p;
    bd::Context c = TouchContext();
    bd::Entity *b = glue.entity(reinterpret_cast<uint8 *>(boss));
    const bool hit = bd::check_boss_hit(p, *b, c, glue);
    s3k_layout::store(p, player);
    return hit ? 1 : 0;
}

void Player_GiveScore(uint8 *player, int32 score)
{
    BreakGlue glue;
    bd::give_score(&glue.player(player), score, glue);
}

bool32 Player_ProjectileHurt(uint8 *player, void *projectile)
{
    namespace pp = s3k_player_projectile;
    uint8 *b = reinterpret_cast<uint8 *>(projectile);
    pp::ProjPlayer p;
    Get(p.x, player, 0x8);
    Get(p.y, player, 0xc);
    Get(p.vel_x, player, 0x18);
    Get(p.shield, player, 0xe8);
    Get(p.state, player, 0xf0);
    p.animation = static_cast<std::uint16_t>(PlayerAnimator(player)->animationID);
    Get(p.player_id, player, 0x196);
    Get(p.character, player, 0x1a8);
    Get(p.invincible_timer, player, 0x1c4);
    Get(p.blink_timer, player, 0x1cc);
    pp::Projectile shot;
    Get(shot.x, b, 0x8);
    Get(shot.y, b, 0xc);
    Get(shot.vel_x, b, 0x18);
    Get(shot.vel_y, b, 0x1c);
    Get(shot.interaction, b, 0x4c);
    pp::ProjContext c;
    c.player_count = kPlayerCount;
    struct Glue {
        uint8 *player;
        std::uint64_t state = 0;
        const std::uint64_t *entity_state(std::uint16_t slot)
        {
            const uint8 *e = reinterpret_cast<const uint8 *>(RSDK.GetEntity(slot));
            if (!e)
                return nullptr;
            Get(state, e, 0x68);
            return &state;
        }
        int32 atan2(int32 x, int32 y) { return RSDK.ATan2(x, y); }
        int32 cos256(int32 a) { return RSDK.Cos256(a); }
        int32 sin256(int32 a) { return RSDK.Sin256(a); }
        void hurt(pp::ProjPlayer &q)
        {
            Put(q.vel_x, player, 0x18);
            Player_Hurt(player, false);
        }
    } glue{ player };
    const bool bounced = pp::projectile_hurt(p, shot, c, glue);
    Put(shot.vel_x, b, 0x18);
    Put(shot.vel_y, b, 0x1c);
    Put(shot.interaction, b, 0x4c);
    return bounced ? 1 : 0;
}

} // namespace s3k
