// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"
#include "EntityLayout.hpp"

#include "big_shaker.hpp"
#include "fan.hpp"
#include "generic_trigger.hpp"
#include "gusher.hpp"
#include "hang_conveyor.hpp"
#include "hcz_badniks.hpp"
#include "hcz_act2.hpp"
#include "hcz_bars.hpp"
#include "hcz_flood.hpp"
#include "hcz_slides.hpp"
#include "hcz_small.hpp"
#include "hcz2_outro.hpp"
#include "hcz_transition.hpp"
#include "screw_mobile.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace hz = s3k_hcz;
namespace gu = s3k_gusher;
namespace hc = s3k_conveyor;
namespace fa = s3k_fan;
namespace ba = s3k_badniks;
namespace br = s3k_bars;
namespace bs = s3k_shaker;
namespace tr = s3k_transition;
namespace ac = s3k_act2;
namespace sl = s3k_slides;
namespace sm = s3k_small;
namespace sc = s3k_screw;
namespace ho = s3k_hcz2_outro;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(w.id(c)); }

constexpr int kSetupLayer = 8, kSetupStarted = 0x18;

void Current_Serialize()
{
    const uint8 id = Id(kCurrent);
    RSDK.SetEditableVar(VAR_INT32, "type", id, hz::kCurType);
    RSDK.SetEditableVar(VAR_VECTOR2, "size", id, hz::kCurWidth);
    RSDK.SetEditableVar(VAR_UINT8, "strength", id, hz::kCurStrength);
    RSDK.SetEditableVar(VAR_VECTOR2, "strengthEX", id, hz::kCurSpeedX);
    RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, hz::kCurTag);
    RSDK.SetEditableVar(VAR_INT32, "planeFilter", id, hz::kCurPlane);
    RSDK.SetEditableVar(VAR_BOOL, "waterOnly", id, hz::kCurWaterOnly);
    RSDK.SetEditableVar(VAR_BOOL, "fbzAchievement", id, 0xdc);
}
void Door_Serialize()
{
    const uint8 id = Id(kHCZOneWayDoor);
    RSDK.SetEditableVar(VAR_INT32, "length", id, hz::kDoorLength);
    RSDK.SetEditableVar(VAR_INT32, "duration", id, hz::kDoorDuration);
    RSDK.SetEditableVar(VAR_UINT8, "orientation", id, hz::kDoorSide);
    RSDK.SetEditableVar(VAR_UINT8, "detectDirection", id, hz::kDoorDetect);
    RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, hz::kDoorTag);
}

void Background(ScanlineInfo *lines)
{
    TileLayer *layer = RSDK.GetTileLayer(w.st(kHCZSetup).u16(kSetupLayer));
    if (layer)
        RSDK.ProcessParallax(layer);
    hz::setup_scanlines(ScreenInfo->position.x, ScreenInfo->position.y, ScreenInfo->size.y, w.st(kWater).i16(6), [&](int i, int32 x, int32 y) {
        lines[i].position.x = x;
        lines[i].position.y = y;
    });
}

void Setup_StageLoad()
{
    const Static st       = w.st(kHCZSetup);
    st.i32(kSetupStarted) = 0;
    const Static animals{ Animals_StaticFields() };
    animals.i32(8)   = 2;
    animals.i32(0xc) = 6;
    Water_UsePalette(1);
    Music_UseHCZSpeed();
    if (Zone->act == 0) {
        const uint16 background = RSDK.GetTileLayerID("Background");
        st.u16(kSetupLayer)     = background;
        if (TileLayer *layer = background < LAYER_COUNT ? RSDK.GetTileLayer(background) : nullptr)
            layer->scanlineCallback = Background;
    }
    if (RawStatics[kGenericTrigger]) {
        const Static triggers = w.st(kGenericTrigger);
        set_state(triggers, s3k_generic_trigger::kCallbacks, hz::kTriggerFall);
        if (Zone->act != 0) {
            set_state(triggers, s3k_generic_trigger::kCallbacks + 0x10, sc::kTriggerBoss);
            set_state(triggers, s3k_generic_trigger::kCallbacks + 0x20, s3k_generic_trigger::kCallback3);
        }
    }
}
/** Those of the act's end (S3K_HCZ2Outro) have their own states. */
void Gusher_Update()
{
    const Ent self = RawSelf();
    if (!ho::gusher_state(self, self.u64(0x60), w))
        gu::update(self, w);
}
void Setup_StaticUpdate()
{
    if (Zone)
        tr::setup_static_update(w);
}

