// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "drill_mobile.hpp"
#include "flame_mobile.hpp"
#include "icz_setup.hpp"

namespace s3k_icedus {

using namespace s3k_icz;
using s3k_drill::Point;

// The entity. A pair of values is x and y; the parts' six pairs are in the order of kPartFrames.
constexpr int kIceKind = 0x60, kIceState = 0x68, kIceShown = 0x78, kIceStart = 0x98, kIceBox = 0xa0, kIceHits = 0xa8, kIceHurt = 0xaa, kIceTimer = 0xac,
              kIceAttack = 0xb0, kIcePass = 0xb4, kIceAwake = 0xb8, kIceOwner = 0xbc, kIceIndex = 0xc0, kIceParts = 0xc4, kIceSlow = 0xf4,
              kIceSlowAt = 0xf6, kIceGlow = 0xf8, kIceOpen = 0xfc, kIceTurn = 0x100, kIceRing = 0x108, kIceSpin = 0x110, kIceBalls = 0x118,
              kIceArrived = 0x11c, kIceKept = 0x120, kIcePost = 0x128, kIceOffset = 0x130;
// The static.
constexpr int kIceSprites = 4, kIceSfxHit = 6, kIceSfxCall = 8, kIceSfxSweep = 0xa, kIceSfxThrow = 0xc, kIceSfxFall = 0xe, kIceThrows = 0x10, kIceStatic = 0x50;
constexpr int kIceBoss = 0, kIceBall = 1;
constexpr std::uint64_t kIceInit = 0x245ce0, kIceBegin = 0x244fc0, kIceSummon = 0x246670, kIceWaits = 0x246b60, kIcePrepare = 0x2460c0, kIceSweep = 0x2468f0,
                        kIceSwept = 0x245e10, kIceChoose = 0x2461d0, kIceThrown = 0x246a60, kIceRise = 0x246520, kIceLetFall = 0x246590,
                        kIceRepeat = 0x246c00, kIceDestroy = 0x245070;
constexpr std::uint64_t kBallWait = 0x245b10, kBallCome = 0x245800, kBallOrbit = 0x245660, kBallThrow = 0x2456d0, kBallOff = 0x2459c0, kBallFall = 0x245580;
constexpr std::uint64_t kActStore = 0x228300, kActGoOn = 0x227f70;
constexpr std::int32_t kRound = 0x4000000;   // of the ring, 1024 in 16.16
constexpr int kIceCount = 8, kIceRadius = 0x30, kIceAbove = 0xb8, kIcePieces = 6;
constexpr std::uint8_t kPartFrames[kIcePieces][2] = {{1, 0}, {1, 1}, {2, 0}, {2, 1}, {3, 1}, {3, 0}};   // animation and frame

template <class B> inline std::int32_t i32_of(B e, int off) { return static_cast<std::int32_t>(e.i32(off)); }
template <class B> inline void zero_pair(B e, int off) { e.i32(off) = e.i32(off+4) = std::int32_t{0}; }
inline void ice_move(Ent e) {
    for (int k : {0, 4}) e.i32(8+k) += i32_of(e, 0x18+k);
}
/** The timer one on; true once it was @p last before. */
inline bool ice_time(Ent e, int last) {
    const int was = e.i16(kIceTimer);
    e.i16(kIceTimer) += 1;
    return was>=last;
}
/** The bottom line, in pixels: where it comes down to. */
template <class W> inline std::int32_t ice_line(W& w) { return w.screen(0xc)-kIceAbove+w.screen(4); }

inline void ice_static_load(Static st) {
    st.i32(0) = 0;
    for (int i = kIceSprites; i<kIceThrows; i += 2) st.u16(i) = 0xffff;
    for (int i = kIceThrows; i<kIceStatic; i += 4) st.i32(i) = 0;
}
template <class W> inline void ice_stage_load(W& w) {
    const Static st = w.st(kBigIcedus);
    st.u16(kIceSprites) = w.sprites("BigIcedus.bin");
    st.u16(kIceSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kIceSfxCall) = w.sfx("Stage/Repel.wav");
    st.u16(kIceSfxSweep) = w.sfx("3K_HCZ/Wash.wav");
    st.u16(kIceSfxThrow) = w.sfx("Stage/RocketJet.wav");
    st.u16(kIceSfxFall) = w.sfx("Stage/Push.wav");
    w.badnik_class(kBigIcedus, 0, 0, 1);
}
template <class W> inline void ice_create(Ent e, int kind, W& w) {
    if (!w.in_game()) return;
    if (kind!=0) e.u8(kIceKind) = static_cast<std::uint8_t>(kind);
    const bool boss = e.u8(kIceKind)==kIceBoss;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    for (int k : {0, 4}) e.i32(kIceStart+k) = i32_of(e, 8+k);
    if (boss) e.i16(kIceHits) = 6;
    set_state(e, kIceState, boss ? kIceInit : kBallWait);
    w.anim(e, kIceShown, w.st(kBigIcedus).u16(kIceSprites), boss ? 0 : 4, true, 0);
    const Box box = w.hitbox(e, kIceShown, 0);
    std::memcpy(e.at(kIceBox), &box, sizeof(box));
    if (boss) return;
    e.i32(kIceShown+8) = 4;
    e.u8(0x54) = 2;
}

// --- The ring ---
/** the ring's two angles stay on their round; seen from the side it is as flat as the second makes it. */
template <class W> inline void ice_turned(Ent e, W& w) {
    for (int k : {0, 4}) {
        std::int32_t angle = e.i32(kIceTurn+k);
        if (angle<0) angle += kRound;
        e.i32(kIceTurn+k) = angle%kRound;
    }
    e.i32(kIceRing+4) = low32(std::int64_t{e.i16(kIceRing+2)}*w.cos1024(e.i16(kIceTurn+6))*64);
}
template <class W> inline void ice_turn(Ent e, W& w) {
    for (int k : {0, 4}) e.i32(kIceTurn+k) += i32_of(e, kIceSpin+k);
    ice_turned(e, w);
}
template <class W> inline Ent ice_owner(Ent e, W& w) { return w.entity(e.u16(kIceOwner)); }

/** where the ball @p e is from the middle of its ring. Shown, it lies before or behind the boss and as large as it is near. */
template <class W> inline Point ring_place(Ent e, bool shown, W& w) {
    if (e.i32(kIceOwner)==0) return {0, 0};
    const Ent boss = ice_owner(e, w);
    const int own = low32(std::int64_t{1024/i32_of(boss, kIceBalls)}*e.i32(kIceIndex)), turned = boss.i16(kIceTurn+2);
    const std::int32_t angle = low32(std::int64_t{0x100}-turned-own);
    const Point place{low32(std::int64_t{w.cos1024(angle)}*boss.i16(kIceRing+2)*64), low32(std::int64_t{w.sin1024(angle)}*boss.i16(kIceRing+6)*64)};
    const std::int32_t at = low32(std::int64_t{turned}+own);
    e.i32(0x28) = (at<0 ? -at : at) & 0x3ff;
    if (!shown) return place;
    const int lean = (0x100-boss.i16(kIceTurn+6)) & 0x3ff;
    constexpr std::int8_t depths[8] = {0, 1, 2, 1, 0, -1, -1, -1};   // by the eighths of the round
    const int depth = depths[(low32(std::int64_t{angle}+0x40+(lean>0x100&&lean<0x300 ? 0 : 0x200)) & 0x3ff) >> 7];
    e.u8(0x57) = static_cast<std::uint8_t>(boss.u8(0x57)+depth);
    const auto size = [](std::int32_t v) { return v<0 ? -v : v; };
    const int frame = std::max(size(w.cos1024(angle))/0x80, size(w.sin1024(boss.i16(kIceRing+6)))/0x40);
    w.anim(e, kIceShown, w.st(kBigIcedus).u16(kIceSprites), depth>0 ? 4 : 5, true, frame);
    return place;
}
template <class W> inline Point ring_at(Ent e, bool shown, W& w) {
    const Point p = ring_place(e, shown, w);
    const Ent boss = ice_owner(e, w);
    return {low32(std::int64_t{p.x}+boss.i32(8)), low32(std::int64_t{p.y}+boss.i32(0xc))};
}
inline void ice_put(Ent e, Point p) {
    e.i32(8) = p.x;
    e.i32(0xc) = p.y;
}

// --- The boss ---
/** its parts move apart, one pixel a frame; kIceOpen once the last is there. */
inline void ice_open(Ent e) {
    const auto pair = [&](int part, int x, int y, int most) {   // the y ends the way for both
        e.i16(part+2) += x;
        e.i16(part+6) += y;
        if (e.i16(part+6)>=-most) return;
        e.i16(part+2) = static_cast<std::int16_t>(x*most);
        e.i16(part+6) = static_cast<std::int16_t>(-most);
    };
    pair(kIceParts, -1, -1, 7);
    pair(kIceParts+8, -1, -1, 3);
    pair(kIceParts+0x10, 1, -1, 7);
    pair(kIceParts+0x18, 1, -1, 3);
    e.i16(kIceParts+0x2e) += 1;
    if (e.i16(kIceParts+0x2e)>9) {
        e.i32(kIceOpen) = 1;
        e.i16(kIceParts+0x2e) = 9;
    }
    e.i16(kIceParts+0x26) += 1;
    if (e.i16(kIceParts+0x26)>4) e.i16(kIceParts+0x26) = 4;
}
/** The glow in the middle: each of its three colours for as many frames as it is slow; faster each time, or slower again. */
inline void ice_glow(Ent e, bool slower) {
    constexpr int slowest = 8;
    if (slower&&e.i16(kIceSlow)==slowest) return;
    if (!slower&&e.i16(kIceSlow)>slowest) e.i16(kIceSlow) = slowest;
    if (e.i16(kIceSlowAt)<e.i16(kIceSlow)) {
        e.i16(kIceSlowAt) += 1;
        e.i32(kIceGlow) = 0;
        return;
    }
    e.i32(kIceGlow) += 1;
    if (e.i32(kIceGlow)<=2) return;
    e.i32(kIceGlow) = 0;
    e.i16(kIceSlow) += slower ? 1 : -1;
    if (slower&&e.i16(kIceSlow)>slowest) e.i16(kIceSlow) = slowest;
    if (!slower&&e.i16(kIceSlow)<0) e.i16(kIceSlow) = 0;
    e.i16(kIceSlowAt) = 0;
}
/** off to the other side, in 96 frames. */
template <class W> inline void ice_cross(Ent e, W& w) {
    e.i32(0xc) = i32_of(e, kIcePost+4);
    for (int k : {0, 4}) e.i32(kIceKept+k) = i32_of(e, 8+k);
    const bool right = e.u8(0x56)!=0;
    const std::int64_t x = i32_of(e, 8), left = std::int64_t{w.screen(0)}*0x10000, far = (std::int64_t{w.screen(0)}+w.screen(8))*0x10000;
    const std::int32_t way = low32((right ? far-x : x-left)-i32_of(e, kIcePost))/96;
    e.i32(0x18) = right ? way : -way;
    e.i32(0x1c) += -0x1000;
    e.i32(0xc) += i32_of(e, 0x1c);
    set_state(e, kIceState, kIceSweep);
}
/** The ring as at the start. */
inline void ice_ring_new(Ent e) {
    e.i32(kIceBalls) = kIceCount;
    e.i32(kIceRing) = e.i32(kIceRing+4) = kIceRadius*0x10000;
    zero_pair(e, kIceSpin);
}
inline void ice_speed(Ent e, std::int32_t y) {
    e.i32(0x18) = 0;
    e.i32(0x1c) = y;
}

template <class W> inline void ice_init(Ent e, W& w) {
    e.u8(0x5d) = 0;
    e.u8(0x54) = 2;
    const auto zone = w.zone();
    const int track = w.music().i32(0x24c);
    const bool there = low32(std::int64_t{w.screen(0)}+w.screen(8))>=zone.i32(0x160)&&low32(std::int64_t{w.screen(4)}+w.screen(0xc))>=zone.i32(0x180);
    const bool awake = there&&(track==3||track==4);   // behind the camera's bounds, with a boss' music
    e.i32(kIceAwake) = awake;
    e.i16(kIceSlow) = 8;
    e.i16(kIceSlowAt) = 0;
    e.i32(kIceGlow) = 0;
    if (!awake) return;
    e.i32(kIceIndex) = w.slot(e);
    ice_ring_new(e);
    ice_speed(e, 0x8000);
    e.i32(kIcePass) = 0;
    e.u8(0x5d) = 1;
    set_state(e, kIceState, kIceBegin);
}
template <class W> inline void ice_begin(Ent e, W& w) {
    ice_move(e);
    const std::int32_t line = ice_line(w);
    if (e.i16(0xe)>=line) {
        e.i32(kIcePost) = low32((std::int64_t{w.screen(0)}-e.i16(0xa)+w.screen(8))*0x10000);
        e.i32(kIcePost+4) = low32((std::int64_t{line}+0x18)*0x10000);
        zero_pair(e, 0x18);
        e.i32(0xc) = low32(std::int64_t{line}*0x10000);
        set_state(e, kIceState, kIceSummon);
    }
    ice_turned(e, w);
}
template <class W> inline void ice_summon(Ent e, W& w) {
    ice_move(e);
    ice_open(e);
    if (e.i32(kIceOpen)==0||!ice_time(e, 0x18)) return;
    ice_glow(e, false);
    if (e.i16(kIceSlow)!=0) return;
    set_state(e, kIceState, kIceWaits);
    w.each(kBigIcedus, true, [&](Ent b) {
        if (b.u8(kIceKind)==kIceBall) w.reset(b);
    });
    const std::int32_t count = e.i32(kIceBalls);
    std::int64_t x = std::int64_t{w.screen(0)}-0x64+std::int64_t{count}*64;
    const std::int64_t y = std::int64_t{w.screen(4)}-8+w.screen(0xc)+e.i32(kIceOffset);
    for (int i = count-1; i>=0; --i, x -= 64) {
        const Ent b = w.create(kBigIcedus, kIceBall, low32(x*0x10000), low32(y*0x10000));
        b.i32(kIceOwner) = i32_of(e, kIceIndex);
        b.i32(kIceIndex) = i;
        b.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+1);
        ice_speed(b, -0x4000);
    }
    e.i32(kIceArrived) = 0;
    w.play(w.st(kBigIcedus).u16(kIceSfxCall));
}
inline void ice_wait(Ent e) {
    ice_glow(e, false);
    ice_move(e);
}
template <class W> inline void ice_prepare(Ent e, W& w) {
    ice_glow(e, false);
    ice_move(e);
    ice_turn(e, w);
    e.i16(kIceTimer) += 1;
    if (e.i16(kIceTimer)==0x1f) ice_speed(e, 0x30000);
    if (e.i16(kIceTimer)>=0x1f&&e.i32(0xc)>=i32_of(e, kIcePost+4)) ice_cross(e, w);
    ice_turned(e, w);
}
template <class W> inline void ice_sweep(Ent e, W& w) {
    const int sfx = w.st(kBigIcedus).u16(kIceSfxSweep);
    if (!w.sfx_playing(sfx)) w.play(sfx);
    ice_glow(e, false);
    ice_move(e);
    ice_turn(e, w);
    e.i32(0x1c) += -0x1000;
    if (e.i32(0x1c)>=0||e.i32(0xc)>i32_of(e, kIceKept+4)) return;
    const std::int64_t at = e.u8(0x56)==0 ? std::int64_t{w.screen(0)}+e.i16(kIcePost+2) : std::int64_t{w.screen(0)}+w.screen(8)-e.i16(kIcePost+2);
    e.i32(8) = low32(at*0x10000);
    e.i32(0xc) = i32_of(e, kIceKept+4);
    zero_pair(e, 0x18);
    e.i16(kIceTimer) = 0;
    set_state(e, kIceState, kIceSwept);
}
/** behind a sweep it waits for the ring to lie right, or sweeps back first. */
template <class W> inline void ice_swept(Ent e, W& w) {
    ice_glow(e, false);
    ice_move(e);
    const int was = e.i16(kIceTurn+6);
    ice_turn(e, w);
    const int now = e.i16(kIceTurn+6), spin = e.i16(kIceSpin+2);
    const bool half = was>=0x200&&now<0x200, level = was<=(spin<0 ? -spin : spin)&&now<=0x400;
    const auto turned_round = [&] { e.u8(0x56) = e.u8(0x56)==0; };
    const auto choose = [&](std::int32_t lean) {
        e.i32(kIceTurn+4) = lean;
        e.i32(kIceSpin+4) = 0;
        e.i16(kIceTimer) = 0;
        set_state(e, kIceState, kIceChoose);
    };
    const int attack = e.i32(kIceAttack);
    switch (attack) {
        case 1: case 4: case 6: case 7:   // at once, upright
            if (!half) return;
            e.i32(kIcePass) += 1;
            if (e.i32(kIcePass)!=1) return;
            choose(0x2000000);
            turned_round();
            return;
        case 0: case 2: case 3: case 5: break;
        default: return;
    }
    if (e.i32(kIcePass)==0) {
        if (!ice_time(e, 0x3f)) return;
        turned_round();
        e.i32(kIcePass) = 1;
        ice_speed(e, 0x30000);
        ice_cross(e, w);
    } else if (attack==0) {   // upright behind the second sweep
        if (!half) return;
        choose(0x2000000);
        turned_round();
    } else {                  // flat
        if (!level) return;
        e.i32(kIcePass) += 1;
        if (e.i32(kIcePass)!=2) return;
        choose(0);
        if (attack!=5) turned_round();
    }
}
/** the balls are thrown one after the other, from the one that comes to the edge next. */
template <class W> inline void ice_choose(Ent e, W& w) {
    ice_glow(e, false);
    ice_move(e);
    ice_turn(e, w);
    if (!ice_time(e, 0x1f)) return;
    const int side = e.u8(0x56);
    const std::int32_t spin = e.i32(kIceSpin);
    const bool with = side==0 ? spin>0 : spin<0, second = e.i32(kIceTurn+4)>=0x200;
    const bool any = side<2&&!with, right = side<2&&(any||(side==0 ? !second : second));
    const std::int32_t edge = right ? 0x100 : 0x300;
    int index = 0;
    std::int32_t best = 0;
    w.each(kBigIcedus, true, [&](Ent b) {
        const std::int32_t at = b.i32(0x28);
        if (b.u8(kIceKind)!=kIceBall||at>edge||(any ? at<best : at<=best)) return;
        index = b.i32(kIceIndex);
        best = at;
    });
    const Static st = w.st(kBigIcedus);
    std::int32_t vx = 0;
    int thrown = 0;
    for (std::int32_t i = 0; i<e.i32(kIceBalls); ++i) {
        w.each(kBigIcedus, true, [&](Ent b) {
            if (b.u8(kIceKind)!=kIceBall||b.i32(kIceIndex)!=index) return true;
            if (thrown==3) vx = right ? 0x50000 : -0x50000;
            vx += right ? -0x10000 : 0x10000;
            b.i32(kIceTurn) = edge;
            ice_speed(b, -0x40000);
            b.i32(0x18) = vx;
            st.i32(kIceThrows+8*thrown) = vx;
            st.i32(kIceThrows+8*thrown+4) = -0x40000;
            if (--index<0) index = e.i32(kIceBalls)-1;
            set_state(b, kIceState, kBallThrow);
            b.i16(kIceSpin+6) = static_cast<std::int16_t>(thrown++);
            return false;
        });
    }
    e.i16(kIceTimer) = 0;
    set_state(e, kIceState, kIceThrown);
}
template <class W> inline void ice_thrown(Ent e, W& w) {
    ice_glow(e, true);
    ice_move(e);
    ice_turn(e, w);
    if (e.i16(kIceSlow)<8||!ice_time(e, 0x6f)) return;
    ice_speed(e, -0x10000);
    e.i16(kIceTimer) = 0;
    set_state(e, kIceState, kIceRise);
}
template <class W> inline void ice_rise(Ent e, W& w) {
    ice_move(e);
    const std::int32_t line = ice_line(w);
    if (e.i16(0xe)>line) return;
    e.i32(0xc) = low32(std::int64_t{line}*0x10000);
    e.i16(kIceTimer) = 0;
    zero_pair(e, 0x18);
    set_state(e, kIceState, kIceLetFall);
}
template <class W> inline void ice_let_fall(Ent e, W& w) {
    if (!ice_time(e, 0xf)) return;
    w.each(kBigIcedus, true, [&](Ent b) {
        if (b.u8(kIceKind)==kIceBall) set_state(b, kIceState, kBallFall);
    });
    e.i16(kIceTimer) = 0;
    set_state(e, kIceState, kIceRepeat);
}
/** once the last ball is gone, the next of the eight attacks. */
inline void ice_repeat(Ent e) {
    if (e.i32(kIceBalls)!=0||!ice_time(e, 0x4f)) return;
    e.i32(kIceAttack) += 1;
    if (e.i32(kIceAttack)>7) e.i32(kIceAttack) = 0;
    e.i32(kIcePass) = 0;
    e.i16(kIceTimer) = 0;
    ice_ring_new(e);
    zero_pair(e, kIceTurn);
    set_state(e, kIceState, kIceSummon);
}

