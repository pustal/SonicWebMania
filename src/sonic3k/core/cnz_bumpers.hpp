// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <initializer_list>

#include "raw_entity.hpp"

namespace s3k_cnz {

using namespace s3k_raw;

constexpr std::uint64_t kAir = 0x1e63a0, kFlying = 0x1e80b0, kDropDash = 0x1e7c20, kHammer = 0x1e7c10, kCarried = 0x1e69b0, kNoGravity = 0x1e31a0;
constexpr int kPlayerAnim = 0x144, kFrames = 0x190, kJumpCap = 0x2c0;

inline std::int32_t wrap(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(v))); }
inline std::int32_t mul(std::int32_t a, std::int32_t b) { return wrap(static_cast<std::int64_t>(a)*b); }
inline std::int32_t mag(std::int32_t v) { return v<0 ? wrap(-static_cast<std::int64_t>(v)) : v; }

// CircleBumper.
constexpr std::uint64_t kRest = 0x1925f0, kBumped = 0x1923d0;
constexpr std::uint64_t kStays = 0x192520, kLinear = 0x192550, kCircular = 0x192470, kTrack = 0x1926a0, kPath = 0x192610;
constexpr int kBmpState = 0x60, kBmpMove = 0x70, kBmpHits = 0x80, kBmpType = 0x84, kBmpWay = 0x88, kBmpSpeed = 0x90, kBmpAt = 0xa8, kBmpSprite = 0xb0,
              kBmpPause = 0xd0;
constexpr int kBmpBox = 4, kBmpSprites = 0xc, kBmpSfx = 0xe;   // the static's

