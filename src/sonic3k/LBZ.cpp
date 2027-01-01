// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "lbz_doors.hpp"
#include "lbz_setup.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace lb = s3k_lbz;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }
std::uint64_t Data(void *data) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(data))); }

} // namespace

void LBZ_Register()
{
    RegisterRaw<0x70>(
        kLBZSetup, "S3K_LBZSetup", 0x78, nullptr,
        [] {
            if (Zone)
                lb::setup_static_update(w);
        },
        nullptr, nullptr, [] { lb::setup_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, lb::setup_static_load); });
    RegisterRaw<0x98>(
        kExhaustPort, "ExhaustPort", 0x8, [] { lb::port_update(RawSelf(), w); }, nullptr, nullptr,
        [](void *data) { lb::port_create(RawSelf(), Data(data), w); }, [] { lb::port_stage_load(w); },
        [] {
            const uint8 id = Id(kExhaustPort);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kPortType);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_VECTOR2, "size", id, lb::kPortSize);
            RSDK.SetEditableVar(VAR_INT32, "travelSpeed", id, lb::kPortSpeed);
        },
        nullptr);
    RegisterRaw<0xd8>(
        kDoorTrigger, "DoorTrigger", 0x6, [] { lb::lamp_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), lb::kLampSprite); },
        [](void *) { lb::lamp_create(RawSelf(), w); }, [] { lb::lamp_stage_load(w); },
        [] {
            const uint8 id = Id(kDoorTrigger);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_UINT8, "tag", id, lb::kLampTag);
        },
        nullptr);
    RegisterRaw<0xc8>(
        kReversingDoor, "ReversingDoor", 0x6, [] { lb::door_update(RawSelf(), w); }, nullptr, [] { lb::door_draw(RawSelf(), w); },
        [](void *data) { lb::door_create(RawSelf(), Data(data), w); }, [] { lb::door_stage_load(w); },
        [] {
            const uint8 id = Id(kReversingDoor);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kDoorType);
            RSDK.SetEditableVar(VAR_UINT8, "length", id, lb::kDoorLength);
            RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, lb::kDoorTag);
        },
        nullptr);
    RegisterRaw<0xb8>(
        kLBZFlamethrower, "LBZFlamethrower", 0x6, [] { lb::flame_update(RawSelf(), w); }, nullptr, [] { lb::flame_draw(RawSelf(), w); },
        [](void *) { lb::flame_create(RawSelf(), w); }, [] { lb::flame_stage_load(w); },
        [] {
            const uint8 id = Id(kLBZFlamethrower);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_UINT16, "interval", id, lb::kFlameEvery);
            RSDK.SetEditableVar(VAR_UINT16, "intervalOffset", id, lb::kFlameAfter);
        },
        nullptr);
}

} // namespace s3k
