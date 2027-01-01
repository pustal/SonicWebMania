// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>

#include "hang_conveyor.hpp"

namespace s3k_bars {

using namespace s3k_raw;
using s3k_conveyor::box_put;
using s3k_conveyor::kGravityNone;
using s3k_conveyor::kPAnim;
using s3k_conveyor::kPFrames;
using s3k_conveyor::kPJump;
using s3k_conveyor::kPlayerStatic;
using s3k_conveyor::kPSpeed;
using s3k_conveyor::kPSprite;
using s3k_conveyor::kSide;
using s3k_conveyor::Point;
using s3k_conveyor::point;
using s3k_conveyor::put;
using s3k_conveyor::wrap;

constexpr std::uint64_t kPlayerGround = 0x1ea160;
constexpr int kState = 0x60;

// -------------------------------------------------------------------------------------------------------------- BreakBar

constexpr std::uint64_t kBarInit = 0x145610, kBarHeld = 0x1452b0, kOnBar = 0x145130;   // the last is the player's state
constexpr int kBarLevel = 0x70, kBarLength = 0x72, kBarHolding = 0x74, kBarLeaving = 0x75;   // bits by the player's slot
constexpr int kBarWait = 0x76, kBarStart = 0x7c, kBarTimer = 0x84, kBarBroken = 0x88, kBarBox = 0x8a, kBarSprite = 0x98;
constexpr int kBarSprites = 0x1c, kBarSfx = 0x1e, kBarDelays = 4;   // in the static

inline void bar_static_load(Static s) {
    constexpr std::uint8_t delays[24] = {15, 13, 11, 9, 6, 3, 0, 5, 7, 5, 2, 0, 1, 3, 4, 6, 7, 2, 1, 4, 8, 10, 12, 14};
    s.i32(0) = 0;
    std::memcpy(s.at(kBarDelays), delays, sizeof(delays));
    s.u16(kBarSprites) = 0xffff;
    s.u16(kBarSfx) = 0xffff;
}
template <class W> inline void bar_stage_load(W& w) {
    w.st(kBreakBar).u16(kBarSprites) = w.sprites_of("3K_HCZ/BreakBar.bin");
    w.st(kBreakBar).u16(kBarSfx) = w.sfx("Stage/LedgeBreak3.wav");
}
template <class W> inline void bar_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5d) = 1;
    put(e, kBarStart, point(e));
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    const auto reach = static_cast<std::int16_t>(8+4*e.u16(kBarLength)), back = static_cast<std::int16_t>(-8-4*e.u16(kBarLength));
    box_put(e, kBarBox, e.u8(kBarLevel)==0 ? Box{0x18, back, 0x20, reach} : Box{back, 0x18, reach, 0x20});
    set_state(e, kState, kBarInit);
}

template <class W> inline void bar_break(Ent e, W& w) {
    if (e.u8(kBarBroken)!=0) return;
    const bool level = e.u8(kBarLevel)!=0;
    const int length = e.u16(kBarLength), count = static_cast<std::uint16_t>(length+2);
    Point at = point(e);
    std::int32_t& along = level ? at.x : at.y;
    along = wrap(static_cast<std::int64_t>(along)-(4*length+4)*0x10000LL);
    const Static own = w.st(kBreakBar);
    for (int i = 0; i<count; ++i, along = wrap(static_cast<std::int64_t>(along)+0x80000)) {
        const Ent d = w.create(kDebris, 2, at.x, at.y);
        d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
        d.i32(0xf4) = 0x800;
        d.i32(0x110) = own.u8(kBarDelays+(i-count/2+12)%24)+1;
        d.i32(0x18) = level ? 0 : 0x40000;
        d.i32(0x1c) = level ? -0x40000 : 0;
        w.anim(d, 0x70, own.u16(kBarSprites), level, true, i==count-1 ? 2 : i!=0);
    }
    w.play(own.u16(kBarSfx));
    e.u8(kBarBroken) = 1;
}