template <class W> inline void bumper_create(Ent e, W& w) {
    const auto sprite = [&] { w.anim(e, kBmpSprite, w.st(kCircleBumper).u16(kBmpSprites), 0, true, 0); };
    const auto range = [&](int shift) {
        for (int k = 0; k<8; k += 4) e.i32(0x20+k) = wrap((static_cast<std::int64_t>(mag(e.i32(kBmpWay+k))) << shift)+0x400000);
    };
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    for (int k = 0; k<8; k += 4) e.i32(kBmpAt+k) = static_cast<std::int32_t>(e.i32(8+k));
    e.u8(0x54) = 4;
    for (int k = 0; k<8; k += 4) e.i32(kBmpWay+k) = e.i32(kBmpWay+k) >> 10;
    switch (e.i32(kBmpType)) {
        case 1:
            range(10);
            set_state(e, kBmpMove, kLinear);
            break;
        case 2:
            range(10);
            sprite();
            set_state(e, kBmpMove, kCircular);
            break;
        case 3:
            range(9);
            set_state(e, kBmpMove, kTrack);
            break;
        case 4:
            e.i32(0x20) = 0x400000;
            e.i32(0x24) = 0x400000;
            e.u8(0x54) = 0;
            set_state(e, kBmpMove, kPath);
            break;
        default:
            e.i32(0x20) = 0x400000;
            e.i32(0x24) = 0x400000;
            sprite();
            set_state(e, kBmpMove, kStays);
            break;
    }
    sprite();
    set_state(e, kBmpState, kRest);
    if (e.i32(kBmpHits)==0) e.i32(kBmpHits) = 10;
}
template <class W> inline void bumper_collide(Ent e, W& w) {   // at the place it is drawn
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    e.i32(8) = static_cast<std::int32_t>(e.i32(kBmpAt));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(kBmpAt+4));
    const Static st = w.st(kCircleBumper);
    w.each(kPlayer, false, [&](Ent p) {
        const auto pause = e.i32(kBmpPause+4*p.u16(0x196));
        if (pause>0) pause -= 1;
        if (pause!=0||p.u16(kPlayerAnim)==0x16||w.check(kBadnikTouch, p, e, w.box_at(st.address(kBmpBox)))!=1) return;
        w.anim(e, kBmpSprite, st.u16(kBmpSprites), 0, true, 1);
        set_state(e, kBmpState, kBumped);
        w.play(st.u16(kBmpSfx));
        pause = 2;
        e.u8(0x54) = 2;
        const int angle = w.atan2(wrap(static_cast<std::int64_t>(p.i32(8))-e.i32(8)), wrap(static_cast<std::int64_t>(p.i32(0xc))-e.i32(0xc)));
        const std::int32_t vx = mul(w.cos256(angle), 0x700), vy = mul(w.sin256(angle), 0x700);
        if (p.u64(0xf0)==kCarried) w.entity(1).i32(0x2e8) = 30;   // the carrier lets go for a while
        const std::uint64_t state = p.u64(0xf0);
        if (state==kHammer) {
            w.anim(p, 0x138, p.u16(kFrames), 0xf, false, 0);
        } else if (p.u16(kPlayerAnim)!=0x47&&p.u16(kPlayerAnim)!=0x4a&&state!=kFlying) {
            if (state!=kDropDash) set_state(p, 0xf0, kAir);
            switch (p.u16(kPlayerAnim)) {
                case 0xf: case 0x1c: case 0x38: case 9: case 0xb: case 0xd: case 0x14: break;
                default: p.u16(kPlayerAnim) = 5; break;
            }
        }
        if (p.u16(kPlayerAnim)!=0x47) {
            p.i32(0x18) = vx;
            p.i32(0x34) = vx;
            p.i32(kJumpCap) = 0;
        }
        p.i32(0x1c) = vy;
        p.i32(0x50) = 0;
        p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
        if (e.i32(kBmpHits)==0) return;
        Ent bonus = w.create(kScoreBonus, 0, e.i32(8), e.i32(0xc));
        bonus.i32(0x70) = 0x10;
        bonus.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        w.give_score(p, 10);
        e.i32(kBmpHits) -= 1;
    });
    e.i32(8) = x;
    e.i32(0xc) = y;
}
template <class W> inline void bumper_move(Ent e, std::uint64_t callback, W& w) {
    const std::int32_t timer = w.zone().i32(0x14c), speed = e.i32(kBmpSpeed);
    const auto put = [&](std::int32_t dx, std::int32_t dy) {
        e.i32(kBmpAt) = wrap(static_cast<std::int64_t>(e.i32(8))+dx);
        e.i32(kBmpAt+4) = wrap(static_cast<std::int64_t>(e.i32(0xc))+dy);
    };
    switch (callback) {
        case kStays: put(0, 0); break;
        case kLinear: {
            const std::int32_t s = w.sin1024(mul(timer, speed));
            put(mul(s, e.i32(kBmpWay)), mul(s, e.i32(kBmpWay+4)));
            break;
        }
        case kCircular: {
            const std::int32_t angle = wrap(static_cast<std::int64_t>(mul(timer, speed))+static_cast<std::int64_t>(e.i32(0x28))*4);
            put(mul(w.cos1024(angle), e.i32(kBmpWay)), mul(w.sin1024(angle), e.i32(kBmpWay+4)));
            break;
        }
        case kTrack: {
            const std::int32_t t = wrap(static_cast<std::int64_t>(timer)*128), part = t & 0xffff;
            const bool ahead = ((t >> 16) & 1)==e.u8(0x56);
            const auto way = [&](std::int32_t far) {
                const std::int32_t v = wrap(static_cast<std::int64_t>(mul(far, part) >> 6)-wrap(static_cast<std::int64_t>(far)*0x8000));
                return ahead ? v : wrap(-static_cast<std::int64_t>(v));
            };
            put(way(e.i32(kBmpWay)), way(e.i32(kBmpWay+4)));
            break;
        }
        case kPath: {
            const Ent node = w.entity(e.u16(kBmpSpeed));
            for (int k = 0; k<8; k += 4) {
                const auto at = e.i32(kBmpAt+k);
                at += e.i32(0x18+k);
                const std::int32_t end = node.i32(8+k);
                if (e.i32(0x18+k)>0 ? at>end : at<end) at = end;
            }
            break;
        }
        default: break;
    }
}
template <class W> inline void bumper_state(Ent e, std::uint64_t callback, W& w) {
    if (callback!=kRest&&callback!=kBumped) return;
    bumper_collide(e, w);
    if (callback==kRest) return;
    w.process(e, kBmpSprite);
    if (e.i32(kBmpSprite+8)!=w.frame_count(e, kBmpSprite)-1) return;
    w.anim(e, kBmpSprite, w.st(kCircleBumper).u16(kBmpSprites), 0, true, 0);
    e.u8(0x54) = 4;
    set_state(e, kBmpState, kRest);
}
template <class W> inline void bumper_update(Ent e, W& w) {
    bumper_move(e, next_state(e, kBmpMove), w);
    bumper_state(e, next_state(e, kBmpState), w);
}
template <class W> inline void bumper_draw(Ent e, W& w) { w.draw_at(e, kBmpSprite, e.i32(kBmpAt), e.i32(kBmpAt+4)); }
template <class W> inline void bumper_stage_load(W& w) {
    const Static st = w.st(kCircleBumper);
    st.u16(kBmpSprites) = w.sprites("Bumper.bin");
    Box b = w.frames_box(st.u16(kBmpSprites), 0);
    if (b.left==0) b = {-7, -6, 7, 6};
    std::memcpy(st.at(kBmpBox), &b, sizeof(b));
    st.u16(kBmpSfx) = w.sfx("Stage/Bumper.wav");
}

