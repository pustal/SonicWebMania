// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_graviton.hpp"
#include "debris_fragments.hpp"
#include "drill_mobile.hpp"
#include "hcz_badniks.hpp"
#include "lbz_rides.hpp"
#include "mgz_gakin.hpp"

namespace s3k_lbz {

using namespace s3k_raw;

/** What all four begin with. */
template <class W> inline void badnik_create(Ent e, int start, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.i32(start) = static_cast<std::int32_t>(e.i32(8));
    e.i32(start+4) = static_cast<std::int32_t>(e.i32(0xc));
}
/** Away from the screen, and its start too: it waits there again. */
template <class W> inline void badnik_home(Ent e, int start, int state, std::uint64_t init, W& w) {
    if (e.u8(0x54)!=2||w.on_screen(e)||w.start_on_screen(e, start)) return;
    s3k_badniks::go_home(e, start);
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    set_state(e, state, init);
}
template <class W> inline bool last_frame(Ent e, int off, W&) { return e.i32(off+8)==e.u16(off+0x16)-1; }

// ------------------------------------------------------------------------------------------------------------- the Keroppo

constexpr int kKeroKind = 0x60, kKeroWay = 0x61, kKeroOrbs = 0x62, kKeroSpeed = 0x63, kKeroState = 0x68, kKeroShown = 0x78, kKeroStart = 0x98,
              kKeroBox = 0xa0, kKeroHands = 0xa8, kKeroArm = 0xb8, kKeroHand = 0xc0, kKeroTimer = 0xc1;
constexpr int kKeroStatic = 0x10, kKeroFrames = 4, kKeroSfx = 6, kKeroFist = 8;
constexpr std::uint64_t kKeroDrop = 0x21b240, kKeroInit = 0x21b390, kKeroPunch = 0x21b5d0, kKeroUnpunch = 0x21b690, kKeroLift = 0x21b780,
                        kKeroSwing = 0x21b870, kKeroWait = 0x21b920;

struct Way {
    std::int32_t x, y;
};
inline std::int32_t plus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b)); }
/** One of the two hands: 0 the left one. */
inline int kero_hand(Ent e) { return kKeroHands+8*e.i8(kKeroHand); }
/** Where the chain begins sideways (or down): at the other side for the left hand. */
inline std::int32_t kero_arm(Ent e, int axis) {
    const std::int32_t v = e.i32(kKeroArm+axis);
    return e.i8(kKeroHand)!=0 ? v : s3k_badniks::less(0, v);
}
/** the way from the chain's start to its orb @p n. */
template <class W> inline Way kero_orb(Ent e, int n, W& w) {
    const int kind = e.i8(kKeroKind);
    if (kind==2) {
        const std::int32_t angle = e.i8(kKeroSpeed)*e.i32(0x28);
        const std::int32_t x = w.cos1024(angle)*(n*16)*64, y = w.sin1024(angle)*(n*16)*64;
        return {e.u8(0x56)!=0 ? x : -x, y};
    }
    const int axis = kind==1 ? 0 : 4;
    const std::int32_t far = s3k_badniks::less(s3k_badniks::less(e.i32(kero_hand(e)+axis), kero_arm(e, axis)), e.i32(8+axis));
    const auto by = static_cast<std::int32_t>(static_cast<std::uint32_t>(far/(e.u8(kKeroOrbs)+1))*static_cast<std::uint32_t>(n));
    return kind==1 ? Way{by, 0} : Way{0, by};
}
/** The hands of its kind, the right one first. */
template <class F> inline void kero_hands(Ent e, F f) {
    const int kind = e.i8(kKeroKind);
    if (kind<0||kind>2) return;
    if (kind<2) {
        e.u8(kKeroHand) = 1;
        f();
    }
    e.u8(kKeroHand) = 0;
    f();
}
/** It falls apart: the orbs and the hands. */
template <class W> inline void kero_break(Ent e, W& w) {
    kero_hands(e, [&] {
        for (int i = 0; i<e.u8(kKeroOrbs)+1; ++i) {
            const Way at = kero_orb(e, (i+1) & 0xff, w);
            const Ent d = w.create(kDebris, 2, at.x, at.y);
            d.i32(8) += e.i32(8);
            d.i32(0xc) += e.i32(0xc);
            d.i32(8) += kero_arm(e, 0);
            d.i32(0xc) += e.i32(kKeroArm+4);
            d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
            s3k_drill::throw_piece(d, 2*i, w);
            if (d.i32(8)>e.i32(8)) d.i32(0x18) = s3k_badniks::less(0, d.i32(0x18));
            d.i32(s3k_fragments::kGravity) = 0x3800;
            d.i32(s3k_fragments::kBlink) = 1;
            d.i32(s3k_fragments::kAnimating) = 0;
            w.anim(d, s3k_fragments::kSprite, w.st(kKeroppo).u16(kKeroFrames), 3, true, i==e.u8(kKeroOrbs));
        }
    });
}
template <class W> inline void kero_players(Ent e, W& w) {
    constexpr std::uint64_t kSpindash = 0x1ec560;
    const Way at = {e.i32(8), e.i32(0xc)};
    const auto fist = [&](Ent p, int hand) {
        e.i32(8) = static_cast<std::int32_t>(e.i32(kKeroHands+8*hand));
        e.i32(0xc) = static_cast<std::int32_t>(e.i32(kKeroHands+8*hand+4));
        return w.check(kTouch, p, e, s3k_badniks::box(w.st(kKeroppo), kKeroFist))!=0&&w.check_hit(p, e);
    };
    w.each(kPlayer, false, [&](Ent p) {
        if (!w.can_act(p)||p.u64(0xf0)==kSpindash) return true;
        const int kind = e.i8(kKeroKind);
        const bool hurt = (kind>=0&&kind<2&&fist(p, 1))||(kind>=0&&kind<=2&&fist(p, 0));
        e.i32(8) = at.x;
        e.i32(0xc) = at.y;
        if (hurt||w.check(kBadnikTouch, p, e, s3k_badniks::box(e, kKeroBox))==0||!w.badnik_break(p, e, 0)) return true;
        kero_break(e, w);
        w.reset(e);
        return false;
    });
}
template <class W> inline void kero_stage_load(W& w) {
    const Static st = w.st(kKeroppo);
    st.u16(kKeroFrames) = w.sprites("Keroppo.bin");
    st.u16(kKeroSfx) = w.sfx("Stage/Impact2.wav");
    s3k_badniks::box_put(st, kKeroFist, w.frame_box(st.u16(kKeroFrames), 3, 1));
    w.badnik_class(kKeroppo, 1, 1, 1);
}
template <class W> inline void kero_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kKeroKind) = static_cast<std::uint8_t>(data);
    badnik_create(e, kKeroStart, w);
    if (e.u8(kKeroKind)==0) e.i32(0x20) = 0x1000000;
    set_state(e, kKeroState, kKeroInit);
    w.anim(e, kKeroShown, w.st(kKeroppo).u16(kKeroFrames), e.i8(kKeroKind), true, 0);
    s3k_badniks::box_put(e, kKeroBox, w.hitbox(e, kKeroShown, 0));
}
template <class W> inline void kero_draw(Ent e, W& w) {
    w.draw(e, kKeroShown);
    const auto hand = static_cast<std::uint8_t>(e.u8(kKeroHand));
    const int frames = w.st(kKeroppo).u16(kKeroFrames);
    kero_hands(e, [&] {
        Way at = {plus(e.i32(8), kero_arm(e, 0)), plus(e.i32(0xc), e.i32(kKeroArm+4))};
        for (int i = 0; i<e.u8(kKeroOrbs); ++i) {
            const Way by = kero_orb(e, 1, w);
            at = {plus(at.x, by.x), plus(at.y, by.y)};
            w.draw_new_facing(e, frames, 3, 0, at.x, at.y);
        }
        w.draw_new_facing(e, frames, 3, 1, e.i32(kero_hand(e)), e.i32(kero_hand(e)+4));
    });
    e.u8(kKeroHand) = hand;
}
inline void kero_move(Ent e) {
    e.i32(kero_hand(e)) += e.i32(0x18);
    e.i32(kero_hand(e)+4) += e.i32(0x1c);
}
inline void kero_stop(Ent e) { e.i32(0x18) = e.i32(0x1c) = 0; }
inline void kero_rest(Ent e) {
    e.u8(kKeroTimer) = 0;
    set_state(e, kKeroState, kKeroWait);
}
template <class W> inline void kero_init(Ent e, W& w) {
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kKeroWay));
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    kero_stop(e);
    e.u8(kKeroHand) = 1;
    e.u8(kKeroTimer) = 0;
    const int kind = e.i8(kKeroKind);
    if (kind==2) {
        e.u8(kKeroHand) = 0;
        e.i32(kKeroArm) = 0;
        e.i32(kKeroArm+4) = -0x100000;
        set_state(e, kKeroState, kKeroSwing);
        return;
    }
    if (kind!=0&&kind!=1) return;
    e.i32(0x28) = kind==0 ? 0xa0 : 0;
    e.i32(kKeroArm) = 0xc0000;
    e.i32(kKeroArm+4) = 0;
    const std::int32_t out = kind==0 ? 0xc0000 : 0x180000, down = kind==0 ? 0xc0000 : 0;
    for (int i = 0; i<2; ++i) {
        e.i32(kKeroHands+8*i) = plus(e.i32(8), i==0 ? -out : out);
        e.i32(kKeroHands+8*i+4) = plus(e.i32(0xc), down);
    }
    if (kind==0&&e.i16(0xa)<=w.screen_centre(0)+w.screen_place(0, 0)) e.u8(kKeroHand) = 0;
    set_state(e, kKeroState, kind==0 ? kKeroDrop : kKeroPunch);
}
/** A hand falls and bounces; the entity itself is there for the ground. */
template <class W> inline void kero_drop(Ent e, W& w) {
    kero_move(e);
    e.i32(0x1c) += 0x3800;
    const int hand = kero_hand(e);
    const Way at = {e.i32(8), e.i32(0xc)};
    e.i32(8) = static_cast<std::int32_t>(e.i32(hand));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(hand+4));
    if (w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0x80000, true)) {
        e.i32(hand) = static_cast<std::int32_t>(e.i32(8));
        e.i32(hand+4) = static_cast<std::int32_t>(e.i32(0xc));
        if (e.i16(0x1e)>=2) w.play_at(w.st(kKeroppo).u16(kKeroSfx), e.i16(hand+2), e.i16(hand+6));
        if (e.i32(0x1c)>0xc000) {
            e.i32(0x1c) = -(e.i32(0x1c)/4);
        } else {
            e.i32(0x1c) = 0;
            kero_rest(e);
        }
    }
    e.i32(8) = at.x;
    e.i32(0xc) = at.y;
}
inline void kero_wait(Ent e) {
    const int was = e.i8(kKeroTimer);
    e.u8(kKeroTimer) += 1;
    const bool yoyo = e.u8(kKeroKind)==0;
    if (was<=(yoyo ? 0xb : 0xf)) return;
    e.u8(kKeroTimer) = 0;
    e.i32(yoyo ? 0x1c : 0x18) = 0;
    if (yoyo) e.i16(0x1e) = static_cast<std::int16_t>(-e.i8(kKeroSpeed));
    set_state(e, kKeroState, yoyo ? kKeroLift : kKeroUnpunch);
}
/** Up to where the other hand hangs; after a while there it is that one's turn. */
inline void kero_lift(Ent e) {
    kero_move(e);
    const int hand = kero_hand(e), other = kKeroHands+(e.i8(kKeroHand)!=0 ? 0 : 8);
    if (e.i32(hand+4)>e.i32(other+4)) return;
    e.i32(hand+4) = static_cast<std::int32_t>(e.i32(other+4));
    const int was = e.i8(kKeroTimer);
    e.u8(kKeroTimer) += 1;
    if (was<=3) return;
    e.i32(0x1c) = 0;
    e.u8(kKeroHand) = e.i8(kKeroHand)==0;
    set_state(e, kKeroState, kKeroDrop);
}
inline void kero_punch(Ent e) {
    kero_move(e);
    const bool right = e.i8(kKeroHand)!=0;
    const std::int32_t speed = e.i8(kKeroSpeed)*0x10000;
    e.i32(0x18) = right ? speed : -speed;
    const std::int32_t reach = plus((e.u8(kKeroOrbs)+1)*0x100000, e.i32(kKeroArm));
    const std::int32_t end = plus(right ? reach : s3k_badniks::less(0, reach), e.i32(8));
    const std::int32_t past = s3k_badniks::less(e.i32(kero_hand(e)), end);
    if (right ? past<0 : past>0) return;
    e.i32(kero_hand(e)) = end;
    kero_stop(e);
    kero_rest(e);
}
inline void kero_unpunch(Ent e) {
    kero_move(e);
    const bool right = e.i8(kKeroHand)!=0;
    const std::int32_t speed = e.i8(kKeroSpeed)*0x10000, near = right ? 0xc0000 : -0xc0000;
    e.i32(0x18) = right ? -speed : speed;
    const std::int32_t from = plus(kero_arm(e, 0), e.i32(8));
    const std::int32_t left = s3k_badniks::less(e.i32(kero_hand(e)), from<0 ? s3k_badniks::less(0, from) : from);
    if (right ? left>near : left<near) return;
    e.i32(kero_hand(e)) = plus(near, from);
    e.u8(kKeroTimer) = 0;
    kero_stop(e);
    e.u8(kKeroHand) = !right;
    set_state(e, kKeroState, kKeroPunch);
}
template <class W> inline void kero_swing(Ent e, W& w) {
    e.i32(0x28) = static_cast<std::int32_t>(w.zone().i32(0x14c));
    const int hand = kero_hand(e);
    e.i32(hand) = plus(e.i32(8), e.i32(kKeroArm));
    e.i32(hand+4) = plus(e.i32(0xc), e.i32(kKeroArm+4));
    const Way by = kero_orb(e, (e.u8(kKeroOrbs)+1) & 0xff, w);
    e.i32(hand) += by.x;
    e.i32(hand+4) += by.y;
}
template <class W> inline void kero_update(Ent e, W& w) {
    switch (next_state(e, kKeroState)) {
        case kKeroInit: kero_init(e, w); break;
        case kKeroDrop: kero_drop(e, w); break;
        case kKeroLift: kero_lift(e); break;
        case kKeroPunch: kero_punch(e); break;
        case kKeroUnpunch: kero_unpunch(e); break;
        case kKeroWait: kero_wait(e); break;
        case kKeroSwing: kero_swing(e, w); break;
        default: break;
    }
    w.process(e, kKeroShown);
    kero_players(e, w);
    badnik_home(e, kKeroStart, kKeroState, kKeroInit, w);
}

