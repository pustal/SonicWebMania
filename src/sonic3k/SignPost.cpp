// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <set>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "signpost.hpp"

namespace s3k {

ObjectSignPost *SignPost = nullptr;

namespace {

namespace si = s3k_signpost;
using s3k_layout::load;
using s3k_layout::store;

si::SignPostStatic signStatic;

constexpr std::size_t kRingAnimator = 0xb8; // the Ring's animator (its frame 8 bytes in)
constexpr uint16 kActClearSlot      = 0x10;

Animator *AnimatorAt(uint8 *e, std::size_t at) { return reinterpret_cast<Animator *>(e + at + 8 - offsetof(Animator, frameID)); }

si::Context MakeContext()
{
    static std::int32_t none[4] = {};
    si::Context c;
    c.st           = &signStatic;
    c.in_editor    = SceneInfo->inEditor;
    c.mode         = 0;
    c.characters   = Player_Characters();
    c.ring_style   = 4;
    c.screen_x     = ScreenInfo[0].position.x;
    c.screen_y     = ScreenInfo[0].position.y;
    c.screen_width = ScreenInfo[0].size.x;
    c.layers       = Zone ? Zone->fgLayers : 0;
    c.zone_timer   = Zone ? Zone->timer : 0;
    c.group_25e    = Zone ? Zone->drawGroups[2] : 0;
    c.group_25f    = Zone ? Zone->drawGroups[3] : 0;
    // Only a sign made in debug mode clears these.
    c.zone_state   = Zone ? &Zone->actEnd : nullptr;
    c.scene_18     = &S3K_SceneGlobals().transfer.stored;
    c.scene_c30b8  = &none[1];
    c.scene_b2cac  = &none[2];
    c.scene_b2cb0  = &none[3];
    return c;
}

/** The engine side, on views of the entities (EntityViews.hpp), the sign's own too. */
struct Glue : EntityViews {
    bool gone = false;

    uint8 *raw_of(const void *o) { return raw(o); }
    template <class F> auto on(F f)
    {
        flush();
        auto r = f();
        reload();
        return r;
    }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
    void set_animation(si::SignPost &e, int part, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on([&] {
            RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(raw_of(&e), static_cast<std::size_t>(part)), force, frame);
            return 0;
        });
    }
    void animate(si::SignPost &e, int part)
    {
        on([&] {
            RSDK.ProcessAnimation(AnimatorAt(raw_of(&e), static_cast<std::size_t>(part)));
            return 0;
        });
    }
    void draw(si::SignPost &e, int part)
    {
        flush();
        RSDK.DrawSprite(AnimatorAt(raw_of(&e), static_cast<std::size_t>(part)), nullptr, false);
    }
    void reset(si::SignPost &e)
    {
        uint8 *b = raw_of(&e);
        flush();
        forget(b);
        RSDK.ResetEntity(b, TYPE_BLANK, nullptr);
        gone = true;
    }
    si::SignPost &create()
    {
        flush();
        uint8 *b = reinterpret_cast<uint8 *>(RSDK.CreateEntity(SignPost->classID, reinterpret_cast<void *>(1), 0, 0));
        return view<si::SignPost>(b);
    }
    int frame_height(si::SignPost &e, int part)
    {
        flush();
        const Animator *a       = AnimatorAt(raw_of(&e), static_cast<std::size_t>(part));
        const SpriteFrame *frame = RSDK.GetFrame(signStatic.frames, static_cast<uint16>(a->animationID), a->frameID);
        return frame ? frame->height : 0;
    }
    std::uint8_t leader_group() { return reinterpret_cast<const Entity *>(RSDK.GetEntity(0))->drawGroup; }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.Rand(lo, hi); }

    // The sparkles.
    si::SparkleRing &create_ring(std::int32_t x, std::int32_t y)
    {
        flush();
        return view<si::SparkleRing>(reinterpret_cast<uint8 *>(RSDK.CreateEntity(Ring->classID, nullptr, x, y)));
    }
    void ring_animation(si::SparkleRing &r, std::uint16_t anim)
    {
        on([&] {
            RSDK.SetSpriteAnimation(Ring->aniFrames, anim, AnimatorAt(raw_of(&r), kRingAnimator), true, 0);
            return 0;
        });
    }
    void animate_ring(si::SparkleRing &r)
    {
        on([&] {
            RSDK.ProcessAnimation(AnimatorAt(raw_of(&r), kRingAnimator));
            return 0;
        });
    }
    void reset_ring(si::SparkleRing &r)
    {
        uint8 *b = raw_of(&r);
        flush();
        forget(b);
        RSDK.ResetEntity(b, TYPE_BLANK, nullptr);
    }