// Balloon.
constexpr int kBalSprite = 0x60, kBalStart = 0x80, kBalColour = 0x84, kBalBubbles = 0x88, kBalPopped = 0x8c;
constexpr int kBalSprites = 4, kBalBox = 6, kBalPop = 0xe, kBalBounce = 0x10, kBalSizes = 0x12;

inline void balloon_static_load(Static st) {
    std::memset(st.p, 0, 0x16);
    for (int off : {4, 0xe, 0x10}) st.u16(off) = 0xffff;
    const std::uint8_t sizes[4] = {5, 5, 4, 3};
    std::memcpy(st.at(kBalSizes), sizes, 4);
}
template <class W> inline void balloon_create(Ent e, std::uint64_t data, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    if (data!=0) e.u8(kBalColour) = static_cast<std::uint8_t>((data & 0xff)<4 ? data & 0xff : 4);
    w.anim(e, kBalSprite, w.st(kBalloon).u16(kBalSprites), e.u8(kBalColour)*2, true, 0);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    if (!w.in_game()) return;
    e.i32(0x28) = w.rand(0, 0xff);
    e.i32(kBalStart) = static_cast<std::int32_t>(e.i32(0xc));
}
template <class W> inline void balloon_collide(Ent e, W& w) {
    const Static st = w.st(kBalloon);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(st.address(kBalBox)))==0) return true;
        p.i32(0x1c) = e.i32(kBalBubbles)!=0 ? -0x38000 : -0x70000;
        const std::uint64_t state = p.u64(0xf0);
        if (state!=kFlying&&p.u16(kPlayerAnim)!=0x47&&state!=kDropDash) {
            set_state(p, 0xf0, kAir);
            const int animation = p.u16(kPlayerAnim);
            if (animation!=5&&animation!=0xb&&animation!=0xf) {
                p.i32(0x28) = 0;
                p.u16(kPlayerAnim) = 5;
            }
        }
        p.i32(0x50) = 0;
        p.i32(kJumpCap) = 0;
        const int animation = p.u16(kPlayerAnim);
        if (p.i32(0x20c)!=0&&!(p.i32(0x1a8)==2&&(animation==0x4d||animation==0x4e))) {
            if (!w.sfx_playing(st.u16(kBalBounce))) w.play(st.u16(kBalBounce));
            return false;
        }
        w.anim(e, kBalSprite, st.u16(kBalSprites), e.u8(kBalColour)*2+1, true, 0);
        if (e.i32(kBalBubbles)!=0&&e.i32(0xc)>=w.st(kWater).i32(4)) {
            for (int i = 0; i<4; ++i) {
                const std::int32_t by = (w.rand(0, 0xf)-8)*0x10000;
                Ent b = w.create(kWater, 7, wrap(static_cast<std::int64_t>(e.i32(8))+by), wrap(static_cast<std::int64_t>(e.i32(0xc))+by));
                const int size = st.u8(kBalSizes+i);
                w.anim(b, 0x108, w.st(kWater).u16(0x8c), size, false, size==3 ? 3 : 0);
                b.i32(0x90) = static_cast<std::int32_t>(b.i32(8));
                b.u64(0x88) = e.address();
                b.i32(0x1c) = -0x8800;
            }
        }
        w.play(st.u16(kBalPop));
        e.u8(kBalPopped) = 1;
        return false;
    });
}
template <class W> inline void balloon_update(Ent e, W& w) {
    if (e.u8(kBalPopped)==0) {
        balloon_collide(e, w);
        e.i32(0xc) = wrap(static_cast<std::int64_t>(w.sin256(e.i32(0x28)))*0x800+e.i32(kBalStart));
        e.i32(0x28) += 1;
        w.process(e, kBalSprite);
        return;
    }
    w.process(e, kBalSprite);
    if (e.i32(kBalSprite+8)==w.frame_count(e, kBalSprite)-1) w.reset(e);
}
template <class W> inline void balloon_draw(Ent e, W& w) { w.draw(e, kBalSprite); }
template <class W> inline void balloon_stage_load(W& w) {
    const Static st = w.st(kBalloon);
    st.u16(kBalSprites) = w.sprites_of(w.is_folder("M3K_LRZ2")||w.is_folder("DLC_FBZ") ? "Mission/Balloon.bin" : "3K_CNZ/Balloon.bin");
    st.u16(kBalPop) = w.sfx("Stage/BalloonPop.wav");
    st.u16(kBalBounce) = w.sfx("Stage/Bumper3.wav");
    const Box b{-16, -16, 16, 16};
    std::memcpy(st.at(kBalBox), &b, sizeof(b));
}

