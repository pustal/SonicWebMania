// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>
#include <utility>

#include "hcz_flood.hpp"

namespace s3k_conveyor {

using namespace s3k_raw;

constexpr std::uint64_t kPlayerAir = 0x1e63a0, kPlayerStatic = 0x15fa20, kGravityNone = 0x1e31d0;
constexpr int kLength = 0x70, kRiders = 0x74, kUpper = 0x75, kLower = 0x76, kHolding = 0x77;       // bits by the player's slot
constexpr int kEdges = 0x78;                                                                       // two points above, two below
constexpr int kUpperWait = 0x98, kLowerWait = 0xa8, kLast = 0xb8, kBlown = 0xd8;                   // by the player's slot
constexpr int kStart = 0xe8, kUpperBox = 0xf4, kLowerBox = 0xfc, kWholeBox = 0x104;
constexpr int kEndSprite = 0x110, kPartSprite = 0x130;
constexpr int kSide = 0x56, kGap = 0x150000;
// The ball's: its start, its place on the way, the belt, the box, the animator.
constexpr int kBallStart = 0x64, kBallPlace = 0x70, kBallBelt = 0x78, kBallBox = 0x80, kBallSprite = 0x88;
// The player's.
constexpr int kPAnim = 0x144, kPFrame = 0x140, kPSpeed = 0x148, kPFrames = 0x190, kPSprite = 0x138;
constexpr int kPLeft = 0x2b0, kPRight = 0x2b4, kPJump = 0x2b8, kPDown = 0x2ac;

struct Point {
    std::int32_t x = 0, y = 0;
    bool operator==(const Point& o) const { return x==o.x&&y==o.y; }
};
inline std::int32_t wrap(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)); }
inline Point point(Ent e, int off = 8) { return {static_cast<std::int32_t>(e.i32(off)), static_cast<std::int32_t>(e.i32(off+4))}; }
inline void put(Ent e, int off, Point p) {
    e.i32(off) = p.x;
    e.i32(off+4) = p.y;
}
inline void box_put(Ent e, int off, Box b) { std::memcpy(e.at(off), &b, sizeof(b)); }
inline std::int16_t half(int v) { return static_cast<std::int16_t>(v); }

/** @p p in @p b on @p e, turned as it is drawn; the edges belong to it. */
inline bool contains(Ent e, Box b, Point p) {
    const int side = e.u8(kSide);
    std::int16_t left = b.left, right = b.right, top = b.top, bottom = b.bottom;
    if (side & 1) left = half(-left), right = half(-right);
    if (side & 2) top = half(-top), bottom = half(-bottom);
    if (left>right) std::swap(left, right);
    if (top>bottom) std::swap(top, bottom);
    const auto at = [](std::int32_t from, int px) { return wrap(static_cast<std::int64_t>(from)+px*0x10000); };
    const Point c = point(e);
    return p.x>=at(c.x, left)&&p.x<=at(c.x, right)&&p.y>=at(c.y, top)&&p.y<=at(c.y, bottom);
}
inline int side_of(Point a, Point b, Point c) {
    const auto px = [](std::int32_t to, std::int32_t from) { return static_cast<std::int64_t>(wrap(static_cast<std::int64_t>(to)-from) >> 16); };
    const std::int32_t d = wrap(((px(c.y, a.y)*px(b.x, a.x)) >> 16)-((px(b.y, a.y)*px(c.x, a.x)) >> 16));
    return d>0 ? 1 : d<0 ? -1 : 0;
}
/** whether the ways @p a to @p b and @p c to @p d meet. */
inline bool cross(Point a, Point b, Point c, Point d) {
    if (std::min(a.x, b.x)>std::max(c.x, d.x)||std::max(a.x, b.x)<std::min(c.x, d.x)) return false;
    if (std::min(a.y, b.y)>std::max(c.y, d.y)||std::max(a.y, b.y)<std::min(c.y, d.y)) return false;
    if (a==b) return a==c||a==d;
    if (c==d) return c==a||c==b;
    const int one = side_of(a, b, c), two = side_of(a, b, d);
    if (one==0&&two==0) return true;   // on a line; the original looks for a point within the other way, which the overlap gives
    if (one==two) return false;
    const int three = side_of(c, d, a);
    return three==0||three!=side_of(c, d, b);
}

// ----------------------------------------------------------------------------------------------------------- HangConveyor