void Fan_Serialize()
{
    const uint8 id = Id(kFan);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, fa::kType);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(hc::kSide));
    RSDK.SetEditableVar(VAR_UINT8, "activation", id, fa::kActivation);
    RSDK.SetEditableVar(VAR_UINT8, "deactivation", id, fa::kDeactivation);
    RSDK.SetEditableVar(VAR_INT16, "size", id, fa::kSize);
    RSDK.SetEditableVar(VAR_UINT16, "interval", id, fa::kInterval);
    RSDK.SetEditableVar(VAR_UINT16, "intervalOffset", id, fa::kOffset);
    RSDK.SetEditableVar(VAR_UINT16, "duration", id, fa::kDuration);
    RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, fa::kTag);
}

void Gusher_Serialize()
{
    const uint8 id = Id(kGusher);
    RSDK.SetEditableVar(VAR_UINT8, "orientation", id, gu::kSide);
    RSDK.SetEditableVar(VAR_UINT8, "length", id, gu::kLength);
}

void Direction_Serialize(Cls c) { RSDK.SetEditableVar(VAR_UINT8, "direction", Id(c), s3k_layout::host(ba::kSide)); }

void Badniks_Register()
{
    RegisterRaw<0x98>(
        kPointer, "Pointer", 0x18, [] { ba::pointer_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ba::kPointerSprite); },
        [](void *data) { ba::pointer_create(RawSelf(), data != nullptr, w); }, [] { ba::pointer_stage_load(w); },
        [] { Direction_Serialize(kPointer); }, [](ObjectRaw *object) { KeepHeader(object, ba::pointer_static_load); });
    RegisterRaw<0xc8>(
        kBunbun, "Bunbun", 0x16, [] { ba::bunbun_update(RawSelf(), w); }, nullptr, [] { ba::bunbun_draw(RawSelf(), w); },
        [](void *) { ba::bunbun_create(RawSelf(), w); }, [] { ba::bunbun_stage_load(w); },
        [] {
            Direction_Serialize(kBunbun);
            RSDK.SetEditableVar(VAR_BOOL, "passThrough", Id(kBunbun), ba::kBunPass);
        },
        [](ObjectRaw *object) { KeepHeader(object, ba::frames14_static_load); });
    RegisterRaw<0xb8>(
        kKapukapu, "Kapukapu", 0x16, [] { ba::kapukapu_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ba::kKapuSprite); },
        [](void *) { ba::kapukapu_create(RawSelf(), w); }, [] { ba::kapukapu_stage_load(w); }, [] { Direction_Serialize(kKapukapu); },
        [](ObjectRaw *object) { KeepHeader(object, ba::frames14_static_load); });
    RegisterRaw<0xa0>(
        kPuff, "Puff", 0xe, [] { ba::puff_update(RawSelf(), w); }, nullptr, [] { w.draw(RawSelf(), ba::kPuffSprite); },
        [](void *) { ba::puff_create(RawSelf(), w); }, [] { ba::puff_stage_load(w); }, [] { Direction_Serialize(kPuff); },
        [](ObjectRaw *object) { KeepHeader(object, ba::puff_static_load); });
    RegisterRaw<0x128>(
        kYadorinJet, "YadorinJet", 0x4c, [] { ba::yadorin_update(RawSelf(), w); }, nullptr, [] { ba::yadorin_draw(RawSelf(), w); },
        [](void *data) { ba::yadorin_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { ba::yadorin_stage_load(w); },
        [] {
            const uint8 id = Id(kYadorinJet);
            RSDK.SetEditableVar(VAR_INT32, "type", id, ba::kYadHidden);
            Direction_Serialize(kYadorinJet);
            RSDK.SetEditableVar(VAR_UINT8, "timer", id, ba::kYadTimer);
        },
        [](ObjectRaw *object) { KeepHeader(object, ba::yadorin_static_load); });
}

