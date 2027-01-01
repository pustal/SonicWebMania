// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_yoyo {

using namespace s3k_raw;

constexpr int kSide = 0x56, kHolds = 0x60, kWheel = 0x68, kKnob = 0x88, kShine = 0xa8, kHandle = 0xc8, kPullsIn = 0xe8, kLength = 0xec, kSpeed = 0xf0,
              kEnd = 0xf4, kRope = 0xf8, kRest = 0xfc, kPlace = 0x10c, kOutX = 0x116, kOutY = 0x11a, kStartX = 0x11c, kStartY = 0x120, kTurned = 0x124,
              kSince = 0x128;
constexpr int kSprites = 4, kBox = 6, kGrab = 0xe;
constexpr std::uint64_t kPlayerAir = 0x1e63a0, kPlayerStatic = 0x15fa20;
constexpr int kAnimHang = 0x2c, kAnimSpring = 0xf;

inline std::int32_t mul(std::int64_t a, std::int64_t b) { return static_cast<std::int32_t>(static_cast<std::uint64_t>(a)*static_cast<std::uint64_t>(b)); }
inline std::int32_t add(std::int64_t a, std::int64_t b) { return static_cast<std::int32_t>(static_cast<std::uint64_t>(a)+static_cast<std::uint64_t>(b)); }
inline std::int32_t distance(std::int32_t v) { return v<0 ? add(0, -static_cast<std::int64_t>(v)) : v; }

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kYoyoPulley);
    st.u16(kSprites) = w.sprites("Wheel.bin");
    st.u16(kGrab) = w.sfx("3K_MGZ/PulleyGrab.wav");
    const Box box = w.frames_box(st.u16(kSprites), 3);
    std::memcpy(st.at(kBox), &box, sizeof(box));
}

template <class W> inline void create(Ent e, W& w) {
    const int frames = w.st(kYoyoPulley).u16(kSprites);
    e.i16(kOutX) = 0x1e;
    e.i16(kOutY) = 0x1d;
    e.i16(kStartX+2) = 10;
    e.i16(kStartY+2) = -1;
    if (e.u8(kSide)!=0) {
        e.i32(kStartX) = add(0, -static_cast<std::int64_t>(e.i32(kStartX)));
        e.i16(kStartX+2) -= 1;
        e.i32(0x28) = add(0x100, -static_cast<std::int64_t>(e.i32(0x28)));
    }
    if (w.in_editor()) return;
    e.u8(kPullsIn) = e.u8(kPullsIn)^1;
    e.i32(kSpeed) = mul(e.i32(kSpeed), 64);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 3;
    e.i32(kRope) = 0;
    const std::int32_t length = mul(e.i32(kLength), 256), cos = w.cos512(e.i32(0x28)), sin = w.sin512(e.i32(0x28));
    e.i32(0x20) = add(distance(mul(length, cos)), 0x800000);
    e.i32(0x24) = add(distance(mul(length, sin)), 0x800000);
    w.anim(e, kWheel, frames, 0, true, 0);
    w.anim(e, kShine, frames, 1, true, 0);
    w.anim(e, kKnob, frames, 2, true, 0);
    w.anim(e, kHandle, frames, 3, true, 0);
    e.u8(0x57) = w.zone().u8(0x25e);
    if (e.u8(kPullsIn)==1) {
        e.i32(kRope) = length;
        e.i32(kPlace) = add(e.i32(8), mul(add(length, 0x2b00), cos));
        e.i32(kPlace+4) = add(e.i32(0xc), mul(add(length, 0x2b00), sin));
    }
    e.i32(kTurned) = 0;
}

/** the handle at the end of the rope. */
template <class W> inline void hang(Ent e, W& w) {
    const std::int32_t rope = e.i32(kRope)>>8;
    e.i32(kPlace) = add(e.i32(8), mul(e.i16(kStartX+2)+e.i16(kOutX)+0x1d+std::int64_t{rope}, w.cos512(e.i32(0x28))*128));
    e.i32(kPlace+4) = add(e.i32(0xc), mul(e.i16(kStartY+2)+e.i16(kOutY)+8+std::int64_t{rope}, w.sin512(e.i32(0x28))*128));
    if (e.u8(kSide)!=0) e.i16(kPlace+2) -= 8;
}

/** The rope of this frame; how the wheel turns: -0x20 pulling in, 0x20 letting out. */
template <class W> inline int rope(Ent e, W& w) {
    const int holds = e.u8(kHolds);
    const bool held = holds!=0&&!(holds==2&&w.entity(1).i32(0x20c)==1);   // the computer's companion alone does not count
    const std::int32_t length = mul(e.i32(kLength), 256), speed = e.i32(kSpeed), out = e.i32(kRope);
    const bool pulls_in = e.u8(kPullsIn)!=0;
    if (held!=pulls_in) {   // out to its length
        if (out<length) {
            e.i32(kRope) = add(out, pulls_in ? speed/2 : speed);
            if (e.i32(kRope)<length) return 0x20;
        }
        e.i32(kRope) = length;
        e.i32(kEnd) = 0;
        return out<length ? 0x20 : 0;
    }
    if (out>0) {   // in; whoever grabbed it first gives it a jerk down, then it rests for a moment
        const int since = e.i16(kSince);
        if (!pulls_in||since<=-12) e.i32(kRope) = add(out, -static_cast<std::int64_t>(speed));
        else if (since>=0) e.i32(kRope) = add(out, speed/3);
        if (e.i32(kRope)>0) return -0x20;
    }
    e.i32(kEnd) = 0;
    e.i32(kRope) = 0;
    return out>0 ? -0x20 : 0;
}

