// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "flame_mobile.hpp"
#include "hcz_bars.hpp"

namespace s3k_shaker {

using namespace s3k_raw;
using s3k_bars::kPlayerStatic;
using s3k_conveyor::kGravityNone;
using s3k_conveyor::kPFrames;
using s3k_conveyor::kPlayerAir;
using s3k_conveyor::kPSprite;
using s3k_conveyor::kSide;
using s3k_conveyor::Point;
using s3k_conveyor::point;
using s3k_conveyor::put;
using s3k_conveyor::wrap;

// The body's states.
constexpr std::uint64_t kWait = 0x142c70, kAscend = 0x143c00, kAscendConnect = 0x143aa0, kAscendUp = 0x143b60, kDie = 0x143c50;
constexpr std::uint64_t kFloor = 0x143c80, kIntroAscend = 0x143d10, kIntroDescend = 0x143d90, kIntroPresent = 0x143e00;
constexpr std::uint64_t kMove = 0x143e60, kFall = 0x143ea0, kPrepare = 0x143ee0, kPause = 0x143fc0, kDescend = 0x144010;
constexpr std::uint64_t kSitAscend = 0x143810, kSitAscended = 0x143840, kSitConnect = 0x1438a0, kSitDisconnect = 0x143920;
constexpr std::uint64_t kSitReady = 0x143980, kSitStart = 0x1439e0, kSitStop = 0x143a40, kFallApart = 0x141760;
// The agitator's, and the players' in it.
constexpr std::uint64_t kAgInit = 0x142ea0, kAgMain = 0x1432c0, kAgSpin = 0x143430, kAgDown = 0x143700, kAgUp = 0x143780;
constexpr std::uint64_t kInPull = 0x142c90, kPlayerDeath = 0x1e7f80, kGravity = 0x1e31e0;
constexpr std::uint64_t kRockets = 0x142710, kSpin = 0x144110, kSpinSlower = 0x144180, kSpinDown = 0x1441f0, kSpinWait = 0x1442a0;
constexpr std::uint64_t kStop = 0x144310, kStopWait = 0x1443a0, kStart2 = 0x1443e0, kStart3 = 0x144450, kStop1 = 0x1444c0;
constexpr std::uint64_t kStop2 = 0x144540, kStart1 = 0x144580;
// The Waters it makes, and the act's end.
constexpr std::uint64_t kBubble = 0x144780, kBubbleIn = 0x144800, kBubbleOut = 0x144870, kSplashLater = 0x1448e0, kWaterSplash = 0x1ba580;
constexpr std::uint64_t kToAct2 = 0x14b180;

constexpr int kBody = 0x60, kNext = 0x70, kFrames = 0x80, kTop = 0x84, kBodySprite = 0x88, kTurnX = 0xa8, kPlace = 0xac, kDives = 0xad;
constexpr int kSplashed = 0xae, kFlame = 0xaf, kBeaten = 0xb0, kAgitator = 0xb8, kSpins = 0xda, kAgSprite = 0xe8;
constexpr int kRocketsState = 0x118, kRocket = 0x128, kRocketSize = 0x28, kTurning = 0x180, kRocketSprite = 0x188, kRocketFlame = 0x1a8;
constexpr int kHealth = 0x1c8, kFlash = 0x1c9, kHit = 0x1ca, kEnd = 0x1cb;
constexpr int kRState = 0x130, kRNext = 0x140, kRFrames = 0x150, kRAngle = 0x152, kRSpeed = 0x153, kRFlame = 0x154, kRHurts = 0x155;   // of the first
// The static.
constexpr int kPlaces = 4, kHome = 0x14, kSprites = 0x64, kHitBox = 0x66, kArena = 0x6e, kSfxHit = 0x7a, kSfxClose = 0x7c, kSfxFire = 0x7e;
constexpr int kSfxWash = 0x80, kSfxPush = 0x82, kHomeX = 0x84;
// A Water's: its timer, its animator, who made it.
constexpr int kWTimer = 0x9c, kWSprite = 0x108, kWOwner = 0x88;
constexpr int kPPulled = 0x308;   // a player's speed and place in the pull

constexpr float kMusicSpeed = 0.0175f;

inline void static_load(Static s) {
    std::memset(s.at(0), 0, 0x88);
    constexpr std::uint8_t places[16] = {0xa0, 2, 0x60, 2, 0xa0, 1, 0xa0, 2, 0x60, 1, 0x60, 2, 0xa0, 1, 0x60, 1};   // x, dives
    std::memcpy(s.at(kPlaces), places, sizeof(places));
    // Eight speeds nothing uses.
    constexpr std::int32_t speeds[17] = {-0x240000, -0x80000, 0, 0x80000, 0, -0xc0000, 0x300000, 0xc0000, 0x300000,
                                         -0xc0000, -0xc0000, -0xc0000, 0xc0000, 0xc0000, -0xc0000, 0xc0000, 0xc0000};
    for (int i = 0; i<17; ++i) s.i32(0x20+4*i) = speeds[i];
    s.u16(kSprites) = 0xffff;
    for (int off = 0x76; off<0x84; off += 2) s.u16(off) = 0xffff;
}
template <class W> inline void stage_load(W& w) {
    const Static s = w.st(kBigShaker);
    s.u16(kSprites) = w.sprites("BigShaker.bin");
    s.u16(0x76) = w.sfx("3K_HCZ/SmallFan.wav");
    s.u16(0x78) = w.sfx("3K_HCZ/Whirlpool.wav");
    s.u16(kSfxHit) = w.sfx("Stage/BossHit.wav");
    s.u16(kSfxClose) = w.sfx("Stage/HullClose.wav");
    s.u16(kSfxFire) = w.sfx("Stage/Fireball.wav");
    s.u16(kSfxWash) = w.sfx("3K_HCZ/Wash.wav");
    w.stop(s.u16(kSfxWash));
    s.u16(kSfxPush) = w.sfx("Stage/Push.wav");
    constexpr Box boxes[2] = {{-0x18, -0x18, 0x18, 0x18}, {-0x80, 0x20, 0x7f, 0x37}};
    std::memcpy(s.at(kHitBox), boxes, sizeof(boxes));
    w.badnik_class(kBigShaker, 0, 0, 1);
}
inline void clear_state(Ent e, int off) {
    e.u64(off) = 0;
    e.u64(off+8) = 0;
}
template <class W> inline void create(Ent e, W& w) {
    const Static s = w.st(kBigShaker);
    const int frames = s.u16(kSprites);
    w.anim(e, kBodySprite, frames, 0, true, 0);
    w.anim(e, kRocketSprite, frames, 2, true, 0);
    w.anim(e, kAgSprite, frames, 4, true, 0);
    w.anim(e, kRocketFlame, frames, 3, true, 0);
    if (!w.in_game()) return;
    e.i32(0x44) = 1;
    e.u8(0x54) = 5;
    e.u16(0x22) = 0x80;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    s.i32(kHome) = e.i32(8);
    s.i32(kHome+4) = e.i32(0xc);
    s.u16(kHomeX) = e.u16(0xa);
    e.i16(0xe) -= 0x148;
    e.i32(kTop) = e.i32(0xc);
    clear_state(e, kBody);
    clear_state(e, kAgitator);
    set_state(e, kAgitator, kAgInit);
    e.u8(kHealth) = 6;
}

// ----------------------------------------------------------------------------------------------------------------- drawing

template <class W> inline bool every_other(W& w) { return w.zone().i32(0x14c)%2==1; }
/** Of a rocket, two to a pair: opposite each other. */
inline int angle_of(Ent e, int rocket) { return e.u8(kRAngle+kRocketSize*(rocket >> 1))+0x80*(rocket & 1); }
/** Where a rocket is: on a slanted line through the body, the second pair's mirrored. */
template <class W> inline Point rocket_place(Ent e, int rocket, int angle, W& w) {
    const std::int64_t by = static_cast<std::int64_t>(w.cos256(angle))*0x1800;
    return {wrap(e.i32(8)+(rocket<2 ? by : -by)), wrap(e.i32(0xc)+by)};
}
template <class W> inline Point draw_rocket(Ent e, int rocket, W& w) {
    const int angle = angle_of(e, rocket) & 0xff, frame = angle >> 4;
    const Point at = rocket_place(e, rocket, angle, w);
    e.u8(kSide) = rocket>1;
    e.i32(kRocketSprite+8) = frame;
    const bool behind = frame<4||frame>12, flame = e.u8(kRFlame+kRocketSize*(rocket >> 1))==1&&every_other(w);
    if (!behind) w.draw_at(e, kRocketSprite, at.x, at.y);
    if (flame) {
        e.i32(kRocketFlame+8) = frame;
        w.draw_at(e, kRocketFlame, at.x, at.y);
    }
    if (behind) w.draw_at(e, kRocketSprite, at.x, at.y);
    e.u8(kSide) = 0;
    return at;
}
/** Colours 0xd1 to 0xdf of the first two palettes, from lines of the third: the hit's, then the usual ones again. */
template <class W> inline void colours(Ent e, int first, int second, W& w) {
    if ((e.u8(kFlash) & 1)==0) return;
    for (int i = 1; i<16; ++i) {
        w.palette(0, 0xd0+i, w.palette_entry(2, first+i));
        w.palette(1, 0xd0+i, w.palette_entry(2, second+i));
    }
}
template <class W> inline void draw(Ent e, W& w) {
    colours(e, 0x00, 0x20, w);
    if (e.i8(kEnd)<0x78) {
        const Static s = w.st(kBigShaker);
        w.draw_at(e, kAgSprite, s.i32(kHome), s.i32(kHome+4));
    }
    const auto rockets = [&](bool behind) {
        if (e.u8(kBeaten)!=0) return;
        for (int i = 0; i<4; ++i) {
            e.u8(kRocket) = i>1;
            if (((angle_of(e, i) & 0xff)>0x80)==behind) draw_rocket(e, i, w);
        }
    };
    if (e.u64(kBody)!=0) {
        rockets(true);
        if (e.u8(kFlame)==1&&every_other(w)) {
            e.i32(kBodySprite+8) = 1;
            w.draw(e, kBodySprite);
        }
        e.i32(kBodySprite+8) = 0;
        w.draw(e, kBodySprite);
        rockets(false);
    }
    colours(e, 0x10, 0x30, w);
}

// ------------------------------------------------------------------------------------------------------------- the rockets

inline void rocket_turn(Ent e, int r) { e.u8(kRAngle+r) += e.u8(kRSpeed+r); }
/** To @p next after @p frames, turning until then, or standing. */
inline void rocket_then(Ent e, int r, std::uint64_t next, int frames, bool turning = true) {
    e.u16(kRFrames+r) = static_cast<std::uint16_t>(frames);
    set_state(e, kRNext+r, next);
    set_state(e, kRState+r, turning ? kSpinWait : kStopWait);
}
template <class W> inline void rocket_run(Ent e, int which, std::uint64_t state, W& w) {
    const int r = kRocketSize*which;
    switch (state) {
        case kStop:   // not turning, until the body wants them to
            if (e.u8(kTurning)==0) return;
            e.u8(kRSpeed+r) = 1;
            rocket_then(e, r, kStart1, 0x3f, which==0);
            break;
        case kStart1: rocket_then(e, r, kStart2, 0x3f); break;
        case kStart2:
            e.u8(kRSpeed+r) = 2;
            e.u8(kRHurts+r) = 1;
            rocket_then(e, r, kStart3, 0x1f);
            break;
        case kStart3:
            set_state(e, kRState+r, kSpin);
            e.u8(kRSpeed+r) = 4;
            e.u8(kRFlame+r) = 1;
            w.play(w.st(kBigShaker).u16(kSfxPush));
            break;
        case kSpin:
            rocket_turn(e, r);
            if (e.u8(kTurning)==0) set_state(e, kRState+r, kSpinDown);
            break;
        case kSpinDown:   // on until it is where it can stop
            rocket_turn(e, r);
            if (e.u8(kRAngle+r)!=(which==0 ? 0 : 0xc0)) return;
            e.u8(kRSpeed+r) = 2;
            e.u8(kRFlame+r) = 0;
            rocket_then(e, r, kSpinSlower, 0x1f);
            e.u8(kRHurts+r) = 0;
            break;
        case kSpinSlower:
            e.u8(kRSpeed+r) = 2;
            rocket_then(e, r, kStop1, 0x1f);
            break;
        case kStop1:
            e.u8(kRSpeed+r) = 1;
            rocket_then(e, r, kStop2, 0x3f, which!=0);
            break;
        case kStop2: set_state(e, kRState+r, kStop); break;
        case kSpinWait:
        case kStopWait:
            if (state==kSpinWait) rocket_turn(e, r);
            e.i16(kRFrames+r) -= 1;
            if (e.i16(kRFrames+r)<0) rocket_run(e, which, next_state(e, kRNext+r), w);
            break;
        default: break;
    }
}
template <class W> inline void scatter(Ent d, int index, W& w) {
    const Static speeds = w.st(kDebris);
    const std::int32_t vx = speeds.i32(0x238+8*index);
    d.i32(0xf4) = 0x3800;
    d.i32(0x18) = d.u8(kSide) & 1 ? wrap(-static_cast<std::int64_t>(vx)) : vx;
    d.i32(0x1c) = static_cast<std::int32_t>(speeds.i32(0x23c+8*index));
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    d.i32(0x20) = 0x400000;
    d.i32(0x24) = 0x400000;
    d.i32(0xf8) = 1;
}
template <class W> inline void rockets(Ent e, W& w) {
    for (int i = 0; i<2; ++i) {
        e.u8(kRocket) = i!=0;
        rocket_run(e, i, next_state(e, kRState+kRocketSize*i), w);
    }
    if (e.u8(kBeaten)==0) return;
    for (int i = 0; i<4; ++i) {
        e.u8(kRocket) = i>1;
        const Point at = draw_rocket(e, i, w);
        const Ent d = w.create(kDebris, 2, at.x, at.y);
        w.anim(d, 0x70, w.st(kBigShaker).u16(kSprites), 2, true, e.i32(kRocketSprite+8));
        if (w.frame_width(d, 0x70, w.st(kBigShaker).u16(kSprites))==0) d.i32(0x78) = d.u16(0x86)-1;   // an empty frame: the last one
        scatter(d, i, w);
    }
    set_state(e, kRocketsState, 0);
}
/** whether a rocket hurt someone. */
template <class W> inline bool rockets_hit(Ent e, W& w) {
    const std::uint8_t side = e.u8(kSide);
    bool hit = false;
    e.u8(kSide) = 0;
    for (int i = 0; i<4; ++i) {
        if (e.u8(kRHurts+kRocketSize*(i >> 1))==0) continue;
        const Point at = rocket_place(e, i, angle_of(e, i), w);
        if (e.u8(kFlash)!=0) continue;
        const int dx = (at.x >> 16)-e.i16(0xa), dy = (at.y >> 16)-e.i16(0xe);
        const auto px = [](int v) { return static_cast<std::int16_t>(v); };
        const Box box{px(dx-8), px(dy-8), px(dx+8), px(dy+8)};
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, box)!=0) hit = w.check_hit(p, e);
        });
    }
    e.u8(kSide) = side;
    return hit;
}