void Act1_Register()
{
    RegisterRaw<0xb8>(
        kBreakBar, "BreakBar", 0x20, [] { br::bar_update(RawSelf(), w); }, nullptr, [] { br::bar_draw(RawSelf(), w); },
        [](void *) { br::bar_create(RawSelf(), w); }, [] { br::bar_stage_load(w); },
        [] {
            RSDK.SetEditableVar(VAR_UINT8, "orientation", Id(kBreakBar), br::kBarLevel);
            RSDK.SetEditableVar(VAR_UINT16, "length", Id(kBreakBar), br::kBarLength);
        },
        [](ObjectRaw *object) { KeepHeader(object, br::bar_static_load); }, [] { br::bar_late_update(RawSelf(), w); });
    RegisterRaw<0xd8>(
        kHandLauncher, "HandLauncher", 0x1e, [] { br::hands_update(RawSelf(), w); }, [] { br::hands_static_update(w); },
        [] { br::hands_draw(RawSelf(), w); }, [](void *) { br::hands_create(RawSelf(), w); }, [] { br::hands_stage_load(w); },
        [] {
            Direction_Serialize(kHandLauncher);
            RSDK.SetEditableVar(VAR_INT32, "speed", Id(kHandLauncher), br::kHandsSpeed);
        },
        [](ObjectRaw *object) { KeepHeader(object, br::hands_static_load); });
    RegisterRaw<0x1d0>(
        kBigShaker, "BigShaker", 0x88, [] { bs::update(RawSelf(), w); }, nullptr, [] { bs::draw(RawSelf(), w); },
        [](void *) { bs::create(RawSelf(), w); }, [] { bs::stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, bs::static_load); });
    RegisterRaw<0x2b8>(
        kScrewMobile, "ScrewMobile", 0x54, [] { sc::update(RawSelf(), w); }, [] { sc::static_update(w); }, [] { sc::draw(RawSelf(), w); },
        [](void *) { sc::create(RawSelf(), w); }, [] { sc::stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, sc::static_load); });
    RegisterRaw<0x60>(
        kHCZ2Outro, "S3K_HCZ2Outro", 0x18, [] { ho::update(RawSelf(), w); }, nullptr, nullptr, [](void *) { ho::create(RawSelf(), w); },
        [] { ho::stage_load(w); }, nullptr, nullptr);
    RegisterRaw<0x60>(
        kHCZTransition, "S3K_HCZTransition", 0x28, [] { tr::update(RawSelf(), w); }, nullptr, nullptr, [](void *) { tr::create(RawSelf(), w); },
        [] { w.st(kHCZTransition).i32(tr::kPlaceX) = 0; }, nullptr, nullptr);
}

void Slides_Register()
{
    RegisterRaw<0x80>(
        kSlideTrigger, "SlideTrigger", 0x12, [] { sl::trigger_update(RawSelf(), w); }, [] { sl::trigger_static_update(w); }, nullptr,
        [](void *) { sl::trigger_create(RawSelf(), w); }, [] { sl::trigger_stage_load(w); },
        [] {
            const uint8 id = Id(kSlideTrigger);
            RSDK.SetEditableVar(VAR_VECTOR2, "range", id, sl::kRangeX - 2);
            RSDK.SetEditableVar(VAR_INT8, "spdLimit", id, sl::kLimit);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, sl::kKind);
            RSDK.SetEditableVar(VAR_UINT8, "planeFilter", id, sl::kPlane);
        },
        [](ObjectRaw *object) { KeepHeader(object, sl::trigger_static_load); });
    RegisterRaw<0xc0>(
        kTwistingSlide, "TwistingSlide", 0xe, [] { sl::tube_update(RawSelf(), w); }, nullptr, nullptr,
        [](void *) { sl::tube_create(RawSelf(), w); }, [] { sl::tube_stage_load(w); },
        [] {
            const uint8 id = Id(kTwistingSlide);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, sl::kType);
            RSDK.SetEditableVar(VAR_INT32, "endLen", id, sl::kLength);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(sl::kSide));
        },
        nullptr);
}

