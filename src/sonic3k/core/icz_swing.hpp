// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>
#include <cstdlib>
#include <initializer_list>

#include "raw_entity.hpp"

namespace s3k_icz_swing {

using namespace s3k_raw;

constexpr std::uint64_t kFirst = 0x1ac050, kRests = 0x1ac780, kSwings = 0x1ac1f0, kBroken = 0x1ab950, kFollows = 0x1adc50, kPartner = 0x1a9c30, kCarries = 0x1a7b20,
                        kTilesFall = 0x1ab910, kPlayerRolls = 0x1eba50;
constexpr int kState = 0x60, kCollide = 0x70, kType = 0x80, kReachX = 0x84, kReachY = 0x88, kSpeed = 0x8c, kTension = 0x90, kFrame = 0x94,
              kCollision = 0x95, kLanded = 0x9a, kLink = 0x9c, kFlag = 0x9e, kCentre = 0xa0, kDrawn = 0xa8, kOffset = 0xb0, kStood = 0xb8,
              kTimer = 0xbc, kPlayersOn = 0xc4, kShown = 0xd0, kChildren = 0xf0, kPushed = 0x138;
constexpr int kBase = 0x34;      // its angle at rest, times four; a partner's: how fast the player came
constexpr int kAgainst = 0x2c;   // of a partner: the side a player ran against, 2 left and 3 right
constexpr int kSlides = 0x38, kBreaks = 0x3c, kSlideSfx = 0x1276;   // sounds: the Platforms' and the Player's
constexpr std::int32_t kFalls = 0x3800;

inline std::int32_t sum(std::int64_t a, std::int64_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a+b)); }
inline std::int32_t times(std::int64_t a, std::int64_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a*b)); }
inline std::int32_t size(std::int32_t v) { return v<0 ? times(v, -1) : v; }
inline void copy32(Ent to, Ent from, std::initializer_list<int> offsets) {
    for (int off : offsets) to.i32(off) = static_cast<std::int32_t>(from.i32(off));
}

inline void copy_place(Ent e, int to, int from) {
    for (int k = 0; k<8; k += 4) e.i32(to+k) = static_cast<std::int32_t>(e.i32(from+k));
}

/** after the swings' set-up. @p frame is the one it was placed with. */
template <class W> inline void parts(Ent e, int frame, W& w) {
    const int self = w.slot(e);
    e.u16(0x98) = static_cast<std::uint16_t>(self+1);
    const Ent partner = w.entity(static_cast<std::uint16_t>(self+1));
    const Static st = w.st(kPlatformClass);
    partner.u16(0x3e) = static_cast<std::uint16_t>(st.u16(0));
    copy32(partner, e, {8, 0xc});
    w.platform_create(partner);
    partner.i32(kType) = 0x18;
    partner.u8(kCollision) = 0x15;
    w.platform_create(partner);
    w.anim(partner, kShown, st.u16(4), 1, true, 3);
    partner.u8(kFrame) = 4;
    partner.u16(kLink) = static_cast<std::uint16_t>(self);
    partner.u8(0x5b) = 1;
    partner.u8(0x56) = e.i32(kReachX)>0;
    partner.i32(0x24) = times(e.i32(0x24), 4);
    partner.i32(0x20) = times(e.i32(0x20), 4);
    partner.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+4);

    e.u16(kLink) = static_cast<std::uint16_t>(self+2);
    const Ent way = w.entity(static_cast<std::uint16_t>(self+2));
    way.u64(8) = 0;
    w.platform_create(way);
    way.u64(8) = 0;
    set_state(way, kState, 0);
    set_state(way, kCollide, 0);
    way.i32(kType) = 0x3e7;
    way.u8(kCollision) = 4;
    way.u8(0x5d) = way.u8(0x54) = 0;
    way.i32(0x30) = times(size(e.i32(kReachX)), 0x400);
    const int reach = way.i32(0x30)>>16, base = e.i32(kBase)>>2;
    way.i32(0x28) = sum(times(e.i32(kReachX)>=0 ? base+reach : base-reach, 4), 0x100);
    way.u16(kLink) = static_cast<std::uint16_t>(self);
    way.u8(kFrame) = static_cast<std::uint8_t>(frame);
}

