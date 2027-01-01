// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include "EntityLayout.hpp"
#include "three_path.hpp"

namespace s3k {

ObjectThreePath *ThreePath = nullptr;

namespace {

namespace tp = s3k_three_path;
using s3k_layout::load;
using s3k_layout::store;

struct Glue {
    uint8 *self;
    uint8 *player = nullptr;

    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            player = reinterpret_cast<uint8 *>(entityPtr);
            tp::ThreePathPlayer p;
            load(p, player);
            f(p);
            store(p, player);
        }
    }
    bool touch(tp::ThreePathPlayer &, const tp::Box &b)
    {
        Hitbox h{ b.left, b.top, b.right, b.bottom };
        return Player_CheckCollisionTouch(player, self, &h) != 0;
    }
};

void ThreePath_Update(void)
{
    Glue glue{ reinterpret_cast<uint8 *>(SceneInfo->entity) };
    tp::ThreePathEntity self;
    load(self, glue.self);
    tp::update(self, 1, glue);
}

void ThreePath_LateUpdate(void) {}

void ThreePath_StaticUpdate(void) {}

void ThreePath_Draw(void) {}

void ThreePath_Create(void *data)
{
    (void)data;
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    tp::ThreePathEntity self;
    load(self, e);
    tp::create(self);
    store(self, e);
}

void ThreePath_StageLoad(void) {}

} // namespace

void ThreePath_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&ThreePath), "ThreePath", sizeof(EntityThreePath), sizeof(ObjectThreePath),
                        ThreePath_Update, ThreePath_LateUpdate, ThreePath_StaticUpdate, ThreePath_Draw, ThreePath_Create,
                        ThreePath_StageLoad, nullptr, nullptr, nullptr, nullptr);
}

} // namespace s3k
