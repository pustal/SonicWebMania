// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <initializer_list>

#include "cnz_bumpers.hpp"

namespace s3k_cnz {

constexpr std::uint64_t kStatic = 0x15fa20, kGround = 0x1ea160, kRolling = 0x1eba50, kHurt = 0x1eaa20, kDying = 0x1e7ac0, kNullGravity = 0x1e31d0;

template <class W> inline std::uint8_t group_of(W& w, int off) { return static_cast<std::uint8_t>(w.zone().u8(off)); }
template <class W> inline std::int32_t tile_mode(W& w) { return static_cast<std::int32_t>(w.scene(kSceneTileMode)); }

// Cannon.
constexpr int kCanSprite = 0x60, kCanAim = 0x80, kCanSmoke = 0x81, kCanInside = 0x82, kCanStep = 0x83, kCanTimer = 0x8b, kCanPhase = 0x93;
constexpr int kCanSprites = 4, kCanBox = 6, kCanTurn = 0xe, kCanFire = 0x12;

inline void cannon_static_load(Static st) {
    std::memset(st.p, 0, 0x14);
    for (int off : {4, 0xe, 0x10, 0x12}) st.u16(off) = 0xffff;
}
template <class W> inline void cannon_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5b) = 2;
    e.u8(0x57) = static_cast<std::uint8_t>(group_of(w, 0x25e)+1);
    w.anim(e, kCanSprite, w.st(kCannon).u16(kCanSprites), 0, false, 0);
    if (w.in_game()) e.u8(kCanAim) = 4;
}
inline int cannon_angle(Ent e) { return (e.u8(kCanAim)+8) << 4; }
template <class W> inline void cannon_turn(Ent e, W& w) {
    const auto aim = static_cast<std::uint8_t>((static_cast<std::int16_t>(w.sin256(e.i32(0x28)))+0x120) >> 6);
    e.i32(0x28) += 2;
    e.u8(kCanAim) = aim;
    e.i32(0x30) = (aim+0xc) << 5;
}
template <class W> inline void cannon_works(Ent e, W& w) {
    const Static st = w.st(kCannon);
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << (w.slot(p) & 31);
        if (e.u8(kCanPhase)==0&&(e.u8(kCanInside) & bit)==0&&w.check(kPlatform, p, e, w.box_at(st.address(kCanBox)))!=0) e.u8(kCanInside) |= bit;
    });
    const std::int32_t timer = w.zone().i32(0x14c);
    switch (e.u8(kCanPhase)) {
        case 1:
            cannon_turn(e, w);
            if (timer%32==0) w.play(st.u16(kCanTurn));
            break;
        case 2: {
            e.u8(kCanSmoke) -= 1;
            if (e.i8(kCanSmoke)<0) e.u8(kCanPhase) = 3;
            if (timer%4!=0) break;
            Ent boom = w.create(kExplosion, 1, e.i32(8), e.i32(0xc));
            boom.u16(0xe) -= 0x18;
            boom.i32(0x18) = w.cos256(cannon_angle(e))*0x800;
            boom.i32(0x1c) = w.sin256(cannon_angle(e))*0x800;
            boom.i32(0xac) = 0;
            w.anim(boom, 0x60, w.st(kExplosion).u16(4), 1, true, 1);
            boom.u16(0x70) = static_cast<std::uint16_t>(boom.u16(0x70)*2);
            break;
        }
        case 3:
            cannon_turn(e, w);
            if (e.u8(kCanAim)==4) e.u8(kCanPhase) = 0;
            break;
        default: break;
    }
}
template <class W> inline void cannon_update(Ent e, W& w) {
    cannon_works(e, w);
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p) & 31;
        const auto step = e.u8(kCanStep+slot);
        switch (step) {
            case 0:
                if ((e.u8(kCanInside) & 1 << slot)==0) return;
                p.i32(8) = static_cast<std::int32_t>(e.i32(8));
                for (int off : {0x18, 0x1c, 0x34, 0x50}) p.i32(off) = 0;
                set_state(p, 0xf0, kStatic);
                set_state(p, 0x100, 0);
                set_state(p, 0x120, kNullGravity);
                p.u8(0x57) = group_of(w, 0x25e);
                w.anim(p, 0x138, p.u16(kFrames), 0xf, false, 0);
                step = 1;
                e.i32(0x44) = 1;
                break;
            case 1:   // sinks in
                p.i32(0x1c) += 0x3800;
                if (p.i32(0xc)<=e.i32(0xc)) return;
                p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
                p.i32(0x1c) = 0;
                p.u8(0x5d) = 0;
                step = 2;
                break;
            case 2:   // turned about, until he or the other one fires
                if (e.u8(kCanStep)==2&&(e.u8(kCanStep+1) & 0xfd)==0) e.u8(kCanPhase) = 1;
                if (p.i32(0x2b8)==0&&e.u8(kCanPhase)!=2) return;
                p.i32(0x18) = w.cos256(cannon_angle(e))*0x1000;
                p.i32(0x34) = static_cast<std::int32_t>(p.i32(0x18));
                p.i32(0x1c) = w.sin256(cannon_angle(e))*0x1000;
                p.i32(8) = static_cast<std::int32_t>(e.i32(8));
                p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
                p.u16(0xe) -= 0x18;
                set_state(p, 0xf0, kAir);
                p.i32(0x50) = 0;
                p.i32(kJumpCap) = 0;
                w.anim(p, 0x138, p.u16(kFrames), 0xf, true, 0);
                p.u8(0x5d) = 1;
                e.u8(kCanPhase) = 2;
                e.u8(kCanSmoke) = 0xf;
                step = 3;
                e.u8(kCanTimer+slot) = 8;
                w.play(w.st(kCannon).u16(kCanFire));
                break;
            case 3:
                e.u8(kCanTimer+slot) -= 1;
                if (e.i8(kCanTimer+slot)>0) return;
                p.u8(0x57) = group_of(w, 0x260);
                step = 0;
                e.i32(0x44) = 0;
                e.u8(kCanInside) &= ~(1 << slot);
                break;
            default: break;
        }
    });
}
template <class W> inline void cannon_draw(Ent e, W& w) {
    const int frames = w.st(kCannon).u16(kCanSprites);
    const auto shifted = [](std::int32_t v, int by) {   // the whole pixels only
        return static_cast<std::int32_t>((static_cast<std::uint32_t>(v) & 0xffff)|(static_cast<std::uint32_t>((v >> 16)+by) << 16));
    };
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    w.anim(e, kCanSprite, frames, 1, false, 0);
    w.draw_at(e, kCanSprite, x, shifted(y, -0x18));
    const int dx = (w.cos256(cannon_angle(e))*24) >> 8, dy = (w.sin256(cannon_angle(e))*24) >> 8;
    w.anim(e, kCanSprite, frames, 0, false, 0);
    w.set_frame(e, kCanSprite, 0);
    w.draw_at(e, kCanSprite, shifted(x, -dx), shifted(y, -0x18-dy));
    w.set_frame(e, kCanSprite, 1);
    w.draw(e, kCanSprite);
}
template <class W> inline void cannon_stage_load(W& w) {
    const Static st = w.st(kCannon);
    st.u16(kCanSprites) = w.sprites_of("3K_CNZ/Cannon.bin");
    st.u16(kCanTurn) = w.sfx("3K_CNZ/CannonTurn.wav");
    st.u16(kCanFire) = w.sfx("Stage/CannonFire.wav");
    const Box b{-16, -40, 16, 0};
    std::memcpy(st.at(kCanBox), &b, sizeof(b));
}