template <class W> inline void rests(Ent e, W& w) {
    const int before = e.u16(kFlag);
    e.u16(kFlag) = e.u8(kPlayersOn) & 1;
    const Ent partner = w.entity(static_cast<std::uint16_t>(w.slot(e)+1)), way = w.entity(e.u16(kLink)), p = w.entity(0);
    way.u8(0x54) = 0;
    std::int32_t v = size(p.i32(0x18))>=size(p.i32(0x34)) ? p.i32(0x18) : e.i32(kBase);
    const bool against = partner.i32(kAgainst)==(e.u8(0x56)!=0 ? 2 : 3);
    if (against) v = partner.i32(kBase)/2;
    if (((before!=e.u16(kFlag)&&e.i32(kStood)!=0)||against)&&(e.i32(kReachX)<0 ? v>0 : v<0)) {
        way.i32(kCentre) = static_cast<std::int32_t>(e.i32(0x28));
        std::int32_t turn = times(-1, times(e.i32(kSpeed), size(v)));
        way.i32(0x1c) = 0x4800;
        turn = std::max(turn, times(times(-1, e.i32(kSpeed)), 0x80000));
        turn = std::min(turn, -0x10000);
        way.i32(0x18) = turn;
        if (e.i32(kReachX)>0) {
            way.i32(0x18) = times(-1, turn);
            way.i16(0x1a) = static_cast<std::int16_t>((way.i32(0x18)>>16)+1);
        }
        way.i32(kTimer) = -1;
        set_state(e, kState, kSwings);
        e.i32(kPushed+4*p.u16(0x196)) = 0x18;
    }
    e.u64(0x18) = 0;
    w.each(kPlayer, false, [&](Ent q) { copy32(partner, e, {kPushed+4*q.u16(0x196)}); });
}

template <class W> inline void first(Ent e, W& w) {
    set_state(e, kState, kRests);
    rests(e, w);
    if (e.i32(kTension)==0) return;
    const Ent kept = w.entity(static_cast<std::uint16_t>(w.slot(e)+3));
    kept.i32(kTension) = 1;
    kept.i32(kType) = 0x19;
    copy32(kept, e, {kBase, kReachX, kReachY, kSpeed, 0x98, kLink, kChildren, 0x28, 0x20, 0x24, kCentre, kCentre+4, 8, 0xc, kDrawn, kDrawn+4});
    kept.u8(kFrame) = static_cast<std::uint8_t>(e.u8(kFrame));
    kept.u8(kCollision) = static_cast<std::uint8_t>(e.u8(kCollision));
    set_state(kept, kState, 0);
    set_state(kept, kCollide, 0);
    kept.u16(kLink) = static_cast<std::uint16_t>(w.slot(e));
    kept.u8(0x54) = kept.u8(0x5d) = 0;
    kept.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
    kept.i32(0x44) = 1;
    kept.u16(0x3e) = static_cast<std::uint16_t>(w.st(kPlatformClass).u16(0));
}