    // The players and the monitors.
    template <class T, class F> void loop(uint16 cls, F f)
    {
        flush();
        void *entity = nullptr;
        while (cls != TYPE_BLANK && RSDK.GetActiveEntities(cls, &entity)) {
            uint8 *b = reinterpret_cast<uint8 *>(entity);
            f(view<T>(b));
            flush();
            forget(b);
        }
    }
    template <class F> void for_each_active_player(F f) { loop<si::SignPlayer>(Player->classID, f); }
    template <class F> void for_each_active_item_box(F f) { loop<si::SignItemBox>(ItemBox ? ItemBox->classID : static_cast<uint16>(TYPE_BLANK), f); }
    bool touch(si::SignPlayer &p, si::SignPost &e, const si::Hitbox &h)
    {
        flush();
        Hitbox box = { h.left, h.top, h.right, h.bottom };
        return Player_CheckCollisionTouch(raw_of(&p), raw_of(&e), &box) != 0;
    }
    bool touch_tail(si::SignPlayer &p, si::SignPost &e, const si::Hitbox &h)
    {
        // the player's animation's hitbox 2 (the tails').
        flush();
        Hitbox box          = { h.left, h.top, h.right, h.bottom };
        static Hitbox zero = {};
        Hitbox *tail        = RSDK.GetHitbox(reinterpret_cast<Animator *>(raw_of(&p) + kPlayerAnimator), 2);
        return RSDK.CheckObjectCollisionTouchBox(raw_of(&e), &box, raw_of(&p), tail ? tail : &zero) != 0;
    }
    bool touch_item_box(si::SignItemBox &b, si::SignPost &e, const si::Hitbox &h)
    {
        flush();
        Hitbox foot = { h.left, h.top, h.right, h.bottom };
        return RSDK.CheckObjectCollisionTouchBox(raw_of(&b), &ItemBox->hitboxHidden, raw_of(&e), &foot) != 0;
    }
    void score_bonus(si::SignPost &e)
    {
        if (!ScoreBonus)
            return;
        flush();
        uint8 *b = reinterpret_cast<uint8 *>(RSDK.CreateEntity(ScoreBonus->classID, nullptr, e.x, e.y));
        AnimatorAt(b, 0x70)->frameID                = 0;
        reinterpret_cast<Entity *>(b)->drawGroup = Zone->drawGroups[3];
    }
    void give_score(si::SignPlayer &p, int score)
    {
        on([&] {
            Player_GiveScore(raw_of(&p), score);
            return 0;
        });
    }

    // Its floor, the screen and what follows.
    bool tile_collision(si::SignPost &e, std::uint8_t layers, int mode, int plane, std::int32_t xo, std::int32_t yo, bool set)
    {
        return on([&] {
            return RSDK.ObjectTileCollision(raw_of(&e), layers, static_cast<uint8>(mode), static_cast<uint8>(plane), xo, yo, set) != 0;
        });
    }
    bool on_screen(si::SignPost &e)
    {
        flush();
        Entity *s = reinterpret_cast<Entity *>(raw_of(&e));
        return RSDK.CheckOnScreen(s, &s->updateRange) != 0;
    }
    void victory()
    {
        on([&] {
            ActClear_Victory();
            return 0;
        });
    }
    void start_act_clear()
    {
        flush();
        RSDK.ResetEntitySlot(kActClearSlot, ActClear->classID, nullptr);
    }
    void run_state(si::SignPost &, std::uint64_t callback)
    {
        static std::set<std::uint64_t> reported;
        if (reported.insert(callback).second)
            RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] SignPost: state 0x%llx is not reconstructed yet", static_cast<unsigned long long>(callback));
    }
};

uint8 *SelfRaw() { return reinterpret_cast<uint8 *>(SceneInfo->entity); }

void SignPost_Update(void)
{
    Glue glue;
    si::update(glue.view<si::SignPost>(SelfRaw()), MakeContext(), glue);
    glue.drop();
}

void SignPost_Draw(void)
{
    Glue glue;
    si::draw(glue.view<si::SignPost>(SelfRaw()), glue);
    glue.drop();
}

void SignPost_Create(void *data)
{
    Glue glue;
    si::create(glue.view<si::SignPost>(SelfRaw()), reinterpret_cast<std::uintptr_t>(data), MakeContext(), glue);
    glue.drop();
}

void SignPost_StageLoad(void)
{
    Glue glue;
    signStatic = {};
    si::stage_load(signStatic, 4, glue);
}

void SignPost_Serialize(void)
{
    const uint8 id = static_cast<uint8>(SignPost->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x70);
    RSDK.SetEditableVar(VAR_VECTOR2, "vsBoundsSize", id, 0x74);
    RSDK.SetEditableVar(VAR_VECTOR2, "vsBoundsOffset", id, 0x7c);
    RSDK.SetEditableVar(VAR_ENUM, "vsExtendTop", id, 0x84);
    RSDK.SetEditableVar(VAR_ENUM, "vsExtendBottom", id, 0x88);
}

} // namespace

void SignPost_Drop(int32 x)
{
    Glue glue;
    si::drop(x, MakeContext(), glue);
    glue.drop();
}

void SignPost_Setup(uint8 *sign, uint8 type)
{
    Glue glue;
    si::create(glue.view<si::SignPost>(sign), type, MakeContext(), glue);
    glue.drop();
}

bool SignPost_RunSparkle(uint8 *ring)
{
    std::uint64_t state = 0;
    std::memcpy(&state, ring + 0x60, sizeof(state));
    if (state != si::kSparkleS3K)
        return false;
    Glue glue;
    si::SparkleRing &r = glue.view<si::SparkleRing>(ring);
    if (r.state.timer != 0)
        --r.state.timer;
    si::state_sparkle(r, MakeContext(), glue);
    glue.drop();
    return true;
}

void SignPost_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&SignPost), "SignPost", sizeof(EntitySignPost), sizeof(ObjectSignPost),
                        SignPost_Update, nullptr, nullptr, SignPost_Draw, SignPost_Create, SignPost_StageLoad, nullptr,
                        nullptr, SignPost_Serialize, nullptr);
}

} // namespace s3k
