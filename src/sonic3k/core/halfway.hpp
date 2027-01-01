// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>

#include "raw_entity.hpp"

namespace s3k_halfway {

using namespace s3k_raw;

constexpr std::uint64_t kSinks = 0x26c6d0, kDown = 0x26c4f0;
constexpr int kType = 0x60, kState = 0x68, kSprite = 0x78, kStart = 0x98, kTimer = 0xa0;   // of type 0 the Death Egg, 1 the mountain
constexpr int kSprites = 4, kViewX = 8, kViewY = 0xc, kShakes = 0x10;

inline void static_load(Static st) {
    std::memset(st.p, 0, 0x14);
    st.u16(kSprites) = 0xffff;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kHalfway);
    st.u16(kSprites) = w.sprites_of("3K_Halfway/Halfway.bin");
    st.i32(kViewX) = 0x80000;
    st.i32(kViewY) = 0;
    st.i32(kShakes) = 0x10000;
    w.screen(0) = st.i16(kViewX+2);
    w.screen(4) = st.i16(kViewY+2);
}
template <class W> inline void create(Ent e, int type, W& w) {
    if (!w.in_game()) return;
    if (type!=0) e.u8(kType) = static_cast<std::uint8_t>(type);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = 8;
    for (int off : {0, 4}) e.i32(kStart+off) = static_cast<std::int32_t>(e.i32(8+off));
    if (e.i8(kType)==0) {
        set_state(e, kState, kSinks);
        const Ent fade = w.create(kFXFade, 0, e.i32(8), e.i32(0xc));
        set_state(fade, 0x60, 0);
        fade.i32(0x70) = 0x200;
        fade.i32(0x74) = 0x18;
        fade.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x262));
        fade.u8(0x54) = 1;
    } else if (e.i8(kType)==1) {
        e.u8(0x57) += 1;
        set_state(e, kState, 0);
    }
    w.anim(e, kSprite, w.st(kHalfway).u16(kSprites), e.i8(kType), true, 0);
}
/** The view goes down. */
template <class W> inline void static_update(W& w) {
    const Static st = w.st(kHalfway);
    st.i32(kViewY) += st.i32(kShakes);
    w.screen(0) = st.i16(kViewX+2);
    w.screen(4) = st.i16(kViewY+2);
}
/** A sound loaded as it is played, to one side. */
template <class W> inline void sounds(const char* name, float side, W& w) { w.set_channel(w.play_channel(w.sfx(name)), 1, side, 1); }
template <class W> inline Ent explodes(Ent e, int top, int bottom, W& w) {
    const Ent x = w.create(kExplosion, 4, e.i32(8), e.i32(0xc));
    x.i16(0xa) += static_cast<std::int16_t>(w.rand(-0x30, 0x31));
    x.i16(0xe) += static_cast<std::int16_t>(w.rand(top, bottom));
    x.u8(0x57) = 9;
    return x;
}
template <class W> inline void sinks(Ent e, W& w) {
    e.i16(0xe) += 1;
    e.i32(0xc) += 0x8000;
    if (e.i32(kTimer)==0) {
        sounds("Stage/FallL.wav", -1, w);
        sounds("Stage/FallR.wav", 1, w);
    }
    if (e.i32(kTimer)%7==0) explodes(e, -0x58, 0x1c, w).i32(0x1c) = 0x8000;
    e.i32(kTimer) += 1;
    const Ent ground = w.entity(w.slot(e)+1);
    if (e.i32(0xc)<ground.i32(0xc)) return;
    e.i32(0xc) = static_cast<std::int32_t>(ground.i32(0xc));
    e.i32(kTimer) = 0;
    set_state(e, kState, kDown);
    sounds("Stage/LedgeBreak2.wav", -0.25f, w);
    sounds("Stage/DrillShort.wav", 0.25f, w);
}
template <class W> inline void down(Ent e, W& w) {
    const Static st = w.st(kHalfway);
    const std::int32_t time = e.i32(kTimer);
    const volatile float quieter = static_cast<float>(time)*0.0175f;   // rounded by itself, never one step with the difference
    const float loud = 1-quieter;
    if (loud>=0) w.set_channel(-1, loud, 0, 1);
    else w.stop_channel(-1);
    if (time%12==0) explodes(e, -0x48, 1, w);
    e.i32(kTimer) = time+1;
    if (time<0x20) {
        for (int off : {0, 4}) {
            const int far = st.i32(kShakes)>>14, by = w.rand(-far, far+1);
            w.screen(off) += by;
        }
    }
    if (st.i32(kShakes)>0) {
        st.i32(kShakes) -= 0x2e0;
        if (st.i32(kShakes)<0x4000) st.i32(kShakes) = 0x4000;
    }
    if (e.i32(kTimer)!=0x80) return;
    w.set_scene("Regular Stages", "Mushroom Hill Zone 1");
    w.fade_out(8, 0);
}
template <class W> inline void update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kSinks: sinks(e, w); break;
        case kDown: down(e, w); break;
        default: break;
    }
}

}  // namespace s3k_halfway