/** A link of the chain, or what it hung on. */
template <class W> inline Ent link(Ent e, std::int32_t x, std::int32_t y, int frame, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    d.i32(0xf4) = kFalls;
    w.anim(d, 0x70, w.st(kPlatformClass).u16(4), 1, true, e.u8(kFrame)+frame);
    d.i32(0xfc) = 0;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    return d;
}
template <class W> inline void chain_falls(Ent e, W& w) {
    int count = (e.i32(kReachY)>>10)-1;
    const std::int32_t angle = e.i32(0x28), step = e.i32(0x18)/count;
    std::int32_t v = step;
    for (int at = 0x400; count>0; --count, at += 0x400) {
        const std::int32_t x = sum(times(w.cos1024(angle), at), e.i32(kCentre)), y = sum(times(w.sin1024(angle), at), e.i32(kCentre+4));
        const Ent d = link(e, x, y, 1, w);
        d.i32(0x18) = v;
        d.i32(0x1c) = times(v, -1);
        v = sum(v, step);
    }
    link(e, e.i32(kCentre), e.i32(kCentre+4), 2, w).u64(0x18) = 0;
    e.u16(kFlag) = e.u16(kLanded) = 0;
    w.play(w.st(kPlatformClass).u16(kBreaks));
}
template <class W> inline void swings(Ent e, W& w) {
    const std::int32_t x = e.i32(kDrawn), y = e.i32(kDrawn+4);
    const Ent way = w.entity(e.u16(kLink));
    const bool right = e.i32(kReachX)>0;
    e.i32(0x28) = sum(e.i32(0x28), way.i16(0x1a));
    std::int32_t t = way.i32(kTimer);
    if (t>0) {
        way.i32(kTimer) = --t;
        if (t<=0) way.i32(0x18) = times(e.i32(kReachX)<0 ? 0x2aaaa : -0x2aaaa, e.i32(kSpeed));
    }
    const std::int32_t end = way.i32(0x28);
    if (t==-1&&(right ? e.i32(0x28)>=sum(end, 1) : e.i32(0x28)<=sum(end, -1))) {
        e.i32(0x28) = end;
        way.i32(kTimer) = static_cast<std::int32_t>(e.i16(kLanded));
        if (e.i32(kTension)==0) {
            way.i32(0x18) = 0;
        } else {
            const std::int32_t along = times(w.cos1024(end), right ? -0x100 : 0x100);
            e.i32(0x18) = along;
            e.i32(0x1c) = times(w.cos1024(end), -0x100);
            e.i16(0x1e) -= 2;
            e.i32(0x1c) = sum(e.i32(0x1c), -0x8000);
            e.u8(0x58) = static_cast<std::uint8_t>(w.zone().u8(0x240));
            e.u8(0x54) = 2;
            e.i32(0x48) = 1;
            set_state(e, kState, kBroken);
        }
    }
    if (way.i32(kTimer)<=0) way.i32(0x18) = sum(way.i32(0x18), right ? -static_cast<std::int64_t>(way.i32(0x1c)) : way.i32(0x1c));
    const std::int32_t start = way.i32(kCentre);
    if (right ? e.i32(0x28)<=start : e.i32(0x28)>=start) {
        e.i32(0x28) = start;
        way.u64(0x18) = 0;
        way.u64(kCentre) = 0;
        set_state(e, kState, kRests);
        e.u16(kFlag) = 1;
    }
    e.i32(kDrawn) = sum(times(w.cos1024(e.i32(0x28)), e.i32(kReachY)), e.i32(kCentre));
    e.i32(kDrawn+4) = sum(times(w.sin1024(e.i32(0x28)), e.i32(kReachY)), e.i32(kCentre+4));
    if (e.u64(kState)==kBroken) {
        chain_falls(e, w);
    } else {
        e.i32(0x18) = sum(e.i32(kDrawn), -static_cast<std::int64_t>(x));
        e.i32(0x1c) = sum(e.i32(kDrawn+4), -static_cast<std::int64_t>(y));
    }
}

