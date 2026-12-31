// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "debris.hpp"
#include "zip_rope.hpp"

namespace s3k {

ObjectZipRope *ZipRope = nullptr;

namespace {

namespace zr = s3k_zip_rope;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kAnimators[4] = { 0xd0 + 8 - offsetof(Animator, frameID), 0xf0 + 8 - offsetof(Animator, frameID),
                                        0x110 + 8 - offsetof(Animator, frameID), 0x70 + 8 - offsetof(Animator, frameID) };
constexpr std::size_t kPlayerCamera = 0x130;   // the player's camera: a pointer

constexpr std::size_t kDrawGroups = 0xa8, kKept = 0x148;

void Load(zr::ZipEntity &z, uint8 *e)
{
    load(z, e);
    std::memcpy(z.draw_groups, e + kDrawGroups, sizeof(z.draw_groups));
    std::memcpy(z.kept, e + kKept, sizeof(z.kept));
}

void Store(const zr::ZipEntity &z, uint8 *e)
{
    store(z, e);
    std::memcpy(e + kDrawGroups, z.draw_groups, sizeof(z.draw_groups));
    std::memcpy(e + kKept, z.kept, sizeof(z.kept));
}

Animator *AnimatorOf(uint8 *e, int which) { return reinterpret_cast<Animator *>(e + kAnimators[which]); }

zr::ZipContext Context()
{
    zr::ZipContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    if (Zone)
        c.draw_group = Zone->drawGroups[2];
    c.ani_frames = ZipRope->aniFrames;
    if (Player) {
        c.sfx_jump = Player->sfxJump;
        c.sfx_grab = Player->sfxGrab;
    }
    return c;
}

/** The engine side of the core: the rope written to its entity before any engine call that reads it, the players
 * loaded as the loop reaches them and written back around the calls on their entities. */
struct Glue {
    explicit Glue(uint8 *e, zr::ZipEntity *r) : self(e), rope(r) {}
    uint8 *self;
    zr::ZipEntity *rope = nullptr;
    std::deque<std::pair<uint8 *, zr::ZipPlayer>> players;

