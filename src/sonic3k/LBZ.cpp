// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "halfway.hpp"
#include "hang_point.hpp"
#include "lbz_act_end.hpp"
#include "lbz_badniks.hpp"
#include "lbz_ball_shooter.hpp"
#include "lbz_beam_rocket.hpp"
#include "lbz_big_arm.hpp"
#include "lbz_death_egg.hpp"
#include "lbz_pipes.hpp"
#include "lbz_rides.hpp"
#include "lbz_setup.hpp"
#include "lbz_space.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace lb = s3k_lbz;
namespace hp = s3k_hang_point;
namespace hw = s3k_halfway;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }
std::uint64_t Data(void *data) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(data))); }

} // namespace

bool LBZ_RunPlatform(uint8 *platform, std::uint64_t callback)
{
    const Ent e{ platform };
    if (callback == lb::kColumnFalls) {
        lb::column_falls(e, w);
        return true;
    }
    if (!w.is(e, kPneumaticTube) || !lb::is_tube_state(callback))
        return false;
    lb::tube_state(e, callback, w);
    return true;
}

void (*LBZ_SpaceLines(std::uint64_t callback))(ScanlineInfo *)
{
    static_assert(sizeof(ScanlineInfo) == 16 && offsetof(ScanlineInfo, position) == 0);
    const auto run = [](std::uint64_t which, ScanlineInfo *lines) { lb::space_scan(which, { reinterpret_cast<uint8 *>(lines) }, w); };
    static const auto scan = run;
    switch (callback) {
        case lb::kScanSpace: return [](ScanlineInfo *lines) { scan(lb::kScanSpace, lines); };
        case lb::kScanSky: return [](ScanlineInfo *lines) { scan(lb::kScanSky, lines); };
        case lb::kScanSky2: return [](ScanlineInfo *lines) { scan(lb::kScanSky2, lines); };
        default: return [](ScanlineInfo *lines) { scan(lb::kScanPlain, lines); };
    }
}

bool LBZ_RunDebris(uint8 *debris, std::uint64_t callback)
{
    const Ent d{ debris };
    switch (callback) {
        case lb::kSpoutDrop: lb::spout_drop(d, w); return true;
        default: return lb::run_egg_debris(d, callback, w);
    }
}
bool LBZ_DrawDebris(uint8 *debris, std::uint64_t callback)
{
    if (callback != lb::kEggmanDrawn)
        return false;
    lb::fleeing_draw({ debris }, w);
    return true;
}
bool LBZ_Act2End(std::uint64_t callback)
{
    switch (callback) {
        case lb::kAfterResults: lb::after_results(w); return true;
        case lb::kAfterCapsule: lb::after_capsule(w); return true;
        default: return false;
    }
}

void LBZ_ActEnd() { lb::act_end(w); }