// --------------------------------------------------------------------------------------------------------------- the Laser

constexpr int kLaserRange = 0x60, kLaserWay = 0x64, kLaserState = 0x68, kLaserShown = 0x78, kLaserBeam = 0x98, kLaserStart = 0xb8, kLaserBox = 0xc0,
              kLaserBeamBox = 0xc8, kLaserTimer = 0xd4, kLaserRate = 0xd8, kLaserStep = 0xdc;
constexpr int kLaserLength = 0x14;   // of the beam, in two pixels
constexpr int kLaserStatic = 8, kLaserFrames = 4, kLaserSfx = 6;
constexpr std::uint64_t kLaserCharge = 0x21c040, kLaserCool = 0x21c1b0, kLaserFire = 0x21c2a0, kLaserInit = 0x21c380, kLaserHover = 0x21c460;

template <class W> inline void laser_stage_load(W& w) {
    w.st(kLaser).u16(kLaserFrames) = w.sprites("Laser.bin");
    w.st(kLaser).u16(kLaserSfx) = w.sfx("Stage/LaserFire.wav");
    w.badnik_class(kLaser, 1, 1, 1);
}
template <class W> inline void laser_create(Ent e, W& w) {
    if (!w.in_game()) return;
    badnik_create(e, kLaserStart, w);
    set_state(e, kLaserState, kLaserInit);
}
template <class W> inline void laser_draw(Ent e, W& w) {
    w.draw_new_facing(e, w.st(kLaser).u16(kLaserFrames), 0, 0, e.i32(8), e.i32(0xc));
    w.draw(e, kLaserShown);
    if (e.u64(kLaserState)!=kLaserFire) return;
    for (int i = 0; i<e.i32(kLaserLength); ++i) w.draw_at(e, kLaserBeam, e.i32(8), plus(e.i32(0xc), i*0x20000));
}
/** Until the next shot it flies to and fro. */
template <class W> inline void laser_hovers(Ent e, W& w) {
    w.anim(e, kLaserShown, w.st(kLaser).u16(kLaserFrames), 1, true, 0);
    e.i32(kLaserRate) = e.u16(kLaserShown+0x10);
    s3k_badniks::box_put(e, kLaserBox, w.hitbox(e, kLaserShown, 0));
    const int wait = w.rand_zone(0, 0x40);
    e.i32(kLaserTimer) = wait<0x10 ? wait+0x30 : wait;
    set_state(e, kLaserState, kLaserHover);
}
template <class W> inline void laser_hover(Ent e, W& w) {
    const std::int32_t range = e.i32(kLaserRange);
    if (range>0) {
        const bool right = e.u8(0x56)!=0;
        e.i16(0xa) += right ? 1 : -1;
        const int home = e.i16(kLaserStart+2), x = e.i16(0xa);
        if (x<=s3k_badniks::less(home, range)||x>=plus(home, range)) e.u8(0x56) = !right;
    }
    e.i32(kLaserTimer) -= 1;
    if (e.i32(kLaserTimer)>0) return;
    w.anim(e, kLaserShown, w.st(kLaser).u16(kLaserFrames), 1, true, 1);
    e.i32(kLaserStep) = static_cast<std::int32_t>(e.i32(kLaserRate));
    e.u16(kLaserShown+0x10) = 1;
    set_state(e, kLaserState, kLaserCharge);
}
/** It blinks, a frame faster each time around. */
template <class W> inline void laser_blink(Ent e, W& w) {
    e.u16(kLaserShown+0x14) = static_cast<std::uint16_t>(e.i32(kLaserStep));
    w.process(e, kLaserShown);
    if (!last_frame(e, kLaserShown, w)) return;
    w.set_frame(e, kLaserShown, w.loop_index(e, kLaserShown));
    if (e.i32(kLaserStep)>1) e.i32(kLaserStep) -= 1;
}
template <class W> inline void laser_charge(Ent e, W& w) {
    laser_blink(e, w);
    if (e.i32(kLaserStep)!=1) return;
    w.anim(e, kLaserBeam, w.st(kLaser).u16(kLaserFrames), 3, true, 0);
    s3k_badniks::box_put(e, kLaserBeamBox, w.hitbox(e, kLaserBeam, 0));
    set_state(e, kLaserState, kLaserFire);
    for (int i = 0; i<0xa0; ++i) {   // down to the ground
        e.i32(kLaserLength) = i;
        if (w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, (i+8)<<17, false)) break;
    }
    w.play(w.st(kLaser).u16(kLaserSfx));
}
template <class W> inline void laser_fire(Ent e, W& w) {
    laser_blink(e, w);
    w.process(e, kLaserBeam);
    if (!last_frame(e, kLaserBeam, w)) return;
    w.anim(e, kLaserShown, w.st(kLaser).u16(kLaserFrames), 2, true, 0);
    set_state(e, kLaserState, kLaserCool);
}
template <class W> inline void laser_update(Ent e, W& w) {
    switch (next_state(e, kLaserState)) {
        case kLaserInit:
            e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kLaserWay));
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            laser_hovers(e, w);
            break;
        case kLaserHover: laser_hover(e, w); break;
        case kLaserCharge: laser_charge(e, w); break;
        case kLaserFire: laser_fire(e, w); break;
        case kLaserCool:
            w.process(e, kLaserShown);
            if (last_frame(e, kLaserShown, w)) laser_hovers(e, w);
            break;
        default: break;
    }
    s3k_badniks::step(e);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, s3k_badniks::box(e, kLaserBox))!=0) {
            if (!w.badnik_break(p, e, 0)) return true;
            w.reset(e);
            return false;
        }
        if (e.u64(kLaserState)==kLaserFire&&w.check(kTouch, p, e, s3k_badniks::box(e, kLaserBeamBox))!=0) s3k_cnz::grav_blow(p, e, w);
        return true;
    });
    badnik_home(e, kLaserStart, kLaserState, kLaserInit, w);
}