// WireCylinder.
constexpr std::uint64_t kOnCylinder = 0x117ab0, kOffCylinder = 0x117a70;
constexpr int kCylRiders = 0x80, kCylTimer = 0x81, kCylAngle = 0x89, kCylSlow = 0x91, kCylSize = 0x99, kCylBox = 0x9a;
constexpr int kCylSfx = 6, kCylFrames = 8, kCylHeard = 0x14;
constexpr int kOwnSlow = 0x308, kOwnSpeed = 0x30c;   // the player's

inline void cylinder_static_load(Static st) {
    std::memset(st.p, 0, 0x16);
    st.u32(4) = 0xffffffffu;
    for (int i = 0; i<12; ++i) st.u8(kCylFrames+i) = static_cast<std::uint8_t>((18-i)%12);
}
template <class W> inline void cylinder_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x57) = group_of(w, 0x25f);
    e.u8(0x54) = 5;
    e.i32(0x20) = 0x800000;
    const auto high = static_cast<std::int16_t>(e.u8(kCylSize)*8);
    const Box b{-68, static_cast<std::int16_t>(-high), 68, high};
    std::memcpy(e.at(kCylBox), &b, sizeof(b));
    if (w.in_game()) e.i32(0x1c) = (e.u8(0x56) & 1)!=0 ? -0x10000 : 0x10000;
}
template <class W> inline void cylinder_release(Ent e, Ent p, int slot, W& w) {
    p.i32(0x30) = 0;
    p.i32(0x28) = 0;
    w.anim(p, 0x138, p.u16(kFrames), 5, false, 0);
    e.u8(kCylRiders) &= ~(1 << slot);
    p.u8(0x57) = group_of(w, 0x260);
    e.u8(kCylTimer+slot) = 0x10;
}
template <class W> inline void cylinder_jump(Ent p, int dx, std::uint64_t state, W& w) {
    p.i32(0x50) = 0;
    set_state(p, 0xf0, state);
    p.i32(kJumpCap) = 0;
    p.i32(0x18) = dx<0 ? -0x80000 : 0x80000;
    p.i32(0x1c) = -0x20000;
    p.u8(0x56) = dx<0;
    w.play(w.player_sfx(0x124c));
}
/** Round the axis by a step; the angle after it. */
template <class W> inline int cylinder_round(Ent e, Ent p, int slot, W& w) {
    const auto angle = e.u8(kCylAngle+slot);
    p.i32(8) = wrap(static_cast<std::int64_t>(w.cos256(angle)*0x4000)+e.i32(8));
    angle = static_cast<std::uint8_t>(angle+4);
    p.u8(0x57) = group_of(w, angle<0x80 ? 0x260 : 0x261);
    return angle;
}
struct OnCylinder {
    int dx, far, high;   // from the axis, from the upper end, between the ends
};
inline OnCylinder on_cylinder(Ent e, Ent p) {
    const int bottom = e.u16(kCylBox+6), top = e.i16(kCylBox+2);
    return {static_cast<std::int16_t>(whole(p, 8)-whole(e, 8)), static_cast<std::int16_t>(whole(p, 0xc)-whole(e, 0xc)+bottom),
            static_cast<std::uint16_t>(bottom+(top<0 ? -top : top))};
}
template <class W> inline void ride_slow(Ent e, Ent p, W& w) {
    const int slot = w.slot(p) & 31;
    const OnCylinder at = on_cylinder(e, p);
    const auto angle = e.u8(kCylAngle+slot);
    if (p.i32(0x2b8)!=0) {
        cylinder_jump(p, at.dx, kOffCylinder, w);
        cylinder_release(e, p, slot, w);
        return;
    }
    if (at.far>=at.high&&(angle & 0x7f)==0) {   // out at the lower end
        const bool left = angle>=0x80;
        p.i32(0x18) = left ? -0x10000 : 0x10000;
        p.i32(0x1c) = 0;
        p.i32(0x34) = 0;
        p.i32(0x50) = 0;
        p.u16(0xa) += left ? -15 : 15;
        set_state(p, 0xf0, kAir);
        cylinder_release(e, p, slot, w);
        return;
    }
    if (at.far<0x10) p.u16(0xe) += 0x10-at.far;
    else if (at.far>=at.high) p.u16(0xe) += at.high-at.far;
    const int now = cylinder_round(e, p, slot, w);
    w.anim(p, 0x138, p.u16(kFrames), 0x26, true, 6-now*3/128);
}
template <class W> inline void ride_fast(Ent e, Ent p, W& w) {
    const int slot = w.slot(p) & 31;
    const OnCylinder at = on_cylinder(e, p);
    if (p.i32(0x2b8)!=0) {
        cylinder_jump(p, at.dx, kAir, w);
        cylinder_release(e, p, slot, w);
        return;
    }
    if (at.far>=at.high+0x10) {
        cylinder_release(e, p, slot, w);
        return;
    }
    if (at.far<0x10) p.u16(0xe) += 0x10-at.far;
    const int now = cylinder_round(e, p, slot, w);
    w.anim(p, 0x138, p.u16(kFrames), 0x3c, true, w.st(kWireCylinder).u8(kCylFrames+now*3/64)+3);
}
template <class W> inline void cylinder_update(Ent e, W& w) {
    for (int i = 0; i<4; ++i) {
        if ((e.u8(kCylRiders) & 1 << i)!=0&&!w.is(w.entity(i), kPlayer)) e.u8(kCylRiders) &= ~(1 << i);
    }
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p) & 31, bit = 1 << slot;
        const auto timer = e.i8(kCylTimer+slot);
        const auto slow = e.u8(kCylSlow+slot);
        if ((e.u8(kCylRiders) & bit)!=0) {
            if (p.u64(0xf0)!=kOnCylinder) {
                e.u8(kCylRiders) &= ~bit;
                timer = 0x10;
                return;
            }
            if (slow==0&&mag(p.i32(kOwnSpeed))>=0x30000) {
                ride_fast(e, p, w);
                return;
            }
            if (slow==0) {
                slow = 1;
                p.i32(kOwnSlow) = 1;
                p.i32(0x1c) = static_cast<std::int32_t>(e.i32(0x1c));
            }
            ride_slow(e, p, w);
            return;
        }
        const bool leaves = timer>0;
        if (leaves) {
            timer = static_cast<std::int8_t>(timer-1);
            if (timer==0) {
                set_state(p, 0xf0, kAir);
                p.i32(0x48) = tile_mode(w);
                return;
            }
        }
        Box b = w.box_at(e.address(kCylBox));
        const int feet = w.own_box(p).bottom;
        b.left = static_cast<std::int16_t>(b.left-feet);
        b.right = static_cast<std::int16_t>(b.right+feet);
        const bool touches = w.touch_default(p, e, b)!=0;
        const std::uint64_t state = p.u64(0xf0);
        if (leaves) {
            if (touches) p.i32(0x48) = 0;
            else if (state!=kAir) set_state(p, 0xf0, kAir);
            return;
        }
        if (!touches||state==kHurt||state==kDying) return;
        const std::int32_t speed = mag(p.i32(0x34));
        slow = p.i32(0x1e0)==0&&(p.i32(0x28)==0x100||speed<0x40000);
        p.i32(kOwnSlow) = slow;
        p.i32(kOwnSpeed) = speed;
        p.i32(0x48) = 0;
        p.i32(0x50) = 0;
        e.u8(kCylRiders) |= bit;
        set_state(p, 0xf0, kOnCylinder);
        set_state(p, 0x110, 0);
        set_state(p, 0x100, 0);
        set_state(p, 0x120, kNullGravity);
        p.u8(0x56) = 0;
        p.i32(0x18) = 0;
        p.i32(0x1c) = static_cast<std::int32_t>(e.i32(0x1c));
        e.u8(kCylAngle+slot) = static_cast<std::int16_t>(whole(p, 8)-whole(e, 8))<0 ? 0x80 : 0;
        p.i32(0x28) = 0;
    });
    const int x = whole(e, 8), y = whole(e, 0xc), high = e.u8(kCylSize)*8;
    const std::int32_t left = w.screen(0), top = w.screen(4), right = wrap(static_cast<std::int64_t>(left)+w.screen(8)),
                       bottom = wrap(static_cast<std::int64_t>(top)+w.screen(0xc));
    if (x+68>=left&&x-68<=right&&y+high>=top&&y-high<=bottom) w.st(kWireCylinder).u8(kCylHeard) = 1;
}
/** his state as he runs up it. */
template <class W> inline void on_cylinder_state(Ent p, W& w) {
    if (p.i32(kOwnSlow)!=0) return;
    p.i32(kOwnSpeed) += w.sin256(-0x40)*32;
    p.i32(0x1c) = mul(p.i32(kOwnSpeed), w.sin256(-0x40)) >> 8;
}
template <class W> inline void cylinder_static_update(W& w) {
    const Static st = w.st(kWireCylinder);
    if (!w.sfx_playing(st.u16(kCylSfx))&&st.u8(kCylHeard)!=0) w.play(st.u16(kCylSfx));
    st.u8(kCylHeard) = 0;
}
template <class W> inline void cylinder_stage_load(W& w) { w.st(kWireCylinder).u16(kCylSfx) = w.sfx("Stage/Hover2.wav"); }

