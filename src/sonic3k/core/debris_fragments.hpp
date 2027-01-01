// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "fire_breath.hpp"
#include "hcz_badniks.hpp"

namespace s3k_fragments {

using namespace s3k_raw;

constexpr std::uint64_t kFragments = 0x1c6530, kGone = 0x1c6440;
constexpr int kSpritesFile = 4, kSpritesUsed = 6, kTable = 8, kSpeeds = 0x238, kFragmentSize = 0x1c, kStaticSize = 0x368;
constexpr int kSprite = 0x70, kState = 0x60, kList = 0xd0, kCount = 0xd8, kFall = 0xdc, kPlaceUnit = 0xe0, kSpeedUnit = 0xe2, kAnimates = 0xe4,
              kBlinks = 0xe8, kWait = 0xf0, kGravity = 0xf4, kBlink = 0xf8, kAnimating = 0xfc, kStep = 0x108, kDelay = 0x110, kHurts = 0x120;

inline void static_load(Static st) {
    std::memset(st.p, 0, kStaticSize);
    st.i32(kSpritesFile) = -1;
    // The table's upward speeds are 16 bits wide, the downward ones have their upper half set.
    constexpr struct { std::int16_t frame, vx, vy; } fragments[] = {
        {0, -0x400, -0x400}, {1, 0x400, -0x400}, {2, -0x80, -0x400}, {0, 0x80, -0x400}, {0, -0x300, -0x200}, {1, 0x300, -0x200}, {0, -0x200, -0x300},
        {2, 0x200, -0x300}, {0, -0x80, -0x200}, {1, 0x80, -0x200}, {0, -0x400, 0x400}, {1, 0x400, 0x400}, {2, -0x80, 0x400}, {0, 0x80, 0x400},
        {0, -0x300, 0x200}, {1, 0x300, 0x200}, {0, -0x200, 0x300}, {2, 0x200, 0x300}, {0, -0x80, 0x200}, {1, 0x80, 0x200}};
    int at = kTable;
    for (const auto& f : fragments) {
        st.i32(at+4) = f.frame;
        st.i32(at+0x10) = f.vx & 0xffff;
        st.i32(at+0x14) = f.vy<0 ? f.vy & 0xffff : f.vy-0x10000;
        at += kFragmentSize;
    }
    at = kSpeeds;
    for (const auto& v : s3k_fire_breath::kDebrisSpeeds) {
        st.i32(at) = v[0];
        st.i32(at+4) = v[1];
        at += 8;
    }
}

template <class W>
inline Ent burst(std::uint64_t table, int count, std::int32_t x, std::int32_t y, std::int32_t gravity, int place_unit, int speed_unit, int animates,
                 int blinks, W& w) {
    const Ent d = w.create(kDebris, 0, x, y);
    d.i16(kPlaceUnit) = static_cast<std::int16_t>(place_unit);
    d.i16(kSpeedUnit) = static_cast<std::int16_t>(speed_unit);
    d.i32(kAnimates) = animates;
    d.i16(kCount) = static_cast<std::int16_t>(count);
    d.i32(kFall) = gravity;
    d.i32(kBlinks) = blinks;
    d.u64(kList) = table;
    return d;
}

/** A place or a speed of the table in 16.16, @p sign with its mirroring. */
inline std::int32_t scaled(std::int32_t v, int unit, int sign) {
    v = static_cast<std::int32_t>(static_cast<std::uint32_t>(v)*static_cast<std::uint32_t>(sign));
    if (unit==1) return static_cast<std::int8_t>(v)*0x10000;
    if (unit==2) return static_cast<std::int16_t>(v)*0x100;
    return v;
}
template <class W> inline void fragments(Ent e, W& w) {
    const std::int16_t wait = e.i16(kWait);
    e.i16(kWait) = static_cast<std::int16_t>(wait-1);
    if (wait>0) return;
    const Static st = w.st(kDebris);
    const int side = e.u8(0x56), sign_x = side==1||side==3 ? -1 : 1, sign_y = side>=2 ? -1 : 1;
    for (int i = 0; i<e.i16(kCount); ++i) {
        const Static f{entity_at(e.u64(kList)+static_cast<unsigned>(i*kFragmentSize)).p};
        const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
        d.i32(kDelay) = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(kStep))*static_cast<std::uint32_t>(i)+static_cast<std::uint32_t>(e.i32(kDelay)));
        d.i32(8) += scaled(f.i32(8), e.i16(kPlaceUnit), sign_x);
        d.i32(0xc) += scaled(f.i32(0xc), e.i16(kPlaceUnit), sign_y);
        d.i32(0x18) = scaled(f.i32(0x10), e.i16(kSpeedUnit), sign_x);
        d.i32(0x1c) = scaled(f.i32(0x14), e.i16(kSpeedUnit), sign_y);
        d.u8(0x56) = static_cast<std::uint8_t>(side);
        d.i32(kGravity) = static_cast<std::int32_t>(e.i32(kFall));
        const int blinks = e.i32(kBlinks);
        d.i32(kBlink) = blinks;
        if (blinks==1) d.u8(0x5d) = 0;
        else if (blinks==2) d.u8(0x5d) = 1;
        else if (blinks==3) d.u8(0x5d) = i & 1;
        else if (blinks==4) d.u8(0x5d) = static_cast<std::uint8_t>(w.rand_zone(0, 2));
        d.u8(0x54) = 2;
        d.i32(0x20) = static_cast<std::int32_t>(e.i32(0x20));
        d.i32(0x24) = static_cast<std::int32_t>(e.i32(0x24));
        d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
        w.anim(d, kSprite, st.u16(kSpritesUsed), f.u16(0), false, 0);
        d.i32(kAnimating) = static_cast<std::int32_t>(e.i32(kAnimates));
        w.set_frame(d, kSprite, e.i32(kAnimates)==2 ? w.rand_zone(0, w.frame_count(d, kSprite)) : static_cast<int>(f.i32(4)));
        w.debris_drift(d);
    }
    set_state(e, kState, kGone);
    st.u16(kSpritesUsed) = static_cast<std::uint16_t>(st.u16(kSpritesFile));
}

template <class W> inline void hurt_players(Ent e, W& w) {
    if (e.i32(kHurts)==0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (s3k_badniks::shot_touch(p, e, w.hitbox(e, kSprite), w)!=0) w.projectile_hurt(p, e);
    });
}

/** a Debris' speed by @p index from its static's table, to the other side if it is turned. */
template <class W> inline void speed(Ent d, int index, W& w) {
    const Static st = w.st(kDebris);
    const std::int32_t vx = st.i32(kSpeeds+8*index);
    d.i32(0x18) = d.u8(0x56) & 1 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(vx)) : vx;
    d.i32(0x1c) = static_cast<std::int32_t>(st.i32(kSpeeds+4+8*index));
}

}  // namespace s3k_fragments
