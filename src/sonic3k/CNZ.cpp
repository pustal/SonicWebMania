// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "cnz_act2.hpp"
#include "cnz_badniks.hpp"
#include "cnz_barrel.hpp"
#include "cnz_bowling.hpp"
#include "cnz_bumpers.hpp"
#include "cnz_carriers.hpp"
#include "cnz_graviton.hpp"
#include "cnz_setup.hpp"
#include "cnz_tubes.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace cb = s3k_cnz_badniks;
namespace cn = s3k_cnz;
namespace hz = s3k_hcz;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }
std::int64_t Data(void *data) { return static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(data)); }
void Direction_Serialize(Cls c) { RSDK.SetEditableVar(VAR_UINT8, "direction", Id(c), s3k_layout::host(cb::kSide)); }

} // namespace

bool CNZ_RunPlatform(uint8 *platform, std::uint64_t callback)
{
    const Ent e{ platform };
    return (w.is(e, kBarrel) && cn::barrel_state(e, callback, w)) || (w.is(e, kJumpInflator) && cn::inflator_state(e, callback, w));
}

void CNZ_ActEnd() { cn::setup_act_end(w); }
void CNZ_Act2End() { cn::outro_begin(w); }

bool CNZ_RunStep(uint8 *sequence, std::uint64_t step, bool &done)
{
    const Ent seq{ sequence };
    return cn::run_step(step, seq, done, w) || cn::run_outro_step(step, seq, done, w);
}