template <class W> inline void bar_hold(Ent e, Ent p, int bit, W& w) {
    if (p.i32(kPJump)==0&&e.i32(kBarTimer)<0xf0&&e.u8(kBarBroken)==0) {
        w.anim(p, kPSprite, p.u16(kPFrames), 0x32, false, 0);
        p.i32(0x50) = 0;
        set_state(p, 0x110, 0);
        set_state(p, 0x100, 0);
        set_state(p, 0x120, kGravityNone);
        set_state(p, 0xf0, kOnBar);
        p.i32(0x1c) = 0;
    } else {
        e.u8(kBarLeaving) |= bit;
    }
    if (p.i32(0x20c)==0&&w.scene(kScenePlay)!=3) e.i32(kBarTimer) += 1;
}
template <class W> inline void bar_held(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p), bit = 1 << slot;
        const auto off = [&] {
            e.u8(kBarLeaving) &= ~bit;
            e.u8(kBarHolding) &= ~bit;
            e.u8(kBarWait+slot) = 8;
        };
        if ((p.i32(0x20c)==1&&w.offscreen_timer()>=0xef)||!w.can_act(p)) {
            off();
            return;
        }
        if (e.u8(kBarWait+slot)!=0) {
            e.u8(kBarWait+slot) -= 1;
        } else if (((e.u8(kBarHolding) | e.u8(kBarLeaving)) & bit)==0) {
            e.u8(kSide) = static_cast<std::uint8_t>((p.i32(0x18)<0)+2*(p.i32(0x1c)<0));
            if (w.check(kTouch, p, e, w.box_at(e.address(kBarBox)))!=0) {
                e.u8(kBarHolding) |= bit;
                w.play(w.player_sfx(0x1262));
            }
        }
        if ((e.u8(kBarHolding) & bit)!=0&&(e.u8(kBarLeaving) & bit)==0) bar_hold(e, p, bit, w);
        if ((e.u8(kBarLeaving) & bit)==0) return;
        if (w.scene(kScenePlay)==3) off();   // time attack: the bar stays
        else if (p.i32(0x20c)==0) bar_break(e, w);
        w.anim(p, kPSprite, p.u16(kPFrames), 0x1e, false, 0);
        set_state(p, 0x120, kGravityNone);
        set_state(p, 0xf0, kPlayerStatic);
    });
    if (e.u8(kBarBroken)!=0) w.reset(e);
}
template <class W> inline void bar_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kState);
    if (state==kBarHeld) return bar_held(e, w);
    if (state!=kBarInit) return;
    e.u16(kBarHolding) = 0;
    e.i32(kBarTimer) = 0;
    set_state(e, kState, kBarHeld);
}
template <class W> inline void bar_late_update(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << w.slot(p);
        if ((e.u8(kBarHolding) & bit)==0||(e.u8(kBarLeaving) & bit)!=0) return;
        if (!w.can_act(p)) {
            e.u8(kBarHolding) &= ~bit;
            return;
        }
        p.u8(kSide) = 0;
        const int axis = e.u8(kBarLevel)!=0 ? 4 : 0;
        const bool forth = p.i32(0x18+axis)>0;
        p.i32(8+axis) = wrap(static_cast<std::int64_t>(e.i32(kBarStart+axis))+(forth ? 0x140000 : -0x140000));
        p.i32(0x30) = (axis!=0 ? 0x80 : 0)+(forth ? 0 : 0x100);
    });
}
template <class W> inline void bar_draw(Ent e, W& w) {
    const int length = e.u16(kBarLength), frames = w.st(kBreakBar).u16(kBarSprites);
    const bool level = e.u8(kBarLevel)!=0;
    Point at = point(e);
    std::int32_t& along = level ? at.x : at.y;
    along = wrap(static_cast<std::int64_t>(along)-(length+1LL)*0x40000);
    for (int i = 0; i<length+2; ++i, along = wrap(static_cast<std::int64_t>(along)+0x80000))
        w.draw_frame(e, kBarSprite, frames, level, i==0 ? 0 : i<=length ? 1 : 2, at.x, at.y);
}
/** The state of a player on a bar: up or down along it, even on a level one. */
template <class W> inline void on_bar(Ent p, W& w) {
    if (p.i32(0x2a8)!=0) w.move(p, 0, -0x10000, 0);
    else if (p.i32(0x2ac)!=0) w.move(p, 0, 0x10000, 0);
}

// ---------------------------------------------------------------------------------------------------------- HandLauncher

