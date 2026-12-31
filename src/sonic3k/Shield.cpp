// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "player_shield.hpp"
#include "water.hpp"

namespace s3k {

ObjectShield *Shield = nullptr;

namespace {

namespace sp = s3k_player;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kParent = 0x60;
constexpr std::size_t kDebrisAnimator = 0x70 + 8 - offsetof(Animator, frameID);
constexpr std::size_t kPlayerAnimator = 0x138 + 8 - offsetof(Animator, frameID);

void LoadAnimator(sp::ShieldAnimator &a, const Animator *an)
{
    a.frame_id    = an->frameID;
    a.animation   = static_cast<std::uint16_t>(an->animationID);
    a.anim_speed  = static_cast<std::uint16_t>(an->speed);
    a.frame_count = static_cast<std::uint16_t>(an->frameCount);
}
void StoreAnimator(const sp::ShieldAnimator &a, Animator *an)
{
    an->frameID     = a.frame_id;
    an->animationID = static_cast<int16>(a.animation);
    an->speed       = static_cast<int16>(a.anim_speed);
    an->frameCount  = static_cast<int16>(a.frame_count);
}

uint8 *ParentOf(const uint8 *e)
{
    uint8 *p = nullptr;
    std::memcpy(&p, e + kParent, sizeof(p));
    return p;
}

/** The shield's scene: S3K's ring style, no competition, the gravity not turned. */
sp::ShieldScene Scene(sp::WaterPalette *water)
{
    sp::ShieldScene sc;
    sc.floor_mode   = 0;
    sc.scene_4c34dc = 0;
    sc.player_class = Player ? Player->classID : 0;
    sc.ani_frames   = Shield->aniFrames;
    sc.debris_class = Debris ? Debris->classID : 0;
    sc.zone_261     = Zone ? static_cast<std::uint8_t>(Zone->drawGroups[5]) : 0;
    sc.water        = water;
    return sc;
}

/** The engine side of the core: the shield (its animators the entity's own), its player and the sparks it makes. */
struct Glue {
    uint8 *e;
    sp::ShieldObject &s;
    uint8 *parent;
    sp::ShieldParent &p;
    std::deque<std::pair<uint8 *, sp::ShieldSpark>> sparks;
    bool destroyed = false;

    ~Glue()
    {
        for (auto &k : sparks)
            store(k.second, k.first);
    }
    Animator *real(const sp::ShieldAnimator &a) { return Shield_Animator(e, &a == &s.anim ? 0 : 1); }
    /** Runs the engine call @p f on the real animator of @p a, kept in step with the core's copy. */
    template <class F> void onAnimator(sp::ShieldAnimator &a, F f)
    {
        Animator *an = real(a);
        StoreAnimator(a, an);
        f(an);
        LoadAnimator(a, an);
    }

    void set_animation(sp::ShieldAnimator &a, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        onAnimator(a, [&](Animator *an) { RSDK.SetSpriteAnimation(frames, anim, an, force, frame); });
    }
    void process_animation(sp::ShieldAnimator &a)
    {
        onAnimator(a, [&](Animator *an) { RSDK.ProcessAnimation(an); });
    }
    std::int32_t frame_id(sp::ShieldAnimator &a)
    {
        std::int32_t id = 0;
        onAnimator(a, [&](Animator *an) { id = an->frames ? RSDK.GetFrameID(an) : 0; });
        return id;
    }
    void draw_sprite(sp::ShieldObject &, sp::ShieldAnimator &a)
    {
        store(s, e);
        onAnimator(a, [&](Animator *an) { RSDK.DrawSprite(an, nullptr, false); });
    }
    void draw_hook() {} // Stand-in: the ScreenWrap's hook does nothing without a ScreenWrap.
    const sp::Hitbox *hitbox(sp::ShieldParent &)
    {
        static_assert(sizeof(sp::Hitbox) == sizeof(Hitbox), "the hitboxes must match the engine's");
        const Hitbox *box = RSDK.GetHitbox(reinterpret_cast<Animator *>(parent + kPlayerAnimator), 0);
        return reinterpret_cast<const sp::Hitbox *>(box);
    }
    void reset_entity(sp::ShieldObject &)
    {
        RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
        load(s, e);
        s.parent  = nullptr;
        destroyed = true;
    }
    sp::ShieldSpark &spawn_spark(std::uint16_t classID, std::int32_t x, std::int32_t y)
    {
        uint8 *spark = reinterpret_cast<uint8 *>(RSDK.CreateEntity(classID, reinterpret_cast<void *>(1), x, y));
        sparks.emplace_back(spark, sp::ShieldSpark());
        load(sparks.back().second, spark);
        return sparks.back().second;
    }
    void set_spark_animation(sp::ShieldSpark &spark, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        for (auto &k : sparks)
            if (&k.second == &spark)
                RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(k.first + kDebrisAnimator), force, frame);
    }
    std::uint32_t get_palette_entry(std::uint8_t bank, std::uint8_t index) { return RSDK.GetPaletteEntry(bank, index); }
    void set_palette_entry(std::uint8_t bank, std::uint8_t index, std::uint32_t color) { RSDK.SetPaletteEntry(bank, index, color); }
};

/** Runs @p f with the shield, its player and the glue loaded from the entities, and stores them afterwards. */
template <class F> void Run(uint8 *e, uint8 *parent, F f)
{
    sp::ShieldObject s;
    load(s, e);
    LoadAnimator(s.anim, Shield_Animator(e, 0));
    LoadAnimator(s.anim2, Shield_Animator(e, 1));
    sp::ShieldParent p;
    if (parent)
        load(p, parent);
    s.parent = parent ? &p : nullptr;
    sp::WaterPalette water;
    if (Water) {
        water.bank     = Water->body.palette_bank;
        water.flashing = Water->body.palette_flash;
        std::memcpy(water.colors, Water->body.saved_palette, sizeof(water.colors));
    }
    {
        Glue glue{ e, s, parent, p, {} };
        f(s, Scene(Water ? &water : nullptr), glue);
        if (!glue.destroyed) {
            store(s, e);
            StoreAnimator(s.anim, Shield_Animator(e, 0));
            StoreAnimator(s.anim2, Shield_Animator(e, 1));
        }
    }
    if (parent)
        store(p, parent);
    if (Water)
        Water->body.palette_flash = water.flashing;
}

void Shield_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Run(e, ParentOf(e), [](sp::ShieldObject &s, const sp::ShieldScene &sc, Glue &glue) { sp::shield_update(s, sc, glue); });
}

