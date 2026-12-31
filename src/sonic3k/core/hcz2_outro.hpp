// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "aiz_ending.hpp"
#include "gusher.hpp"

namespace s3k_hcz2_outro {

using namespace s3k_raw;

constexpr std::uint64_t kStepLook = 0x178d50, kStepShake = 0x178b90, kStepBurst = 0x178b40, kStepFade = 0x178e60, kStepStay = 0xf0ca0;
constexpr std::uint64_t kBelow = 0x178ad0, kRise = 0x1789d0, kCarry = 0x178980;
constexpr std::uint64_t kPlayerStatic = 0x15fa20, kGravityNone = 0x1e31d0;
constexpr int kStarted = 0x38, kRumble = 4, kFirst = 0x10, kGPlayer = 0x9c, kShakeAt = 0x324, kTimer = 0x14c;

template <class W> inline void create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 0;
}
template <class W> inline void stage_load(W& w) { w.st(kHCZ2Outro).u16(kRumble) = w.sfx("Stage/Rumble.wav"); }
template <class W> inline void update(Ent e, W& w) {
    if (e.i32(kStarted)==0) {
        constexpr std::uint64_t steps[] = {kStepLook, kStepShake, kStepBurst, kStepFade, kStepStay};
        s3k_aiz_ending::sequence_start(e, steps, w);
        const Ent seq = w.entity(s3k_aiz_ending::kSequenceSlot);
        if (seq.u16(0x3e)!=0) seq.u8(s3k_aiz_ending::kSkip) = 1;
        e.i32(kStarted) = 1;
        return;
    }
    w.each(kBoundsMarker, false, [&](Ent m) {   // the way up is open
        if (m.u8(0x90)==2) m.u16(0xe) = static_cast<std::uint16_t>(w.screen(4)-0x10);
    });
}

template <class W> inline void shake(W& w) {
    if ((w.zone().i32(kTimer) & 3)==0) w.shake(0, 0, 2, 1, 1);
}
template <class W> inline bool step_look(W& w) {
    for (int i = 0; i<w.player_count(); ++i) {   // no input
        const Ent p = w.entity(i);
        for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
        for (int off = 0x1178; off<0x1184; off += 2) w.player_key(off) = 0;
    }
    w.each(kPlayer, false, [&](Ent p) {
        w.anim(p, 0x138, p.u16(0x190), 0x1b, true, 0);
        set_state(p, 0xf0, kPlayerStatic);
        p.i32(kShakeAt) = static_cast<std::int32_t>(w.zone().u32(kTimer)+1u)%16;
    });
    if (w.scene(kSceneMode34f8)==0) w.music_play(0, true);
    w.zone().i32(0x170) = 0;
    return true;
}
template <class W> inline bool step_shake(Ent seq, W& w) {
    shake(w);
    const Static st = w.st(kHCZ2Outro);
    if (w.zone().i32(kTimer)%16==w.entity(0).i32(kShakeAt)) w.play(st.u16(kRumble));
    if (seq.i32(s3k_aiz_ending::kStepTimer)<0x60) return false;
    w.each(kPlayer, false, [&](Ent p) {
        const Ent g = w.create(kGusher, 0, p.i32(8), static_cast<std::int32_t>(w.st(kWater).u32(4)+0x880000u));
        g.u16(s3k_gusher::kSide) = 0x401;   // upwards, four pieces long
        g.u8(0x5d) = 1;
        g.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)-1);
        set_state(g, 0x60, kBelow);
        const int slot = w.slot(p);
        g.u8(kGPlayer) = static_cast<std::uint8_t>(slot);
        g.u8(s3k_gusher::kTime) = static_cast<std::uint8_t>(4*slot);
        if (slot==0) st.u64(kFirst) = g.address();
    });
    return true;
}
/** One of the steps, for s3k_aiz_ending::sequence_late_update. */
template <class W> inline bool step(std::uint64_t which, Ent seq, W& w) {
    switch (which) {
        case kStepLook: return step_look(w);
        case kStepShake: return step_shake(seq, w);
        case kStepBurst: shake(w); return entity_at(w.st(kHCZ2Outro).u64(kFirst)).u64(0x60)==kCarry;
        case kStepFade:
            shake(w);
            if (seq.i32(s3k_aiz_ending::kStepTimer)<0x60) return false;
            w.fade_out(10, 0);
            if (w.scene(kSceneMode34f8)==0) w.music_fade(0.0175f);
            return true;
        default: return false;
    }
}
/** The Gushers' states; false for another's. */
template <class W> inline bool gusher_state(Ent g, std::uint64_t callback, W& w) {
    switch (callback) {
        case kBelow:
            g.i8(s3k_gusher::kTime) -= 1;
            if (g.i8(s3k_gusher::kTime)>=0) return true;
            set_state(g, 0x60, kRise);
            s3k_gusher::burst(g, w);
            w.play(w.st(kGusher).u16(s3k_gusher::kSfx));
            return true;
        case kRise: {
            const Ent p = w.entity(g.u8(kGPlayer));
            g.i16(0xe) += -6;
            if (p.i16(0xe)<=g.i16(0xe)-0x60) return true;
            w.anim(p, 0x138, p.u16(0x190), 0x35, true, 0);
            set_state(p, 0xf0, kPlayerStatic);
            set_state(p, 0x120, kGravityNone);
            set_state(p, 0x110, 0);
            set_state(p, 0x100, 0);
            for (int off : {0x48, 0x4c, 0x50, 0x18, 0x1c}) p.i32(off) = 0;
            set_state(g, 0x60, kCarry);
            return true;
        }
        case kCarry:
            g.i16(0xe) += -6;
            w.entity(g.u8(kGPlayer)).i16(0xe) += -6;
            return true;
        default: return false;
    }
}

}  // namespace s3k_hcz2_outro