/** Snow at its lower right corner. */
template <class W> inline Ent snow(std::int32_t x, std::int32_t y, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    d.i32(0xf4) = 0;
    w.anim(d, 0x70, w.st(kDebris).u16(4), 2, true, 0);
    return d;
}
inline void to_corner(Ent d, Box b) {
    d.i16(0xa) = static_cast<std::int16_t>(d.i16(0xa)+b.right);
    d.i16(0xe) = static_cast<std::int16_t>(d.i16(0xe)+b.bottom+1);
}
/** While it slides: snow every so often. */
template <class W> inline void strews(Ent e, Ent way, W& w) {
    const Ent d = snow(e.i32(8), e.i32(0xc), w);
    d.u16(8) = 0;
    to_corner(d, w.hitbox(e, kShown, 1));
    const int width = w.frame_width(d, 0x70, w.st(kDebris).u16(4)), x = d.i16(0xa);
    d.i16(0xa) = static_cast<std::int16_t>(size(x%width-width)+x-width);
    if (d.i16(0xa)==way.i16(kCentre+2)) w.reset(d);
    else if (d.i16(0xa)%24==0) w.play(w.player_sfx(kSlideSfx));
    way.i32(kCentre) = static_cast<std::int32_t>(d.i32(8));
    way.i32(kCentre+4) = static_cast<std::int32_t>(d.i32(0xc));
}
/** It fell hard: it bounces. */
template <class W> inline void bounces(Ent e, std::int32_t v, W& w) {
    e.i32(0x50) = 0;
    e.i32(0x1c) = -0x8000-v/4;
    const Ent d = snow(e.i32(8), e.i32(0xc), w);
    to_corner(d, w.hitbox(e, kShown, 1));
    const Ent other = snow(d.i32(8), d.i32(0xc), w);
    const int width = w.frame_width(other, 0x70, w.st(kDebris).u16(4));
    other.i32(0x110) = 8;
    other.u8(0x5d) = 0;
    other.i16(0xa) = static_cast<std::int16_t>(other.i16(0xa)+(e.i32(0x18)>0 ? -width : width));
    w.play(w.player_sfx(kSlideSfx));
}
/** Out of sight, at rest: it hangs there again. */
template <class W> inline void hangs_again(Ent e, Ent way, Ent kept, W& w) {
    e.i32(kTension) = 1;
    copy32(e, kept, {kBase, kReachX, kReachY, kSpeed, kChildren, 0x28, 0x20, 0x24, kCentre, kCentre+4});
    e.u8(kCollision) = static_cast<std::uint8_t>(kept.u8(kCollision));
    for (int k = 0; k<8; k += 4) e.i32(8+k) = e.i32(kDrawn+k) = static_cast<std::int32_t>(kept.i32(kCentre+k));
    e.u64(0x18) = 0;
    e.u8(0x58) = 0;
    e.i32(0x48) = 0;
    e.i32(kReachX) = times(e.i32(kReachX), 0x400);
    e.i32(kReachY) = times(e.i32(kReachY), 0x400)>>4;
    e.i32(0x28) = e.i32(kBase)>>2;
    e.u8(0x57) = static_cast<std::uint8_t>(kept.u8(0x57));
    e.u8(kFrame) = static_cast<std::uint8_t>(way.u8(kFrame));
    w.platform_again(e);
    set_state(way, kState, kRests);
    e.u8(0x57) = static_cast<std::uint8_t>(kept.u8(0x57));
    copy32(e, kept, {0x28, kBase, kCentre, kCentre+4, 8, 0xc, kDrawn, kDrawn+4});
    e.i32(0x50) = 0;
}
template <class W> inline void broken(Ent e, W& w) {
    const Ent way = w.entity(e.u16(kLink));
    const bool grounded = e.i32(0x50)!=0;
    const std::int32_t fell = e.i32(0x1c);
    if (grounded&&e.u16(kFlag)==0) {
        e.i32(kTimer) = 0;
        e.u16(kFlag) = 1;
    }
    std::int32_t v = grounded ? e.i32(kBase) : e.i32(0x18);
    if (e.u16(kFlag)==1) v = v>0 ? std::max(v-0xf67, 0) : v<0 ? std::min(v+0xf67, 0) : 0;
    e.i32(grounded ? kBase : 0x18) = v;
    e.i32(0x1c) = sum(e.i32(0x1c), kFalls);
    const Box outer = w.hitbox(e, kShown, 1);
    Box inner = outer;
    inner.left = static_cast<std::int16_t>(inner.left+1);
    inner.right = static_cast<std::int16_t>(inner.right-1);
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    copy_place(e, 8, kDrawn);
    w.movement(e, outer, inner);
    if (e.i32(0x50)!=0) {
        if (e.u16(kLanded)==0) {
            w.play(w.st(kPlatformClass).u16(kSlides));
            e.u16(kLanded) = 1;
        }
        if (!grounded) {
            if (fell>0x10000) bounces(e, fell, w);
        } else {
            if (size(e.i32(0x18))>=0x8000) strews(e, way, w);
            e.i32(kTimer) = sum(e.i32(kTimer), 1);
        }
    }
    copy_place(e, kDrawn, 8);
    e.i32(8) = x;
    e.i32(0xc) = y;
    if (e.i32(0x18)!=0||w.start_on_screen(e, kDrawn)||w.start_on_screen(e, kCentre)) return;
    const int at = w.slot(e)+3;
    w.each(kPlatformClass, true, [&](Ent kept) {
        if (w.slot(kept)!=at) return true;
        hangs_again(e, way, kept, w);
        return false;
    });
}

template <class W> inline void follows(Ent e, W& w) {
    if (e.u16(kLink)==0) return;
    const Ent swing = w.entity(e.u16(kLink));
    e.u8(0x57) = static_cast<std::uint8_t>(swing.u8(0x57)+2);
    if (e.i32(kStood)==0||swing.u64(kState)==kTilesFall||swing.u64(kState)==kBroken)
        for (int k = 0; k<8; k += 4) e.i32(8+k) = static_cast<std::int32_t>(swing.i32(kDrawn+k));
    copy32(e, swing, {kDrawn, kDrawn+4, 0x18, 0x1c});
    for (int off : {0x54, 0xc5, 0xc6}) e.u8(off) = static_cast<std::uint8_t>(swing.u8(off));
}