// StripedPole.
constexpr std::uint64_t kDownward = 0x115a70, kUpward = 0x1163f0;
constexpr int kPoleStep = 0x60, kPolePlace = 0x64, kPoleFront = 0x74, kPoleState = 0x78;
constexpr int kPoleOf = 4;   // the static's: the pole each player is on
constexpr std::int32_t kPoleFast = 0x11800;

template <class W> inline void pole_create(Ent e, W&) {
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    set_state(e, kPoleState, (e.u8(0x56) & 1)!=0 ? kUpward : kDownward);
}
template <class W> inline void pole_touch(Ent e, Ent p, int slot, Box b, bool up, W& w) {
    const auto pole = w.st(kStripedPole).u16(kPoleOf+2*slot);
    const int from = pole, before = up ? 0x60 : 0x40;
    const auto feet = static_cast<std::uint16_t>(b.bottom-whole(e, 0xc)+whole(p, 0xc));
    auto along = static_cast<std::uint16_t>(whole(p, 8)-whole(e, 8)+(up ? b.right : b.left)+before);
    if (from!=0) along = static_cast<std::uint16_t>(along-0x10);
    if (along>(from!=0 ? 0x7f : 0x9f)) return;
    const int deep = up ? feet+along-(from!=0 ? 0x2f : 0x3f) : feet-along+(from!=0 ? 0x50 : 0x60);
    if (static_cast<std::uint16_t>(deep)>0xf||(p.i32(0x50)==0&&p.i32(0x1c)<0)) return;
    if (from!=0&&w.entity(from).u8(0x56)!=e.u8(0x56)) return;
    const int place = kPolePlace+4*slot;
    e.i32(place) = static_cast<std::int32_t>(p.i32(8));
    e.u16(place+2) += before-whole(e, 8);
    const int at = e.i16(place+2);
    bool front;
    if (from!=0) front = at>=0x20&&at<0x80;
    else if (mag(p.i32(0x34))>=kPoleFast) front = at>=0x18&&at<=0x88;
    else front = at<=0xa0;
    e.u8(kPoleFront) = static_cast<std::uint8_t>((e.u8(kPoleFront) & ~(1 << slot))|front << slot);
    if (from!=0) w.entity(from).u8(kPoleStep+slot) = 0;
    pole = static_cast<std::uint16_t>(w.slot(e));
    if (p.i32(0x50)==0) {
        p.i32(0x1c) = 0;
        p.i32(0x34) = static_cast<std::int32_t>(p.i32(0x18));
    }
    if (p.u64(0xf0)!=kGround&&p.u64(0xf0)!=kRolling) set_state(p, 0xf0, kGround);
    set_state(p, 0x100, 0);
    p.i32(0x50) = 1;
    set_state(p, 0x120, kNoGravity);
    p.i32(0x48) = 0;
    e.u8(kPoleStep+slot) = 1;
    p.i32(0x28) = up ? 0xe0 : 0x20;
}
/** How he winds about it, @p phase of its 128. */
template <class W> inline void pole_pose(Ent p, int phase, bool up, W& w) {
    const int animation = p.u16(kPlayerAnim);
    if (phase%128==0) {
        if (animation!=9&&animation!=0xb&&animation!=0xd) w.anim(p, 0x138, p.u16(kFrames), 5, false, 0);
        p.u8(0x56) &= 0xfd;
        return;
    }
    const int who = p.i32(0x1a8);
    const bool left = (p.u8(0x56) & 1)!=0, tails = who==2;
    if (who==1||tails||who==4||who==8) {
        const int turned = phase*(tails ? 11 : 12), steps = tails ? 11 : 12, half = tails ? 11 : 12;   // in 128ths
        int frame;
        if (!left) frame = up ? (turned+half*64)/128 : turned/128;
        else if (up) frame = steps-turned/128;
        else frame = (steps*2-2*(turned/128)+half)/2;
        w.anim(p, 0x138, p.u16(kFrames), 0x3d, true, frame%steps);
    }
    if (left!=up) p.u8(0x56) |= 2;
    else p.u8(0x56) &= 0xfd;
}
template <class W> inline void pole_leave(Ent e, Ent p, int slot, W& w) {
    e.u8(kPoleStep+slot) = 2;
    p.u8(0x57) = group_of(w, 0x260);
    w.st(kStripedPole).u16(kPoleOf+2*slot) = 0;
}
template <class W> inline void pole_ride(Ent e, Ent p, int slot, Box b, bool up, W& w) {
    const int bit = 1 << slot;
    if (p.u64(0xf0)==kHurt||p.u64(0xf0)==kDying) {
        e.u8(kPoleStep+slot) = 0;
        w.st(kStripedPole).u16(kPoleOf+2*slot) = 0;
        return;
    }
    if ((e.u8(kPoleFront) & bit)==0&&mag(p.i32(0x34))<kPoleFast) {
        p.i32(0x50) = 0;
        set_state(p, 0xf0, kAir);
        pole_leave(e, p, slot, w);
        return;
    }
    if (p.i32(0x1f0)!=0) {
        pole_leave(e, p, slot, w);
        return;
    }
    const int place = kPolePlace+4*slot;
    e.i32(place) += static_cast<std::int32_t>(static_cast<float>(p.i32(0x18))*0.75f);
    const auto along = static_cast<std::uint16_t>(e.u16(place+2)+(up ? b.right : b.left));
    if (along>0xa0) {
        pole_leave(e, p, slot, w);
        return;
    }
    const std::int32_t speed = p.i32(0x34);
    p.i32(0x48) = 0;
    p.i32(0x50) = 1;
    p.i32(0x28) = up ? 0xe0 : 0x20;
    p.i32(0x18) = mul(w.cos256(p.i32(0x28)), speed) >> 8;
    p.i32(0x1c) = mul(w.sin256(p.i32(0x28)), speed) >> 8;
    int turn = along-0x10;
    if (turn<0||turn>=0x80) {
        if (turn>=0x90||mag(speed)>=kPoleFast) e.u8(kPoleFront) &= ~bit;
        turn = turn<0 ? 0 : 0x80;
    }
    p.u8(0x57) = group_of(w, up ? (turn<0x4c ? 0x260 : 0x261) : turn<0x34 ? 0x261 : 0x260);
    const int phase = (e.u8(kPoleFront) & bit)!=0 ? 0 : turn;
    if (p.u16(kPlayerAnim)!=0xf) pole_pose(p, phase, up, w);
    const std::int32_t c = w.cos256(phase*2)*0x100;
    const int out = (b.right*c) >> 16, more = (c*16) >> 16, down = ((b.bottom<0 ? -b.bottom : b.bottom)-1)*c >> 16;
    p.u16(0xa) = static_cast<std::uint16_t>(up ? whole(e, 8)-out-more-0x50+along : whole(e, 8)+out+more-0x50+along);
    p.u16(0xe) = static_cast<std::uint16_t>(up ? whole(e, 0xc)-down-more+78-along : whole(e, 0xc)-down-more-81+along);
}
template <class W> inline void pole_after(Ent e, Ent p, int slot, Box b, bool up, W& w) {
    if (p.u16(kPlayerAnim)==0x3d) return;
    p.i32(0x48) = tile_mode(w);
    if (!up) p.u8(0x56) = static_cast<std::uint8_t>(tile_mode(w)==1 ? p.u8(0x56) & 0xfd : p.u8(0x56)|2);
    if (p.i32(0x50)!=0&&w.st(kStripedPole).u16(kPoleOf+2*slot)==0) {
        w.tile_grip(p, p.u8(0x58), 0, p.u8(0x59), (up ? b.right : b.left)*0x10000, b.bottom*0x10000, 10);
        const std::int32_t angle = p.i32(0x28), under = b.bottom+1;
        const auto line = [](std::int32_t v) { return static_cast<std::int16_t>(v >> 16) >> 4; };
        const int layer = w.zone().u16(0x244);
        const int tile = w.tile_at(layer, line(wrap(static_cast<std::int64_t>(p.i32(8))-under*w.sin256(angle)*0x100)),
                                   line(wrap(static_cast<std::int64_t>(p.i32(0xc))+under*w.cos256(angle)*0x100)));
        p.i32(0x28) = w.tile_angle(tile, p.u8(0x59), p.u8(0x5a));
        p.u64(0x78) = static_cast<std::uint64_t>(layer);
        set_state(p, 0x110, kGround);
        set_state(p, 0x120, kNoGravity);
    }
    e.u8(kPoleStep+slot) = 0;
}
template <class W> inline void pole_state(Ent e, std::uint64_t callback, W& w) {
    if (callback!=kDownward&&callback!=kUpward) return;
    const bool up = callback==kUpward;
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p) & 31;
        const Box b = w.inner_box(p);
        switch (e.u8(kPoleStep+slot)) {
            case 0: pole_touch(e, p, slot, b, up, w); break;
            case 1: pole_ride(e, p, slot, b, up, w); break;
            case 2: pole_after(e, p, slot, b, up, w); break;
            default: break;
        }
    });
}
template <class W> inline void pole_update(Ent e, W& w) {
    for (int i = 0; i<4; ++i) {
        if (e.u8(kPoleStep+i)==0||w.is(w.entity(i), kPlayer)) continue;
        e.u8(kPoleStep+i) = 0;
        w.st(kStripedPole).u16(kPoleOf+2*i) = 0;
    }
    pole_state(e, next_state(e, kPoleState), w);
}