inline void setup(Ent e) {
    const int n = e.i32(kLength), whole = half(half(n+6)*8), belt = half(half(n+2)*8), below = half(belt+4);
    box_put(e, kWholeBox, {half(-whole), -0x18, half(whole), 0x18});
    box_put(e, kUpperBox, {half(-belt), -0x1a, half(belt), -0x10});
    box_put(e, kLowerBox, {half(-4-belt), 0x10, half(below), 0x1a});
    const Point at = point(e);
    const int ends[4] = {half(-belt), belt, half(-4-belt), below};
    for (int i = 0; i<4; ++i)
        put(e, kEdges+8*i, {wrap(static_cast<std::int64_t>(at.x)+ends[i]*0x10000), wrap(static_cast<std::int64_t>(at.y)+(i<2 ? -kGap : kGap))});
}
template <class W> inline void create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    put(e, kStart, point(e));
    setup(e);
    e.i32(0x20) = 0x800000+(e.i16(kUpperBox+4)-e.i16(kUpperBox))*0x10000;
    e.i32(0x24) = 0x800000;
    const int frames = w.st(kHangConveyor).u16(4);
    w.anim(e, kEndSprite, frames, 0, true, 0);
    w.anim(e, kPartSprite, frames, 2, true, 0);
}
template <class W> inline void draw(Ent e, W& w) {
    const std::uint32_t n = static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(kLength)));
    const std::uint8_t side = e.u8(kSide);
    const Point at = point(e);
    std::uint32_t x = static_cast<std::uint32_t>(at.x)-((n-1) << 19);
    for (std::uint32_t i = 0; i<n; ++i, x += 0x100000)
        for (int up : {1, 0}) {
            e.u8(kSide) = (side!=0)==(up!=0);
            w.draw_at(e, kPartSprite, static_cast<std::int32_t>(x), wrap(static_cast<std::int64_t>(at.y)+(up ? -kGap : kGap)));
        }
    const std::uint32_t reach = (n+3) << 19;
    for (int end : {0, 1}) {
        e.u8(kSide) = end==0 ? side!=0 : (side==0) ^ 2;
        const bool right = (side!=0)==(end==0);
        w.draw_at(e, kEndSprite, static_cast<std::int32_t>(static_cast<std::uint32_t>(at.x)+(right ? reach : 0-reach)), at.y);
    }
    e.u8(kSide) = side;
}