// --- Its end ---
template <class W> inline Ent ice_piece(Ent boss, std::int32_t x, std::int32_t y, int animation, int frame, int way, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    w.anim(d, s3k_fragments::kSprite, w.st(kBigIcedus).u16(kIceSprites), animation, true, frame);
    d.i32(s3k_fragments::kGravity) = 0x3800;
    d.u8(0x57) = static_cast<std::uint8_t>(boss.u8(0x57));
    d.i32(s3k_fragments::kBlink) = 1;
    d.i32(s3k_fragments::kAnimating) = 0;
    for (int off : {0x20, 0x24}) d.i32(off) = low32(std::int64_t{d.i32(off)}*16);
    s3k_drill::throw_piece(d, way, w);
    return d;
}
template <class W> inline void ice_shatter(Ent e, W& w) {
    int way = 0;
    w.each(kBigIcedus, true, [&](Ent b) {
        if (b.u8(kIceKind)!=kIceBall) return;
        ice_piece(e, b.i32(8), b.i32(0xc), b.u16(kIceShown+0xc), b.i32(kIceShown+8), way++, w);
        w.reset(b);
    });
    const int count = e.u8(kIceShown+0x16);
    const auto halved = [](Ent d) { d.i32(0x18) = d.i32(0x18)/2; };
    for (int i = kIcePieces-1; i>=0; --i) {   // all of the first animation
        const int part = kIceParts+8*(i>3 ? 9-i : i);
        const Ent d = ice_piece(e, e.i32(8), e.i32(0xc), 1, i, i+0x20+count, w);
        for (int k : {0, 4}) d.i32(8+k) += i32_of(e, part+k);
        halved(d);
    }
    w.anim(e, kIceShown, w.st(kBigIcedus).u16(kIceSprites), 6, true, 0);
    for (int i = w.frame_count(e, kIceShown)-1; i>=0; --i) halved(ice_piece(e, e.i32(8), e.i32(0xc), 6, i, i+0x20, w));
}
template <class W> inline void ice_destroy(Ent e, W& w) {
    zero_pair(e, 0x18);
    e.i32(kIceGlow) = 0;
    ice_turn(e, w);
    e.i16(kIceTimer) += 1;
    if (e.i16(kIceTimer)==0x40) {
        ice_shatter(e, w);
        w.each(kIceHazard, false, [&](Ent h) {   // the falling snow
            if (h.u8(0x60)==3) w.reset(h);
        });
        if (const Static setup = w.st(kICZSetup)) {   // and the sky grows light
            setup.u8(kFadeRow) = 0;
            fade_rows(0, w);
            setup.i16(kFadeTimer) = 1;
        }
        e.u8(0x5d) = 0;
        w.music_track(0, "3K/IceCap1.ogg", 0x279bc);
        w.music_transition(0, kMusicFade);
    }
    if (e.i16(kIceTimer)<0xb8) return;
    w.signpost_drop(e.i32(8));
    const auto zone = w.zone();
    const bool first = zone.i32(4)==0;
    if (!first||w.first_act()) {
        if (!first) w.next_act() = 1;
        zone.i32(0x18) = 1;
        set_state(zone, 8, first ? kActStore : kActGoOn);
    }
    w.reset(e);
}