// JumpInflator.
constexpr std::uint64_t kInflated = 0x1132f0, kFlat = 0x113500;
constexpr int kInfCentre = 0xa0, kInfAt = 0xa8, kInfStood = 0xb8, kInfSprite = 0xd0, kInfPressed = 0xf5;
constexpr int kInfSprites = 4, kInfSfx = 6;

template <class W> inline void inflator_create(Ent e, W& w) {
    e.i32(0x80) = 2;
    e.u8(0x95) = 0;
    w.platform_create(e);
    w.anim(e, kInfSprite, w.st(kJumpInflator).u16(kInfSprites), 1, true, 2);
    if (!w.in_game()) return;
    for (int k = 0; k<8; k += 4) {
        e.i32(kInfCentre+k) = static_cast<std::int32_t>(e.i32(8+k));
        e.i32(kInfAt+k) = static_cast<std::int32_t>(e.i32(8+k));
    }
    set_state(e, 0x60, kInflated);
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.u8(0x57) = group_of(w, 0x25e);
}
template <class W> inline bool inflator_anew(Ent e, W& w) {
    if (w.place_on_screen(e, e.i32(kInfAt), e.i32(kInfAt+4))||w.place_on_screen(e, e.i32(kInfCentre), e.i32(kInfCentre+4))) return false;
    for (int k = 0; k<8; k += 4) {
        e.i32(kInfAt+k) = static_cast<std::int32_t>(e.i32(kInfCentre+k));
        e.i32(0x18+k) = 0;
    }
    w.anim(e, kInfSprite, w.st(kJumpInflator).u16(kInfSprites), 1, true, 2);
    return true;
}
/** The states a JumpInflator puts into the Platform's slot; false for another. */
template <class W> inline bool inflator_state(Ent e, std::uint64_t callback, W& w) {
    if (callback==kFlat) {
        if (inflator_anew(e, w)) set_state(e, 0x60, kInflated);
        return true;
    }
    if (callback!=kInflated) return false;
    const Static st = w.st(kJumpInflator);
    const auto sprite = [&](int animation) { w.anim(e, kInfSprite, st.u16(kInfSprites), animation, true, 0); };
    const auto vy = e.i32(0x1c);
    const auto moves = [&] {
        e.i32(kInfAt) += e.i32(0x18);
        e.i32(kInfAt+4) += vy;
    };
    const bool stood = e.i32(kInfStood)!=0;
    if (e.u8(kInfPressed)==0) {
        if (stood) {
            e.u8(kInfPressed) = 1;
            sprite(2);
        }
        if (vy!=0) {
            moves();
            vy += 0x800;
            if (vy>=0) {
                vy = 0;
                sprite(1);
            }
        }
    } else if (stood) {
        moves();
        if (vy<0x20000) vy += 0x1800;
        if (w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0x80000, true)) {
            set_state(e, 0x60, kFlat);
            sprite(1);
            e.u16(kInfSprite+0x10) = 0;
        }
    } else {
        e.u8(kInfPressed) = 0;
        vy = wrap(-0x8000-static_cast<std::int64_t>(vy));
        w.play(st.u16(kInfSfx));
    }
    inflator_anew(e, w);
    return true;
}
template <class W> inline void inflator_draw(Ent e, W& w) { w.draw_at(e, kInfSprite, e.i32(kInfAt), e.i32(kInfAt+4)); }
template <class W> inline void inflator_stage_load(W& w) {
    const Static st = w.st(kJumpInflator);
    st.u16(kInfSprites) = w.sprites_of("3K_CNZ/Platform.bin");
    st.u16(kInfSfx) = w.sfx("3K_CNZ/PlatformInflate.wav");
}

}  // namespace s3k_cnz
