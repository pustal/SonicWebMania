// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "spikes.hpp"

namespace s3k {

ObjectSpikes *Spikes = nullptr;

namespace {

namespace sk = s3k_spikes;
using s3k_layout::load;
using s3k_layout::store;

sk::SpikesContext Context()
{
    sk::SpikesContext c;
    c.in_editor = SceneInfo->inEditor;
    if (Zone) {
        c.draw_group_low  = Zone->drawGroups[2];
        c.draw_group_high = Zone->drawGroups[3];
        c.zone_timer      = Zone->timer;
    }
    c.player_class = Player ? Player->classID : 0;
    c.sfx_move     = Spikes->sfxMove;
    c.sfx_spike    = Spikes->sfxSpike;
    c.sfx_hurt     = Player ? Player->sfxHurt : 0;
    c.sfx_pimpom   = Player ? Player->sfxPimPom : 0;
    return c;
}

/** The engine side of the core: the players, loaded as the loop reaches them; the box check and the hurt run on the
 * entity, so the player is stored before and loaded after. */
struct Glue {
    uint8 *self;
    std::deque<std::pair<uint8 *, sk::SpikesPlayer>> players;

    uint8 *entity_of(const sk::SpikesPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    template <class F> auto on_entity(sk::SpikesPlayer &p, F f)
    {
        uint8 *e = entity_of(p);
        store(p, e);
        auto r = f(e);
        load(p, e);
        return r;
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void set_animation(sk::SpikesPlayer &p, std::uint16_t frames, std::uint16_t anim)
    {
        on_entity(p, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kPlayerAnimator), false, 0);
            return 0;
        });
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetAllEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            players.emplace_back(e, sk::SpikesPlayer());
            load(players.back().second, e);
            f(players.back().second);
            store(players.back().second, e);
        }
    }
    int check_box(sk::SpikesPlayer &p, const sk::SpikesEntity &spikes)
    {
        // The box check runs on the entity at the position the core has moved the spikes to (less their offset).
        Entity *s = reinterpret_cast<Entity *>(self);
        const Vector2 at = s->position;
        s->position = { spikes.x, spikes.y };
        Hitbox box  = { spikes.hitbox_left, spikes.hitbox_top, spikes.hitbox_right, spikes.hitbox_bottom };
        const int side = on_entity(p, [&](uint8 *e) { return static_cast<int>(Player_CheckCollisionBox(e, self, &box)); });
        s->position = at;
        return side;
    }
    void player_hurt(sk::SpikesPlayer &p)
    {
        on_entity(p, [&](uint8 *e) {
            Player_Hurt(e, false);
            return 0;
        });
    }
};

void Spikes_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sk::SpikesEntity self;
    load(self, e);
    Glue glue{ e, {} };
    sk::update(self, Context(), glue);
    store(self, e);
}

void Spikes_LateUpdate(void) {}

void Spikes_StaticUpdate(void)
{
    // both animators run.
    RSDK.ProcessAnimation(&Spikes->verticalAnimator);
    RSDK.ProcessAnimation(&Spikes->horizontalAnimator);
}

void Spikes_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sk::SpikesEntity self;
    load(self, e);
    sk::draw(self, [&](int animator, std::int32_t x, std::int32_t y) {
        Vector2 pos = { x, y };
        RSDK.DrawSprite(animator == 0 ? &Spikes->verticalAnimator : &Spikes->horizontalAnimator, &pos, false);
    });
}

void Spikes_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sk::SpikesEntity self;
    load(self, e);
    sk::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), Context());
    store(self, e);
}

void Spikes_StageLoad(void)
{
    Spikes->aniFrames = RSDK.LoadSpriteAnimation("3K_Global/Spikes.bin", SCOPE_STAGE);
    RSDK.SetSpriteAnimation(Spikes->aniFrames, 0, &Spikes->verticalAnimator, true, 0);
    RSDK.SetSpriteAnimation(Spikes->aniFrames, 1, &Spikes->horizontalAnimator, true, 0);
    Spikes->unknown5c = 0x100000;
    Spikes->unknown60 = 0x100000;
    Spikes->sfxMove   = RSDK.GetSfx("Global/SpikesMove.wav");
    Spikes->sfxSpike  = RSDK.GetSfx("Global/Spike.wav");
}

void Spikes_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Spikes->classID);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x60);
    RSDK.SetEditableVar(VAR_BOOL, "moving", id, 0x64);
    RSDK.SetEditableVar(VAR_UINT8, "count", id, 0x68);
    RSDK.SetEditableVar(VAR_UINT8, "stagger", id, 0x69);
    RSDK.SetEditableVar(VAR_UINT8, "timer", id, 0x6a);
    RSDK.SetEditableVar(VAR_INT32, "planeFilter", id, 0x6c);
}

} // namespace

void Spikes_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Spikes), "Spikes", sizeof(EntitySpikes), sizeof(ObjectSpikes),
                        Spikes_Update, Spikes_LateUpdate, Spikes_StaticUpdate, Spikes_Draw, Spikes_Create,
                        Spikes_StageLoad, nullptr, nullptr, Spikes_Serialize, nullptr);
}

} // namespace s3k