void Act2_Register()
{
    RegisterRaw<0x60>(
        kHCZ2WallEvent, "HCZ2WallEvent", 0x28, [] { ac::wall_update(RawSelf(), w); }, nullptr, nullptr,
        [](void *) { ac::wall_create(RawSelf(), w); }, [] { ac::wall_stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, ac::wall_static_load); }, [] { ac::wall_late_update(RawSelf(), w); });
    RegisterRaw<0x98>(
        kInvisibleBlock, "InvisibleBlock", 0x28, [] { ac::block_update(RawSelf(), w); }, nullptr, [] { ac::block_draw(RawSelf(), w); },
        [](void *) { ac::block_create(RawSelf(), w); }, [] { ac::block_stage_load(w); },
        [] {
            const uint8 id = Id(kInvisibleBlock);
            RSDK.SetEditableVar(VAR_UINT8, "width", id, ac::kBlockWidth);
            RSDK.SetEditableVar(VAR_UINT8, "height", id, ac::kBlockHeight);
            RSDK.SetEditableVar(VAR_INT32, "planeFilter", id, ac::kBlockPlane);
            RSDK.SetEditableVar(VAR_BOOL, "noCrush", id, ac::kNoCrush);
            RSDK.SetEditableVar(VAR_BOOL, "noPush", id, ac::kNoPush);
            RSDK.SetEditableVar(VAR_BOOL, "activeNormal", id, ac::kActiveNormal);
            RSDK.SetEditableVar(VAR_BOOL, "timeAttackOnly", id, ac::kTimeAttackOnly);
            RSDK.SetEditableVar(VAR_BOOL, "noChibi", id, ac::kNoChibi);
            RSDK.SetEditableVar(VAR_UINT8, "hurtType", id, ac::kHurtType);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreTop", id, ac::kIgnoreTop);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreBottom", id, ac::kIgnoreBottom);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreLeft", id, ac::kIgnoreLeft);
            RSDK.SetEditableVar(VAR_BOOL, "ignoreRight", id, ac::kIgnoreRight);
        },
        nullptr);
    RegisterRaw<0xb0>(
        kHCZSnakePlatform, "HCZSnakePlatform", 0xe, [] { ac::snake_update(RawSelf(), w); }, nullptr, [] { ac::snake_draw(RawSelf(), w); },
        [](void *) { ac::snake_create(RawSelf(), w); }, [] { ac::snake_stage_load(w); },
        [] {
            const uint8 id = Id(kHCZSnakePlatform);
            RSDK.SetEditableVar(VAR_INT32, "angle", id, s3k_layout::host(ac::kSnakeAngle));
            RSDK.SetEditableVar(VAR_INT8, "angleSpd", id, ac::kSnakeSpeed);
            RSDK.SetEditableVar(VAR_INT8, "angleDir", id, ac::kSnakeSide);
        },
        nullptr);
    RegisterRaw<0xb8>(
        kBridge, "Bridge", 0x28, [] { ac::bridge_update(RawSelf(), w); }, nullptr, [] { ac::bridge_draw(RawSelf(), w); },
        [](void *) { ac::bridge_create(RawSelf(), w); }, [] { ac::bridge_stage_load(w); },
        [] {
            const uint8 id = Id(kBridge);
            RSDK.SetEditableVar(VAR_UINT8, "length", id, ac::kPlanks);
            RSDK.SetEditableVar(VAR_BOOL, "burnable", id, 0x64);
            RSDK.SetEditableVar(VAR_INT32, "slant", id, ac::kSlant);
        },
        [](ObjectRaw *object) { KeepHeader(object, ac::bridge_static_load); });
}