// BoostRing.
constexpr int kRingCount = 0x60, kRingLifted = 0x61, kRingSize = 0x62, kRingTime = 0x63;
constexpr int kRingAcross = 4, kRingRepel = 0xc, kRingShaft = 0xe, kRingLift = 0x16;

template <class W> inline void ring_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    if (e.u8(kRingSize)==0) e.u8(kRingSize) = 8;
    e.u8(0x54) = (e.u8(0x56) & 2)!=0 ? 5 : 2;
}
inline int whole(Ent e, int off) { return e.i16(off+2); }
template <class W> inline void to_middle(Ent p, int dx, W& w) {
    if (dx!=0) w.move(p, dx<0 ? 0x10000 : -0x10000, 0, 0);
}
template <class W> inline void ring_across(Ent e, W& w) {
    const Static st = w.st(kBoostRing);
    const int side = e.u8(0x56) & 1, way = side*2-1;
    w.each(kPlayer, false, [&](Ent p) {
        if (w.touch_default(p, e, w.box_at(st.address(kRingAcross)))==0) return;
        const auto past = static_cast<std::int16_t>(static_cast<std::int16_t>(whole(p, 8)-whole(e, 8))*way);
        if (past<0) {
            p.i32(0x34) = way*0x100000;
            p.i32(0x18) = way*0x100000;
            return;
        }
        const auto far = static_cast<std::uint16_t>(static_cast<std::int16_t>(past+0x30)*way*2);
        const auto by = static_cast<std::int16_t>((far & ~0xf0)|(-far & 0xf0));
        w.move(p, (by >> 4)*0x10000, 0, 0);
        if (p.i32(0x1f0)!=0) {
            p.i32(0x50) = 0;
            p.u64(0x78) = 0;
        }
        if (e.u8(kRingCount)==0) w.play(st.u16(kRingRepel));
        e.u8(kRingCount) = static_cast<std::uint8_t>((e.u8(kRingCount)+1) & 31);
    });
}
template <class W> inline void ring_up(Ent e, W& w) {
    const Static st = w.st(kBoostRing);
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p) & 31, bit = 1 << slot;
        const auto dx = static_cast<std::int16_t>(whole(p, 8)-whole(e, 8));
        const auto time = e.u8(kRingTime+slot);
        if ((e.u8(kRingLifted) & bit)==0) {
            const int y = whole(p, 0xc);
            if (w.touch_default(p, e, w.box_at(st.address(kRingShaft)))==0) return;
            const auto deep = static_cast<std::int16_t>(whole(e, 0xc)-y+0x20);
            if (deep>=0x40) {
                e.u8(kRingLifted) |= bit;
                time = static_cast<std::uint8_t>(e.u8(kRingSize)*2+1);
                w.play(st.u16(kRingLift));
            }
            w.move(p, 0, (deep >> (p.i32(0x1a8)==2 ? 2 : 3))*-0x10000, 0);
            to_middle(p, dx, w);
            set_state(p, 0xf0, kAir);
            set_state(p, 0x120, kNoGravity);
            p.i32(0x50) = 0;
            p.i32(kJumpCap) = 0;
            w.anim(p, 0x138, p.u16(kFrames), 0x1e, true, 0);
            return;
        }
        time = static_cast<std::uint8_t>(time-1);
        p.i32(0x1c) = -0x80000;
        if (time==0) {
            e.u8(kRingLifted) &= ~bit;
            return;
        }
        to_middle(p, dx, w);
        p.i32(0x18) = 0;
        p.i32(0x34) = 0;
    });
}
template <class W> inline void ring_update(Ent e, W& w) {
    if ((e.u8(0x56) & 2)!=0) ring_up(e, w);
    else ring_across(e, w);
}
template <class W> inline void ring_stage_load(W& w) {
    const Static st = w.st(kBoostRing);
    const Box shaft{-24, -32, 24, 48}, across{-79, -32, 79, 32};
    std::memcpy(st.at(kRingShaft), &shaft, sizeof(shaft));
    std::memcpy(st.at(kRingAcross), &across, sizeof(across));
    st.u16(kRingRepel) = w.sfx("Stage/Repel.wav");
    st.u16(kRingLift) = w.sfx("Stage/Elevator.wav");
}