// --------------------------------------------------------------------------------------------------------------- the Moeve

constexpr int kGullKind = 0x60, kGullWay = 0x64, kGullOffset = 0x68, kGullSpeed = 0x70, kGullState = 0x78, kGullShown = 0x88, kGullStart = 0xa8,
              kGullBox = 0xb0, kGullFrom = 0xb8, kGullTo = 0xc0, kGullTimer = 0xc8, kGullBirds = 0xcc;
constexpr int kGullStatic = 8, kGullFrames = 4, kGullSfx = 6;
constexpr int kTilesShown = 0x60, kTilesRuns = 0x8c, kTilesFlag = 0x94;   // of the FXAniTiles, the windows
constexpr std::uint64_t kGullDive = 0x21cf40, kGullFollow = 0x21cfd0, kGullInit = 0x21d150, kGullPrepare = 0x21d250, kGullRise = 0x21d320,
                        kGullFlock = 0x21d3c0, kGullWait = 0x21d680;

template <class W> inline void gull_stage_load(W& w) {
    w.st(kMoeve).u16(kGullFrames) = w.sprites("Moeve.bin");
    w.st(kMoeve).u16(kGullSfx) = w.sfx("3K_LBZ/Alarm.wav");
    w.badnik_class(kMoeve, 1, 1, 1);
}
template <class W> inline void gull_show(Ent e, int animation, W& w) { w.anim(e, kGullShown, w.st(kMoeve).u16(kGullFrames), animation, true, 0); }
template <class W> inline void gull_draw(Ent e, W& w) {
    if (e.i32(kGullKind)<=0) w.draw(e, kGullShown);
}
template <class W> inline void gull_create(Ent e, W& w) {
    e.u8(0x5b) = 1;
    e.i32(kGullTimer) = 8;
    if (!w.in_game()) return;
    badnik_create(e, kGullStart, w);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    const bool place = e.i32(kGullKind)!=0;
    set_state(e, kGullState, place ? kGullWait : kGullInit);
    gull_show(e, 0, w);
    s3k_badniks::box_put(e, kGullBox, place ? Box{-16, -16, 16, 16} : w.hitbox(e, kGullShown, 0));
}
/** in a Teacup a player is as good as rolling. */
template <class W> inline void gull_players(Ent e, W& w) {
    if (e.i32(kGullKind)>0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, s3k_badniks::box(e, kGullBox))==0) return;
        const auto shown = static_cast<std::uint16_t>(p.u16(0x144));
        const bool cup = p.u64(0xf0)==kInCup;
        if (cup) p.u16(0x144) = 0xf;
        if (w.badnik_break(p, e, 0)) w.reset(e);
        if (cup) p.u16(0x144) = shown;
    });
}
/** A speed by 0x1000 towards what it is after, at most @p top. */
inline std::int32_t gull_steer(std::int32_t v, bool back, std::int32_t top) {
    if (back) return std::max(plus(v, -0x1000), s3k_badniks::less(0, top));
    return std::min(plus(v, 0x1000), top);
}
template <class W> inline void gull_follow(Ent e, W& w) {
    const Ent p = w.entity(0);
    const std::int32_t over = plus(p.i32(0xc), e.i32(kGullOffset+4));
    e.i32(0x18) = gull_steer(e.i32(0x18), e.i32(8)>p.i32(8), e.i32(kGullSpeed));
    e.i32(0x1c) = gull_steer(e.i32(0x1c), e.i32(0xc)>over, e.i32(kGullSpeed+4));
    e.u8(0x56) = e.i32(0x18)>=0;
    w.process(e, kGullShown);
    if (e.i32(kGullTimer)>0) {
        e.i32(kGullTimer) -= 1;
        return;
    }
    // Close enough and on its way there, it dives.
    if (e.i32(0xc)>plus(over, e.i32(kGullSpeed+4))) return;
    const std::int32_t x = e.i32(8), to = p.i32(8), reach = e.i32(kGullOffset);
    if (x>to ? e.i32(0x18)>=0||x>=plus(to, reach) : e.i32(0x18)<=0||x<=s3k_badniks::less(to, reach)) return;
    for (int k : {0, 4}) {
        e.i32(kGullFrom+k) = static_cast<std::int32_t>(e.i32(8+k));
        e.i32(kGullTo+k) = static_cast<std::int32_t>(p.i32(8+k));
    }
    e.i32(0x1c) = 0;
    gull_show(e, 1, w);
    set_state(e, kGullState, kGullPrepare);
}
template <class W> inline void gull_prepare(Ent e, W& w) {
    w.process(e, kGullShown);
    if (!last_frame(e, kGullShown, w)) return;
    const std::int32_t speed = e.i32(kGullSpeed);
    e.i32(0x18) = e.i32(8)>w.entity(0).i32(8) ? s3k_badniks::less(0, speed) : speed;
    e.i32(0x1c) = 0x20000;
    e.u8(0x56) = e.i32(0x18)>=0;
    gull_show(e, 2, w);
    set_state(e, kGullState, kGullDive);
}
template <class W> inline void gull_dive(Ent e, W& w) {
    w.process(e, kGullShown);
    if (e.i32(0xc)<e.i32(kGullTo+4)) return;
    e.i32(0x1c) = s3k_badniks::less(0, e.i32(0x1c));
    gull_show(e, 3, w);
    set_state(e, kGullState, kGullRise);
}
template <class W> inline void gull_rise(Ent e, W& w) {
    w.process(e, kGullShown);
    const std::int32_t speed = e.i32(kGullSpeed+4);
    if (e.i32(0xc)>s3k_badniks::less(e.i32(kGullFrom+4), plus(speed, speed))) return;
    e.i32(kGullTimer) = 0x20;
    e.i32(0x1c) = 0;
    gull_show(e, 0, w);
    set_state(e, kGullState, kGullFollow);
}
/** The first player comes by: the windows' birds wake. */
template <class W> inline void gull_wait(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u16(0x196)!=0||w.check(kTouch, p, e, s3k_badniks::box(e, kGullBox))==0) return true;
        w.each(kFXAniTiles, true, [&](Ent tiles) {
            if (tiles.i32(kTilesFlag)==1) tiles.i32(kTilesRuns) = 1;
        });
        e.i32(kGullTimer) = e.i32(kGullBirds) = 0;
        e.u8(0x54) = 2;
        set_state(e, kGullState, kGullFlock);
        return false;
    });
}
/** A gull from the side of the screen, if there are less than three. */
template <class W> inline void gull_comes(Ent e, W& w) {
    int gulls = 0;
    w.each(kMoeve, false, [&](Ent o) { gulls += o.i32(kGullKind)==0; });
    if (gulls>=3) return;
    const std::int32_t x = w.screen_place(0, 0), y = w.screen_place(0, 1);
    const auto side = static_cast<std::int16_t>(e.u8(kGullWay)==0 ? x-0x20 : x+0x20+w.screen_size(0, 0));
    const Ent gull = w.create(kMoeve, 0, side*0x10000, static_cast<std::int32_t>(static_cast<std::uint32_t>(y)<<16));
    gull.i32(0x44) = 1;
    gull.u8(0x54) = 2;
    for (int k = 0; k<16; k += 4) gull.i32(kGullOffset+k) = static_cast<std::int32_t>(e.i32(kGullOffset+k));
}
/** With the alarm; each time the windows' birds have flown by, one is counted, and the first or the fifth comes out. */
template <class W> inline void gull_flock(Ent e, W& w) {
    if (e.i32(kGullBirds)<8) {
        if (e.i32(kGullTimer)%32==0) w.play(w.st(kMoeve).u16(kGullSfx));
        e.i32(kGullTimer) += 1;
    }
    bool over = false;
    w.each(kFXAniTiles, true, [&](Ent tiles) {
        if (tiles.i32(kTilesFlag)!=1) return true;
        const int birds = e.i32(kGullBirds);
        if (birds>=10) {
            w.anim(tiles, kTilesShown, w.st(kFXAniTiles).u16(4), tiles.u16(kTilesShown+0xc), true, 0);
            tiles.i32(kTilesRuns) = 0;
            over = true;
            return true;
        }
        if (!last_frame(tiles, kTilesShown, w)||w.frame_char(tiles, kTilesShown, tiles.i32(kTilesShown+8))!='1') return true;
        e.i32(kGullBirds) = birds+1;
        if (birds+1==(e.i32(kGullKind)>1 ? 5 : 1)) gull_comes(e, w);
        return false;
    });
    if (!over) return;
    e.i32(kGullTimer) = e.i32(kGullBirds) = 0;
    e.u8(0x54) = 4;
    set_state(e, kGullState, kGullWait);
}
template <class W> inline void gull_update(Ent e, W& w) {
    switch (next_state(e, kGullState)) {
        case kGullInit:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            gull_show(e, 0, w);
            set_state(e, kGullState, kGullFollow);
            break;
        case kGullFollow: gull_follow(e, w); break;
        case kGullPrepare: gull_prepare(e, w); break;
        case kGullDive: gull_dive(e, w); break;
        case kGullRise: gull_rise(e, w); break;
        case kGullWait: gull_wait(e, w); break;
        case kGullFlock: gull_flock(e, w); break;
        default: break;
    }
    s3k_badniks::box_put(e, kGullBox, w.hitbox(e, kGullShown, 0));
    s3k_badniks::step(e);
    gull_players(e, w);
    if (e.i32(kGullKind)==0) badnik_home(e, kGullStart, kGullState, kGullInit, w);
}

