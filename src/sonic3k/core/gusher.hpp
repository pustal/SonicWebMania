// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_gusher {

using namespace s3k_raw;

constexpr std::uint64_t kSideIdle = 0x1463a0, kSideBurst = 0x1462d0, kUpIdle = 0x1465f0, kUpPush = 0x146700, kUpBurst = 0x146430, kUpWait = 0x146850;
constexpr std::uint64_t kBrick = 0x1460c0, kBrickWater = 0x1461a0, kSpray = 0x146200;
constexpr std::uint64_t kPlayerAir = 0x1e63a0, kPlayerStatic = 0x15fa20, kGravityNone = 0x1e31d0;
constexpr int kGState = 0x60, kSprite = 0x70, kFrame = 0x78, kSide = 0x90, kLength = 0x91, kTime = 0x92, kBox = 0x94, kStartX = 0xa0, kStartY = 0xa4;
// The static's: the bricks' places and speeds (eight of four numbers) sideways and upwards, the sprites, the sound.
constexpr int kBricksSide = 4, kBricksUp = 0x84, kSprites = 0x106, kSfx = 0x108;

/** The first two frames of the Gusher's animation: a piece of the water, and its head. */
template <class W> inline int whole(Ent e, bool height, W& w) {
    return w.frame_side(e, kSprite, 0, height)*e.u8(kLength)+w.frame_side(e, kSprite, 1, height);
}
template <class W> inline void create(Ent e, W& w) {
    w.anim(e, kSprite, w.st(kGusher).u16(kSprites), e.u8(kSide), true, 0);
    if (!w.in_game()) return;
    e.u16(0x5c) = 0;
    e.u8(0x54) = 2;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    Box b;
    if (e.u8(kSide)==0) {
        const int half = w.frame_side(e, kSprite, 1, true)/2;
        e.u8(kTime) = 0x20;
        b = {0x60, static_cast<std::int16_t>(-half), 0x80, static_cast<std::int16_t>(half)};
        std::memcpy(e.at(kBox), &b, sizeof(b));
        set_state(e, kGState, kSideIdle);
    } else if (e.u8(kSide)==1) {
        const int half = w.frame_side(e, kSprite, 1, false)/2, top = -(whole(e, true, w)/2);
        e.u8(kTime) = 0x60;
        b = {static_cast<std::int16_t>(-half), static_cast<std::int16_t>(top), static_cast<std::int16_t>(half), static_cast<std::int16_t>(top+0x10)};
        std::memcpy(e.at(kBox), &b, sizeof(b));
        set_state(e, kGState, kUpIdle);
        e.i32(kStartX) = static_cast<std::int32_t>(e.i32(8));
        e.i32(kStartY) = static_cast<std::int32_t>(e.i32(0xc));
    }
}
/** The pieces from its start on (left or bottom), then the head. */
template <class W> inline void draw(Ent e, W& w) {
    const int side = e.u8(kSide);
    w.anim(e, kSprite, w.st(kGusher).u16(kSprites), side, true, 0);
    if (side>1) return;
    const bool up = side==1;
    const std::int32_t half = whole(e, up, w)*0x8000, step = w.frame_side(e, kSprite, 0, up)*0x10000;
    std::uint32_t x = static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(8))), y = static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(0xc)));
    if (up) y += static_cast<std::uint32_t>(half);
    else x -= static_cast<std::uint32_t>(half);
    e.i32(kFrame) = 0;
    for (int i = 0; i<e.u8(kLength); ++i) {
        w.draw_at(e, kSprite, static_cast<std::int32_t>(x), static_cast<std::int32_t>(y));
        if (up) y -= static_cast<std::uint32_t>(step);
        else x += static_cast<std::uint32_t>(step);
    }
    e.i32(kFrame) = 1;
    w.draw_at(e, kSprite, static_cast<std::int32_t>(x), static_cast<std::int32_t>(y));
}
/** the wall or the floor before its head breaks. */
template <class W> inline void burst(Ent e, W& w) {
    const int side = e.u8(kSide);
    if (side>1) return;
    const Static st = w.st(kGusher);
    for (int i = 0; i<8; ++i) {
        const int at = (side==1 ? kBricksUp : kBricksSide)+16*i;
        std::int32_t x = e.i32(8)+st.i32(at), y = e.i32(0xc)+st.i32(at+4);
        if (side==1) {
            const int head = w.frame_height_at(st.u16(kSprites), 1, 1), piece = w.frame_height_at(st.u16(kSprites), 1, 0);
            y -= (piece*e.u8(kLength)+head)*0x8000+0x2a0000;
        } else {
            x += whole(e, false, w)*0x8000;
        }
        Ent d = w.create(kDebris, 2, x, y);
        set_state(d, 0x60, kBrick);
        d.i32(0x18) = static_cast<std::int32_t>(st.i32(at+8));
        d.i32(0x1c) = static_cast<std::int32_t>(st.i32(at+12));
        d.i32(0xf4) = 0x3800;
        d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
        if (side==1) d.u8(0x54) = 2;
        w.anim(d, 0x70, st.u16(kSprites), 2, true, 7-i);
    }
}
/** a drop of spray, one of three (@p random's bits from 4 on). */
template <class W> inline Ent spray(Ent e, int random, W& w) {
    Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    set_state(d, 0x60, kSpray);
    d.i32(0xf4) = 0x2800;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    d.u8(0x54) = 2;
    w.anim(d, 0x70, w.st(kGusher).u16(kSprites), 3+((random & 0xffff) >> 4)%3, true, 0);
    return d;
}

