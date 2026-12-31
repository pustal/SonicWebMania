// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include "EntityLayout.hpp"
#include "plane_switch.hpp"

namespace s3k {

ObjectPlaneSwitch *PlaneSwitch = nullptr;

namespace {

namespace sp = s3k_plane_switch;
using s3k_layout::load;
using s3k_layout::store;

sp::ZoneGroups LoadZoneGroups()
{
    sp::ZoneGroups z;
    if (Zone) {
        z.g25e = Zone->drawGroups[2];
        z.g25f = Zone->drawGroups[3];
        z.g260 = Zone->drawGroups[4];
        z.g261 = Zone->drawGroups[5];
        z.g262 = Zone->drawGroups[6];
    }
    return z;
}

struct Glue {
    int32 sin256(int32 angle) const { return RSDK.Sin256(angle); }
    int32 cos256(int32 angle) const { return RSDK.Cos256(angle); }
    template <class F> void for_each_passer(int kind, F f)
    {
        if (kind != 0 || !Player)
            return; // kind 1: the CompItem class, not here
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            uint8 *e = static_cast<uint8 *>(entityPtr);
            sp::Passer p;
            load(p, e);
            f(p);
            store(p, e);
        }
    }
};

void PlaneSwitch_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sp::PlaneSwitchEntity self;
    load(self, e);
    Glue glue;
    sp::update(self, LoadZoneGroups(), false, glue);
    store(self, e);
}

void PlaneSwitch_LateUpdate(void) {}
void PlaneSwitch_StaticUpdate(void) {}
void PlaneSwitch_Draw(void) {}

void PlaneSwitch_Create(void *data)
{
    (void)data;
    if (SceneInfo->inEditor)
        return;
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    sp::PlaneSwitchEntity self;
    load(self, e);
    Glue glue;
    sp::create(self, LoadZoneGroups(), glue);
    store(self, e);
}

void PlaneSwitch_StageLoad(void) {}

void PlaneSwitch_Serialize(void)
{
    const uint8 id = static_cast<uint8>(PlaneSwitch->classID);
    RSDK.SetEditableVar(VAR_INT32, "flags", id, 0x60);
    RSDK.SetEditableVar(VAR_INT32, "size", id, 0x64);
    RSDK.SetEditableVar(VAR_INT32, "angle", id, static_cast<int32>(offsetof(EntityPlaneSwitch, angle)));
    RSDK.SetEditableVar(VAR_UINT8, "onPath", id, 0x68);
}

} // namespace

void PlaneSwitch_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&PlaneSwitch), "PlaneSwitch", sizeof(EntityPlaneSwitch), sizeof(ObjectPlaneSwitch),
                        PlaneSwitch_Update, PlaneSwitch_LateUpdate, PlaneSwitch_StaticUpdate, PlaneSwitch_Draw, PlaneSwitch_Create,
                        PlaneSwitch_StageLoad, nullptr, nullptr, PlaneSwitch_Serialize, nullptr);
}

} // namespace s3k