void Small_Register()
{
    RegisterRaw<0xa0>(
        kJawzun, "Jawzun", 0xe, [] { sm::jawz_update(RawSelf(), w); }, nullptr, [] { sm::jawz_draw(RawSelf(), w); },
        [](void *) { sm::jawz_create(RawSelf(), w); }, [] { sm::jawz_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "triggerDir", Id(kJawzun), sm::kJawzSide); },
        [](ObjectRaw *object) { KeepHeader(object, ba::puff_static_load); });
    RegisterRaw<0x98>(
        kWaterDrip, "WaterDrip", 0xe, [] { sm::drip_update(RawSelf(), w); }, nullptr, [] { sm::drip_draw(RawSelf(), w); },
        [](void *data) { sm::drip_create(RawSelf(), reinterpret_cast<std::uintptr_t>(data), w); }, [] { sm::drip_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "dripRate", Id(kWaterDrip), sm::kDripRate); },
        [](ObjectRaw *object) { KeepHeader(object, sm::drip_static_load); });
    RegisterRaw<0xb8>(
        kDecoration, "Decoration", 0x6, [] { sm::deco_update(RawSelf(), w); }, nullptr, [] { sm::deco_draw(RawSelf(), w); },
        [](void *) { sm::deco_create(RawSelf(), w); }, [] { sm::deco_stage_load(w); },
        [] {
            const uint8 id = Id(kDecoration);
            RSDK.SetEditableVar(VAR_UINT8, "type", id, sm::kDecoType);
            RSDK.SetEditableVar(VAR_UINT8, "subtype", id, sm::kDecoFrame);
            RSDK.SetEditableVar(VAR_ENUM, "rangeType", id, sm::kDecoRange);
            RSDK.SetEditableVar(VAR_UINT8, "direction", id, s3k_layout::host(0x56));
            RSDK.SetEditableVar(VAR_ENUM, "rotSpeed", id, sm::kDecoTurn);
            RSDK.SetEditableVar(VAR_ENUM, "startRot", id, sm::kDecoAngle);
            RSDK.SetEditableVar(VAR_VECTOR2, "repeatTimes", id, sm::kDecoTimes);
            RSDK.SetEditableVar(VAR_VECTOR2, "repeatSpacing", id, sm::kDecoSpacing);
            RSDK.SetEditableVar(VAR_BOOL, "additive", id, sm::kDecoAdditive);
            RSDK.SetEditableVar(VAR_BOOL, "reverseX", id, sm::kDecoReverseX);
            RSDK.SetEditableVar(VAR_BOOL, "reverseY", id, sm::kDecoReverseY);
            RSDK.SetEditableVar(VAR_BOOL, "knuxDelete", id, 0xac);
            RSDK.SetEditableVar(VAR_UINT8, "waterVis", id, sm::kDecoWater);
        },
        [](ObjectRaw *object) { KeepHeader(object, sm::deco_static_load); });
    RegisterRaw<0x70>(
        kForceUnstick, "ForceUnstick", 0x28, [] { sm::unstick_update(RawSelf(), w); }, nullptr, [] { sm::unstick_draw(RawSelf(), w); },
        [](void *) { sm::unstick_create(RawSelf(), w); }, [] { sm::unstick_stage_load(w); },
        [] {
            const uint8 id = Id(kForceUnstick);
            RSDK.SetEditableVar(VAR_UINT8, "width", id, sm::kUnstickWidth);
            RSDK.SetEditableVar(VAR_UINT8, "height", id, sm::kUnstickHeight);
            RSDK.SetEditableVar(VAR_BOOL, "breakClimb", id, sm::kUnstickClimb);
        },
        nullptr);
}

} // namespace

bool HCZ_RunWater(uint8 *water, std::uint64_t callback)
{
    if (callback != tr::kBubble)
        return sc::water_state(Ent{ water }, callback, w) || bs::water_state(Ent{ water }, callback, w);
    tr::bubble(Ent{ water }, w);
    return true;
}
bool HCZ_RunStep(uint8 *sequence, std::uint64_t step)
{
    const bool outro = step == ho::kStepLook || step == ho::kStepShake || step == ho::kStepBurst || step == ho::kStepFade || step == ho::kStepStay;
    return outro ? ho::step(step, Ent{ sequence }, w) : tr::step(step, Ent{ sequence }, w);
}
void HCZ_RecoverPlayers(uint8 *actClear) { tr::recover(Ent{ actClear }, w); }
void HCZ_ActEnd() { tr::act_end(w); }
void HCZ_Act2End() { sc::act_end(w); }
void HCZ_SpawnBoss() { sc::trigger(w); }

bool HCZ_RunDebris(uint8 *debris, std::uint64_t callback)
{
    if (callback != gu::kBrick && callback != gu::kBrickWater && callback != gu::kSpray)
        return sc::debris_state(Ent{ debris }, callback, w);
    gu::debris_state(Ent{ debris }, callback, w);
    return true;
}

