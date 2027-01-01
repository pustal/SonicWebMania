// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "icz_badniks.hpp"
#include "icz_boss.hpp"
#include "icz_freezer.hpp"
#include "icz_frost.hpp"
#include "icz_ice.hpp"
#include "icz_intro.hpp"
#include "icz_setup.hpp"
#include "icz_swing.hpp"
#include "icz_trampoline.hpp"
#include "lbz_setup.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace ic = s3k_icz;
namespace bi = s3k_icedus;
namespace fm = s3k_freezer;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }
std::int64_t Data(void *data) { return static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(data)); }

/** The background's own lines: the two layers of the mountain seen from the caves stand still up and down but for the screen's part. */
void Lines(ScanlineInfo *lines, int layer, int below)
{
    if (TileLayer *l = RSDK.GetTileLayer(static_cast<uint16>(layer)))
        RSDK.ProcessParallax(l);
    ic::far_lines(ScreenInfo->position.y, ScreenInfo->size.y, below,
                  [&](int i, int32 y) { lines[i].position.y = (lines[i].position.y & 0xffff) | y; });
}
void PlainLines(ScanlineInfo *)
{
    if (TileLayer *l = RSDK.GetTileLayer(0))
        RSDK.ProcessParallax(l);
}
void NearLines(ScanlineInfo *lines) { Lines(lines, 1, ic::kNearBelow); }
void FarLines(ScanlineInfo *lines) { Lines(lines, 0, ic::kFarBelow); }

} // namespace

void RawGlue::layer_scanline(int i, std::uint64_t callback)
{
    TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
    if (!layer)
        return;
    if (s3k_lbz::is_space_scan(callback))
        layer->scanlineCallback = LBZ_SpaceLines(callback);
    else
        layer->scanlineCallback = callback == ic::kScanNear ? NearLines : callback == ic::kScanFar ? FarLines : PlainLines;
}

void ICZ_ActEnd() { bi::act_store(w); }
void ICZ_ActGoOn() { bi::act_go_on(w); }
void ICZ_Act2End() { fm::freezer_act_end(w); }

bool ICZ_RunStep(uint8 *sequence, std::uint64_t step, bool &done)
{
    if (!ic::is_snow_step(step))
        return false;
    done = ic::snow_step(step, Ent{ sequence }, w);
    return true;
}

bool ICZ_RunPlatform(uint8 *platform, std::uint64_t callback)
{
    const Ent e{ platform };
    if (w.is(e, kIceColumn) && ic::is_column_state(callback)) {
        ic::column_state(e, callback, w);
        return true;
    }
    if (w.is(e, kIceBlock) && ic::is_block_state(callback)) {
        ic::block_state(e, callback, w);
        return true;
    }
    if (w.is(e, kTrampoline) && ic::is_trampoline_state(callback)) {
        ic::trampoline_state(e, callback, w);
        return true;
    }
    if (callback == fm::kFollows) {
        fm::freezer_platform_follows(e, w);
        return true;
    }
    return s3k_icz_swing::run(e, callback, w);
}
void ICZ_SwingParts(uint8 *platform, int frame) { s3k_icz_swing::parts(Ent{ platform }, frame, w); }