    uint8 *entity_of(const zr::ZipPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    void sync()
    {
        if (rope)
            Store(*rope, self);
    }

    void set_animation(zr::ZipEntity &e, int which, std::uint16_t frames, std::uint16_t anim, bool forced, std::int32_t frame)
    {
        Store(e, self);
        RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(self, which), forced, frame);
        Load(e, self);
    }
    void set_player_animation(zr::ZipPlayer &p, std::uint16_t frames, std::uint16_t anim)
    {
        uint8 *e = entity_of(p);
        store(p, e);
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kPlayerAnimator), false, 0);
        load(p, e);
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    std::int32_t sin512(std::int32_t a) { return RSDK.Sin512(a); }
    std::int32_t cos512(std::int32_t a) { return RSDK.Cos512(a); }
    const zr::Box *player_hitbox(zr::ZipPlayer &p)
    {
        static zr::Box box;
        const Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(entity_of(p) + kPlayerAnimator), 0);
        if (!h)
            return nullptr;
        box = zr::Box{ h->left, h->top, h->right, h->bottom };
        return &box;
    }
    zr::Box default_hitbox() { return zr::Box{}; }
    int touch(zr::ZipPlayer &p, zr::ZipEntity &e, zr::Box b)
    {
        Store(e, self);
        uint8 *pe = entity_of(p);
        store(p, pe);
        Hitbox h{ b.left, b.top, b.right, b.bottom };
        return Player_CheckCollisionTouch(pe, self, &h) ? 1 : 0;
    }
    int touch_box(zr::ZipEntity &e, zr::Box b, zr::ZipPlayer &p, zr::Box q)
    {
        Store(e, self);
        uint8 *pe = entity_of(p);
        store(p, pe);
        Hitbox h{ b.left, b.top, b.right, b.bottom }, other{ q.left, q.top, q.right, q.bottom };
        return RSDK.CheckObjectCollisionTouchBox(self, &h, pe, &other) ? 1 : 0;
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *e = reinterpret_cast<uint8 *>(entityPtr);
            players.emplace_back(e, zr::ZipPlayer());
            load(players.back().second, e);
            f(players.back().second);
            store(players.back().second, e);
        }
    }
    std::int32_t create_debris(std::int32_t x, std::int32_t y)
    {
        if (!Debris)
            return 0;
        void *d = RSDK.CreateEntity(Debris->classID, reinterpret_cast<void *>(3), x, y);
        return static_cast<std::uint16_t>(RSDK.GetEntitySlot(d));
    }
    void move_debris(std::int32_t slot, std::int32_t x, std::int32_t y)
    {
        uint8 *d = reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        s3k_debris::DebrisEntity piece;
        load(piece, d);
        piece.x = x;
        piece.y = y;
        store(piece, d);
    }
    void reset_debris(std::int32_t slot) { RSDK.ResetEntity(RSDK.GetEntity(static_cast<uint16>(slot)), TYPE_BLANK, nullptr); }
    void run_state(zr::ZipEntity &, std::uint64_t) {} // only its own states are ever set
    bool on_screen(zr::ZipEntity &e)
    {
        Store(e, self);
        return RSDK.CheckOnScreen(self, nullptr);
    }
    bool pos_on_screen(std::int32_t x, std::int32_t y, std::int32_t rx, std::int32_t ry)
    {
        Vector2 pos{ x, y }, range{ rx, ry };
        return RSDK.CheckPosOnScreen(&pos, &range);
    }
    void *camera_of(zr::ZipPlayer &p)
    {
        void *camera = nullptr;
        std::memcpy(&camera, entity_of(p) + kPlayerCamera, sizeof(camera));
        return camera;
    }
    bool has_camera(zr::ZipPlayer &p) { return camera_of(p) != nullptr; }
    void camera_late_update(zr::ZipPlayer &p)
    {
        store(p, entity_of(p));
        Camera_LateUpdateEntity(camera_of(p));
    }
    void draw(zr::ZipEntity &e, int which, bool at)
    {
        Store(e, self);
        Vector2 pos{ e.drawn_x, e.drawn_y };
        RSDK.DrawSprite(AnimatorOf(self, which), at ? &pos : nullptr, false);
    }
};

void ZipRope_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    zr::ZipEntity self;
    Load(self, e);
    Glue glue(e, &self);
    zr::update(self, Context(), glue);
    Store(self, e);
}

void ZipRope_LateUpdate(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    zr::ZipEntity self;
    Load(self, e);
    Glue glue(e, &self);
    zr::late_update(self, glue);
    Store(self, e);
}

void ZipRope_StaticUpdate(void) {}

void ZipRope_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    zr::ZipEntity self;
    Load(self, e);
    Glue glue(e, &self);
    zr::draw(self, glue);
    Store(self, e);
}

void ZipRope_Create(void *data)
{
    (void)data;
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    zr::ZipEntity self;
    Load(self, e);
    Glue glue(e, &self);
    zr::create(self, Context(), glue);
    Store(self, e);
}

void ZipRope_StageLoad(void)
{
    ZipRope->aniFrames = RSDK.LoadSpriteAnimation("3K_AIZ/SwingRope.bin", SCOPE_STAGE);
}

void ZipRope_Serialize(void)
{
    const uint8 id = static_cast<uint8>(ZipRope->classID);
    RSDK.SetEditableVar(VAR_BOOL, "catchFire", id, 0x130);
    RSDK.SetEditableVar(VAR_INT32, "limit", id, 0x134);
}

} // namespace

void ZipRope_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&ZipRope), "ZipRope", sizeof(EntityZipRope), sizeof(ObjectZipRope),
                        ZipRope_Update, ZipRope_LateUpdate, ZipRope_StaticUpdate, ZipRope_Draw, ZipRope_Create,
                        ZipRope_StageLoad, nullptr, nullptr, ZipRope_Serialize, nullptr);
}

} // namespace s3k