template <class W, class F> inline void both(W& w, F f) {
    f(w.entity(0));
    Ent partner = w.entity(1);
    if (w.is(partner, kPlayer)&&partner.i32(0x20c)!=0) f(partner);
}
template <class W> inline void leave(Ent e, W& w) {
    e.u8(0x5d) = 1;
    w.play(w.st(kGusher).u16(kSfx));
    burst(e, w);
}
template <class W> inline void fly(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    e.i32(0x1c) += 0x4800;
}
template <class W> inline void run_state(Ent e, std::uint64_t callback, W& w) {
    const int time = e.i8(kTime);
    switch (callback) {
        case kSideIdle:
            if (w.touch_default(w.entity(0), e, w.box_at(e.address(kBox)))!=1) return;
            set_state(e, kGState, kSideBurst);
            leave(e, w);
            break;
        case kSideBurst: {
            if (!w.on_screen_now(e)) {
                w.reset(e);
                return;
            }
            if (time>0) {
                e.i16(0xa) += 8;
                e.i8(kTime) = static_cast<std::int8_t>(time-1);
            }
            const int random = w.rand(0, 0xffff);
            Ent d = spray(e, random, w);
            d.i16(0xa) += ((random & 0xf)-0xa)*8;
            d.i32(0xc) += 0x180000;
            d.i32(0x18) = 0x40000;
            d.i32(0x1c) = 0;
            break;
        }
        case kUpIdle:
            if (w.touch_default(w.entity(0), e, w.box_at(e.address(kBox)))!=1) return;
            set_state(e, kGState, kUpPush);
            both(w, [](Ent p) {
                set_state(p, 0x120, kGravityNone);
                set_state(p, 0xf0, kPlayerStatic);
                p.u64(0x18) = 0;
                p.u64(0x48) = 0;
            });
            break;
        case kUpPush:
            if (time>0) {
                e.i16(0xe) += -8;
                e.i8(kTime) = static_cast<std::int8_t>(time-1);
            }
            both(w, [](Ent p) { p.i16(0xe) += -8; });
            if (e.i8(kTime)>0x28) return;
            both(w, [&](Ent p) { w.anim(p, 0x138, p.u16(0x190), 0x35, true, 0); });
            set_state(e, kGState, kUpBurst);
            leave(e, w);
            break;
        case kUpBurst: {
            if (time>0) {
                e.i32(0x1c) = -0xa0000;
                e.i8(kTime) = static_cast<std::int8_t>(time-1);
                if (time==1) {
                    set_state(e, kGState, kUpWait);
                    both(w, [&](Ent p) {
                        p.i32(0x18) = 0;
                        set_state(p, 0xf0, kPlayerAir);
                        p.i32(0x1c) = -0xc0000;
                        p.i32(0x4c) = 1;
                        p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
                    });
                    e.i32(0x1c) = -0x80000;
                }
            }
            both(w, [](Ent p) { p.i16(0xe) += -10; });
            fly<W>(e);
            const int random = w.rand(0, 0xffff);
            for (int way : {1, -1}) {
                Ent d = spray(e, random, w);
                d.i16(0xa) += 16*way;
                d.i32(0x1c) = -0x70000;
                d.i32(0x18) = (random & 0xf)*0x4000*way;
            }
            break;
        }
        case kUpWait:
            fly<W>(e);
            if (w.on_screen_now(e)) return;
            set_state(e, kGState, kUpIdle);
            e.i32(8) = static_cast<std::int32_t>(e.i32(kStartX));
            e.i32(0xc) = static_cast<std::int32_t>(e.i32(kStartY));
            e.u8(kTime) = 0x60;
            e.u8(0x5d) = 0;
            break;
        default: break;
    }
}
template <class W> inline void update(Ent e, W& w) { run_state(e, next_state(e, kGState), w); }