/** What the sides of a solid Platform do to a player: @p hit is the one he met. */
template <class W> inline void meets(Ent e, Ent p, int hit, int slot, int before, W& w) {
    const std::int32_t v = e.i32(0x18);
    switch (hit) {
        case 1:
            w.platform_stood(e, p, slot, before);
            if (e.i32(0x1c)<=0) p.i32(0x21c) |= 1;
            break;
        case 2: case 3: {
            const bool left = hit==2;
            if (p.i32(0x50)!=0&&p.i32(left ? 0x2b4 : 0x2b0)!=0) e.u8(left ? 0xc5 : 0xc6) |= static_cast<std::uint8_t>(1u<<(slot & 31));
            if (left ? v>0 : v<0) break;
            if (p.i32(left ? 0x2b0 : 0x2b4)!=0) {
                p.i32(0x34) = v;
                p.i32(0x18) = sum(v, left ? -static_cast<std::int64_t>(p.i32(0x224)) : p.i32(0x224));
            }
            p.i32(0x218) |= left ? 1 : 2;
            break;
        }
        case 4:
            if (e.i32(0x1c)>=0) p.i32(0x21c) |= 2;
            break;
        default: break;
    }
}
template <class W> inline void partner(Ent e, W& w) {
    const Box side = w.hitbox(e, kShown, 1), top = w.hitbox(e, kShown, 0);
    const int before = e.u8(kPlayersOn);
    e.i32(kAgainst) = 0;
    e.u16(kPlayersOn) = 0;
    e.u8(0xc6) = 0;
    e.u64(0x18) = 0;
    const bool mirrored = e.u8(0x56)!=0;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i32(kPushed+4*p.u16(0x196))>0&&p.i32(0x1e0)==0&&p.i32(0x1c)<0) return;
        const int slot = w.slot(p), at = e.i16(kDrawn+2);
        const std::int32_t came = p.i32(0x34);
        if (p.i32(0x50)==0) {
            const int half = std::abs(static_cast<int>(top.left));
            const bool past = mirrored ? p.i16(0xa)<at-half-1 : p.i16(0xa)>at+half+1;
            if (std::abs(static_cast<int>(e.i16(kOffset+6)))<=1&&e.i16(kOffset+2)!=0&&!past) {
                w.check(kPlatform, p, e, top);
                return;
            }
        }
        Box box = side;
        if (p.u64(0xf0)==kPlayerRolls&&p.i32(0x1e0)!=0
            &&sum((w.hitbox(p, 0x138, 0).bottom+2)*0x10000, p.i32(0xc))>=e.i32(kDrawn+4)) {
            // Who rolls in from the open side is stopped by more than the box.
            const int left = std::abs(static_cast<int>(side.left)), middle = at+left+(std::abs(static_cast<int>(side.right))-left)/2;
            if (mirrored ? p.i16(0xa)+p.i16(0x36)>middle : p.i16(0xa)-p.i16(0x36)<middle) {
                box.top = static_cast<std::int16_t>(box.top-0x20);
                box.right = static_cast<std::int16_t>(box.right+0x20);
                box.bottom = static_cast<std::int16_t>(box.bottom+0x20);
            }
        }
        const int hit = w.check(kSolid, p, e, box);
        if ((hit==2||hit==3)&&std::abs(came>>16)>=6&&p.u16(0x196)==0) {
            e.i32(kAgainst) = hit;
            e.i32(kBase) = came;
        }
        meets(e, p, hit, slot, before, w);
    });
}
template <class W> inline void carries(Ent e, W& w) {
    const Box box = w.hitbox(e, kShown, 1);
    const int before = e.u8(kPlayersOn);
    e.u16(kPlayersOn) = 0;
    e.u8(0xc6) = 0;
    w.each(kPlayer, false, [&](Ent p) {
        const int id = p.u16(0x196);
        const auto pushed = e.i32(kPushed+4*id);
        if (pushed>0) {
            pushed -= 1;
            if (p.i32(0x1e0)==0&&p.i32(0x1c)<0) return;
        }
        const int hit = w.check(kSolid, p, e, box);
        if (hit==1&&e.i32(0x1c)!=0&&p.i32(0x2b8)!=0) {   // against a ceiling: he leaves it
            p.i32(0x1c) = sum(p.i32(0x1c), -static_cast<std::int64_t>(sum(size(e.i32(kOffset)), -static_cast<std::int64_t>(e.i32(kOffset+4)))/8));
            p.i32(0xc) = sum(p.i32(0xc), e.i32(kOffset+4));
            e.u8(kPlayersOn) &= static_cast<std::uint8_t>(~(1u<<(id & 31)));
            pushed = 0x18;
            return;
        }
        meets(e, p, hit, w.slot(p), before, w);
    });
}

/** Such a state or collision of a Platform. */
template <class W> inline bool run(Ent e, std::uint64_t callback, W& w) {
    switch (callback) {
        case kFirst: first(e, w); return true;
        case kRests: rests(e, w); return true;
        case kSwings: swings(e, w); return true;
        case kBroken: broken(e, w); return true;
        case kFollows: follows(e, w); return true;
        case kPartner: partner(e, w); return true;
        case kCarries: carries(e, w); return true;
        default: return false;
    }
}

}  // namespace s3k_icz_swing