// --- The ice ---
template <class W> inline void ball_wait(Ent e, W& w) {
    e.i32(8) = i32_of(e, kIceStart);
    e.i16(0xa) += (w.zone().i32(0x14c) & 1)!=0 ? 1 : -1;
    ice_move(e);
    if (!ice_time(e, 0x38)) return;
    e.i32(8) = i32_of(e, kIceStart);
    zero_pair(e, 0x18);
    // Straight to its place on the ring, in about thirty frames.
    const Point to = ring_at(e, false, w);
    const auto pixels = [](std::int32_t a, std::int32_t b) {
        const std::int32_t d = low32(std::int64_t{a}-b) >> 16;
        return d<0 ? -d : d;
    };
    const std::int32_t wide = pixels(to.x, e.i32(8)), high = pixels(to.y, e.i32(0xc));
    const auto other = [](std::int32_t less, std::int32_t more) { return more==0 ? 0 : low32(std::int64_t{low32(std::int64_t{less}*0x10000)/more >> 2}*(more/8)); };
    const bool flat = high<wide;
    std::int32_t vx = flat ? wide/8*0x4000 : other(wide, high), vy = flat ? other(high, wide) : high/8*0x4000;
    e.i32(0x18) = to.x<e.i32(8) ? -vx : vx;
    e.i32(0x1c) = to.y<e.i32(0xc) ? -vy : vy;
    set_state(e, kIceState, kBallCome);
    if (e.i32(kIceIndex)==0) w.play(w.st(kBigIcedus).u16(kIceSfxThrow));
}
template <class W> inline void ball_come(Ent e, W& w) {
    const Ent boss = ice_owner(e, w);
    const Point to = ring_at(e, false, w);
    ice_move(e);
    if (e.i32(0x18)>0 ? e.i32(8)<to.x : e.i32(8)>to.x) return;
    if (e.i32(0x1c)>0 ? e.i32(0xc)<to.y : e.i32(0xc)>to.y) return;
    zero_pair(e, 0x18);
    ice_put(e, to);
    set_state(e, kIceState, kBallOrbit);
    boss.i32(kIceArrived) += 1;
    if (boss.i32(kIceArrived)!=boss.i32(kIceBalls)||boss.u64(kIceState)!=kIceWaits) return;
    boss.i16(kIceTimer) = 0;
    set_state(boss, kIceState, kIcePrepare);
    zero_pair(boss, kIceSpin);
    const int attack = boss.i32(kIceAttack);
    if (attack>=0&&attack<kIceCount) {
        if (attack==6) boss.u8(0x56) = boss.u8(0x56)==0;
        boss.i16(kIceSpin+2) = attack==1||attack==5||attack==6 ? -16 : 16;
    }
    boss.i16(kIceSpin+6) = -4;
    if (next_state(boss, kIceState)==kIcePrepare) ice_prepare(boss, w);
    else ice_wait(boss);
    w.play(w.st(kBigIcedus).u16(kIceSfxSweep));
}
template <class W> inline void ball_throw(Ent e, W& w) {
    const Ent boss = ice_owner(e, w);
    const std::int32_t was = e.i32(0x28), edge = e.i32(kIceTurn);
    ice_put(e, ring_at(e, true, w));
    const std::int32_t now = e.i32(0x28);
    if (boss.i32(kIceSpin)>0 ? was>edge||now<edge : was<=edge||now>edge) return;
    const Static st = w.st(kBigIcedus);
    const int at = kIceThrows+8*(boss.i32(kIceBalls)-boss.i32(kIceArrived));
    for (int k : {0, 4}) e.i32(0x18+k) = i32_of(st, at+k);
    boss.i32(kIceArrived) += -1;
    w.anim(e, kIceShown, st.u16(kIceSprites), 4, true, 4);
    set_state(e, kIceState, kBallOff);
    w.play(st.u16(kIceSfxThrow));
}
/** up and off the screen; each waits up there at its own column and height until the boss lets them fall. */
template <class W> inline void ball_off(Ent e, W& w) {
    const Ent boss = ice_owner(e, w);
    ice_move(e);
    const std::int32_t top = w.screen(4)-0x32;
    if (e.i32(0xc)>low32(std::int64_t{top}*0x10000)) return;
    std::int64_t x = e.i32(kIceStart);
    const float wider = static_cast<float>(w.screen(8))*0.003125f;   // than 320 pixels
    if (wider>1.0f) x += std::int64_t{static_cast<int>(wider)}*0x400000;
    const std::int64_t index = e.i32(kIceIndex);
    const bool left = boss.u8(0x56)==0;
    const std::int64_t y = left==(index<=2) ? top+(left ? index-2 : -index-2)*40 : top+(left ? index : -index)*34-0x142;
    ice_put(e, {low32(x), low32(y*0x10000)});
    ice_speed(e, 0x40000);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-2);
    set_state(e, kIceState, 0);
}
template <class W> inline void ball_fall(Ent e, W& w) {
    const Ent boss = ice_owner(e, w);
    const int was = e.i16(0xe);
    ice_move(e);
    const std::int32_t top = w.screen(4);
    if (was<=top&&e.i16(0xe)>=top) w.play(w.st(kBigIcedus).u16(kIceSfxFall));
    if (was<low32(std::int64_t{top}+0x10+w.screen(0xc))) return;
    boss.i32(kIceBalls) += -1;
    zero_pair(e, 0x18);
    w.reset(e);
}