// ------------------------------------------------------------------------------------------------------------ the agitator

/** a player or a bubble pulled round the agitator's middle; before it or behind it by the way it moves. */
template <class W> inline void pull(Ent e, W& w) {
    const Static s = w.st(kBigShaker);
    const bool player = w.is(e, kPlayer);
    std::int32_t vx = e.i32(0x18);
    const auto dx = static_cast<std::int16_t>(e.i16(0xa)-s.i16(kHome+2));
    if (player) {
        vx = e.i32(kPPulled);
        if (e.i16(kPPulled+6)==e.i16(0xa)) e.i32(8) = e.i32(kPPulled+4);   // not moved since: his exact place again
    }
    const int far = dx<0 ? -dx : dx;
    if (far<=3) vx = wrap(static_cast<std::int64_t>(vx)+(vx>0 ? 0x4000 : -0x4000));
    else vx = wrap(static_cast<std::int64_t>(far<=0x70 ? vx : 0)+(dx>0 ? -0x4000 : 0x4000));
    const auto dy = static_cast<std::int16_t>(e.i16(0xe)-s.i16(kHome+6));
    e.i32(8) += vx;
    e.i32(0xc) += dy<-0x10 ? 0x8000 : dy>0x10 ? -0x8000 : 0;
    e.i32(player ? kPPulled : 0x18) = vx;
    if (player) e.i32(kPPulled+4) = e.i32(8);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(vx<0 ? 0x25e : 0x25f));
}
/** He falls out of the pull. */
template <class W> inline bool let_go(Ent p, W& w) {
    if (p.u64(0xf0)!=kInPull) return false;
    set_state(p, 0xf0, kPlayerAir);
    set_state(p, 0x120, kGravity);
    p.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    return true;
}
template <class W> inline void ag_start(Ent e, W& w) {   // until the first player is in the arena
    const Static s = w.st(kBigShaker);
    if (w.place_on_screen(e, s.i32(kHome), s.i32(kHome+4))&&e.u8(kEnd)==0) e.u8(kEnd) = 0;
    const int dx = s.i16(kHome+2)-e.i16(0xa), dy = s.i16(kHome+6)-e.i16(0xe);
    const Box arena = w.box_at(s.address(kArena));
    const auto px = [](int v) { return static_cast<std::int16_t>(v); };
    if (w.check(kTouch, w.entity(0), e, {px(arena.left+dx), px(arena.top+dy), px(arena.right+dx), px(arena.bottom+dy)})==0) return;
    w.music_transition(3, kMusicSpeed);
    set_state(e, kBody, kIntroDescend);
    set_state(e, kRocketsState, kRockets);
    for (int i = 0; i<2; ++i) set_state(e, kRState+kRocketSize*i, kStop);
    set_state(e, kAgitator, kAgMain);
    e.u8(kEnd) = 0;
}
template <class W> inline void ag_main(Ent e, W& w) {
    if (e.u8(kSpins)==0) return;
    set_state(e, kAgitator, kAgUp);
    w.play(w.st(kHCZLargeFan).u16(8));
    const Static s = w.st(kBigShaker);
    for (int i = 0; i<30; ++i) {
        const Ent b = w.create(kWater, 7, s.i32(kHome), s.i32(kHome+4));
        set_state(b, 0x60, kBubbleIn);
        const int look = w.rand(0, 0xffff) & 0x3f;
        b.i16(0xa) += static_cast<std::int8_t>(w.rand(0, 0xffff));
        b.i16(0xe) += look-8;
        w.anim(b, kWSprite, s.u16(kSprites), 5, true, look & 3);
        b.i32(kWTimer) = 0x1f;
        b.u8(0x5c) = 0;
        b.u64(kWOwner) = e.address();
    }
}
template <class W> inline void ag_spin(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0xc)<w.st(kWater).i32(4)||p.u64(0xf0)==kPlayerDeath) {
            if (let_go(p, w)) p.i32(0x18) = p.i32(kPPulled);
            return;
        }
        p.i32(0x50) = 0;
        p.u64(0x78) = 0;
        pull(p, w);
        if (p.u64(0xf0)==kInPull) return;
        set_state(p, 0xf0, kInPull);
        set_state(p, 0x120, kGravityNone);
        set_state(p, 0x110, 0);
        set_state(p, 0x100, 0);
        w.anim(p, kPSprite, p.u16(kPFrames), 0x1e, true, 0);
        p.u64(0x18) = 0;
        p.i32(0x34) = 0;
    });
    if (e.u8(kSpins)!=0) {
        w.process(e, kAgSprite);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (let_go(p, w)) p.i32(0x18) = p.i32(kPPulled);
    });
    set_state(e, kAgitator, kAgDown);
    w.stop(w.st(kBigShaker).u16(kSfxWash));
}
template <class W> inline void ag_run(Ent e, std::uint64_t state, W& w) {
    const Ref<std::uint16_t> speed = e.u16(kAgSprite+0x10);
    switch (state) {
        case kAgInit: ag_start(e, w); break;
        case kAgMain: ag_main(e, w); break;
        case kAgSpin: ag_spin(e, w); break;
        case kAgUp:
            if (speed<0x80) {
                speed += 1;
            } else {
                set_state(e, kAgitator, kAgSpin);
                w.play_loop(w.st(kBigShaker).u16(kSfxWash), 1);
            }
            w.process(e, kAgSprite);
            break;
        case kAgDown:
            w.process(e, kAgSprite);
            if (speed>0x20) speed -= 1;
            else if (e.i32(kAgSprite+8)==0) set_state(e, kAgitator, kAgMain);
            break;
        default: break;
    }
}
/** The states of the Waters it makes. */
template <class W> inline bool water_state(Ent b, std::uint64_t state, W& w) {
    const auto blink = [&] {
        pull(b, w);
        const std::int32_t t = b.i32(kWTimer);
        b.u8(0x5d) = ~t & 1;
        b.i32(kWTimer) = t-1;
        return t-1<0;
    };
    switch (state) {
        case kBubbleIn:
            if (blink()) {
                b.u8(0x5d) = 1;
                set_state(b, 0x60, kBubble);
            }
            return true;
        case kBubble: {
            const std::uint64_t agitator = entity_at(b.u64(kWOwner)).u64(kAgitator);
            if (agitator!=kAgSpin&&agitator!=kAgUp) {
                set_state(b, 0x60, kBubbleOut);
                b.i32(kWTimer) = 0x1f;
            } else {
                pull(b, w);
            }
            return true;
        }
        case kBubbleOut:
            if (blink()) w.reset(b);
            return true;
        case kSplashLater:
            b.i32(kWTimer) -= 1;
            if (b.i32(kWTimer)>=0) return true;
            b.u8(0x5d) = 1;
            set_state(b, 0x60, kWaterSplash);
            return true;
        default: return false;
    }
}

