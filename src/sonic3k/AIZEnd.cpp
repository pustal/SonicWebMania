// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"

#include "EntityLayout.hpp"
#include "aiz_bombing.hpp"
#include "aiz_ending.hpp"
#include "aiz_intro.hpp"
#include "boss_bridges.hpp"
#include "capsule.hpp"
#include "cnz_act2.hpp"
#include "egg_mobile.hpp"
#include "flame_mobile.hpp"
#include "generic_trigger.hpp"
#include "lbz_act_end.hpp"
#include "lbz_egg_mobile.hpp"
#include "lbz_ride.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace bb = s3k_boss_bridges;
namespace gt = s3k_generic_trigger;
namespace ab = s3k_aiz_bombing;
namespace fm = s3k_flame_mobile;
namespace em = s3k_egg_mobile;
namespace ca = s3k_capsule;
namespace ae = s3k_aiz_ending;
namespace ai = s3k_intro;

RawGlue w;

uint8 Id(Cls c) { return static_cast<uint8>(RawGlue::id(c)); }

void BossBridge_StageLoad()
{
    const Static st         = w.st(kBossBridge);
    st.u16(4)               = w.sprites("BossBridge.bin");
    st.u16(bb::kBossSfxBreak) = w.sfx("Stage/LedgeBreak3.wav");
}
void BossBridge_Draw()
{
    // the piece and its flame.
    w.draw(RawSelf(), 0x70);
    w.draw(RawSelf(), 0x90);
}

void DrawBridge_StageLoad()
{
    const Static st            = w.st(kDrawBridge);
    st.u16(4)                  = w.sprites("BossBridge.bin");
    st.u16(bb::kDrawSfxExplode) = w.sfx("Stage/BridgeExplode.wav");
    st.u16(bb::kDrawSfxOpen)    = w.sfx("Stage/DBridgeOpen.wav");
    st.u16(bb::kDrawSfxStop)    = w.sfx("Stage/DBridgeStop.wav");
}

void GenericTrigger_Serialize()
{
    const uint8 id = Id(kGenericTrigger);
    RSDK.SetEditableVar(VAR_VECTOR2, "size", id, 0x60);
    RSDK.SetEditableVar(VAR_UINT8, "triggerID", id, 0x68);
    RSDK.SetEditableVar(VAR_INT32, "activationLimit", id, 0x70);
    RSDK.SetEditableVar(VAR_INT32, "parameter", id, 0xa4);
    RSDK.SetEditableVar(VAR_BOOL, "allPlayers", id, 0x6c);
}

// Types 1 to 3 are those of Launch Base.
void EggMobile_Update()
{
    const Ent e = RawSelf();
    if (s3k_lbz::is_lift(e))
        s3k_lbz::lift_update(e, w);
    else if (s3k_lbz::is_ride(e))
        s3k_lbz::ride_update(e, w);
    else
        em::update(e, w);
}
void EggMobile_Create(void *)
{
    const Ent e = RawSelf();
    if (s3k_lbz::is_lift(e))
        s3k_lbz::lift_create(e, w);
    else if (s3k_lbz::is_ride(e))
        s3k_lbz::ride_create(e, w);
    else
        em::create(e, w);
}
void EggMobile_Serialize()
{
    const uint8 id = Id(kEggMobile);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, em::kType);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, 0x56 - kHeaderShift);
    RSDK.SetEditableVar(VAR_INT32, "hitCount", id, 0x11c);
}

void Capsule_Create(void *data)
{
    ca::create(RawSelf(), data != nullptr, data ? *static_cast<const std::int32_t *>(data) : 0, w);
}
void Capsule_Serialize()
{
    const uint8 id = Id(kCapsule);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x120);
    RSDK.SetEditableVar(VAR_BOOL, "dontSetBounds", id, 0x1d0);
}

// Type 0 is the one Sonic meets at Act 1's start (aiz_intro.hpp).
void Knuckles_Update()
{
    const Ent e = RawSelf();
    if (e.u8(ai::kKnuxType) == 0)
        ai::knux_update(e, w);
    else if (e.u8(ae::kType) == 3 || e.u8(ae::kType) == 4)
        s3k_cnz::knux_update(e, w);
    else if (s3k_lbz::is_end_knux(e))
        s3k_lbz::knux_update(e, w);
    else if (s3k_lbz::is_guard_knux(e))
        s3k_lbz::guard_update(e, w);
    else
        ae::update(e, w);
}
void Knuckles_Create(void *)
{
    const Ent e = RawSelf();
    if (e.u8(ai::kKnuxType) == 0 && w.in_game())
        ai::knux_create(e, w);
    else if (e.u8(ae::kType) == 3 || e.u8(ae::kType) == 4)
        s3k_cnz::knux_create(e, w);
    else if (s3k_lbz::is_end_knux(e))
        s3k_lbz::knux_create(e, w);
    else if (s3k_lbz::is_guard_knux(e))
        s3k_lbz::guard_create(e, w);
    else
        ae::create(e, w);
}
void Knuckles_Draw()
{
    const Ent e = RawSelf();
    if (s3k_lbz::is_end_knux(e))
        s3k_lbz::knux_draw(e, w);
    else if (s3k_lbz::is_guard_knux(e))
        s3k_lbz::guard_draw(e, w);
    else
        ae::draw(e, w);
}
void Knuckles_Serialize()
{
    const uint8 id = Id(kKnuckles);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x104);
    RSDK.SetEditableVar(VAR_UINT8, "subtype", id, 0x105);
    RSDK.SetEditableVar(VAR_VECTOR2, "itemOffset", id, 0x108);
}

} // namespace