/** The Debris' states; the splash where one falls into the water. */
template <class W> inline void debris_state(Ent d, std::uint64_t callback, W& w) {
    const auto splash = [&](int animation) {
        Ent s = w.create(kWater, 6, d.i32(8), d.i32(0xc));
        w.anim(s, 0x108, w.st(kGusher).u16(kSprites), animation, true, 0);
    };
    switch (callback) {
        case kBrick:
            w.debris_move(d);
            if (d.i32(0xc)<w.st(kWater).i32(4)) return;
            d.i32(0x1c) = 0;
            d.i32(0x18) = d.i32(0x18) >> 2;
            d.u16(0x80) = 1;
            d.i32(0xf4) = 0x800;
            set_state(d, 0x60, kBrickWater);
            splash(6);
            break;
        case kBrickWater:
            if (w.on_screen_now(d)) w.debris_move(d);
            else w.reset(d);
            break;
        case kSpray:
            w.debris_move(d);
            if (d.i32(0xc)>=w.st(kWater).i32(4)) splash(7);
            else if (w.on_screen_now(d)) return;
            w.reset(d);
            break;
        default: break;
    }
}

inline void static_load(Static st) {
    constexpr std::int32_t bricks[16][4] = {
        {0, -0x180000, 0x40000, -0x8000}, {0, -0x80000, 0x60000, -0x4000}, {0, 0x80000, 0x60000, 0x4000}, {0, 0x180000, 0x40000, 0x8000},
        {0, -0x180000, 0x30000, -0x38000}, {0, -0x80000, 0x40000, -0x34000}, {0, 0x80000, 0x30000, 0x10000}, {0, 0x180000, 0x50000, -0x10000},
        {-0x180000, 0, -0x20000, -0xb0000}, {-0x80000, 0, -0x10000, -0xc0000}, {-0x180000, 0, -0x40000, -0x80000}, {-0x80000, 0, -0x30000, -0xa0000},
        {0x80000, 0, 0x30000, -0xc0000}, {0x180000, 0, 0x40000, -0xb0000}, {0x80000, 0, 0x10000, -0xa0000}, {0x180000, 0, 0x20000, -0x80000}};
    std::memset(st.p, 0, 0x10c);
    for (int i = 0; i<64; ++i) st.i32(kBricksSide+4*i) = bricks[i/4][i%4];
    st.i32(kSprites) = -1;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kGusher);
    st.u16(kSprites) = w.sprites("WaterGush.bin");
    st.u16(kSfx) = w.sfx("3K_HCZ/WaterGush.wav");
}

}  // namespace s3k_gusher
