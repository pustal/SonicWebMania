// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "invincible_stars.hpp"

namespace s3k {

ObjectInvincibleStars *InvincibleStars = nullptr;

namespace {

namespace is = s3k_invincible_stars;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorOf(uint8 *e, int which)
{
    return reinterpret_cast<Animator *>(e + 0xb8 + 0x20 * which + 8 - offsetof(Animator, frameID));
}

is::StarsContext Context()
{
    is::StarsContext c;
    c.in_editor  = SceneInfo->inEditor == 1;
    c.frames     = InvincibleStars->aniFrames;
    c.ring_style = 4;
    return c;
}

/** The engine side of the core: the stars (stored before and loaded after each engine call on them) and their
 * player. */
struct Glue {
    uint8 *self;
    is::StarsEntity *core;
    is::StarsPlayer player_{};
    uint8 *playerEntity = nullptr;

    template <class F> void on_self(F f)
    {
        store(*core, self);
        f();
        load(*core, self);
    }
    void reset_self() { RSDK.ResetEntity(self, TYPE_BLANK, nullptr); }
    std::uint16_t slot_of(const is::StarsPlayer &) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(playerEntity)); }
    void set_animation(is::StarsEntity &, int which, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_self([&] { RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self, which), force, frame); });
    }
    void process_animation(is::StarsEntity &, int which)
    {
        on_self([&] { RSDK.ProcessAnimation(AnimatorOf(self, which)); });
    }
    const is::StarsPlayer &player(std::uint16_t slot)
    {
        playerEntity = reinterpret_cast<uint8 *>(RSDK.GetEntity(slot));
        load(player_, playerEntity);
        return player_;
    }
    const is::Hitbox *hitbox(const is::StarsPlayer &)
    {
        static is::Hitbox box;
        const Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(playerEntity + kPlayerAnimator), 0);
        if (!h)
            return nullptr;
        box = { h->left, h->top, h->right, h->bottom };
        return &box;
    }
    std::int32_t cos512(std::int32_t angle) { return RSDK.Cos512(angle); }
    std::int32_t sin512(std::int32_t angle) { return RSDK.Sin512(angle); }
    void draw_sprite(is::StarsEntity &e, int which, std::int32_t x, std::int32_t y)
    {
        store(e, self); // the draw reads the stars' size and flags
        Vector2 at = { x, y };
        RSDK.DrawSprite(AnimatorOf(self, which), &at, false);
    }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
};

void InvincibleStars_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    is::StarsEntity self;
    load(self, e);
    Glue glue{ e, &self };
    is::update(self, Context(), glue);
    store(self, e);
}

void InvincibleStars_LateUpdate(void) {}

void InvincibleStars_StaticUpdate(void) {}

void InvincibleStars_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    is::StarsEntity self;
    load(self, e);
    Glue glue{ e, &self };
    is::draw(self, glue);
    store(self, e);
}

void InvincibleStars_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    is::StarsEntity self;
    load(self, e);
    Glue glue{ e, &self };
    glue.playerEntity = static_cast<uint8 *>(data);
    is::StarsPlayer player;
    if (data)
        load(player, glue.playerEntity);
    is::create(self, data ? &player : nullptr, Context(), glue);
    if (data)
        store(self, e);
}

void InvincibleStars_StageLoad(void)
{
    Glue glue{ nullptr, nullptr };
    InvincibleStars->aniFrames = is::stage_load(4, InvincibleStars->aniFrames, glue);
}

void InvincibleStars_StaticLoad(void *object)
{
    // no sprites.
    reinterpret_cast<ObjectInvincibleStars *>(object)->aniFrames = 0xffff;
}

} // namespace

void InvincibleStars_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&InvincibleStars), "InvincibleStars", sizeof(EntityInvincibleStars),
                        sizeof(ObjectInvincibleStars), InvincibleStars_Update, InvincibleStars_LateUpdate,
                        InvincibleStars_StaticUpdate, InvincibleStars_Draw, InvincibleStars_Create,
                        InvincibleStars_StageLoad, nullptr, nullptr, nullptr, InvincibleStars_StaticLoad);
}

} // namespace s3k
