// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_carriers.hpp"

namespace s3k_cnz {

constexpr std::uint64_t kBarrelSpring = 0x112460, kBarrelLinear = 0x1123d0, kBarrelSquare = 0x1126b0, kBarrelCollision = 0x111c10;
constexpr std::uint64_t kPlayerGravity = 0x1e31e0, kSpring3 = 0x1e66a0;
constexpr int kBarType = 0x80, kBarWay = 0x84, kBarSpeed = 0x8c, kBarCentre = 0xa0, kBarAt = 0xa8, kBarMoved = 0xb0, kBarStood = 0xb8, kBarSide = 0xbc,
              kBarOn = 0xc4, kBarPushL = 0xc5, kBarPushR = 0xc6, kBarSprite = 0xd0, kBarOff = 0xf8, kBarAngle = 0x108, kBarWas = 0x10c, kBarLook = 0x10e,
              kBarGroup = 0x116;
constexpr int kBarSprites = 4, kBarTop = 8;   // the static's: the frames, the top speeds
constexpr int kRidesBarrel = 0x43;            // the animation

inline void barrel_static_load(Static st) {
    st.i32(0) = 0;
    st.i32(4) = 0xffff;
    constexpr std::int32_t top[8] = {0x4e000, 0x6f000, 0x87000, 0x9c000, 0xae000, 0xc0000, 0xcf000, 0xde000};
    for (int i = 0; i<8; ++i) st.i32(kBarTop+4*i) = top[i];
}
/** @p kind: a type other than 0 takes the place of the scene's. */
template <class W> inline void barrel_create(Ent e, std::int64_t kind, W& w) {
    w.anim(e, kBarSprite, w.st(kBarrel).u16(kBarSprites), 0, false, 0);
    if (!w.in_game()) return;
    for (int k = 0; k<8; k += 4) {
        e.i32(kBarWay+k) = e.i32(kBarWay+k) >> 10;
        e.i32(kBarCentre+k) = static_cast<std::int32_t>(e.i32(8+k));
        e.i32(kBarAt+k) = static_cast<std::int32_t>(e.i32(8+k));
    }
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x57) = group_of(w, 0x25e);
    std::int32_t type = kind!=0 ? static_cast<std::int8_t>(kind) : static_cast<std::int32_t>(e.i32(kBarType));
    if (kind!=0) e.i32(kBarType) = type;
    if (type>=2) {
        e.i32(0x28) = 0x80;
        e.i32(kBarSide) = type-2;
        e.i32(kBarType) = type = 2;
    }
    if (type>=0) {
        e.i32(0x20) = 0x800000;
        if (type==0) {   // its range up and down stays 0
            e.u8(0x54) = 5;
        } else {
            e.i32(0x24) = 0x800000;
            if (type==1)
                for (int k = 0; k<8; k += 4) e.i32(0x20+k) = wrap((static_cast<std::int64_t>(mag(e.i32(kBarWay+k))) << 10)+0x800000);
        }
        set_state(e, 0x60, type==0 ? kBarrelSpring : type==1 ? kBarrelLinear : kBarrelSquare);
    }
    set_state(e, 0x70, kBarrelCollision);
}
template <class W> inline void barrel_spring(Ent e, W& w) {
    const auto speed = e.i32(0x1c);
    const auto offset = [&] { return static_cast<std::int16_t>(whole(e, kBarAt+4)-whole(e, kBarCentre+4)); };
    const std::int32_t grade = e.i32(kBarSpeed), top = w.st(kBarrel).i32(kBarTop+4*(grade<7 ? grade : 7));
    if (e.u8(kBarOn)>e.u8(kBarWas)&&mag(speed)<0x20000&&offset()>=-64&&offset()<=63) speed = speed+0x40000<top ? speed+0x40000 : top;
    e.u8(kBarWas) = static_cast<std::uint8_t>(e.u8(kBarOn));
    e.i32(kBarAt+4) += static_cast<std::int32_t>(speed);
    bool up = false, down = false;
    w.each(kPlayer, false, [&](Ent p) {
        if ((e.u8(kBarOn) & 1 << (w.slot(p) & 31))==0) return;
        up |= p.i32(0x2a8)!=0;
        down |= p.i32(0x2ac)!=0;
    });
    const std::int32_t now = speed;
    const int off = offset();
    if (off==0) {
        if (mag(now)>0x8000) return;
        speed = 0;
        if ((w.scene(kSceneOptions) & 4)!=0) return;
        if (up) speed = now-0x20000;
        else if (down) speed = now+0x20000;
    } else if (off>0) {
        if (now<=-top) return;
        speed = now-(now-0x2000>0 ? 0x3000 : up ? 0x4000 : 0x2000);
    } else {
        if (now>=top) return;
        speed = now+(now+0x2000<0 ? 0x3000 : down ? 0x4000 : 0x2000);
    }
}
template <class W> inline void barrel_linear(Ent e, W& w) {
    const std::int64_t part = w.sin256(e.i32(0x28) >> 8)*0x100;
    for (int k = 0; k<8; k += 4)
        e.i32(kBarAt+k) = wrap(static_cast<std::int64_t>(e.i32(kBarCentre+k))+(static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(kBarWay+k)) << 10)*part >> 16));
    e.i32(0x28) += mul(e.i32(kBarSpeed), 0x40);
}
template <class W> inline void barrel_square(Ent e, W& w) {
    const std::int32_t speed = e.i32(kBarSpeed);
    e.i32(0x28) += mul(speed, 0x40);
    auto angle = static_cast<std::uint8_t>(e.i32(0x28) >> 8);
    if (angle<0x80) {
        e.i32(kBarSide) = (e.i32(kBarSide)+(speed>0 ? 1 : -1)) & 3;
        angle |= 0x80;
    }
    const std::int32_t side = e.i32(kBarSide);
    if (side>=0&&side<4) {
        const int along = w.cos256(angle) >> 3, x = whole(e, kBarCentre), y = whole(e, kBarCentre+4);
        e.u16(kBarAt+2) = static_cast<std::uint16_t>(side==0 ? x+along : side==1 ? x+32 : side==2 ? x-along : x-32);
        e.u16(kBarAt+6) = static_cast<std::uint16_t>(side==0 ? y-32 : side==1 ? y+along : side==2 ? y+32 : y-along);
    }
    e.i32(0x28) = angle << 8|static_cast<std::uint8_t>(e.i32(0x28));
}
/** The frame of who turns about it, at his angle. */
inline int barrel_frame(int angle) { return (12-angle*3/64)%12; }

