// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"

#include "EntityLayout.hpp"
#include "cylinder.hpp"
#include "lbz_cylinder.hpp"

namespace s3k {

ObjectCylinder *Cylinder = nullptr;

namespace {

namespace cy = s3k_cylinder;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kPlayerAnimator = 0x140 - offsetof(Animator, frameID);
constexpr std::size_t kPlayerIndex    = 0x196;

template <class F> void Arrays(F f, cy::CylinderEntity &e, uint8 *raw)
{
    f(e.step, raw + 0x80, sizeof(e.step));
    f(e.angle, raw + 0x90, sizeof(e.angle));
    f(&e.box, raw + 0xa0, sizeof(e.box));
    f(&e.entry, raw + 0xb0, sizeof(e.entry));
    f(&e.exit, raw + 0xb8, sizeof(e.exit));
    f(e.bounds_l, raw + 0xc0, sizeof(e.bounds_l));
    f(e.bounds_r, raw + 0xd0, sizeof(e.bounds_r));
}

void Load(cy::CylinderEntity &e, uint8 *raw)
{
    load(e, raw);
    Arrays([](void *field, uint8 *at, std::size_t size) { std::memcpy(field, at, size); }, e, raw);
}

void Store(cy::CylinderEntity &e, uint8 *raw)
{
    store(e, raw);
    Arrays([](void *field, uint8 *at, std::size_t size) { std::memcpy(at, field, size); }, e, raw);
}

cy::CylinderContext Context()
{
    cy::CylinderContext c;
    c.in_editor = SceneInfo->inEditor == 1;
    c.center_x  = ScreenInfo[0].center.x;
    c.tile_mode = 1;
    if (Zone) {
        c.draw_group = Zone->drawGroups[2];
        c.timer      = Zone->timer;
        c.bounds_l   = Zone->cameraBoundsL;
        c.bounds_r   = Zone->cameraBoundsR;
    }
    return c;
}

/** The engine side of the core. */
struct Glue {
    uint8 *self;
    uint8 *player = nullptr; // the entity of the player the core works on

    template <class F> void for_each_player(F f)
    {
        if (!Player || !Zone)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            player = reinterpret_cast<uint8 *>(entityPtr);
            uint16 index;
            std::memcpy(&index, player + kPlayerIndex, sizeof(index));
            if (index >= cy::kPlayers)
                continue; // the original has room for four
            cy::CylinderPlayer p;
            load(p, player);
            f(p);
            store(p, player);
        }
    }
    std::int32_t foot(cy::CylinderPlayer &)
    {
        const Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kPlayerAnimator), 0);
        return h ? h->bottom : 0;
    }
    bool touch(cy::CylinderPlayer &, const cy::Box &b)
    {
        Hitbox h{ b.left, b.top, b.right, b.bottom };
        return Player_CheckCollisionTouch(player, self, &h) != 0;
    }
    std::int32_t cos1024(std::int32_t a) { return RSDK.Cos1024(a); }
    void set_animation(cy::CylinderPlayer &p, std::uint16_t anim)
    {
        store(p, player);
        RSDK.SetSpriteAnimation(p.ani_frames, anim, reinterpret_cast<Animator *>(player + kPlayerAnimator), true, 0);
        load(p, player);
    }
    std::uint16_t layer_id() { return RSDK.GetTileLayerID("FG High"); }
    void copy_tiles(std::uint16_t layer, std::int32_t dx, std::int32_t dy, std::int32_t sx, std::int32_t sy, std::int32_t w,
                    std::int32_t h)
    {
        RSDK.CopyTileLayer(layer, dx, dy, layer, sx, sy, w, h);
    }
    void run_state(cy::CylinderEntity &, std::uint64_t) {} // only State_Tree is ever set
};

bool Lies(const uint8 *e) { return e[s3k_lbz::kCylType] == s3k_lbz::kTypeLies; }

void Cylinder_Update(void)
{
    if (Lies(RawSelf().p)) {
        RawGlue w;
        if (Player && Zone)
            s3k_lbz::cylinder_update(RawSelf(), w);
        return;
    }
    Glue glue{ reinterpret_cast<uint8 *>(SceneInfo->entity) };
    cy::CylinderEntity self;
    Load(self, glue.self);
    cy::update(self, Context(), glue);
    Store(self, glue.self);
}

void Cylinder_LateUpdate(void) {}

void Cylinder_StaticUpdate(void) {}

void Cylinder_Draw(void) {} // never visible: the tree is made of the scene's tiles

void Cylinder_Create(void *data)
{
    (void)data;
    if (Lies(RawSelf().p)) {
        RawGlue w;
        if (Zone)
            s3k_lbz::cylinder_create(RawSelf(), w);
        return;
    }
    Glue glue{ reinterpret_cast<uint8 *>(SceneInfo->entity) };
    cy::CylinderEntity self;
    Load(self, glue.self);
    if (!cy::create(self, Context(), glue))
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] Cylinder type %d is not reconstructed yet", static_cast<int>(self.type));
    Store(self, glue.self);
}

void Cylinder_StageLoad(void) {} // only the hover sound of the other types

void Cylinder_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Cylinder->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x70);
    RSDK.SetEditableVar(VAR_INT32, "length", id, 0x74);
    RSDK.SetEditableVar(VAR_INT32, "radius", id, 0x78);
}

} // namespace

void Cylinder_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Cylinder), "Cylinder", sizeof(EntityCylinder), sizeof(ObjectCylinder),
                        Cylinder_Update, Cylinder_LateUpdate, Cylinder_StaticUpdate, Cylinder_Draw, Cylinder_Create,
                        Cylinder_StageLoad, nullptr, nullptr, Cylinder_Serialize, nullptr);
}

} // namespace s3k
