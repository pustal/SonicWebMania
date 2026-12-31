// Sonic 3 & Knuckles (Sonic Origins): GenericTrigger, a box that calls one of its class' sixteen callbacks while a player
// touches it, and the two callbacks S3K_AIZSetup gives it for Angel Island Act 2's end.
//
// On raw entities (raw_entity.hpp); w is the engine side (raw_world.hpp shows its calls).
#pragma once

#include "raw_entity.hpp"

namespace s3k_generic_trigger {

using namespace s3k_raw;

constexpr int kCallbacks = 8, kTouchPlayer = 0x108, kTouched = 0x110;
constexpr std::uint64_t kNoCallback = 0x9d5b0;
constexpr std::uint64_t kBGOffset = 0x278610, kNextLevel = 0x2786a0, kUnlockBoundary = 0x278710, kCallback3 = 0x200820;
constexpr float kNextLevelFade = 0.0175f;

template <class W> inline void create(Ent e, W& w) {
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    e.i32(0x20) = static_cast<std::int32_t>(e.i32(0x60));
    e.i32(0x24) = static_cast<std::int32_t>(e.i32(0x64));
    e.u8(0x68) = e.u8(0x68)&0xf;
    const std::int16_t x = e.i16(0x62), y = e.i16(0x66);
    e.u8(0x57) = w.zone().u8(0x262);
    e.i16(0x74) = static_cast<std::int16_t>(-x);
    e.i16(0x76) = static_cast<std::int16_t>(-y);
    e.i16(0x78) = x;
    e.i16(0x7a) = y;
}

template <class W> inline void update(Ent e, W& w) {
    if (e.i32(0x4c)==0) return;
    const Static st = w.st(kGenericTrigger);
    e.u8(0x5d) = w.debug();
    e.i32(0xa0) = 0;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x20c)!=0&&e.i32(0x6c)==0) return;
        if (w.check(kTouch, p, e, Box{e.i16(0x74), e.i16(0x76), e.i16(0x78), e.i16(0x7a)})!=1) return;
        e.i32(0xa0) = 1;
        st.i32(kTouchPlayer) = p.u16(0x196);
        st.u64(kTouched) = e.address();
        if (const std::uint64_t callback = next_state(st, kCallbacks+16*e.u8(0x68))) w.run_trigger(callback, e);
    });
    if (e.i32(0xa0)!=0&&e.i32(0x70)>0) {   // the activation limit
        e.i32(0x70) -= 1;
        if (e.i32(0x70)<=0) w.reset(e);
    }
}

template <class W> inline void bg_offset(Ent e, W& w) {
    if (w.entity(0).i32(8)>e.i32(8)) {
        w.layer(0, 0x1c) = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(0xa4))<<12);
        w.st(kBombing).i32(0x30) = 1;
    } else {
        w.layer(0, 0x1c) = 0;
    }
}

template <class W> inline void next_level(Ent e, W& w) {
    if (w.entity(w.st(kGenericTrigger).i32(kTouchPlayer)).i32(0xc)>=e.i32(0xc)) {
        w.fade_out(10, 0);
        w.music_fade(kNextLevelFade);
    } else {
        e.i32(0xa0) = 0;
    }
}

}  // namespace s3k_generic_trigger