template <class W> inline void barrel_get_on(Ent e, Ent p, int slot, Box box, W& w) {
    std::int32_t off = wrap(static_cast<std::int64_t>(p.i32(8))-e.i32(8));
    if (off<-0x200000) off = -0x200000;
    else if (off>0x200000) off = 0x200000;
    p.i32(8) = wrap(static_cast<std::int64_t>(e.i32(8))+off);
    e.u8(kBarAngle+slot) = off<0 ? 0x80 : 0;
    e.i32(kBarOff+4*slot) = mag(off);
    e.u8(kBarGroup+p.u16(0x196)) = static_cast<std::uint8_t>(p.u8(0x57));
    for (int at : {0x18, 0x1c, 0x34}) p.i32(at) = 0;
    p.u8(0x56) = 0;
    set_state(p, 0xf0, kStatic);
    set_state(p, 0x110, 0);
    set_state(p, 0x120, kNullGravity);
    w.anim(p, 0x138, p.u16(kFrames), kRidesBarrel, false, 0);
    p.u16(0x148) = 0;
    w.set_frame(p, 0x138, barrel_frame(e.u8(kBarAngle+slot)));
    w.check(kSolid, p, e, box);
    p.i32(0x48) = 0;
}
template <class W> inline void barrel_turn(Ent e, Ent p, int slot, W& w) {
    const std::int64_t part = w.cos256(e.u8(kBarAngle+slot))*0x100;
    const auto off = e.i16(kBarOff+4*slot+2);
    if (off>0x20) off = static_cast<std::int16_t>(off-2);
    const std::int32_t to = wrap((e.i32(kBarOff+4*slot)*part >> 16)+e.i32(8));
    const auto layers = static_cast<std::uint8_t>(p.u8(0xb8));
    p.i32(0x48) = 1;
    p.u8(0xb8) = static_cast<std::uint8_t>(layers|0xe|(e.i32(kBarMoved+4)>=0));
    w.move_on(p, wrap(static_cast<std::int64_t>(to)-p.i32(8)), 0);
    p.u8(0xb8) = layers;
    p.i32(0x48) = 0;
    if (whole(p, 8)!=static_cast<std::int16_t>(to >> 16)) off = static_cast<std::int16_t>(off-1);
    const auto angle = e.u8(kBarAngle+slot);
    angle = static_cast<std::uint8_t>(angle+2);
    if (e.i32(kBarType)==0) {   // he looks where he presses
        const auto look = e.i16(kBarLook+2*slot);
        if (p.i32(0x2a8)!=0) look = static_cast<std::int16_t>(look-1<-8 ? -8 : look-1);
        else if (p.i32(0x2ac)!=0) look = static_cast<std::int16_t>(look+1>8 ? 8 : look+1);
        else if (look!=0) look = static_cast<std::int16_t>(look+(look>0 ? -1 : 1));
        if ((w.scene(kSceneOptions) & 4)==0) w.anim(p, 0x138, p.u16(kFrames), kRidesBarrel+(look >> 2), false, 0);
    }
    w.set_frame(p, 0x138, barrel_frame(angle));
    const int near = off >> 4;
    p.u8(0x57) = static_cast<std::uint8_t>(group_of(w, 0x260)+(angle<0x80 ? -near : near));
}
template <class W> inline void barrel_collision(Ent e, W& w) {
    const Box box = w.hitbox(e, kBarSprite, 1), top = w.hitbox(e, kBarSprite, 0);
    const int old = e.u8(kBarOn);
    e.u8(kBarOn) = 0;
    e.u8(kBarPushL) = 0;
    e.u8(kBarPushR) = 0;
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p) & 31, bit = 1 << slot;
        const bool stood = (old & bit)!=0;
        w.check(kPlatform, p, e, top);
        const int side = w.check(kSolid, p, e, box);
        if (side!=1&&stood) {
            set_state(p, 0xf0, kAir);
            set_state(p, 0x120, kPlayerGravity);
            p.u8(0x57) = static_cast<std::uint8_t>(e.u8(kBarGroup+p.u16(0x196)));
        }
        const std::int32_t vx = e.i32(0x18), vy = e.i32(0x1c);
        if (side==4) {
            if (vy>=0) p.i32(0x21c) |= 2;
        } else if (side==3) {
            if (p.i32(0x50)!=0&&p.i32(0x2b0)!=0) e.u8(kBarPushR) |= bit;
            if (vx<0) return;
            if (p.i32(0x2b4)!=0) {
                p.i32(0x34) = vx;
                p.i32(0x18) = wrap(static_cast<std::int64_t>(vx)+p.i32(0x224));
            }
            p.i32(0x218) |= 2;
        } else if (side==2) {
            if (p.i32(0x50)!=0&&p.i32(0x2b4)!=0) e.u8(kBarPushL) |= bit;
            if (vx>0) return;
            if (p.i32(0x2b0)!=0) {
                p.i32(0x34) = vx;
                p.i32(0x18) = wrap(static_cast<std::int64_t>(vx)-p.i32(0x224));
            }
            p.i32(0x218) |= 1;
        }
        if (side!=1) return;
        e.i32(kBarStood) = 1;
        const std::uint64_t state = p.u64(0xf0);
        if ((p.i32(0x1a8)==0x10&&state==kHammer)||(state==kSpring3&&p.u8(0xe8)==2)) return;
        if (stood) barrel_turn(e, p, slot, w);
        else if (state==kStatic) return;
        else barrel_get_on(e, p, slot, box, w);
        e.u8(kBarOn) |= bit;
        w.move_on(p, e.i16(kBarMoved+2)*0x10000, e.i16(kBarMoved+6)*0x10000);
        if (p.i32(0x2b8)!=0) {
            w.jump(p);
            if (vy<=0) p.i32(0x1c) += vy;
        } else if (vy<=0) {
            p.i32(0x21c) |= 1;
        }
    });
}
/** What a Barrel puts into the Platform's slots; false for another callback. */
template <class W> inline bool barrel_state(Ent e, std::uint64_t callback, W& w) {
    switch (callback) {
        case kBarrelSpring: barrel_spring(e, w); return true;
        case kBarrelLinear: barrel_linear(e, w); return true;
        case kBarrelSquare: barrel_square(e, w); return true;
        case kBarrelCollision: barrel_collision(e, w); return true;
        default: return false;
    }
}
template <class W> inline void barrel_stage_load(W& w) { w.st(kBarrel).u16(kBarSprites) = w.sprites_of("3K_CNZ/Barrel.bin"); }

}  // namespace s3k_cnz