// --- Both ---
template <class W> inline void ice_players(Ent e, W& w) {
    Box box;
    std::memcpy(&box, e.at(kIceBox), sizeof(box));
    if (e.u8(kIceKind)==kIceBall) {
        const std::uint64_t state = e.u64(kIceState);
        const Ent boss = ice_owner(e, w);
        bool hurts = state==kBallThrow||state==kBallFall||state==kIceThrown||state==kBallOrbit;
        if (e.u16(kIceShown+0xc)==5&&e.i32(kIceShown+8)<=3) hurts = false;   // far behind
        if (state==kBallOrbit&&boss.i16(kIceHurt)!=0) hurts = false;
        if (!hurts||boss.i16(kIceHits)<=0) return;
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, box)!=0) w.hit(p, e);
        });
        return;
    }
    if (e.i16(kIceHits)<=0) return;
    if (e.i16(kIceHurt)>0) e.i16(kIceHurt) -= 1;
    if (e.i32(kIceAwake)==0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i16(kIceHurt)>0||w.check(kBadnikTouch, p, e, box)==0||!w.boss_hit(p, e)) return;
        e.i16(kIceHits) -= 1;
        e.i16(kIceHurt) = 0x20;
        if (e.i16(kIceHits)>0) {
            w.play(w.st(kBigIcedus).u16(kIceSfxHit));
            return;
        }
        e.i16(kIceHurt) = 0;
        e.i16(kIceTimer) = 0;
        s3k_flame_mobile::explosion_spawner(Ent{}, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x60, 3, 2, w);
        set_state(e, kIceState, kIceDestroy);
        w.stop_clock();
        w.give_score(w.entity(0), 1000);
    });
}
template <class W> inline void ice_update(Ent e, W& w) {
    switch (next_state(e, kIceState)) {
        case kIceInit: ice_init(e, w); break;
        case kIceBegin: ice_begin(e, w); break;
        case kIceSummon: ice_summon(e, w); break;
        case kIceWaits: ice_wait(e); break;
        case kIcePrepare: ice_prepare(e, w); break;
        case kIceSweep: ice_sweep(e, w); break;
        case kIceSwept: ice_swept(e, w); break;
        case kIceChoose: ice_choose(e, w); break;
        case kIceThrown: ice_thrown(e, w); break;
        case kIceRise: ice_rise(e, w); break;
        case kIceLetFall: ice_let_fall(e, w); break;
        case kIceRepeat: ice_repeat(e); break;
        case kIceDestroy: ice_destroy(e, w); break;
        case kBallWait: ball_wait(e, w); break;
        case kBallCome: ball_come(e, w); break;
        case kBallOrbit: ice_put(e, ring_at(e, true, w)); break;
        case kBallThrow: ball_throw(e, w); break;
        case kBallOff: ball_off(e, w); break;
        case kBallFall: ball_fall(e, w); break;
        default: break;
    }
    if (e.u64(kIceState)!=kIceInit) ice_players(e, w);
}
/** the parts behind the body; the one colour of the glow is the palette's for as long as they are drawn. */
template <class W> inline void ice_draw(Ent e, W& w) {
    if (e.u8(kIceKind)==kIceBall) {
        w.draw(e, kIceShown);
        return;
    }
    const bool white = (e.u8(kIceHurt) & 1)!=0;
    const auto colours = [&](int bank) {
        for (int i = 0; i<16; ++i) w.palette(0, 0xd0+i, w.palette_entry(bank, 0xd0+i));
    };
    if (white) colours(5);
    w.palette(0, 0xda, w.palette_entry(4, (e.u8(kIceGlow)+0xc1) & 0xff));
    const int sprites = w.st(kBigIcedus).u16(kIceSprites);
    for (int i : {0, 1, 2, 3, 5, 4}) {
        const int part = kIceParts+8*i;
        w.draw_new(sprites, kPartFrames[i][0], kPartFrames[i][1], low32(std::int64_t{e.i32(8)}+e.i32(part)), low32(std::int64_t{e.i32(0xc)}+e.i32(part+4)));
    }
    w.palette(0, 0xda, w.palette_entry(4, 0xc1));
    w.draw(e, kIceShown);
    if (white) colours(4);
}

