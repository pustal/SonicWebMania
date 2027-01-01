// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "drill_mobile.hpp"
#include "lbz_ride.hpp"
#include "mgz_act2.hpp"
#include "mgz_badniks.hpp"
#include "mgz_gakin.hpp"
#include "mgz_hazards.hpp"
#include "mgz_setup.hpp"
#include "platform_control.hpp"
#include "soundboard.hpp"
#include "tile_platform.hpp"
#include "yoyo_pulley.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace mg = s3k_mgz;
namespace yo = s3k_yoyo;
namespace gk = s3k_gakin;
namespace mb = s3k_mgz_badniks;
namespace pc = s3k_platform_control;
namespace tp = s3k_tile_platform;
namespace dr = s3k_drill;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }

} // namespace

bool ScreenWrap_Get(int32 &way, int32 &buffer)
{
    if (!w.has(kScreenWrap) || w.st(kScreenWrap).u64(mg::kWrapFirst) == 0)
        return false;
    const Ent wrap = entity_at(w.st(kScreenWrap).u64(mg::kWrapFirst));
    way            = wrap.i32(mg::kWrapWay);
    buffer         = wrap.i32(mg::kWrapBuffer);
    return true;
}

bool MGZ_RunPlatform(uint8 *platform, std::uint64_t callback)
{
    const Ent e{ platform };
    if (callback == pc::kGoes) {
        pc::platform_goes(e, w);
        return true;
    }
    if (tp::run(e, callback, w))
        return true;
    return w.is(e, kSpikeColumn) && mg::column_state(e, callback, w);
}

void MGZ_ActEnd() { gk::act_end(w); }
bool MGZ_Act2End(std::uint64_t callback)
{
    if (callback == mg::kEndInAir)
        mg::end_in_air(w);
    else if (callback == mg::kEndOnGround)
        mg::end_on_ground(w);
    else
        return false;
    return true;
}