constexpr std::uint64_t kHandsInit = 0x147610, kHandsBelow = 0x147570, kHandsAbove = 0x147250, kHandsCharging = 0x147330;
constexpr int kHandsSpeed = 0x70, kHandsHolding = 0x74, kHandsStart = 0x78, kHandsOut = 0x80, kHandsHidden = 0x88;
constexpr int kHandsTimer = 0x90, kHandsRest = 0x94, kHandsBack = 0x98, kHandsFront = 0xb8;
constexpr int kHandsSprites = 4, kHandsNear = 6, kHandsTake = 0xe;

inline void hands_static_load(Static s) {
    std::memset(s.at(0), 0, 0x1e);
    s.u16(kHandsSprites) = 0xffff;
}
template <class W> inline void hands_stage_load(W& w) {
    const Static s = w.st(kHandLauncher);
    s.u8(2) = 1;
    s.u16(kHandsSprites) = w.sprites_of("3K_HCZ/HandLauncher.bin");
    constexpr Box boxes[3] = {{-0x18, -0xf0, 0x18, 0}, {-4, -0x36, 4, 0}, {-0x20, -0x20, 0x20, 8}};
    std::memcpy(s.at(kHandsNear), boxes, sizeof(boxes));
}
template <class W> inline void hands_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    if (e.i32(kHandsSpeed)==0) e.i32(kHandsSpeed) = 0x10;
    put(e, kHandsStart, point(e));
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    set_state(e, kState, kHandsInit);
}
template <class W> inline void hands_init(Ent e, W& w) {
    const Point start = point(e, kHandsStart);
    const auto below = [&](int pixels) { return Point{start.x, wrap(static_cast<std::int64_t>(start.y)+pixels*0x10000)}; };
    put(e, kHandsHidden, below(0x4e));
    put(e, kHandsOut, below(0x4e - 0x36));
    put(e, 8, below(0x4e));
    const int frames = w.st(kHandLauncher).u16(kHandsSprites);
    w.anim(e, kHandsBack, frames, 0, true, 0);
    e.u16(kHandsBack+0x10) = 0;
    w.anim(e, kHandsFront, frames, 1, true, 0);
    set_state(e, kState, kHandsBelow);
}
/** one in the column above the hands, or held. */
template <class W> inline bool hands_near(Ent e, W& w) {
    if (e.u8(kHandsHolding)!=0) return true;
    const Point at = point(e);
    put(e, 8, point(e, kHandsOut));
    bool near = false;
    w.each(kPlayer, false, [&](Ent p) -> bool {
        near = w.check(kTouch, p, e, w.box_at(w.st(kHandLauncher).address(kHandsNear)))!=0;
        return !near;
    });
    put(e, 8, at);
    return near;
}
template <class W> inline void hands_take(Ent e, W& w) {
    if (e.i32(kHandsRest)>0) return;
    const bool charging = e.u64(kState)==kHandsCharging;
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << w.slot(p);
        if (!charging&&p.i32(0x20c)!=0) return;
        if ((e.u8(kHandsHolding) & bit)!=0||p.i32(0x50)==0) return;
        if (w.check(kTouch, p, e, w.box_at(w.st(kHandLauncher).address(kHandsTake)))==0) return;
        e.u8(kHandsHolding) |= bit;
        p.i32(0x34) = 0;
        if (!charging) w.play(w.player_sfx(0x124e));
        w.anim(p, kPSprite, p.u16(kPFrames), 0xb, false, 0);
        p.u16(kPSpeed) = 0xf0;
        set_state(p, 0x110, 0);
        set_state(p, 0x100, 0);
        p.i32(0x30) = 0;
        set_state(p, 0x120, kGravityNone);
        set_state(p, 0xf0, kPlayerStatic);
        p.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    });
}
template <class W> inline void hands_carry(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if ((e.u8(kHandsHolding) & 1 << w.slot(p))==0) return;
        p.u64(0x18) = 0;
        p.u8(kSide) = e.u8(kSide)!=0;
        put(p, 8, point(e));
        const int who = p.i32(0x1a8), over = who==2 ? 0x20 : who==8 ? 0x21 : 0x24;
        const std::int16_t y = p.i16(0xe), out = e.i16(kHandsOut+6);
        p.i16(0xe) = static_cast<std::int16_t>((out-over>=static_cast<std::int16_t>(y-over) ? y : out)-over);
    });
}
/** The hands @p steps of @p of parts of the way out of @p from to @p to. */
inline void hands_place(Ent e, int from, int to, int steps, int divisor) {
    const Point at = point(e, from);
    const std::int32_t way = wrap(static_cast<std::int64_t>(at.y)-e.i32(to+4));
    const std::int32_t step = divisor==8 ? way >> 3 : way/divisor;
    put(e, 8, {at.x, wrap(static_cast<std::int64_t>(at.y)-static_cast<std::int64_t>(step)*steps)});
}
template <class W> inline void hands_above(Ent e, W& w) {
    hands_place(e, kHandsHidden, kHandsOut, std::min<int>(e.i32(kHandsTimer), 8), 8);
    e.i32(kHandsTimer) = std::min<int>(e.i32(kHandsTimer), 7)+1;
    hands_take(e, w);
    if (e.u8(kHandsHolding)!=0) {
        e.i32(kHandsTimer) = 0;
        e.i32(kHandsFront+8) = 1;
        e.u16(kHandsBack+0x10) = 1;
        set_state(e, kState, kHandsCharging);
    }
    hands_carry(e, w);
    if (!hands_near(e, w)) set_state(e, kState, kHandsBelow);
}
template <class W> inline void hands_below(Ent e, W& w) {
    hands_place(e, kHandsHidden, kHandsOut, std::min<int>(e.i32(kHandsTimer), 8), 8);
    e.i32(kHandsTimer) = std::max<int>(e.i32(kHandsTimer), 1)-1;
    if (hands_near(e, w)) set_state(e, kState, kHandsAbove);
}
template <class W> inline void hands_launch(Ent e, W& w) {
    const std::int32_t speed = wrap(static_cast<std::int64_t>(e.u8(kSide)!=0 ? wrap(-static_cast<std::int64_t>(e.i32(kHandsSpeed))) : e.i32(kHandsSpeed))*0x10000);
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << w.slot(p);
        if ((e.u8(kHandsHolding) & bit)==0) return;
        e.u8(kHandsHolding) &= ~bit;
        p.i16(0xe) += 8;
        p.i32(0x50) = 1;
        p.i32(0x34) = speed;
        set_state(p, 0xf0, kPlayerGround);
    });
    w.play(w.player_sfx(0x1252));
    e.i32(kHandsFront+8) = 0;
    put(e, 8, point(e, kHandsOut));
    e.i32(kHandsRest) = 0x1e;
    e.u16(kHandsBack+0x10) = 0;
    set_state(e, kState, kHandsBelow);
}
template <class W> inline void hands_charge(Ent e, W& w) {
    const std::int32_t t = e.i32(kHandsTimer);
    if (t>=0x56) return hands_launch(e, w);
    if (t<0x14) put(e, 8, point(e, kHandsOut));
    else if (t<0x17) hands_place(e, kHandsOut, kHandsStart, 3, 3);   // the count of steps is never below 3 here
    else if (t<0x53) put(e, 8, point(e, kHandsStart));
    else hands_place(e, kHandsOut, kHandsStart, 0x56-t, 3);
    e.i32(kHandsTimer) += 1;
    hands_take(e, w);
    hands_carry(e, w);
}
template <class W> inline void hands_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kHandsInit: hands_init(e, w); break;
        case kHandsBelow: hands_below(e, w); break;
        case kHandsAbove: hands_above(e, w); break;
        case kHandsCharging: hands_charge(e, w); break;
        default: break;
    }
    if (e.i32(kHandsRest)>0) e.i32(kHandsRest) -= 1;
    w.process(e, kHandsBack);
}
/** Drawn twice: in the group above the players only the front hand, and only while it holds one. */
template <class W> inline void hands_draw(Ent e, W& w) {
    const bool charging = e.u64(kState)==kHandsCharging, front = w.draw_group()==w.zone().u8(0x261);
    if (!front) w.draw(e, kHandsBack);
    if (front==charging) w.draw(e, kHandsFront);
}
template <class W> inline void hands_static_update(W& w) {
    w.each(kHandLauncher, false, [&](Ent e) { w.draw_list(w.zone().u8(0x261), e); });
}

}  // namespace s3k_bars