void AIZEnd_ActEnd() { ae::act_end(w); }

bool AIZEnd_RunDebris(uint8 *debris, std::uint64_t callback)
{
    const Ent d{ debris };
    switch (callback) {
        case fm::kBigSplash: fm::big_splash(d, w); return true;
        case fm::kMuzzle: fm::muzzle(d, w); return true;
        case fm::kFlight: fm::flight(d, w); return true;
        default: return false;
    }
}

void AIZEnd_SetTriggers()
{
    if (!RawStatics[kGenericTrigger])
        return;
    const Static st = w.st(kGenericTrigger);
    const std::uint64_t callbacks[] = { gt::kBGOffset, gt::kNextLevel, gt::kUnlockBoundary, gt::kCallback3 };
    int slot                        = gt::kCallbacks;
    for (std::uint64_t callback : callbacks) {
        set_state(st, slot, callback);
        slot += 16;
    }
}

void AIZEnd_Register()
{
    RegisterRaw<0xb8>(
        kBossBridge, "BossBridge", 0x8, [] { bb::boss_update(RawSelf(), w); }, nullptr, BossBridge_Draw,
        [](void *) { bb::boss_create(RawSelf(), w); }, BossBridge_StageLoad,
        [] { RSDK.SetEditableVar(VAR_UINT8, "frame", Id(kBossBridge), 0xb4); }, nullptr);
    RegisterRaw<0x98>(
        kDrawBridge, "DrawBridge", 0x18, [] { bb::draw_update(RawSelf(), w); }, nullptr, [] { bb::draw_draw(RawSelf(), w); },
        [](void *) { bb::draw_create(RawSelf(), w); }, DrawBridge_StageLoad, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, bb::draw_static_load); });
    RegisterRaw<0xb0>(
        kGenericTrigger, "GenericTrigger", 0x118, [] { gt::update(RawSelf(), w); }, nullptr, nullptr,
        [](void *) { gt::create(RawSelf(), w); }, nullptr, GenericTrigger_Serialize, nullptr);
    RegisterRaw<0xc0>(
        kBombing, "S3K_AIZBombing", 0x178, [] { ab::update(RawSelf(), w); }, [] { ab::static_update(w); }, [] { w.draw(RawSelf(), 0x70); },
        [](void *) { ab::create(RawSelf(), w); }, [] { ab::stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, ab::static_load); });
    RegisterRaw<0x200>(
        kFlameMobile, "FlameMobile", 0x32, [] { fm::update(RawSelf(), w); }, nullptr, [] { fm::draw(RawSelf(), w); },
        [](void *) { fm::create(RawSelf(), w); }, [] { fm::stage_load(w); }, nullptr,
        [](ObjectRaw *object) { KeepHeader(object, fm::static_load); });
    RegisterRaw<0x148>(
        kEggMobile, "EggMobile", 0x32, EggMobile_Update, nullptr, [] { em::draw(RawSelf(), w); },
        EggMobile_Create, [] { em::stage_load(w); }, EggMobile_Serialize,
        [](ObjectRaw *object) { KeepHeader(object, em::static_load); }, [] { em::late_update(RawSelf(), w); });
    RegisterRaw<0x1e0>(
        kCapsule, "Capsule", 0x54, [] { ca::update(RawSelf(), w); }, [] { ca::static_update(w.st(kCapsule)); },
        [] { ca::draw(RawSelf(), w); }, Capsule_Create, [] { ca::stage_load(w); }, Capsule_Serialize,
        [](ObjectRaw *object) { KeepHeader(object, ca::static_load); });
    RegisterRaw<0x118>(
        kKnuckles, "Knuckles", 0x34, Knuckles_Update, nullptr, Knuckles_Draw, Knuckles_Create, [] { ae::stage_load(w); }, Knuckles_Serialize,
        [](ObjectRaw *object) { KeepHeader(object, ae::static_load); });
    RegisterRaw<0x2e8>(
        kCutsceneSeq, "CutsceneSeq", 0x4, nullptr, nullptr, nullptr, [](void *) { ae::sequence_create(RawSelf(), w); }, nullptr, nullptr,
        nullptr, [] {
            ae::sequence_late_update(RawSelf(), w, [](std::uint64_t step, Ent seq, Ent) {
                bool done = false;
                if (ICZ_RunStep(seq.p, step, done))
                    return done;
                return CNZ_RunStep(seq.p, step, done) ? done : HCZ_RunStep(seq.p, step);
            });
        });
}

} // namespace s3k