void MGZ_Register()
{
    // Before the DashWheel, whose StageLoad adds a sound.
    RegisterRaw<0x60>(
        kSoundboard, "Soundboard", 0x548, nullptr, [] {
            pc::soundboard_static_update(w, [](std::uint64_t check) {
                return check == s3k_lbz::kDeathEggRumble ? s3k_lbz::egg_rumble(w) : s3k_soundboard::Sound{};
            });
        }, nullptr, nullptr,
        [] { s3k_soundboard::stage_load(w.st(kSoundboard)); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, s3k_soundboard::static_load); });
    RegisterRaw<0x98>(
        kPlatformControl, "PlatformControl", 0x6, [] { pc::update(RawSelf(), w); }, nullptr, nullptr, [](void *) { pc::create(RawSelf(), w); },
        nullptr,
        [] {
            const uint8 id = Id(kPlatformControl);
            RSDK.SetEditableVar(VAR_INT32, "nodeCount", id, pc::kCtlNodes);
            RSDK.SetEditableVar(VAR_INT32, "childCount", id, pc::kCtlPlatforms);
            RSDK.SetEditableVar(VAR_INT32, "speed", id, pc::kCtlSpeed);
            RSDK.SetEditableVar(VAR_BOOL, "setActive", id, pc::kCtlStart);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, pc::kCtlType);
            RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, pc::kCtlTag);
            RSDK.SetEditableVar(VAR_BOOL, "resetOffscreen", id, pc::kCtlResets);
        },
        nullptr);
    RegisterRaw<0x88>(
        kPlatformNode, "PlatformNode", 0x6, nullptr, nullptr, nullptr, nullptr, nullptr,
        [] { RSDK.SetEditableVar(VAR_INT32, "nodeFlag", Id(kPlatformNode), pc::kNodeFlag); }, nullptr);
    RegisterRaw<0x60>(
        kMGZSetup, "S3K_MGZSetup", 0x34, nullptr,
        [] {
            if (Zone)
                mg::setup_static_update(w);
        },
        nullptr, nullptr, [] { mg::setup_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, mg::setup_static_load); });
    RegisterRaw<0xa0>(
        kScreenWrap, "ScreenWrap", 0x88, nullptr, [] { mg::wrap_static_update(w); }, nullptr, [](void *) { mg::wrap_create(RawSelf(), w); },
        [] { mg::wrap_stage_load(w); },
        [] {
            const uint8 id = Id(kScreenWrap);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, mg::kWrapType);
            RSDK.SetEditableVar(VAR_VECTOR2, "buffer", id, mg::kWrapWay);
            RSDK.SetEditableVar(VAR_BOOL, "deactivated", id, mg::kWrapOff);
        },
        [](ObjectRaw *object) { KeepHeader(object, mg::wrap_static_load); }, [] { mg::wrap_late_update(RawSelf(), w); });
    RegisterRaw<0xe0>(
        kSpikeFlail, "SpikeFlail", 0x30, [] { mg::flail_update(RawSelf(), w); }, [] { mg::flail_static_update(w); },
        [] { mg::flail_draw(RawSelf(), w); }, [](void *) { mg::flail_create(RawSelf(), w); }, [] { mg::flail_stage_load(w); },
        [] {
            const uint8 id = Id(kSpikeFlail);
            RSDK.SetEditableVar(VAR_UINT8, "chainLength", id, mg::kFlailLength);
            RSDK.SetEditableVar(VAR_UINT16, "phase512", id, mg::kFlailPhase);
            RSDK.SetEditableVar(VAR_BOOL, "vertical", id, mg::kFlailVertical);
            RSDK.SetEditableVar(VAR_BOOL, "flipPost", id, mg::kFlailFlip);
        },
        [](ObjectRaw *object) { KeepHeader(object, mg::flail_static_load); });
    RegisterRaw<0x150>(
        kSpikeColumn, "SpikeColumn", 0x28, [] { mg::column_update(RawSelf(), w); }, [] { mg::column_static_update(w); },
        [] { mg::column_draw(RawSelf(), w); },
        [](void *data) { mg::column_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { mg::column_stage_load(w); },
        [] {
            const uint8 id = Id(kSpikeColumn);
            RSDK.SetEditableVar(VAR_ENUM, "type", id, mg::kColType);
            RSDK.SetEditableVar(VAR_VECTOR2, "distOffset", id, mg::kColWay);
        },
        [](ObjectRaw *object) { KeepHeader(object, mg::column_static_load); });
    RegisterRaw<0x108>(
        kDashWheel, "DashWheel", 0x9c, [] { mg::wheel_update(RawSelf(), w); }, [] { mg::wheel_static_update(w); },
        [] { mg::wheel_draw(RawSelf(), w); }, [](void *) { mg::wheel_create(RawSelf(), w); }, [] { mg::wheel_stage_load(w); },
        [] {
            const uint8 id = Id(kDashWheel);
            RSDK.SetEditableVar(VAR_UINT8, "tag", id, mg::kWheelTag);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(mg::kWheelSide));
        },
        [](ObjectRaw *object) { KeepHeader(object, mg::wheel_static_load); });
    RegisterRaw<0xa8>(
        kSinkingSand, "SinkingSand", 0x6, [] { mg::sand_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { mg::sand_create(RawSelf(), w); },
        nullptr,
        [] {
            const uint8 id = Id(kSinkingSand);
            RSDK.SetEditableVar(VAR_ENUM, "type", id, mg::kSandType);
            RSDK.SetEditableVar(VAR_UINT16, "size", id, mg::kSandSize);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
        },
        nullptr);
    RegisterRaw<0xc8>(
        kRelief, "Relief", 0x22, [] { gk::relief_update(RawSelf(), w); }, nullptr, [] { gk::relief_draw(RawSelf(), w); },
        [](void *data) { gk::relief_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { gk::relief_stage_load(w); },
        [] {
            const uint8 id = Id(kRelief);
            RSDK.SetEditableVar(VAR_UINT8, "tag", id, gk::kTag);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(gk::kSide));
            RSDK.SetEditableVar(VAR_INT8, "health", id, gk::kHits);
        },
        [](ObjectRaw *object) { KeepHeader(object, gk::relief_static_load); });
    RegisterRaw<0xe0>(
        kGakin, "Gakin", 0x5c, [] { gk::update(RawSelf(), w); }, [] { gk::static_update(w); }, [] { gk::draw(RawSelf(), w); },
        [](void *data) { gk::create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); }, [] { gk::stage_load(w); },
        [] {
            const uint8 id = Id(kGakin);
            RSDK.SetEditableVar(VAR_INT8, "type", id, gk::kType);
            RSDK.SetEditableVar(VAR_UINT8, "tag", id, gk::kTag);
        },
        [](ObjectRaw *object) { KeepHeader(object, gk::static_load); });
    RegisterRaw<0xb0>(
        kHarisenbo, "Harisenbo", 0x10, [] { mb::harisenbo_update(RawSelf(), w); }, nullptr, [] { mb::harisenbo_draw(RawSelf(), w); },
        [](void *data) { mb::harisenbo_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { mb::harisenbo_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "direction", Id(kHarisenbo), s3k_layout::host(mb::kSide)); },
        [](ObjectRaw *object) { KeepHeader(object, mb::harisenbo_static_load); });
    RegisterRaw<0xc0>(
        kTogemane, "Togemane", 0x20, [] { mb::togemane_update(RawSelf(), w); }, nullptr, [] { mb::togemane_draw(RawSelf(), w); },
        [](void *data) { mb::togemane_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { mb::togemane_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, mb::togemane_static_load); });
    RegisterRaw<tp::kEntitySize>(
        kTilePlatform, "TilePlatform", 0x30, [] { Platform_UpdateEntity(RawSelf().p); }, nullptr, [] { tp::draw(RawSelf(), w); },
        [](void *) { tp::create(RawSelf(), w); }, [] { tp::stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0xf8>(
        kDrillMobile, "DrillMobile", 0x48, [] { dr::update(RawSelf(), w); }, [] { dr::static_update(w); }, [] { dr::draw(RawSelf(), w); },
        [](void *data) { dr::create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); }, [] { dr::stage_load(w); },
        [] {
            const uint8 id = Id(kDrillMobile);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, dr::kKind);
            RSDK.SetEditableVar(VAR_UINT8, "sequenceID", id, dr::kSequence);
        },
        [](ObjectRaw *object) { KeepHeader(object, dr::static_load); });
    RegisterRaw<0x130>(
        kYoyoPulley, "YoyoPulley", 0x10, [] { yo::update(RawSelf(), w); }, nullptr, [] { yo::draw(RawSelf(), w); },
        [](void *) { yo::create(RawSelf(), w); }, [] { yo::stage_load(w); },
        [] {
            const uint8 id = Id(kYoyoPulley);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(yo::kSide));
            RSDK.SetEditableVar(VAR_UINT8, "pullDir", id, yo::kPullsIn);
            RSDK.SetEditableVar(VAR_INT32, "angle", id, s3k_layout::host(0x28));
            RSDK.SetEditableVar(VAR_INT32, "length", id, yo::kLength);
            RSDK.SetEditableVar(VAR_INT32, "speed", id, yo::kSpeed);
        },
        nullptr);
}

} // namespace s3k