void CNZ_Register()
{
    RegisterRaw<0x60>(
        kCNZSetup, "S3K_CNZSetup", 0x294, nullptr,
        [] {
            if (Zone)
                cn::setup_static_update(w);
        },
        nullptr, nullptr, [] { cn::setup_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, cn::setup_static_load); });
    RegisterRaw<0xe0>(
        kCircleBumper, "CircleBumper", 0x10, [] { cn::bumper_update(RawSelf(), w); }, nullptr, [] { cn::bumper_draw(RawSelf(), w); },
        [](void *) { cn::bumper_create(RawSelf(), w); }, [] { cn::bumper_stage_load(w); },
        [] {
            const uint8 id = Id(kCircleBumper);
            RSDK.SetEditableVar(VAR_INT32, "hitCount", id, cn::kBmpHits);
            RSDK.SetEditableVar(VAR_INT32, "type", id, cn::kBmpType);
            RSDK.SetEditableVar(VAR_VECTOR2, "amplitude", id, cn::kBmpWay);
            RSDK.SetEditableVar(VAR_INT32, "speed", id, cn::kBmpSpeed);
            RSDK.SetEditableVar(VAR_INT32, "angle", id, s3k_layout::host(0x28));
        },
        nullptr);
    RegisterRaw<0x90>(
        kBalloon, "Balloon", 0x16, [] { cn::balloon_update(RawSelf(), w); }, nullptr, [] { cn::balloon_draw(RawSelf(), w); },
        [](void *data) { cn::balloon_create(RawSelf(), static_cast<std::uint64_t>(Data(data)), w); }, [] { cn::balloon_stage_load(w); },
        [] {
            const uint8 id = Id(kBalloon);
            RSDK.SetEditableVar(VAR_UINT8, "color", id, cn::kBalColour);
            RSDK.SetEditableVar(VAR_BOOL, "bubbles", id, cn::kBalBubbles);
        },
        [](ObjectRaw *object) { KeepHeader(object, cn::balloon_static_load); });
    RegisterRaw<0x70>(
        kBoostRing, "BoostRing", 0x18, [] { cn::ring_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { cn::ring_create(RawSelf(), w); },
        [] { cn::ring_stage_load(w); },
        [] {
            const uint8 id = Id(kBoostRing);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_UINT8, "size", id, cn::kRingSize);
        },
        nullptr);
    RegisterRaw<0x70>(
        kTriangleBump, "TriangleBump", 0x6, [] { cn::triangle_update(RawSelf(), w); }, nullptr, nullptr,
        [](void *) { cn::triangle_create(RawSelf(), w); }, [] { cn::triangle_stage_load(w); },
        [] {
            const uint8 id = Id(kTriangleBump);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_INT16, "size", id, cn::kTriSize);
        },
        nullptr);
    RegisterRaw<0x98>(
        kCannon, "Cannon", 0x14, [] { cn::cannon_update(RawSelf(), w); }, nullptr, [] { cn::cannon_draw(RawSelf(), w); },
        [](void *) { cn::cannon_create(RawSelf(), w); }, [] { cn::cannon_stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, cn::cannon_static_load); });
    RegisterRaw<0xb0>(
        kWireCylinder, "WireCylinder", 0x16, [] { cn::cylinder_update(RawSelf(), w); }, [] { cn::cylinder_static_update(w); }, nullptr,
        [](void *) { cn::cylinder_create(RawSelf(), w); }, [] { cn::cylinder_stage_load(w); },
        [] {
            const uint8 id = Id(kWireCylinder);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_UINT8, "size", id, cn::kCylSize);
        },
        [](ObjectRaw *object) { KeepHeader(object, cn::cylinder_static_load); });
    RegisterRaw<0x88>(
        kStripedPole, "StripedPole", 0xc, [] { cn::pole_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { cn::pole_create(RawSelf(), w); },
        nullptr, [] { RSDK.SetEditableVar(VAR_UINT8, "direction", Id(kStripedPole), s3k_layout::host(0x56)); }, nullptr);
    RegisterRaw<0xf8>(
        kJumpInflator, "JumpInflator", 0x8, [] { Platform_UpdateEntity(RawSelf().p); }, nullptr, [] { cn::inflator_draw(RawSelf(), w); },
        [](void *) { cn::inflator_create(RawSelf(), w); }, [] { cn::inflator_stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0x120>(
        kBarrel, "Barrel", 0x28, [] { Platform_UpdateEntity(RawSelf().p); }, nullptr,
        [] { w.draw_at(RawSelf(), cn::kBarSprite, RawSelf().i32(cn::kBarAt), RawSelf().i32(cn::kBarAt + 4)); },
        [](void *data) { cn::barrel_create(RawSelf(), Data(data), w); }, [] { cn::barrel_stage_load(w); },
        [] {
            const uint8 id = Id(kBarrel);
            RSDK.SetEditableVar(VAR_INT32, "type", id, cn::kBarType);
            RSDK.SetEditableVar(VAR_VECTOR2, "amplitude", id, cn::kBarWay);
            RSDK.SetEditableVar(VAR_INT32, "speed", id, cn::kBarSpeed);
        },
        [](ObjectRaw *object) { KeepHeader(object, cn::barrel_static_load); });
    RegisterRaw<0xe8>(
        kOneWayDoor, "OneWayDoor", 0x8, [] { hz::door_update<kOneWayDoor>(RawSelf(), w); }, nullptr, [] { hz::door_draw(RawSelf(), w); },
        [](void *) { hz::door_create<kOneWayDoor>(RawSelf(), w); },
        [] {
            RawGlue::drop_links();
            cn::one_way_door_stage_load(w);
        },
        [] {
            const uint8 id = Id(kOneWayDoor);
            RSDK.SetEditableVar(VAR_INT32, "length", id, hz::kDoorLength);
            RSDK.SetEditableVar(VAR_INT32, "duration", id, hz::kDoorDuration);
            RSDK.SetEditableVar(VAR_UINT8, "orientation", id, hz::kDoorSide);
            RSDK.SetEditableVar(VAR_UINT8, "detectDirection", id, hz::kDoorDetect);
            RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, hz::kDoorTag);
        },
        nullptr);
    RegisterRaw<0x120>(
        kTwistedTubes, "TwistedTubes", 0x24, [] { cn::tubes_update(RawSelf(), w); }, nullptr, [] { cn::tubes_draw(RawSelf(), w); },
        [](void *data) { cn::tubes_create(RawSelf(), static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), w); },
        [] { cn::tubes_stage_load(w); }, [] { RSDK.SetEditableVar(VAR_UINT8, "height", Id(kTwistedTubes), cn::kTubesHeight); },
        [](ObjectRaw *object) { KeepHeader(object, cn::tubes_static_load); });
    RegisterRaw<0x128>(
        kTransportTube, "TransportTube", 0x1c, [] { cn::tube_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { cn::tube_create(RawSelf(), w); },
        [] { cn::tube_stage_load(w); },
        [] {
            const uint8 id = Id(kTransportTube);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, cn::kTubeType);
            RSDK.SetEditableVar(VAR_UINT8, "dirMask", id, cn::kTubeWays);
        },
        [](ObjectRaw *object) { KeepHeader(object, cn::tube_static_load); });
    RegisterRaw<0x80>(
        kTrapDoor, "TrapDoor", 0x18, [] { cn::trap_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), cn::kTrapSprite); },
        [](void *) { cn::trap_create(RawSelf(), w); }, [] { cn::trap_stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, cn::trap_static_load); });
    RegisterRaw<0xf8>(
        kBowlingSpin, "BowlingSpin", 0x2c, [] { cn::bowl_update(RawSelf(), w); }, [] { cn::bowl_static_update(w); },
        [] { w.draw(RawSelf(), cn::kBowlSprite); }, [](void *data) { cn::bowl_create(RawSelf(), static_cast<int>(Data(data)), w); },
        [] { cn::bowl_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, cn::bowl_static_load); });
    RegisterRaw<0x98>(
        kLightManage, "LightManage", 0x28, [] { cn::light_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { cn::light_create(RawSelf(), w); },
        [] { cn::light_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, cn::light_static_load); });
    RegisterRaw<0x80>(
        kLightbulb, "Lightbulb", 0x6, [] { cn::bulb_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), cn::kBulbSprite); },
        [](void *) { cn::bulb_create(RawSelf(), w); }, [] { cn::bulb_stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0xf8>(
        kGravitonMobile, "GravitonMobile", 0x50, [] { cn::grav_update(RawSelf(), w); }, [] { cn::grav_static_update(w); },
        [] { cn::grav_draw(RawSelf(), w); }, [](void *data) { cn::grav_create(RawSelf(), static_cast<std::uint64_t>(Data(data)), w); },
        [] { cn::grav_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, cn::grav_static_load); });
    RegisterRaw<0xc0>(
        kCNZ2Outro, "S3K_CNZ2Outro", 0x10, [] { cn::outro_update(RawSelf(), w); }, nullptr, [] { cn::outro_draw(RawSelf(), w); },
        [](void *data) { cn::outro_create(RawSelf(), static_cast<std::uint64_t>(Data(data)), w); }, [] { cn::outro_stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0x98>(
        kShellStar, "ShellStar", 0x16, [] { cb::shell_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), cb::kShellSprite); },
        [](void *data) { cb::shell_create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { cb::shell_stage_load(w); },
        [] { Direction_Serialize(kShellStar); }, [](ObjectRaw *object) { KeepHeader(object, s3k_badniks::frames14_static_load); });
    RegisterRaw<0xd8>(
        kHalogen, "Halogen", 0xe, [] { cb::lamp_update(RawSelf(), w); }, nullptr, [] { cb::lamp_draw(RawSelf(), w); },
        [](void *) { cb::lamp_create(RawSelf(), w); }, [] { cb::lamp_stage_load(w); }, [] { Direction_Serialize(kHalogen); },
        [](ObjectRaw *object) { KeepHeader(object, s3k_badniks::puff_static_load); });
    RegisterRaw<0xb0>(
        kSparkle, "Sparkle", 0x20, [] { cb::spark_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), cb::kSparkSprite); },
        [](void *data) { cb::spark_create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { cb::spark_stage_load(w); },
        [] { Direction_Serialize(kSparkle); }, [](ObjectRaw *object) { KeepHeader(object, cb::spark_static_load); });
}

} // namespace s3k