// TriangleBump.
constexpr int kTriBox = 0x60, kTriSize = 0x68, kTriSfx = 4;

template <class W> inline void triangle_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = (e.i16(kTriSize)+0x100)*0x8000;
    e.i32(0x24) = 0x800000;
    if (!w.in_game()) return;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    const Box b{static_cast<std::int16_t>(-e.i16(kTriSize)), -8, e.i16(kTriSize), 8};
    std::memcpy(e.at(kTriBox), &b, sizeof(b));
}
template <class W> inline void triangle_update(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(e.address(kTriBox)))==0) return;
        const std::int32_t vx = (e.u8(0x56) & 1)!=0 ? -0x80000 : 0x80000;
        p.i32(0x18) = vx;
        p.i32(0x34) = vx;
        p.i32(0x1c) = (e.u8(0x56) & 2)!=0 ? 0x80000 : -0x80000;
        p.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56) & 1);
        p.i32(0x2a4) = 0xf;
        w.anim(p, 0x138, p.u16(kFrames), 0x1c, false, 0);
        p.i32(kJumpCap) = 0;
        set_state(p, 0xf0, kAir);
        p.i32(0x50) = 0;
        w.play(w.st(kTriangleBump).u16(kTriSfx));
    });
}
template <class W> inline void triangle_stage_load(W& w) { w.st(kTriangleBump).u16(kTriSfx) = w.sfx("Stage/Bumper3.wav"); }

}  // namespace s3k_cnz