void HCZ_Register()
{
    RegisterRaw<0xa8>(
        kGusher, "Gusher", 0x10c, Gusher_Update, nullptr, [] { gu::draw(RawSelf(), w); },
        [](void *) { gu::create(RawSelf(), w); }, [] { gu::stage_load(w); }, Gusher_Serialize,
        [](ObjectRaw *object) { KeepHeader(object, gu::static_load); });
    RegisterRaw<0x100>(
        kCurrent, "Current", 0x30, [] { hz::current_update(RawSelf(), w); }, [] { hz::current_static_update(w); },
        [] { w.draw(RawSelf(), hz::kCurSprite); },
        [](void *data) { hz::current_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] {
            RawGlue::drop_links();
            hz::current_stage_load(w);
        },
        Current_Serialize, nullptr);
    RegisterRaw<0xe8>(
        kHCZOneWayDoor, "HCZOneWayDoor", 0x8, [] { hz::door_update(RawSelf(), w); }, nullptr, [] { hz::door_draw(RawSelf(), w); },
        [](void *) { hz::door_create(RawSelf(), w); },
        [] {
            RawGlue::drop_links();
            hz::door_stage_load(w);
        },
        Door_Serialize, nullptr);
    RegisterRaw<0x60>(
        kHCZIntroTunnel, "HCZIntroTunnel", 0x58, [] { hz::tunnel_update(RawSelf(), w); }, nullptr, [] { hz::tunnel_draw(RawSelf(), w); },
        [](void *) { hz::tunnel_create(RawSelf(), w); },
        [] {
            const Static st           = w.st(kHCZIntroTunnel);
            st.u64(hz::kTunnelButton) = 0;
            st.u64(hz::kTunnelDoor)   = 0;
            set_state(st, hz::kTunnelState, 0);
            hz::tunnel_stage_load(w);
        },
        nullptr, nullptr);
    RegisterRaw<0xa8>(
        kHCZLargeFan, "HCZLargeFan", 0x14, [] { hz::fan_update(RawSelf(), w); }, [] { hz::fan_static_update(w); },
        [] { w.draw(RawSelf(), hz::kFanSprite); }, [](void *) { hz::fan_create(RawSelf(), w); }, [] { hz::fan_stage_load(w); },
        [] { RSDK.SetEditableVar(VAR_UINT8, "tag", Id(kHCZLargeFan), hz::kFanTag); }, nullptr);
    RegisterRaw<0xe0>(
        kFan, "Fan", 0x68, [] { fa::update(RawSelf(), w); }, [] { fa::static_update(w); }, [] { w.draw(RawSelf(), fa::kSprite); },
        [](void *) { fa::create(RawSelf(), w); },
        [] {
            RawGlue::drop_links();
            fa::stage_load(w);
        },
        Fan_Serialize, [](ObjectRaw *object) { KeepHeader(object, fa::static_load); });
    RegisterRaw<0x150>(
        kHangConveyor, "HangConveyor", 0x8, [] { hc::update(RawSelf(), w); }, nullptr, [] { hc::draw(RawSelf(), w); },
        [](void *) { hc::create(RawSelf(), w); }, [] { hc::stage_load(w); },
        [] {
            RSDK.SetEditableVar(VAR_UINT8, "direction", Id(kHangConveyor), s3k_layout::host(hc::kSide));
            RSDK.SetEditableVar(VAR_UINT32, "length", Id(kHangConveyor), hc::kLength);
        },
        nullptr);
    RegisterRaw<0xa8>(
        kHangConveyorSpikeball, "HangConveyorSpikeball", 0x8, [] { hc::ball_update(RawSelf(), w); }, nullptr,
        [] { w.draw(RawSelf(), hc::kBallSprite); }, [](void *) { hc::ball_create(RawSelf(), w); }, [] { hc::ball_stage_load(w); }, nullptr, nullptr);
    Badniks_Register();
    Act1_Register();
    Slides_Register();
    Act2_Register();
    Small_Register();
    RegisterRaw<0x60>(kHCZSetup, "S3K_HCZSetup", 0x1c, nullptr, Setup_StaticUpdate, nullptr, nullptr, Setup_StageLoad, nullptr, nullptr);
}

} // namespace s3k