template <class W> inline void hang(Ent e, Ent p, bool above, bool below, int bit, W& w) {
    e.u8(kRiders) |= bit;
    e.u8(kHolding) |= bit;
    if (above) {
        e.u8(kUpper) |= bit;
        p.i32(0xc) = e.i32(0xc)-kGap;
    }
    if (below) {
        e.u8(kLower) |= bit;
        p.i32(0xc) = e.i32(0xc)+kGap;
    }
    w.play(w.player_sfx(0x1262));
    w.anim(p, kPSprite, p.u16(kPFrames), 0x25, true, 0);
    p.u16(kPSpeed) = 0;
    set_state(p, 0x110, 0);
    set_state(p, 0x100, 0);
    p.u64(0x18) = 0;
    p.i32(0x30) = 0;
    set_state(p, 0x120, kGravityNone);
    set_state(p, 0xf0, kPlayerStatic);
}
/** His legs in the wind, at rest or hand over hand; then the belt and his own way along it. */
template <class W> inline void carry(Ent e, Ent p, int slot, W& w) {
    const int bit = 1 << slot;
    const std::int32_t blown = e.i32(kBlown+4*slot);
    const bool left = p.i32(kPLeft)!=0, right = p.i32(kPRight)!=0;
    if (blown>0) {
        w.anim(p, kPSprite, p.u16(kPFrames), 0x25, true, blown >> 2);
        p.u16(kPSpeed) = 0;
    } else {
        p.u8(kSide) = 0;
        if (left||right) {
            w.anim(p, kPSprite, p.u16(kPFrames), 0x2e, false, 0);
        } else if (p.u16(kPAnim)!=0x25||p.i32(kPFrame)!=0) {
            w.anim(p, kPSprite, p.u16(kPFrames), 0x25, false, 0);
            p.u16(kPSpeed) = 0;
        }
    }
    for (int below : {0, 1}) {
        if ((e.u8(below ? kLower : kUpper) & bit)==0) continue;
        p.i32(0xc) = e.i32(0xc)+(below ? kGap : -kGap);
        const bool to_right = (e.u8(kSide)!=0)!=(below!=0);
        const bool with = to_right ? right : left, against = to_right ? left : right;
        const int speed = with ? 0x30000 : against ? 0x10000 : 0x20000;
        p.i32(8) += to_right ? speed : -speed;
    }
}
template <class W> inline void let_go(Ent e, Ent p, int slot, W& w) {
    const int bit = 1 << slot;
    e.u8(kRiders) &= ~bit;
    p.i32(0xc) += 0x180000;
    if (p.i32(kPJump)!=0&&p.i32(kPDown)==0) {
        w.jump(p);
    } else {
        w.anim(p, kPSprite, p.u16(kPFrames), 0xf, true, 0);
        if (p.i32(0x1a8)!=2) p.u16(kPSpeed) = static_cast<std::uint16_t>(p.u16(kPSpeed) >> 1);
        set_state(p, 0xf0, kPlayerAir);
        p.i32(0x2c4) = 1;
    }
    if (e.u8(kUpper) & bit) e.i32(kUpperWait+4*slot) = 0x3c;
    if (e.u8(kLower) & bit) e.i32(kLowerWait+4*slot) = 0x3c;
}
/** His hands, which are at the entity's middle only in the two hanging animations. */
inline Point hands(Ent p) {
    Point at = point(p);
    if (p.u16(kPAnim)!=0x25&&p.u16(kPAnim)!=0x2e) at.y = wrap(static_cast<std::int64_t>(at.y)-0x180000);
    return at;
}
template <class W> inline void player(Ent e, Ent p, W& w) {
    if (!w.can_act(p)) return;
    const int slot = w.slot(p), bit = 1 << slot;
    const Point now = hands(p), last = point(e, kLast+8*slot);
    put(e, kLast+8*slot, now);
    const auto far = [](std::int32_t a, std::int32_t b) {
        const std::int32_t d = wrap(static_cast<std::int64_t>(a)-b);
        return (d>=0 ? d : wrap(-static_cast<std::int64_t>(d)))>=0x800000;
    };
    if (far(now.x, last.x)||far(now.y, last.y)||last==Point{}||p.i32(0x1c)<0) return;
    const auto crossed = [&](int wait, int edge) {
        return e.i32(wait+4*slot)==0&&cross(now, last, point(e, kEdges+edge), point(e, kEdges+edge+8));
    };
    const bool above = crossed(kUpperWait, 0), below = crossed(kLowerWait, 0x10);
    for (int wait : {kUpperWait, kLowerWait})
        if (e.i32(wait+4*slot)>0) e.i32(wait+4*slot) -= 1;
    if (((e.u8(kRiders) | e.u8(kHolding)) & bit)==0&&(above||below)&&p.u64(0xf0)!=kPlayerStatic&&p.u16(kPAnim)!=0x16) hang(e, p, above, below, bit, w);

    const Point at = hands(p);
    const bool on_upper = contains(e, w.box_at(e.address(kUpperBox)), at), on_lower = contains(e, w.box_at(e.address(kLowerBox)), at);
    if (e.u8(kRiders) & bit) {
        carry(e, p, slot, w);
        const bool off = ((e.u8(kUpper) & bit)&&!on_upper)||((e.u8(kLower) & bit)&&!on_lower);
        const bool hanging = p.u16(kPAnim)==0x25||p.u16(kPAnim)==0x2e;
        if (p.i32(kPJump)!=0||!hanging||p.i32(0x18)!=0||p.i32(0x1c)!=0||off) let_go(e, p, slot, w);
    }
    if (e.u8(kRiders) & bit) return;
    if (e.u8(kHolding) & bit) {
        bool clear = false;
        for (int below_too : {0, 1}) {
            const int side = below_too ? kLower : kUpper;
            if ((e.u8(side) & bit)==0||w.check(kTouch, p, e, w.box_at(e.address(below_too ? kLowerBox : kUpperBox)))!=0) continue;
            e.u8(side) &= ~bit;
            clear = true;
        }
        if (clear) e.u8(kHolding) = static_cast<std::uint8_t>(e.u8(kHolding) & ~bit);
    }
    e.i32(kBlown+4*slot) = 0;
}
template <class W> inline void update(Ent e, W& w) {
    w.process(e, kEndSprite);
    w.process(e, kPartSprite);
    if (w.on_screen(e)) {
        w.each(kPlayer, false, [&](Ent p) { player(e, p, w); });
        e.u8(0x54) = 2;
        return;
    }
    for (int i = 0; i<4; ++i) e.u64(kLast+8*i) = 0;
    e.u8(0x54) = 4;
}
template <class W> inline void stage_load(W& w) { w.st(kHangConveyor).u16(4) = w.sprites("HangConveyor.bin"); }

// -------------------------------------------------------------------------------------------------- HangConveyorSpikeball

constexpr int kTurn = 0x22;   // frames round an end, 7 of 512 parts of a circle each