// --------------------------------------------------------------------------------------------------------------- the body

template <class W> inline void splash(Ent e, W& w) {   // three, the outer ones later
    const Static water = w.st(kWater);
    e.u8(kSplashed) = 1;
    w.play(water.u16(0xa2));
    for (int i = 0; i<3; ++i) {
        const Ent s = w.create(kWater, 6, wrap(e.i32(8)+(i-1)*0x100000LL), e.i32(0xc));
        set_state(s, 0x60, kSplashLater);
        s.u8(0x5d) = 0;
        s.i32(kWTimer) = i==1 ? 0 : 7;
        w.anim(s, kWSprite, water.u16(0x8c), 1, true, 1);
    }
}
inline void fly(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
/** @p state for @p frames, then @p next. */
inline void body_then(Ent e, std::uint64_t state, int frames, std::uint64_t next) {
    e.u16(kFrames) = static_cast<std::uint16_t>(frames);
    set_state(e, kNext, next);
    set_state(e, kBody, state);
}
/** The players let go, the wash stops, the parts fly off; the sign falls once it is gone for a while. */
template <class W> inline void fall_apart(Ent e, W& w) {
    e.u8(kEnd) += 1;
    if (e.u8(kEnd)==1) {
        const Static s = w.st(kBigShaker);
        const auto parts = [&](Point at, int count, int animation, int first) {
            for (int i = 0; i<count; ++i) {
                const Ent d = w.create(kDebris, 2, at.x, at.y);
                w.anim(d, 0x70, s.u16(kSprites), animation, true, i);
                scatter(d, first+i, w);
            }
        };
        parts(point(e), 4, 1, 8);
        parts({s.i32(kHome), s.i32(kHome+4)}, 5, 6, 7);
        e.u8(0x5d) = 0;
    }
    if (e.i8(kEnd)<0x78) return;
    w.signpost_drop(e.i32(8));
    if (w.first_act()) {
        const auto zone = w.zone();
        zone.i32(0x18) = 1;
        set_state(zone, 8, kToAct2);
    }
    set_state(e, kBody, 0);
    e.u8(kEnd) = 0;
}
template <class W> inline void body_run(Ent e, std::uint64_t state, W& w) {
    const Static s = w.st(kBigShaker);
    const auto fire = [&] { w.play(s.u16(kSfxFire)); };
    const auto wait_over = [&] {
        e.i16(kFrames) -= 1;
        if (e.i16(kFrames)<0) body_run(e, next_state(e, kNext), w);
    };
    const int fg = static_cast<std::uint16_t>((w.zone().u8(0x242) & 0x1f)<16 ? 1 << (w.zone().u8(0x242) & 0x1f) : 0);
    switch (state) {
        case kWait: wait_over(); break;
        case kMove:
            fly(e);
            wait_over();
            break;
        case kFall:
            e.i32(0x1c) += 0x2000;
            fly(e);
            wait_over();
            break;
        case kFloor:
            fly(e);
            w.tile_grip(e, fg, 0, 0, 0x10000, 0x280000, 8);
            wait_over();
            break;
        case kDie: wait_over(); break;
        case kFallApart: fall_apart(e, w); break;

        case kIntroDescend:
            e.u8(kTurning) = 1;
            e.i32(0x1c) = 0x10000;
            e.u8(kFlame) = 1;
            body_then(e, kMove, 0xdf, kIntroPresent);
            break;
        case kIntroPresent:
            e.i32(0x1c) = 0;
            body_then(e, kWait, 0x3b, kIntroAscend);
            break;
        case kIntroAscend:
            e.i32(0x1c) = -0x40000;
            body_then(e, kMove, 0x37, kPause);
            fire();
            break;
        case kPause: body_then(e, kWait, 0x3b, kPrepare); break;

        case kPrepare: {   // above the next of the eight places
            const int place = kPlaces+2*e.u8(kPlace);
            e.i32(kTurnX) = s.i8(place)>0 ? -0x40000 : 0x40000;
            e.i16(0xa) = static_cast<std::int16_t>(s.i8(place)+s.i16(kHomeX));
            e.u8(kDives) = static_cast<std::uint8_t>(s.u8(place+1)-1);
            e.u8(kPlace) = (e.u8(kPlace)+1) & 7;
            w.play(w.player_sfx(0x124e));
            e.u8(kSplashed) = 0;
            e.u8(kFlame) = 0;
            e.i32(0x1c) = 0x40000;
            set_state(e, kBody, kDescend);
            break;
        }
        case kDescend:
            if (e.u8(kSplashed)==0&&e.i32(0xc)>=w.st(kWater).i32(4)) splash(e, w);
            fly(e);
            if (!w.tile_collision(e, fg, 0, 0, 0x10000, 0x280000, true)) break;
            e.i32(0x18) = e.i32(kTurnX);
            e.i32(kTurnX) = wrap(-static_cast<std::int64_t>(e.i32(kTurnX)));
            e.i32(0x1c) = 0;
            body_then(e, kFloor, 0x2f, kAscend);
            e.u8(kSplashed) = 0;
            break;
        case kAscend:   // the last dive of a place ends on the agitator
            e.i32(0x1c) = -0x40000;
            e.i32(0x18) = 0;
            e.u8(kDives) -= 1;
            set_state(e, kBody, e.i8(kDives)>=0 ? kAscendUp : kAscendConnect);
            break;
        case kAscendUp:
        case kAscendConnect: {
            if (e.u8(kSplashed)==0&&w.st(kWater).i32(4)>=e.i32(0xc)) splash(e, w);
            fly(e);
            const int stop = e.i16(kTop+2)+(state==kAscendConnect ? 0x108 : 0);
            if (e.i16(0xe)>=stop) break;
            e.u8(kSplashed) = 0;
            if (state==kAscendUp) {
                w.play(w.player_sfx(0x124e));
                e.i32(0x1c) = 0x40000;
                set_state(e, kBody, kDescend);
            } else {
                e.i16(0xe) = static_cast<std::int16_t>(stop);
                e.i32(0x18) = e.i32(kTurnX)<0 ? -0x18000 : 0x18000;
                body_then(e, kFall, 0x3f, kSitConnect);
            }
            break;
        }

        case kSitConnect:
            w.play(s.u16(kSfxClose));
            e.u8(kTurning) = 0;
            body_then(e, kWait, 0x9f, kSitStart);
            e.i32(0x18) = 0;
            break;
        case kSitStart:
            e.u8(kSpins) = 1;
            body_then(e, kWait, 0x17f, kSitStop);
            break;
        case kSitStop:
            e.u8(kSpins) = 0;
            body_then(e, kWait, 0x7f, kSitReady);
            break;
        case kSitReady:
            e.u8(kTurning) = 1;
            body_then(e, kWait, 0x3f, kSitDisconnect);
            break;
        case kSitDisconnect:
            e.i32(0x1c) = -0x2000;
            body_then(e, kMove, 0x7f, kSitAscended);
            break;
        case kSitAscended:
            set_state(e, kBody, kSitAscend);
            e.u8(kFlame) = 1;
            e.i32(0x1c) = -0x40000;
            fire();
            break;
        case kSitAscend:
            fly(e);
            if (e.i16(0xe)<e.i16(kTop+2)) body_run(e, kPrepare, w);
            break;
        default: break;
    }
}
template <class W> inline void check_hits(Ent e, W& w) {
    const Static s = w.st(kBigShaker);
    if (e.u8(kHit)==0)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, w.box_at(s.address(kHitBox)))==0||!w.boss_hit(p, e)) return;
            e.u8(kHealth) -= 1;
            e.u8(kHit) = 1;
        });
    if (e.u8(kHit)!=1) return;
    if (e.i8(kHealth)>0) {
        if (e.u8(kFlash)==0) {
            e.u8(kFlash) = 0x20;
            w.play(s.u16(kSfxHit));
        }
        e.u8(kFlash) -= 1;
        if (e.u8(kFlash)==0) e.u8(kHit) = 0;
        return;
    }
    set_state(e, kBody, kDie);
    set_state(e, kNext, kFallApart);
    e.u8(kBeaten) = 1;
    e.u16(kFrames) = 0x3f;
    e.u8(kEnd) = 0;
    w.stop_clock();
    w.music_transition(0, kMusicSpeed);
    s3k_flame_mobile::explosion_spawner(Ent{}, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x60, 3, 2, w);
    w.give_score(w.entity(0), 1000);
}
template <class W> inline void update(Ent e, W& w) {
    if (e.u64(kBody)!=0) body_run(e, next_state(e, kBody), w);
    if (next_state(e, kRocketsState)==kRockets) rockets(e, w);
    ag_run(e, next_state(e, kAgitator), w);
    if (e.u64(kAgitator)!=0&&e.u8(kBeaten)==1) {
        set_state(e, kAgitator, 0);
        w.each(kPlayer, false, [&](Ent p) { let_go(p, w); });
        w.stop(w.st(kBigShaker).u16(kSfxWash));
    }
    if (e.u64(kRocketsState)!=0&&rockets_hit(e, w)) return;
    if (e.u64(kBody)!=kDie&&e.u64(kBody)!=0) check_hits(e, w);
}

}  // namespace s3k_shaker