void Shield_LateUpdate(void) {}

void Shield_StaticUpdate(void) {}

void Shield_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Run(e, ParentOf(e), [](sp::ShieldObject &s, const sp::ShieldScene &sc, Glue &glue) { sp::shield_draw(s, sc, glue); });
}

void Shield_Create(void *data)
{
    uint8 *e      = reinterpret_cast<uint8 *>(SceneInfo->entity);
    uint8 *player = static_cast<uint8 *>(data);
    Run(e, player, [&](sp::ShieldObject &s, const sp::ShieldScene &sc, Glue &glue) {
        sp::ShieldParent *data = s.parent;
        s.parent               = nullptr;
        sp::shield_create(s, data, sc, glue);
    });
    // The parent, as the original stores the data. Without any it is kept: a shield a player starts the act with is
    // made while the scene is set up, which then creates it once more.
    if (player)
        std::memcpy(e + kParent, &player, sizeof(player));
}

void Shield_StageLoad(void)
{
    Shield->aniFrames          = RSDK.LoadSpriteAnimation("3K_Global/Shields.bin", SCOPE_STAGE);
    Shield->sfxBlueShield      = RSDK.GetSfx("Global/BlueShield.wav");
    Shield->sfxBubbleShield    = RSDK.GetSfx("Global/BubbleShield.wav");
    Shield->sfxFireShield      = RSDK.GetSfx("Global/FireShield.wav");
    Shield->sfxLightningShield = RSDK.GetSfx("Global/LightningShield.wav");
    Shield->sfxInstaShield     = RSDK.GetSfx("Global/InstaShield.wav");
    Shield->sfxBubbleBounce    = RSDK.GetSfx("Global/BubbleBounce.wav");
    Shield->sfxFireDash        = RSDK.GetSfx("Global/FireDash.wav");
    Shield->sfxLightningJump   = RSDK.GetSfx("Global/LightningJump.wav");
}

/** The engine side of the restore: the players and the shield slots, as the entities hold them. */
struct RestoreGlue {
    struct P {
        uint8 *e;
        std::int8_t shield;
        std::int32_t invincibility, super_state, sidekick;
    };
    std::deque<P> players;
    std::deque<std::pair<uint8 *, sp::RestoreShield>> shields;

    ~RestoreGlue()
    {
        for (auto &k : shields)
            store(k.second, k.first);
    }
    P *at(uint8 *e)
    {
        P p{ e, 0, 0, 0, 0 };
        std::memcpy(&p.shield, e + 0xe8, 1);
        std::memcpy(&p.invincibility, e + 0x1c4, 4);
        std::memcpy(&p.super_state, e + 0x1f4, 4);
        std::memcpy(&p.sidekick, e + 0x20c, 4);
        players.push_back(p);
        return &players.back();
    }
    P *leader() { return at(reinterpret_cast<uint8 *>(RSDK.GetEntity(0))); }
    std::uint16_t slot_of(P &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(p.e)); }
    sp::RestoreShield &entity_at(std::uint16_t slot)
    {
        uint8 *e = reinterpret_cast<uint8 *>(RSDK.GetEntity(slot));
        shields.emplace_back(e, sp::RestoreShield());
        load(shields.back().second, e);
        return shields.back().second;
    }
    uint8 *entity_of(const sp::RestoreShield &s)
    {
        for (auto &k : shields)
            if (&k.second == &s)
                return k.first;
        return nullptr;
    }
    void reset_shield(sp::RestoreShield &s, std::uint16_t classID, P *data)
    {
        uint8 *e = entity_of(s);
        store(s, e);
        RSDK.ResetEntity(e, classID, data ? data->e : nullptr);
        load(s, e);
    }
    void set_shield_animation(sp::RestoreShield &s, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        uint8 *e = entity_of(s);
        store(s, e);
        RSDK.SetSpriteAnimation(frames, anim, Shield_Animator(e, 0), force, frame);
        load(s, e);
    }
};

} // namespace

void Shield_Restore(uint8 *player)
{
    if (!Shield || !player)
        return;
    RestoreGlue glue;
    RestoreGlue::P *p = glue.at(player);
    sp::shield_restore(*p, kPlayerCount, Shield->classID, Shield->aniFrames, glue);
}

void Shield_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Shield), "Shield", sizeof(EntityShield), sizeof(ObjectShield), Shield_Update,
                        Shield_LateUpdate, Shield_StaticUpdate, Shield_Draw, Shield_Create, Shield_StageLoad, nullptr, nullptr,
                        nullptr, nullptr);
}

} // namespace s3k