// --- The act's end ---
/** the first act is stored for the second. */
template <class W> inline void act_store(W& w) {
    std::int32_t x = 0x6ef00000, y = 0;
    place_at(kActFirst, x, y, w);
    w.each(kPlayer, true, [&](Ent p) {   // out of the ScreenWrap's seam
        if (p.i32(0xc)<=0) p.i32(0xc) += i32_of(entity_at(w.st(kScreenWrap).u64(0x28)), 0x74);
    });
    w.store_act(x, y);
    const Static st = w.st(kICZSetup);
    w.scene(kSceneTimer) = i32_of(st, kTimer);
    for (int i = 0; i<4; ++i) w.scene(kept_step(i)) = st.u8(kSteps[i]) | st.u16(kSteps[i]+2) << 16;
    w.load_scene();
}
/** the second act goes on in the same scene, with its title. */
template <class W> inline void act_go_on(W& w) {
    w.next_act() = 0;
    w.each(kPlayer, false, [&](Ent p) {
        p.u8(0x56) = 0;
        set_state(p, 0xf0, kPlayerGround);
        w.restore_input(p);
        if (p.u64(0x130)!=0) set_state(entity_at(p.u64(0x130)), 0x60, 0);
        w.post_of(p.u16(0x196)) = 0;
    });
    w.each(kIceHazard, true, [&](Ent h) {
        if (h.u8(0x60)==4) w.reset(h);
    });
    const auto zone = w.zone();
    w.each(kBoundsMarker, false, [&](Ent m) {   // the boss' bounds are the stage's again
        if (m.i32(0x1a0)!=3) return;
        if (m.u8(0x90)==0) {
            int at = 0;
            w.each(kPlayer, true, [&](Ent) {
                zone.i32(0x170+at) = i32_of(m, 0xc4+at);
                zone.i32(0x180+at) = i32_of(m, 0xd4+at);
                at += 4;
            });
        }
        w.reset(m);
    });
    w.scene(kSceneStored) = 1;
    w.scene(kSceneCard) = 1;
    w.scene(kSceneOutside) = 0;
    w.next_act() = 0;
    w.title_card("ICECAP", 1);
    w.scene(kSceneCard) = 0;
    w.scene(kSceneOutside) = 1;
    w.music_play(0, true);
}

}  // namespace s3k_icedus