/** The wheel, its knob and the shine on it. */
template <class W> inline void turn(Ent e, int by, W& w) {
    const int frames = w.st(kYoyoPulley).u16(kSprites), before = e.i32(kTurned);
    const bool side = e.u8(kSide)!=0;
    e.i32(0x30) = add(e.i32(0x30), side ? -by : by);
    if (before!=0&&by==0) {   // it comes to rest at a quarter
        const int eighth = add(e.i32(0x30), side ? -0xc0 : 0x40)/64%8, n = eighth<0 ? -eighth : eighth;
        w.anim(e, kKnob, frames, 2, true, n&1);
        e.i32(0x30) = n/2*0x80;
        w.anim(e, kShine, frames, 1, true, 0);
    } else if (before!=0) {
        w.process(e, kShine);
    } else if (by!=0) {
        w.anim(e, kShine, frames, 1, true, 1);
    }
    e.i32(kTurned) = by;
}

template <class W> inline void update(Ent e, W& w) {
    const Static st = w.st(kYoyoPulley);
    e.i16(kSince) -= 1;
    turn(e, rope(e, w), w);
    hang(e, w);
    const std::int32_t own_x = e.i32(8), own_y = e.i32(0xc);
    e.i32(8) = static_cast<std::int32_t>(e.i32(kPlace));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(kPlace+4));
    const bool side = e.u8(kSide)!=0;
    auto carry = [&](Ent p) {
        p.i32(0x28) = 0;
        p.i32(8) = add(e.i32(8), side ? -0xe0000 : 0xe0000);
        p.i32(0xc) = add(e.i32(0xc), 0xc0000);
        p.u64(0x18) = 0;
        p.u64(0x30) = 0;
    };
    bool first = true;
    w.each(kPlayer, false, [&](Ent p) {
        const int at = w.slot(p), bit = 1<<at;
        const auto rest = e.i32(kRest+4*at);
        const bool held = (e.u8(kHolds)&bit)!=0;
        if (!held&&rest==0) {
            if (p.u64(0xf0)!=kPlayerStatic&&p.i32(0x1c)>=0) {
                Box body = w.hitbox(p, 0x138);
                body.bottom = static_cast<std::int16_t>(body.top+4);   // by the hands
                const Box own{st.i16(kBox), st.i16(kBox+2), st.i16(kBox+4), st.i16(kBox+6)};
                if (w.touch_boxes(e, own, p, body)==1) {
                    e.u8(kHolds) = static_cast<std::uint8_t>(e.u8(kHolds)|bit);
                    carry(p);
                    p.u8(0x56) = e.u8(kSide)^1;
                    p.i32(0x48) = 0;
                    w.anim(p, 0x138, p.u16(0x190), kAnimHang, true, 0);
                    set_state(p, 0xf0, kPlayerStatic);
                    w.play(st.u16(kGrab));
                    if (first) e.i16(kSince) = 4;
                }
            }
        } else if (p.u64(0xf0)!=kPlayerStatic) {   // something else took them away
            e.u8(kHolds) = static_cast<std::uint8_t>(e.u8(kHolds)&~bit);
            p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
        } else {
            carry(p);
            if (p.i32(0x2b8)!=0) {   // off with a jump
                p.u64(0x2bc) = 0;
                p.i32(8) += side ? 0x20000 : -0x20000;
                p.i32(0xc) += -0x40000;
                p.i32(0x18) = side ? -0x40000 : 0x40000;
                p.i32(0x1c) = -0x60000;
                e.u8(kHolds) = static_cast<std::uint8_t>(e.u8(kHolds)&~bit);
                e.i32(kRest+4*at) = 0x1e;
                p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
                w.anim(p, 0x138, p.u16(0x190), kAnimSpring, false, 0);
                p.u16(0x148) = 0x30;
                p.i32(0x50) = 0;
                set_state(p, 0xf0, kPlayerAir);
                p.i32(0x2c4) = 1;
                p.i32(0x1f0) = 1;
                p.i32(0x1ac) = 0;
                w.play(w.player_sfx(0x124c));
            }
        }
        if (e.i32(kRest+4*at)>0) e.i32(kRest+4*at) -= 1;
        first = false;
    });
    e.i32(8) = own_x;
    e.i32(0xc) = own_y;
}

template <class W> inline void draw(Ent e, W& w) {
    const std::int32_t rope = e.i32(kRope)>>8, x = add(e.i32(8), e.i32(kStartX)), y = add(e.i32(0xc), e.i32(kStartY));
    const std::int32_t to_x = add(x, mul(e.i16(kOutX)+std::int64_t{rope}, w.cos512(e.i32(0x28))*128));
    const std::int32_t to_y = add(y, mul(e.i16(kOutY)-1+std::int64_t{rope}, w.sin512(e.i32(0x28))*128));
    std::uint32_t colours[5] = {};
    if (w.in_game()) {   // the original leaves them unset in the editor
        constexpr int shades[5] = {0x9b, 0x98, 0x97, 0x98, 0x9b};
        for (int i = 0; i<5; ++i) colours[i] = w.palette_entry(0, shades[i]);
    }
    for (int i = 0; i<5; ++i) {
        const std::int32_t by = (e.u8(kSide)!=0 ? -i : i)*0x10000;
        w.line(add(x, by), y, add(to_x, by), to_y, colours[i]);
    }
    w.draw(e, kWheel);
    w.draw_at(e, kHandle, e.i32(kPlace), e.i32(kPlace+4));
    w.draw(e, kKnob);
    w.draw(e, kShine);
}

}  // namespace s3k_yoyo