// -------------------------------------------------------------------------------------------------------------- the Denden

constexpr int kSnailWay = 0x60, kSnailState = 0x68, kSnailKept = 0x78, kSnailBody = 0x88, kSnailHatch = 0xa8, kSnailTop = 0xc8, kSnailBottom = 0xe8,
              kSnailCurl = 0x108, kSnailShown = 0x128, kSnailStart = 0x148, kSnailRest = 0x150;
constexpr int kSnailStatic = 0x14, kSnailFrames = 4, kSnailShot = 6, kSnailClack = 8, kSnailPing = 0xa, kSnailBox = 0xc;
constexpr int kPHyper = 0x3a4;   // of the player: as 2 he breaks it all the same
constexpr std::uint64_t kSnailDown = 0x217c90, kSnailUp = 0x217d60, kSnailCurled = 0x217e30, kSnailShoot = 0x217ee0, kSnailClose = 0x218130,
                        kSnailOpen = 0x2181e0, kSnailUncurl = 0x2182a0, kSnailInit = 0x218330;

inline void snail_static_load(Static st) {
    std::memset(st.p, 0, kSnailStatic);
    std::memset(st.at(4), 0xff, 8);
}
template <class W> inline void snail_stage_load(W& w) {
    const Static st = w.st(kDenden);
    st.u16(kSnailFrames) = w.sprites("Denden.bin");
    st.u16(kSnailShot) = w.sfx("Stage/Shot.wav");
    st.u16(kSnailClack) = w.sfx("Stage/Clack2.wav");
    st.u16(kSnailPing) = w.sfx("Stage/PimPom.wav");
    s3k_badniks::box_put(st, kSnailBox, w.frame_box(st.u16(kSnailFrames), 0, 0));
    w.badnik_class(kDenden, 1, 1, 1);
}
template <class W> inline void snail_show(Ent e, int off, int animation, W& w, bool force = true) {
    w.anim(e, off, w.st(kDenden).u16(kSnailFrames), animation, force, 0);
}
template <class W> inline void snail_create(Ent e, W& w) {
    e.u8(0x5b) = 1;
    if (!w.in_game()) return;
    badnik_create(e, kSnailStart, w);
    set_state(e, kSnailState, kSnailInit);
    snail_show(e, kSnailBody, 0, w);
}
template <class W> inline void snail_draw(Ent e, W& w) {
    for (int off : {kSnailTop, kSnailBottom, kSnailShown, kSnailHatch}) w.draw(e, off);
}
/** the next player, not a sidekick, jumps at it. Only who is exactly above it is too near: the distance is in 65536ths. */
template <class W> inline bool snail_scared(Ent e, W& w) {
    const Ent p = s3k_gakin::nearest_sideways(e, w);
    if (s3k_badniks::apart(p.i32(8), e.i32(8))<0x30||p.i32(0x20c)!=0||p.u64(0xf0)!=0x1e63a0) return false;
    const int shown = p.u16(0x144);
    return shown==0xf||shown==0x46||shown==0x47||shown==0x4b;
}
/** The shown frame's mark: a step, a shot, an open hatch. */
template <class W> inline bool snail_mark(Ent e, int off, W& w) { return w.frame_char(e, off, e.i32(off+8))=='1'; }
template <class W> inline void snail_clack(W& w) { w.play(w.st(kDenden).u16(kSnailClack)); }
template <class W> inline void snail_crawl(Ent e, int by, W& w) {
    w.process(e, kSnailBody);
    if (snail_mark(e, kSnailBody, w)) e.i16(0xe) += by;
    if (last_frame(e, kSnailBody, w)) {
        snail_show(e, kSnailHatch, 3, w);
        set_state(e, kSnailState, kSnailOpen);
        snail_clack(w);
    }
    if (!snail_scared(e, w)) return;   // into its shell, and then on with what it did
    for (int k : {0, 8}) e.u64(kSnailKept+k) = static_cast<std::uint64_t>(e.u64(kSnailState+k));
    snail_show(e, kSnailCurl, 1, w);
    set_state(e, kSnailState, kSnailCurled);
}
template <class W> inline void snail_shoot(Ent e, W& w) {
    w.process(e, kSnailTop);
    w.process(e, kSnailBottom);
    const int gun = snail_mark(e, kSnailTop, w) ? kSnailTop : snail_mark(e, kSnailBottom, w) ? kSnailBottom : 0;
    if (gun!=0) {
        const int frames = w.st(kDenden).u16(kSnailFrames);
        const Ent shot = w.create(kDebris, 1, e.i32(8), e.i32(0xc));
        w.anim(shot, s3k_fragments::kSprite, frames, 8, true, 0);
        shot.i32(s3k_fragments::kHurts) = 1;
        const bool right = e.u8(0x56)!=0;
        shot.i32(0x18) = right ? 0x20000 : -0x20000;
        shot.i32(0x1c) = gun==kSnailBottom ? 0x10000 : -0x10000;
        const int ahead = w.pivot(e, gun, frames).x;
        shot.i16(0xa) += right ? -ahead : ahead;
        if (gun==kSnailBottom) shot.i16(0xe) += w.pivot(e, kSnailBottom, frames).y+1;
        w.play(w.st(kDenden).u16(kSnailShot));
    }
    if (!last_frame(e, kSnailBottom, w)) return;
    snail_show(e, kSnailHatch, 4, w, false);
    set_state(e, kSnailState, kSnailClose);
    snail_clack(w);
}
template <class W> inline void snail_state(Ent e, W& w) {
    switch (next_state(e, kSnailState)) {
        case kSnailInit:
            e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kSnailWay));
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            snail_show(e, kSnailBody, 0, w);
            snail_show(e, kSnailHatch, 3, w);
            snail_show(e, kSnailTop, 6, w);
            snail_show(e, kSnailBottom, 7, w);
            snail_show(e, kSnailCurl, 1, w);
            set_state(e, kSnailState, kSnailUncurl);
            break;
        case kSnailUncurl:
            w.process(e, kSnailBody);
            if (!last_frame(e, kSnailBody, w)) break;
            snail_show(e, kSnailBody, 2, w);
            set_state(e, kSnailState, kSnailUp);
            break;
        case kSnailUp: snail_crawl(e, -1, w); break;
        case kSnailDown: snail_crawl(e, 1, w); break;
        case kSnailOpen:
            w.process(e, kSnailHatch);
            if (!last_frame(e, kSnailHatch, w)) break;
            snail_show(e, kSnailTop, 6, w);
            snail_show(e, kSnailBottom, 7, w);
            set_state(e, kSnailState, kSnailShoot);
            break;
        case kSnailShoot: snail_shoot(e, w); break;
        case kSnailClose: {
            w.process(e, kSnailHatch);
            if (!last_frame(e, kSnailHatch, w)) break;
            const bool was_up = e.u16(kSnailBody+0xc)==2;
            snail_show(e, kSnailBody, was_up ? 5 : 2, w);
            set_state(e, kSnailState, was_up ? kSnailDown : kSnailUp);
            break;
        }
        case kSnailCurled:
            w.process(e, kSnailCurl);
            if (e.i32(kSnailCurl+8)==e.u16(kSnailCurl+0x16)>>1&&snail_scared(e, w))
                w.anim(e, kSnailCurl, w.st(kDenden).u16(kSnailFrames), 1, true, e.i32(kSnailCurl+8));
            if (last_frame(e, kSnailCurl, w))
                for (int k : {0, 8}) e.u64(kSnailState+k) = static_cast<std::uint64_t>(e.u64(kSnailKept+k));
            break;
        default: break;
    }
}
template <class W> inline void snail_update(Ent e, W& w) {
    snail_state(e, w);
    const bool curled = e.u64(kSnailState)==kSnailCurled;
    const int shown = curled ? kSnailCurl : kSnailBody;
    w.anim(e, kSnailShown, w.st(kDenden).u16(kSnailFrames), e.u16(shown+0xc), true, e.i32(shown+8));
    s3k_badniks::step(e);
    const int hatch = e.u16(kSnailHatch+0xc);
    const bool closed = curled||((hatch==3||hatch==4)&&snail_mark(e, kSnailHatch, w));
    w.each(kPlayer, false, [&](Ent p) {
        const int rest = kSnailRest+4*p.u16(0x196);
        if (e.i32(rest)>0) e.i32(rest) -= 1;
        if (w.check(kBadnikTouch, p, e, s3k_badniks::box(w.st(kDenden), kSnailBox))==0) return;
        if (closed&&p.i32(kPHyper)!=2) {
            if (e.i32(rest)>0||!w.boss_hit(p, e)) return;
            e.i32(rest) = 0x1e;
            w.play(w.st(kDenden).u16(kSnailPing));
        } else if (w.badnik_break(p, e, 0)) {
            w.reset(e);
        }
    });
    badnik_home(e, kSnailStart, kSnailState, kSnailInit, w);
}

}  // namespace s3k_lbz