void LBZ_Register()
{
    RegisterRaw<0x70>(
        kLBZSetup, "S3K_LBZSetup", 0x7c, nullptr, // and the time of the sea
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
    RegisterRaw<0xb8>(
        kSlapLauncher, "SlapLauncher", 0x6, [] { lb::slap_update(RawSelf(), w); }, nullptr, [] { lb::slap_draw(RawSelf(), w); },
        [](void *data) { lb::slap_create(RawSelf(), Data(data), w); }, [] { lb::slap_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "startDir", Id(kSlapLauncher), lb::kSlapSide); }, nullptr);
    RegisterRaw<0xd8>(
        kTeacup, "Teacup", 0xc, [] { lb::cup_update(RawSelf(), w); }, nullptr, [] { lb::cup_draw(RawSelf(), w); },
        [](void *data) { lb::cup_create(RawSelf(), Data(data), w); }, [] { lb::cup_stage_load(w); },
        [] {
            const uint8 id = Id(kTeacup);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kCupType);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, lb::kCupSide);
            RSDK.SetEditableVar(VAR_INT32, "startAngle", id, lb::kCupAngle);
            RSDK.SetEditableVar(VAR_INT8, "moveCount", id, lb::kCupMoves);
            RSDK.SetEditableVar(VAR_BOOL, "fling", id, lb::kCupFling);
            RSDK.SetEditableVar(VAR_BOOL, "suckAtBase", id, lb::kCupSuck);
            RSDK.SetEditableVar(VAR_BOOL, "lockPlayer", id, lb::kCupLock);
        },
        nullptr, [] { lb::cup_late_update(RawSelf(), w); });
    RegisterRaw<0x140>(
        kPneumaticTube, "PneumaticTube", 0xc, [] { lb::tube_update(RawSelf(), w); }, nullptr, [] { lb::tube_draw(RawSelf(), w); },
        [](void *data) { lb::tube_create(RawSelf(), Data(data), w); }, [] { lb::tube_stage_load(w); },
        [] {
            const uint8 id = Id(kPneumaticTube);
            RSDK.SetEditableVar(VAR_INT32, "type", id, lb::kTubeType);
            RSDK.SetEditableVar(VAR_BOOL, "isClosed", id, lb::kTubeClosed);
            RSDK.SetEditableVar(VAR_BOOL, "respawn", id, 0xfc);
        },
        nullptr, [] { lb::tube_late_update(RawSelf(), w); });
    RegisterRaw<0x108>(
        kZipline, "Zipline", 0xe, [] { lb::zip_update(RawSelf(), w); }, nullptr, [] { lb::zip_draw(RawSelf(), w); },
        [](void *) { lb::zip_create(RawSelf(), w); }, [] { lb::zip_stage_load(w); },
        [] {
            const uint8 id = Id(kZipline);
            RSDK.SetEditableVar(VAR_INT32, "length", id, lb::kZipLength);
            RSDK.SetEditableVar(VAR_INT32, "offLeft", id, lb::kZipLeft);
            RSDK.SetEditableVar(VAR_INT32, "offRight", id, lb::kZipRight);
        },
        nullptr);
    RegisterRaw<0xc8>(
        kKeroppo, "Keroppo", lb::kKeroStatic, [] { lb::kero_update(RawSelf(), w); }, nullptr, [] { lb::kero_draw(RawSelf(), w); },
        [](void *data) { lb::kero_create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { lb::kero_stage_load(w); },
        [] {
            const uint8 id = Id(kKeroppo);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kKeroKind);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, lb::kKeroWay);
            RSDK.SetEditableVar(VAR_UINT8, "orbCount", id, lb::kKeroOrbs);
            RSDK.SetEditableVar(VAR_INT8, "speed", id, lb::kKeroSpeed);
        },
        nullptr);
    RegisterRaw<0xe0>(
        kLaser, "Laser", lb::kLaserStatic, [] { lb::laser_update(RawSelf(), w); }, nullptr, [] { lb::laser_draw(RawSelf(), w); },
        [](void *) { lb::laser_create(RawSelf(), w); }, [] { lb::laser_stage_load(w); },
        [] {
            const uint8 id = Id(kLaser);
            RSDK.SetEditableVar(VAR_INT32, "range", id, lb::kLaserRange);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, lb::kLaserWay);
        },
        nullptr);
    RegisterRaw<0xd8>(
        kMoeve, "Moeve", lb::kGullStatic, [] { lb::gull_update(RawSelf(), w); }, nullptr, [] { lb::gull_draw(RawSelf(), w); },
        [](void *) { lb::gull_create(RawSelf(), w); }, [] { lb::gull_stage_load(w); },
        [] {
            const uint8 id = Id(kMoeve);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kGullKind);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, lb::kGullWay);
            RSDK.SetEditableVar(VAR_VECTOR2, "targetOff", id, lb::kGullOffset);
            RSDK.SetEditableVar(VAR_VECTOR2, "speedCap", id, lb::kGullSpeed);
        },
        nullptr);
    RegisterRaw<0x160>(
        kDenden, "Denden", lb::kSnailStatic, [] { lb::snail_update(RawSelf(), w); }, nullptr, [] { lb::snail_draw(RawSelf(), w); },
        [](void *) { lb::snail_create(RawSelf(), w); }, [] { lb::snail_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "startDir", Id(kDenden), lb::kSnailWay); },
        [](ObjectRaw *object) { KeepHeader(object, lb::snail_static_load); });
    RegisterRaw<0x1e0>(
        kTwinHammer, "TwinHammer", lb::kHamStatic, [] { lb::ham_update(RawSelf(), w); }, [] { lb::ham_static_update(w); },
        [] { lb::ham_draw(RawSelf(), w); }, [](void *) { lb::ham_create(RawSelf(), w); }, [] { lb::ham_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_INT16, "offset", Id(kTwinHammer), lb::kHamOffset); },
        [](ObjectRaw *object) { KeepHeader(object, lb::ham_static_load); });
    RegisterRaw<0x250>(
        kLatchCrate, "LatchCrate", 0x8, [] { lb::crate_update(RawSelf(), w); }, nullptr, [] { lb::crate_draw(RawSelf(), w); },
        [](void *data) { lb::crate_create(RawSelf(), Data(data), w); }, [] { lb::crate_stage_load(w); },
        [] {
            const uint8 id = Id(kLatchCrate);
            RSDK.SetEditableVar(VAR_BOOL, "setOpen", id, lb::kCrateOpen);
            RSDK.SetEditableVar(VAR_BOOL, "isSolid", id, lb::kCrateSolid);
        },
        nullptr);
    RegisterRaw<0x98>(
        kBreakablePipe, "BreakablePipe", 0x12c, [] { lb::pipe_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), lb::kPipeSprite); },
        [](void *) { lb::pipe_create(RawSelf(), w); }, [] { lb::pipe_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT16, "spoutID", Id(kBreakablePipe), lb::kPipeSpout); },
        [](ObjectRaw *object) { KeepHeader(object, lb::pipe_static_load); });
    RegisterRaw<0xc0>(
        kWaterSpout, "WaterSpout", 0x6, [] { lb::spout_update(RawSelf(), w); }, nullptr, [] { lb::spout_draw(RawSelf(), w); },
        [](void *data) { lb::spout_create(RawSelf(), static_cast<uint8>(Data(data)), w); }, [] { lb::spout_stage_load(w); },
        [] {
            const uint8 id = Id(kWaterSpout);
            RSDK.SetEditableVar(VAR_INT8, "type", id, lb::kSpoutType);
            RSDK.SetEditableVar(VAR_INT16, "subtype", id, lb::kSpoutHeight);
            RSDK.SetEditableVar(VAR_INT32, "parameter", id, lb::kSpoutTag);
            RSDK.SetEditableVar(VAR_BOOL, "activated", id, lb::kSpoutOn);
            RSDK.SetEditableVar(VAR_INT32, "forceOffset", id, lb::kSpoutLower);
        },
        [](ObjectRaw *object) { KeepHeader(object, lb::spout_static_load); });
    RegisterRaw<0xa0>(
        kSpinLauncher, "SpinLauncher", 0x8, [] { lb::spin_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), lb::kSpinSprite); },
        [](void *) { lb::spin_create(RawSelf(), w); }, [] { lb::spin_stage_load(w); },
        [] {
            const uint8 id = Id(kSpinLauncher);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_UINT8, "power", id, lb::kSpinPower);
        },
        [](ObjectRaw *object) { KeepHeader(object, lb::spin_static_load); });
    RegisterRaw<0xa0>(
        kScanLaser, "ScanLaser", 0x8, [] { lb::scan_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), lb::kScanSprite); },
        [](void *data) { lb::scan_create(RawSelf(), static_cast<uint8>(Data(data)), w); }, [] { lb::scan_stage_load(w); },
        [] {
            const uint8 id = Id(kScanLaser);
            RSDK.SetEditableVar(VAR_INT32, "interval", id, lb::kScanEvery);
            RSDK.SetEditableVar(VAR_INT32, "length", id, lb::kScanLength);
        },
        [](ObjectRaw *object) { KeepHeader(object, lb::spin_static_load); });
    RegisterRaw<0xa0>(
        kHangPoint, "HangPoint", 0x40, [] { hp::update(RawSelf(), w); }, [] { hp::static_update(w); }, [] { hp::draw(RawSelf(), w); },
        [](void *) { hp::create(RawSelf(), w); }, [] { hp::stage_load(w); },
        [] {
            const uint8 id = Id(kHangPoint);
            RSDK.SetEditableVar(VAR_INT32, "length", id, hp::kLength);
            RSDK.SetEditableVar(VAR_UINT8, "speed", id, hp::kSpeed);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
        },
        [](ObjectRaw *object) { KeepHeader(object, hp::static_load); });
    RegisterRaw<0xc8>(
        kBallShooter, "BallShooter", 0xf4, [] { lb::shooter_update(RawSelf(), w); }, nullptr, [] { lb::shooter_draw(RawSelf(), w); },
        [](void *data) { lb::shooter_create(RawSelf(), Data(data), w); }, [] { lb::shooter_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_INT8, "type", Id(kBallShooter), lb::kShooterType); },
        [](ObjectRaw *object) { KeepHeader(object, lb::shooter_static_load); });
    RegisterRaw<0x180>(
        kBeamRocket, "BeamRocket", 0xa, [] { lb::rocket_update(RawSelf(), w); }, nullptr, [] { lb::rocket_draw(RawSelf(), w); },
        [](void *) { lb::rocket_create(RawSelf(), w); }, [] { lb::rocket_stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0x168>(
        kBigArm, "BigArm", 0x18, [] { lb::arm_update(RawSelf(), w); }, [] { lb::arm_static_update(w); }, [] { lb::arm_draw(RawSelf(), w); },
        [](void *data) { lb::arm_create(RawSelf(), data != nullptr, w); }, [] { lb::arm_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_ENUM, "darkSky", Id(kBigArm), lb::kArmKind); },
        [](ObjectRaw *object) { KeepHeader(object, lb::arm_static_load); });
    RegisterRaw<0xa8>(
        kHalfway, "Halfway", 0x14, [] { hw::update(RawSelf(), w); }, [] { hw::static_update(w); }, [] { w.draw(RawSelf(), hw::kSprite); },
        [](void *data) { hw::create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { hw::stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "type", Id(kHalfway), hw::kType); },
        [](ObjectRaw *object) { KeepHeader(object, hw::static_load); });
}

} // namespace s3k