/** how many frames along the way the ball was placed. */
template <class W> inline void ball_place(Ent e, W& w) {
    if (e.u64(kBallBelt)==0) return;
    const Ent c = entity_at(e.u64(kBallBelt));
    const int whole = wrap(static_cast<std::int64_t>(c.i32(kLength)+3)*0x100000), frames = whole/0x20000, middle = whole >> 1;
    const std::int16_t reach = half(whole >> 17), back = half(-reach);
    const Point at = point(e), belt = point(c);
    const bool turned = c.u8(kSide)!=0;
    const auto along = [&](bool from_right) {
        const std::int32_t from = wrap(static_cast<std::int64_t>(belt.x)+(from_right ? middle : -static_cast<std::int64_t>(middle)));
        const std::int32_t d = wrap(static_cast<std::int64_t>(at.x)-from);
        return (d>=0 ? d : wrap(static_cast<std::int64_t>(from)-at.x))/0x20000;
    };
    const auto round = [&](int from, bool left) {
        const std::int32_t dx = wrap(static_cast<std::int64_t>(at.x)-belt.x+(left ? middle : -static_cast<std::int64_t>(middle)));
        const int v = from-2*w.atan2(dx, wrap(static_cast<std::int64_t>(at.y)-belt.y));
        return (v<0 ? -v : v)/7;
    };
    int place = 0;
    if (contains(c, {back, -0x1a, reach, -0x10}, at)) place = along(!turned);
    else if (contains(c, {c.i16(kWholeBox), c.i16(kWholeBox+2), back, c.i16(kWholeBox+6)}, at))
        place = (turned ? 2*frames+kTurn : frames)+round(turned ? 0x80 : 0x180, true);
    else if (contains(c, {back, 0x10, reach, 0x1a}, at)) place = frames+kTurn+along(turned);
    else if (contains(c, {reach, c.i16(kWholeBox+2), c.i16(kWholeBox+4), c.i16(kWholeBox+6)}, at))
        place = (turned ? frames : 2*frames+kTurn)+round(turned ? 0x180 : 0x80, false);
    e.i32(kBallPlace) = place;
}
template <class W> inline void ball_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    put(e, kBallStart, point(e));
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    box_put(e, kBallBox, {-8, -8, 8, 8});
    if (w.in_game()) {
        w.each(kHangConveyor, true, [&](Ent c) -> bool {
            if (!contains(c, w.box_at(c.address(kWholeBox)), point(e))) return true;
            e.u64(kBallBelt) = c.address(0);
            e.i32(0x20) = static_cast<std::int32_t>(c.i32(0x20));
            e.i32(0x24) = static_cast<std::int32_t>(c.i32(0x24));
            return false;
        });
        ball_place(e, w);
    }
    w.anim(e, kBallSprite, w.st(kHangConveyorSpikeball).u16(4), 0, true, 0);
}
/** 2 px a frame along one side, round the end, back along the other side, round the other end. */
template <class W> inline void ball_move(Ent e, W& w) {
    if (e.u64(kBallBelt)==0) return;
    const Ent c = entity_at(e.u64(kBallBelt));
    const std::uint32_t whole = static_cast<std::uint32_t>(static_cast<std::int32_t>(c.i32(kLength))+3) << 20, frames = whole >> 17;
    const std::int32_t middle = static_cast<std::int32_t>(whole) >> 1;
    const bool turned = c.u8(kSide)!=0;
    const Point belt = point(c);
    std::uint32_t i = static_cast<std::uint32_t>(w.zone().i32(0x14c)+e.i32(kBallPlace))%((2*whole+0x8a3ae6) >> 17);
    const auto end = [&](bool right) { return wrap(static_cast<std::int64_t>(belt.x)+(right ? middle : -static_cast<std::int64_t>(middle))); };
    const auto along = [&](std::int32_t y, bool from_right) {
        const auto way = static_cast<std::int32_t>(i << 17);
        put(e, 8, {wrap(static_cast<std::int64_t>(end(from_right))+(from_right ? -static_cast<std::int64_t>(way) : way)), wrap(static_cast<std::int64_t>(belt.y)+y)});
    };
    const auto round = [&](std::int32_t angle, bool right) {
        put(e, 8, {end(right), belt.y});
        e.i32(8) += w.cos512(angle)*0xb00;
        e.i32(0xc) += w.sin512(angle)*0xb00;
    };
    if (i<frames) {
        along(-0x160000, !turned);
    } else if (i<frames+kTurn) {
        const int k = static_cast<int>(i-frames)*7;
        round(0x180+(turned ? k : -k), turned);
    } else if (i<2*frames+kTurn) {
        i -= frames+kTurn;
        along(0x160000, turned);
    } else {
        const int k = static_cast<int>(i-2*frames)*7;
        round(turned ? k-0x6e : 0x16e - k, !turned);
    }
}
template <class W> inline void ball_update(Ent e, W& w) {
    ball_move(e, w);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(e.address(kBallBox)))==1) w.hit(p, e);
    });
}
template <class W> inline void ball_stage_load(W& w) { w.st(kHangConveyorSpikeball).u16(4) = w.sprites("ConveyorSpike.bin"); }

}  // namespace s3k_conveyor