void ICZ_Register()
{
    RegisterRaw<0x60>(
        kICZSetup, "S3K_ICZSetup", 0x478, nullptr,
        [] {
            if (Zone)
                ic::setup_static_update(w);
        },
        nullptr, nullptr, [] { ic::setup_stage_load(w); }, nullptr, [](ObjectRaw *object) { KeepHeader(object, ic::setup_static_load); });
    RegisterRaw<0x90>(
        kBGSwitch, "BGSwitch", 0xb0, [] { ic::switch_update(RawSelf(), w); }, nullptr, nullptr, [](void *) { ic::switch_create(RawSelf(), w); },
        [] { ic::switch_stage_load(w); },
        [] {
            const uint8 id = Id(kBGSwitch);
            RSDK.SetEditableVar(VAR_VECTOR2, "size", id, ic::kSwitchSize);
            RSDK.SetEditableVar(VAR_UINT8, "bgID", id, ic::kSwitchShows);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::switch_static_load); });
    RegisterRaw<0x108>(
        kICZ1Intro, "S3K_ICZ1Intro", 0x28, [] { ic::intro_update(RawSelf(), w); }, nullptr, [] { ic::intro_draw(RawSelf(), w); },
        [](void *data) { ic::intro_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); }, [] { ic::intro_stage_load(w); },
        [] {
            const uint8 id = Id(kICZ1Intro);
            RSDK.SetEditableVar(VAR_ENUM, "type", id, ic::kIntroType);
            RSDK.SetEditableVar(VAR_VECTOR2, "activationSize", id, ic::kIntroSize);
            RSDK.SetEditableVar(VAR_INT32, "parameter1", id, ic::kIntroParam);
            RSDK.SetEditableVar(VAR_INT32, "parameter2", id, ic::kIntroParam2);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::intro_static_load); });
    RegisterRaw<0x118>(
        kIceColumn, "IceColumn", ic::kColumnStatic, [] { ic::column_update(RawSelf(), w); },
        [] {
            if (Zone)
                ic::column_static_update(w);
        },
        [] { ic::column_draw(RawSelf(), w); }, [](void *) { ic::column_create(RawSelf(), w); }, [] { ic::column_stage_load(w); },
        [] {
            const uint8 id = Id(kIceColumn);
            RSDK.SetEditableVar(VAR_UINT8, "segmentCount", id, ic::kColumnCount);
            RSDK.SetEditableVar(VAR_UINT8, "drawType", id, ic::kColumnLook);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, ic::kColumnWay);
            RSDK.SetEditableVar(VAR_UINT8, "response", id, ic::kColumnResponse);
            RSDK.SetEditableVar(VAR_UINT8, "breakType", id, ic::kColumnBreakBy);
            RSDK.SetEditableVar(VAR_BOOL, "retract", id, ic::kColumnStays);
            RSDK.SetEditableVar(VAR_BOOL, "knuxOnly", id, ic::kColumnOnlyKnux);
            RSDK.SetEditableVar(VAR_BOOL, "enableIfKnux", id, ic::kColumnIfKnux);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::column_static_load); });
    RegisterRaw<0xc0>(
        kBreakableIce, "BreakableIce", ic::kIceStatic, [] { ic::ice_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ic::kIceShown); },
        [](void *data) { ic::ice_create(RawSelf(), Data(data), w); }, [] { ic::ice_stage_load(w); },
        [] {
            const uint8 id = Id(kBreakableIce);
            RSDK.SetEditableVar(VAR_INT8, "type", id, ic::kIceType);
            RSDK.SetEditableVar(VAR_INT8, "subtype", id, ic::kIceCount);
            RSDK.SetEditableVar(VAR_INT8, "modifier", id, ic::kIceMore);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::ice_static_load); });
    RegisterRaw<0x108>(
        kIceBlock, "IceBlock", ic::kBlockStatic, [] { ic::block_update(RawSelf(), w); }, nullptr, [] { ic::block_draw(RawSelf(), w); },
        [](void *data) { ic::block_create(RawSelf(), Data(data), w); }, [] { ic::block_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_INT8, "type", Id(kIceBlock), ic::kBlockType); },
        [](ObjectRaw *object) { KeepHeader(object, ic::block_static_load); });
    RegisterRaw<0xb0>(
        kIceHazard, "IceHazard", ic::kHazardStatic, [] { ic::hazard_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ic::kHazardShown); },
        [](void *data) { ic::hazard_create(RawSelf(), Data(data), w); }, [] { ic::hazard_stage_load(w); },
        [] {
            const uint8 id = Id(kIceHazard);
            RSDK.SetEditableVar(VAR_INT8, "type", id, ic::kHazardType);
            RSDK.SetEditableVar(VAR_INT32, "startFrame", id, ic::kHazardFrame);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, ic::kHazardWay);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::hazard_static_load); });
    RegisterRaw<0xe0>(
        kStalactite, "Stalactite", ic::kStalactiteStatic, [] { ic::stalactite_update(RawSelf(), w); }, nullptr,
        [] { w.draw(RawSelf(), ic::kDropShown); },
        [](void *) { ic::stalactite_create(RawSelf(), 0, w); }, // no one makes one that falls at once
        [] { ic::stalactite_stage_load(w); },
        [] {
            const uint8 id = Id(kStalactite);
            RSDK.SetEditableVar(VAR_VECTOR2, "rangeOffset", id, ic::kDropRangeAt);
            RSDK.SetEditableVar(VAR_VECTOR2, "rangeSize", id, ic::kDropRangeSize);
            RSDK.SetEditableVar(VAR_INT32, "groundOffset", id, ic::kDropGround);
            RSDK.SetEditableVar(VAR_BOOL, "respawn", id, ic::kDropAgain);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreGround", id, ic::kDropNoGround);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreShield", id, ic::kDropNoShield);
            RSDK.SetEditableVar(VAR_INT32, "delayTime", id, ic::kDropDelay);
            RSDK.SetEditableVar(VAR_UINT16, "aniID", id, ic::kDropAnimation);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, ic::kDropWay);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::stalactite_static_load); });
    RegisterRaw<0xb0>(
        kFrostBlower, "FrostBlower", ic::kFrostStatic, [] { ic::frost_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ic::kFrostShown); },
        [](void *data) { ic::frost_create(RawSelf(), Data(data), w); }, [] { ic::frost_stage_load(w); },
        [] {
            const uint8 id = Id(kFrostBlower);
            RSDK.SetEditableVar(VAR_VECTOR2, "detectRange", id, ic::kFrostRange);
            RSDK.SetEditableVar(VAR_INT32, "blowTime", id, ic::kFrostTime);
            RSDK.SetEditableVar(VAR_INT32, "blowWait", id, ic::kFrostWait);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::frost_static_load); });
    RegisterRaw<0x158>(
        kPenPen, "PenPen", ic::kPenStatic, [] { ic::pen_update(RawSelf(), w); }, [] { ic::pen_static_update(w); },
        [] { w.draw(RawSelf(), ic::kPenShown); }, [](void *) { ic::pen_create(RawSelf(), w); }, [] { ic::pen_stage_load(w); },
        [] {
            const uint8 id = Id(kPenPen);
            RSDK.SetEditableVar(VAR_UINT8, "startDir", id, ic::kPenWay);
            RSDK.SetEditableVar(VAR_INT8, "waitTime", id, ic::kPenWaits);
            RSDK.SetEditableVar(VAR_UINT8, "startDrawGroup", id, ic::kPenGroup);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::pen_static_load); });
    RegisterRaw<0xf8>(
        kUni, "Uni", ic::kUniStatic, [] { ic::uni_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ic::kUniShown); },
        [](void *data) { ic::uni_create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { ic::uni_stage_load(w); },
        [] {
            const uint8 id = Id(kUni);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, offsetof(Entity, direction));
            RSDK.SetEditableVar(VAR_INT8, "type", id, ic::kUniKind);
            RSDK.SetEditableVar(VAR_INT8, "subtype", id, ic::kUniIce);
            RSDK.SetEditableVar(VAR_UINT16, "uniAniID", id, ic::kUniBody);
            RSDK.SetEditableVar(VAR_UINT16, "orbAniID", id, ic::kUniOrb);
            RSDK.SetEditableVar(VAR_UINT8, "orbCount", id, ic::kUniCount);
            RSDK.SetEditableVar(VAR_VECTOR2, "orbit.radius", id, ic::kUniRadius);
            RSDK.SetEditableVar(VAR_VECTOR2, "orbit.speed", id, ic::kUniSpin);
            RSDK.SetEditableVar(VAR_VECTOR2, "orbit.angle", id, ic::kUniAngle);
            RSDK.SetEditableVar(VAR_VECTOR2, "throwRangeAndSpeed", id, ic::kUniNear);
            RSDK.SetEditableVar(VAR_VECTOR2, "moveSpeed", id, ic::kUniSpeed);
            RSDK.SetEditableVar(VAR_UINT8, "orderOrbs", id, ic::kUniOrder);
            RSDK.SetEditableVar(VAR_BOOL, "dropOrbs", id, ic::kUniDrops);
        },
        [](ObjectRaw *object) { KeepHeader(object, ic::uni_static_load); }, [] { ic::uni_late_update(RawSelf(), w); });
    RegisterRaw<0x138>(
        kBigIcedus, "BigIcedus", bi::kIceStatic, [] { bi::ice_update(RawSelf(), w); }, nullptr, [] { bi::ice_draw(RawSelf(), w); },
        [](void *data) { bi::ice_create(RawSelf(), static_cast<int>(Data(data)), w); }, [] { bi::ice_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_INT32, "offset", Id(kBigIcedus), bi::kIceOffset); },
        [](ObjectRaw *object) { KeepHeader(object, bi::ice_static_load); });
    RegisterRaw<0x130>(
        kTrampoline, "Trampoline", ic::kTrampStatic, [] { ic::trampoline_update(RawSelf(), w); }, nullptr, [] { ic::trampoline_draw(RawSelf(), w); },
        [](void *data) { ic::trampoline_create(RawSelf(), Data(data), w); }, [] { ic::trampoline_stage_load(w); },
        [] {
            const uint8 id = Id(kTrampoline);
            RSDK.SetEditableVar(VAR_VECTOR2, "amplitude", id, ic::kTrampMost);
            RSDK.SetEditableVar(VAR_UINT16, "linkCount", id, ic::kTrampLinks);
            RSDK.SetEditableVar(VAR_UINT16, "linkOff", id, ic::kTrampLinkOff);
        },
        nullptr);
    RegisterRaw<0xe0>(
        kFreezerMobile, "FreezerMobile", fm::kStatic, [] { fm::freezer_update(RawSelf(), w); }, [] { fm::freezer_static_update(w); },
        [] { fm::freezer_draw(RawSelf(), w); }, [](void *data) { fm::freezer_create(RawSelf(), Data(data), w); }, [] { fm::freezer_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_INT8, "type", Id(kFreezerMobile), fm::kType); },
        [](ObjectRaw *object) { KeepHeader(object, fm::freezer_static_load); });
}

} // namespace s3k
