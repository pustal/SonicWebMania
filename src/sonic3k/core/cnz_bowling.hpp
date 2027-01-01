// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <array>

#include "cnz_setup.hpp"
#include "drill_mobile.hpp"
#include "flame_mobile.hpp"

namespace s3k_cnz {

constexpr std::uint64_t kBowlSetup = 0x206350, kBowlSpawn = 0x205ea0, kBowlInit = 0x206160, kBowlDescend = 0x206120, kBowlHover = 0x205dd0,
                        kBowlMove = 0x206230, kBowlMoveStart = 0x205b30, kBowlTurn = 0x205980, kBowlOpening = 0x206300, kBowlOpen = 0x205bb0,
                        kBowlWaitHit = 0x206da0, kBowlClosing = 0x2060d0, kBowlClosed = 0x2059b0, kBowlLower = 0x206200, kBowlExplode = 0x205a20,
                        kBowlWait = 0x206d70;
constexpr std::uint64_t kTopWait = 0x206690, kTopSpeedUp = 0x206cd0, kTopGo = 0x205f10, kTopBounce = 0x206710;
constexpr std::uint64_t kSparkStart = 0x205e60, kSparkMain = 0x206580, kSparkOpen = 0x206610, kSparkWall = 0x206e30;
constexpr std::uint64_t kJumpRoll = 0x1ebb40, kClimbing = 0x1e6c50, kDropping = 0x1e8fc0;

enum BowlPart : int { kBowlStarts, kBowlBody, kBowlTop, kBowlSpark, kBowlWallSpark, kBowlBeaten };
constexpr int kBowlSprite = 0x60, kTopFrameTime = 0x80, kTopRounds = 0x81, kBowlPart = 0x82, kBowlState = 0x88, kBowlSaved = 0x98, kBowlNext = 0xa8,
              kBowlTimer = 0xb8, kBowlBox = 0xba, kBowlAccel = 0xc4, kBowlSpeed = 0xc8, kBowlMost = 0xcc, kBowlWay = 0xd0, kBowlTurns = 0xd4,
              kBowlRows = 0xd5, kBowlLowerTime = 0xd6, kTopMoved = 0xd8, kTopAt = 0xe0, kBowlParent = 0xe8, kBowlOff = 0xf0;
// The static's.
constexpr int kBowlActive = 4, kBowlSprites = 6, kBowlSfx = 8, kBowlLayer = 0xa, kBowlHurtBox = 0xc, kBowlHits = 0x14, kBowlFlash = 0x15,
              kBowlPause = 0x16, kBowlPhase = 0x18, kBowlShaft = 0x1c, kBowlFree = 0x20, kBowlIsOpen = 0x21, kBowlStruck = 0x22, kBowlSeen = 0x23,
              kBowlGone = 0x24, kBowlBlown = 0x25, kBowlLamp = 0x26, kBowlLampTime = 0x27, kBowlLampAt = 0x28, kBowlBroken = 0x29;
constexpr int kBowlColour = 0xda, kBowlColours = 0xd0;

template <class W> inline Static bowling(W& w) { return w.st(kBowlingSpin); }
template <class W> inline void bowl_show(Ent e, int animation, bool force, int frame, W& w) {
    w.anim(e, kBowlSprite, bowling(w).u16(kBowlSprites), animation, force, frame);
}
inline Ent bowl_parent(Ent e) { return entity_at(e.u64(kBowlParent)); }
inline void bowl_box(Ent e) {
    const Box box{-16, -8, 16, 8};
    std::memcpy(e.at(kBowlBox), &box, sizeof(box));
}
inline void bowl_lamp(Static st, int sequence) {
    st.u8(kBowlLamp) = static_cast<std::uint8_t>(sequence);
    st.u8(kBowlLampAt) = 0;
    st.u8(kBowlLampTime) = 0;
}
inline void bowl_steps(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}

inline void bowl_static_load(Static st) {
    std::memset(st.p, 0, 0x2c);
    st.i32(kBowlSprites) = -1;
}
template <class W> inline void bowl_stage_load(W& w) {
    const Static st = bowling(w);
    st.u16(kBowlSprites) = w.sprites("BowlingSpin.bin");
    st.u16(kBowlSfx) = w.sfx("Stage/BossHit.wav");
    const Box box{-16, -24, 16, 24};
    std::memcpy(st.at(kBowlHurtBox), &box, sizeof(box));
    st.u16(kBowlLayer) = static_cast<std::uint16_t>(w.layer_called("Move"));
    st.i32(kBowlShaft) = 0;
    for (int off : {kBowlActive, 0x17, kBowlPhase, kBowlFree, kBowlIsOpen, kBowlStruck, kBowlSeen, kBowlGone, kBowlBlown, kBowlLamp, kBowlLampTime, kBowlLampAt,
                    kBowlBroken})
        st.u8(off) = 0;
}
/** @p part other than 0 is that of a created one. */
template <class W> inline void bowl_create(Ent e, int part, W& w) {
    e.u8(kBowlPart) = static_cast<std::uint8_t>(part);
    switch (part & 0xff) {
        case kBowlStarts:
            bowling(w).u8(kBowlActive) = 1;
            e.i32(0x44) = 1;
            e.u8(0x54) = 5;
            e.i32(0x20) = 0x800000;
            set_state(e, kBowlState, kBowlSetup);
            break;
        case kBowlBody:
        case kBowlTop: {
            const bool top = (part & 0xff)==kBowlTop;
            e.u8(0x54) = 2;
            e.i32(0x44) = 1;
            bowl_show(e, top ? 2 : 0, false, 0, w);
            set_state(e, kBowlState, top ? kTopWait : kBowlInit);
            bowl_box(e);
            if (top) e.u8(0x58) = static_cast<std::uint8_t>(w.zone().u8(0x254));
            break;
        }
        case kBowlSpark: e.u8(0x54) = 2; break;
        case kBowlWallSpark:
            e.u8(0x54) = 2;
            bowl_show(e, 3, false, 0, w);
            e.u8(0x5b) = 1;
            set_state(e, kBowlState, kSparkWall);
            break;
        default: w.reset(e); break;
    }
    if (!w.in_game()) return;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
}

/** A spark that stays at (x, y) from the machine. */
template <class W> inline Ent bowl_spark(Ent e, int animation, int x, int y, W& w) {
    const Ent s = w.create(kBowlingSpin, kBowlSpark, e.i32(8), e.i32(0xc));
    bowl_show(s, animation, false, 0, w);
    s.i32(kBowlOff) = x*0x10000;
    s.i32(kBowlOff+4) = y*0x10000;
    s.i32(8) += s.i32(kBowlOff);
    s.i32(0xc) += s.i32(kBowlOff+4);
    s.u64(kBowlParent) = e.address();
    return s;
}
inline void bowl_follow(Ent s) {
    const Ent e = bowl_parent(s);
    s.i32(8) = static_cast<std::int32_t>(e.i32(8));
    s.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
    s.i32(8) += s.i32(kBowlOff);
    s.i32(0xc) += s.i32(kBowlOff+4);
}
/** the lamp blinks: yellow, blue and dark, the dark for some frames. */
template <class W> inline void bowl_blink(Ent e, W& w) {
    const Static st = bowling(w);
    st.i8(kBowlLampTime) -= 1;
    if (st.i8(kBowlLampTime)>0) return;
    const int sequence = st.u8(kBowlLamp);
    if (sequence<1||sequence>3) return;
    st.u8(kBowlLampAt) += 1;
    int at = st.u8(kBowlLampAt);
    if (sequence==1&&at>=63) {
        bowl_lamp(st, 2);
        for (int side = 0; side<2; ++side) {
            const Ent s = bowl_spark(e, 4+side, side==0 ? -20 : 20, 24, w);
            s.i16(kBowlTimer) = static_cast<std::int16_t>(2*side);
            set_state(s, kBowlState, kBowlWait);
            set_state(s, kBowlNext, kSparkStart);
        }
        return;
    }
    if (sequence==2&&at>=170) {
        bowl_lamp(st, 1);
        return;
    }
    if (sequence==3&&at>=9) st.u8(kBowlLampAt) = static_cast<std::uint8_t>(at = 0);
    const int round = at/3;
    int step = at%3, dark;
    if (sequence==1) dark = round<3 ? 6 : round<6 ? 4 : round<9 ? 2 : 1;
    else if (sequence==3) dark = round==0 ? 2 : round==1 ? 8 : 3;
    else dark = round<49 ? 1 : round<52 ? 2 : 4;
    if (sequence==2&&at>=168) {
        step = 2;
        dark = 96;
    }
    w.palette(0, kBowlColour, step==0 ? 0xe0e0e0 : step==1 ? 0x2020a0 : 0x2000);
    st.u8(kBowlLampTime) = static_cast<std::uint8_t>(step==2 ? dark : 1);
}

/** the top has struck: a hit point less, and the flashing; at the end the machine falls to pieces. */
template <class W> inline void bowl_hits(Ent e, W& w) {
    const Static st = bowling(w);
    if (st.u8(kBowlStruck)==0) return;
    if (st.u8(kBowlFlash)==0) {
        st.i8(kBowlHits) -= 1;
        if (w.scene(kSceneOneHit)!=0) st.i8(kBowlHits) = 0;
        if (st.i8(kBowlHits)<=0) {
            st.u8(kBowlGone) = 1;
            st.u8(kBowlPhase) = 3;
            w.palette(0, kBowlColour, 0x2000);
            s3k_flame_mobile::explosion_spawner(Ent{}, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x60, 3, 2, w);
            e.i16(kBowlTimer) = 0x3f;
            set_state(e, kBowlState, kBowlWait);
            set_state(e, kBowlNext, kBowlExplode);
            w.give_score(w.entity(0), 1000);
            w.stop_clock();
            if (w.scene(kSceneMode3510)==2) w.music_fade(0.0175f);
            else w.music_transition(0, 0.0175f);
            e.u8(kBowlPart) = kBowlBeaten;
            return;
        }
        st.u8(kBowlSeen) = 1;
        st.u8(kBowlFlash) = 0x20;
        w.play(st.u16(kBowlSfx));
    }
    for (int i = 0; i<16; ++i) w.palette(0, kBowlColours+i, w.palette_entry(2, 16*(st.u8(kBowlFlash) & 1)+i));
    st.u8(kBowlFlash) -= 1;
    if (st.u8(kBowlFlash)!=0) return;
    st.u8(kBowlSeen) = 0;
    st.u8(kBowlStruck) = 0;
}
/** the point (x, y) of the top touches the machine; an open one is hit. */
template <class W> inline bool top_strikes(Ent e, int x, int y, W& w) {
    const Static st = bowling(w);
    const auto px = static_cast<std::int16_t>(x), py = static_cast<std::int16_t>(y);
    const Box point{px, py, px, py}, lower{-12, 16, 12, static_cast<std::int16_t>(st.u8(kBowlIsOpen)!=0 ? 72 : 40)};
    if (w.touch_boxes(e, point, bowl_parent(e), {-24, -16, 24, 16})==0&&w.touch_boxes(e, point, bowl_parent(e), lower)==0) return false;
    if (st.u8(kBowlIsOpen)!=0) st.u8(kBowlStruck) = 1;
    return true;
}
/** the block of 32 px at (x, y) breaks; a row of the floor without any left is counted. */
template <class W> inline void top_breaks(std::int32_t x, std::int32_t y, W& w) {
    const auto cell = [](std::int32_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(((v >> 16) & ~31)+16) << 16); };
    s3k_flame_mobile::explosion_spawner(Ent{}, cell(x), cell(y), w.zone().u8(0x25f), 0x10, 0x10, 6, 2, 2, w);
    const Static st = bowling(w);
    const int column = static_cast<int>(static_cast<std::uint32_t>(x) >> 20) & 0xffe, row = static_cast<int>(static_cast<std::uint32_t>(y) >> 20) & 0xffe;
    for (int i = 0; i<4; ++i) w.set_tile(st.u16(kBowlLayer), column+i%2, row+i/2, 0);
    if (st.u8(kBowlBroken)>=4) return;
    int left = 0;
    for (int i = 800; i<824; i += 2) left |= w.tile_at(w.zone().u16(0x246), i, 0x30+2*st.u8(kBowlBroken)) & 0xffff;
    if (left==0) st.u8(kBowlBroken) += 1;
}

/** the top bounces around, with who stands on it. */
template <class W> inline void top_bounce(Ent e, W& w) {
    const Static st = bowling(w);
    if (st.u8(kBowlGone)!=0) {
        s3k_flame_mobile::explosion_spawner(Ent{}, e.i32(8), e.i32(0xc), w.zone().u8(0x25f), 0x10, 0x10, 6, 2, 2, w);
        w.reset(e);
        return;
    }
    for (int k = 0; k<8; k += 4) {
        const std::int32_t from = e.i32(8+k) & ~0xffff;
        e.i32(8+k) = from;
        e.i32(kTopAt+k) += e.i32(0x18+k);
        e.i32(kTopMoved+k) = wrap(static_cast<std::int64_t>(e.i32(kTopAt+k) & ~0xffff)-from);
    }
    Box stand;
    std::memcpy(&stand, e.at(kBowlBox), sizeof(stand));
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kPlatform, p, e, stand)==0) return;
        p.i32(8) += e.i32(kTopMoved);
        p.i32(0xc) += e.i32(kTopMoved+4);
        p.i32(0xc) &= ~0xffff;
    });
    e.i32(8) = static_cast<std::int32_t>(e.i32(kTopAt));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(kTopAt+4));
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, {-16, -2, 16, 2})!=0) w.hit(p, e);
    });
    w.process(e, kBowlSprite);

    const auto turns = [&](int off) { e.i32(off) = wrap(-static_cast<std::int64_t>(e.i32(off))); };
    const std::int32_t vx = e.i32(0x18), vy = e.i32(0x1c);
    if (vx!=0&&w.tile_collision(e, e.u8(0x58), vx<0 ? 1 : 3, 0, vx<0 ? -0x100000 : 0x100000, 0, false)) {
        turns(0x18);
        top_breaks(wrap(e.i32(8)+(vx<0 ? -std::int64_t{0x100000} : 0x100000)), e.i32(0xc), w);
        return;
    }
    if (e.i16(0xa)<0x3210||e.i16(0xa)>0x3370) {
        const Ent s = w.create(kBowlingSpin, kBowlWallSpark, e.i32(8), e.i32(0xc));
        s.i16(0xa) += vx>0 ? 16 : -16;
        s.u8(0x56) = vx>0;
        turns(0x18);
        return;
    }
    if (top_strikes(e, vx<0 ? -16 : 16, 0, w)) {
        turns(0x18);
        return;
    }
    if (vy!=0&&w.tile_collision(e, e.u8(0x58), vy<0 ? 2 : 0, 0, 0, vy<0 ? -0x80000 : 0x80000, false)) {
        turns(0x1c);
        top_breaks(e.i32(8), wrap(std::int64_t{e.i32(0xc)}+0x80000), w);
        return;
    }
    const int top = e.i16(0xe)-8, bottom = e.i16(0xe)+8;
    if ((vy<0&&(top<=w.screen(4)||top<=0x240))||(vy>0&&(bottom>=wrap(std::int64_t{w.screen(4)}+w.screen(0xc))||bottom>0x380))||top_strikes(e, 0, vy<0 ? -8 : 8, w)) {
        turns(0x1c);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if ((p.i32(0x1c)>=0||p.u16(0x144)!=0xf)&&p.u64(0xf0)!=kJumpRoll) return true;
        if (p.i32(0x304)!=0||w.touch_boxes(e, {0, 12, 0, 12}, p, {-16, -16, 16, 16})==0) return true;
        const std::int32_t by = p.i32(0x18), own = e.i32(0x18);
        if ((by<0&&own>0)||(by>0&&own<0)) turns(0x18);
        if (e.i32(0x1c)<=0) return true;
        turns(0x1c);
        return false;
    });
}

template <class W> inline bool bowl_state(Ent e, std::uint64_t callback, W& w);
template <class W> inline void bowl_next(Ent e, W& w) { bowl_state(e, next_state(e, kBowlNext), w); }
/** The timer; true once it has run out. */
inline bool bowl_time(Ent e) {
    e.i16(kBowlTimer) -= 1;
    return e.i16(kBowlTimer)<0;
}
template <class W> inline bool bowl_last_frame(Ent e, W& w) {
    w.process(e, kBowlSprite);
    return e.i32(kBowlSprite+8)==w.frame_count(e, kBowlSprite)-1;
}

/** the camera has come: the arena's bounds, the boss' music and colours. */
template <class W> inline void bowl_setup(Ent e, W& w) {
    if (w.screen_place(w.entity(0x3c).i32(0x78), 0)<0x31e0) return;
    const auto zone = w.zone();
    w.each(kPlayer, true, [&](Ent p) {
        const int i = 4*w.slot(p);
        zone.i32(0x150+i) = 0x31e0;
        zone.i32(0x160+i) = 0x33a0;
        zone.i32(0x170+i) = 0x1c0;
        zone.i32(0x180+i) = 0x3a0;
        zone.i32(0x1d0+i) = 0x3a00000;
    });
    w.music_transition(3, 0.0175f);
    for (int i = 0; i<16; ++i) {
        const std::uint32_t now = w.palette_entry(0, kBowlColours+i);
        if (w.palette_entry(2, i)==now) w.palette(0, kBowlColours+i, w.palette_entry(2, 0x10+i));
    }
    set_state(e, kBowlState, kBowlWait);
    e.i16(kBowlTimer) = 0x78;
    set_state(e, kBowlNext, kBowlSpawn);
}
/** it moves and swings up and down. */
template <class W> inline void bowl_move(Ent e, W& w) {
    const std::int32_t way = e.i32(kBowlWay), by = e.i32(kBowlAccel);
    const auto faster = [&](std::int64_t v) { e.i32(kBowlSpeed) += v; };
    faster(way!=0 ? by : -static_cast<std::int64_t>(by));
    if (way!=0 ? e.i32(kBowlSpeed)>=e.i32(kBowlMost) : e.i32(kBowlSpeed)<=wrap(-static_cast<std::int64_t>(e.i32(kBowlMost)))) {
        e.i32(kBowlWay) = way==0;
        faster(way!=0 ? -static_cast<std::int64_t>(by) : by);
        e.u8(kBowlTurns) += 1;
    }
    e.i32(0x1c) = static_cast<std::int32_t>(e.i32(kBowlSpeed));
    bowl_steps(e);
    if (bowl_time(e)) bowl_next(e, w);
}
/** the pieces fly off. */
template <class W> inline void bowl_explode(Ent e, W& w) {
    constexpr struct { int x, y, frame; } pieces[] = {{-16, 0, 0}, {16, 0, 1}, {0, 20, 2}, {0, 28, 2}, {0, 36, 2}, {0, 44, 2}, {0, 52, 2}, {0, 60, 2}, {0, 72, 3}};
    int way = 0;
    for (const auto& piece : pieces) {
        const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
        d.i32(8) += piece.x*0x10000;
        d.i32(0xc) += piece.y*0x10000;
        w.anim(d, s3k_fragments::kSprite, bowling(w).u16(kBowlSprites), 9, true, piece.frame);
        d.i32(s3k_fragments::kGravity) = 0x3800;
        d.i32(s3k_fragments::kBlink) = 1;
        s3k_drill::throw_piece(d, way++, w);
    }
    e.u8(0x5d) = 0;
    set_state(e, kBowlState, kBowlWait);
    set_state(e, kBowlNext, 0);
    bowling(w).u8(kBowlBlown) = 1;
}

/** The state @p callback; false when it is none of these. */
template <class W> inline bool bowl_state(Ent e, std::uint64_t callback, W& w) {
    const Static st = bowling(w);
    switch (callback) {
        case kBowlSetup: bowl_setup(e, w); break;
        case kBowlSpawn:
            w.create(kBowlingSpin, kBowlBody, e.i32(8), e.i32(0xc));
            st.u8(kBowlPhase) = 1;
            w.reset(e);
            break;
        case kBowlInit:
            st.u8(kBowlHits) = 4;
            e.u8(kBowlRows) = 0;
            e.i32(0x1c) = 0x8000;
            set_state(e, kBowlState, kBowlDescend);
            e.i16(kBowlTimer) = 0x11f;
            set_state(e, kBowlNext, kBowlHover);
            w.create(kBowlingSpin, kBowlTop, e.i32(8), e.i32(0xc)).u64(kBowlParent) = e.address();
            break;
        case kBowlDescend:
            bowl_steps(e);
            if (bowl_time(e)) bowl_next(e, w);
            break;
        case kBowlHover:
            set_state(e, kBowlState, kBowlMove);
            set_state(e, kBowlNext, kBowlMoveStart);
            st.u8(kBowlFree) = 1;
            e.i16(kBowlTimer) = 0x90;
            e.i32(kBowlMost) = 0x6000;
            e.i32(kBowlWay) = 0;
            e.i32(0x1c) = 0x6000;
            e.i32(kBowlAccel) = 0x800;
            break;
        case kBowlMove: bowl_move(e, w); break;
        case kBowlMoveStart:
            e.i32(0x18) = 0x10000;
            e.i16(kBowlTimer) = 0x9f;
            [[fallthrough]];
        case kBowlClosed:
            set_state(e, kBowlState, kBowlMove);
            bowl_lamp(st, 1);
            set_state(e, kBowlNext, kBowlTurn);
            break;
        case kBowlTurn:
            e.i32(0x18) = wrap(-static_cast<std::int64_t>(e.i32(0x18)));
            e.i16(kBowlTimer) = 0x13f;
            break;
        case kBowlOpening:
        case kBowlClosing:
            if (bowl_last_frame(e, w)) bowl_next(e, w);
            break;
        case kBowlOpen:
            set_state(e, kBowlState, kBowlWaitHit);
            st.u8(kBowlIsOpen) = 1;
            for (const auto& [animation, x, y] : {std::array{6, -4, 40}, std::array{7, 4, 44}, std::array{8, -4, 60}})
                set_state(bowl_spark(e, animation, x, y, w), kBowlState, kSparkOpen);
            break;
        case kBowlWaitHit:
            if (st.u8(kBowlSeen)!=1) break;
            bowl_show(e, 1, true, 0, w);
            st.u8(kBowlIsOpen) = 0;
            set_state(e, kBowlState, kBowlClosing);
            set_state(e, kBowlNext, kBowlClosed);
            break;
        case kBowlLower:
            e.i16(0xe) += 1;
            e.i8(kBowlLowerTime) -= 1;
            if (e.i8(kBowlLowerTime)<0) std::memcpy(e.at(kBowlState), e.at(kBowlSaved), 16);
            break;
        case kBowlExplode: bowl_explode(e, w); break;
        case kBowlWait:
            if (bowl_time(e)) bowl_next(e, w);
            break;

        case kTopWait:
            if (st.u8(kBowlFree)!=0) {
                set_state(e, kBowlState, kTopSpeedUp);
                e.u16(kTopFrameTime) = 0x808;
                set_state(e, kBowlNext, kTopGo);
                break;
            }
            put_at(e, bowl_parent(e));
            e.i16(0xe) += 44;
            break;
        case kTopSpeedUp:
            put_at(e, bowl_parent(e));
            e.i16(0xe) += 44;
            e.u16(kBowlSprite+0x14) = e.u8(kTopFrameTime);
            if (!bowl_last_frame(e, w)) break;
            w.set_frame(e, kBowlSprite, w.loop_index(e, kBowlSprite));
            if (e.u8(kTopFrameTime)>1) {
                e.u8(kTopFrameTime) -= 1;
                break;
            }
            e.i8(kTopRounds) -= 1;
            if (e.i8(kTopRounds)<0) bowl_next(e, w);
            break;
        case kTopGo:
            set_state(e, kBowlState, kTopBounce);
            for (int k = 0; k<8; k += 4) {
                e.i32(kTopAt+k) = static_cast<std::int32_t>(e.i32(8+k));
                e.i32(0x18+k) = 0x20000;
            }
            bowl_show(e, 2, true, e.i32(kBowlSprite+8), w);
            e.u16(kBowlSprite+0x10) = 8;
            break;
        case kTopBounce: top_bounce(e, w); break;

        case kSparkStart:
            set_state(e, kBowlState, kSparkMain);
            e.i16(kBowlTimer) = 0x7f;
            break;
        case kSparkMain:
            if (st.u8(kBowlGone)==0) {
                w.process(e, kBowlSprite);
                bowl_follow(e);
                if (!bowl_time(e)) break;
            }
            w.reset(e);
            break;
        case kSparkOpen:
            if (st.u8(kBowlIsOpen)==0||st.u8(kBowlGone)!=0) {
                w.reset(e);
                break;
            }
            bowl_follow(e);
            w.process(e, kBowlSprite);
            break;
        case kSparkWall:
            if (bowl_last_frame(e, w)) w.reset(e);
            break;
        default: return false;
    }
    return true;
}
template <class W> inline void bowl_update(Ent e, W& w) {
    const Static st = bowling(w);
    const int part = e.u8(kBowlPart);
    if (part==kBowlSpark)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, w.box_at(st.address(kBowlHurtBox)))!=0&&p.u8(0xe8)!=4) w.hit(p, e);
        });
    bowl_state(e, next_state(e, kBowlState), w);
    if (part!=kBowlBody) return;
    if (st.u8(kBowlBroken)!=e.u8(kBowlRows)) {
        std::memcpy(e.at(kBowlSaved), e.at(kBowlState), 16);
        e.u8(kBowlLowerTime) = static_cast<std::uint8_t>(32*(st.u8(kBowlBroken)-e.u8(kBowlRows))-1);
        e.u8(kBowlRows) = static_cast<std::uint8_t>(st.u8(kBowlBroken));
        set_state(e, kBowlState, kBowlLower);
    }
    bowl_blink(e, w);
    if (st.i8(kBowlPause)>0) {
        st.i8(kBowlPause) -= 1;
    } else {
        Box box;
        std::memcpy(&box, e.at(kBowlBox), sizeof(box));
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, box)==0&&(st.u8(kBowlIsOpen)!=0||w.check(kBadnikTouch, p, e, {-12, 16, 12, 40})==0)) return;
            if (!w.boss_hit(p, e)) return;
            if (e.u64(kBowlState)==kBowlMove&&e.i32(0x18)!=0) {
                bowl_show(e, 0, true, 0, w);
                set_state(e, kBowlNext, kBowlOpen);
                set_state(e, kBowlState, kBowlOpening);
                bowl_lamp(st, 3);
            }
            st.u8(kBowlPause) = 16;
        });
    }
    bowl_hits(e, w);
}

/** the layers of the arena. */
template <class W> inline void bowl_static_update(W& w) {
    const Static st = bowling(w);
    if (st.u8(kBowlActive)==0) return;
    const auto zone = w.zone();
    const int move = st.u16(kBowlLayer), low = zone.u16(0x242), high = zone.u16(0x244);
    w.each(kPlayer, false, [&](Ent p) {
        p.u8(0x58) |= zone.u8(0x254);
        p.i32(0x26c) = static_cast<std::int32_t>(w.layer(move, 0x2040));
        p.i32(0x270) = static_cast<std::int32_t>(w.layer(move, 0x1c));
        const Box box = w.own_box(p);
        const auto touches = [&](int layers, int mode, int y) {
            return w.tile_collision(p, layers & 0xffff, mode, 0, (box.left+1)*0x10000, y*0x10000, false)
                || w.tile_collision(p, layers & 0xffff, mode, 0, (box.right-1)*0x10000, y*0x10000, false);
        };
        if (touches(zone.i32(0x250), 0, box.bottom)&&touches(zone.i32(0x254), 2, box.top)) p.i32(0x21c) |= 2;
    });
    w.layer(move, 0xc) = static_cast<std::int32_t>(w.layer(move, 0x2040));
    w.layer(move, 0x10) = static_cast<std::int32_t>(w.layer(move, 0x1c));

    const auto speed = st.i32(kBowlShaft);
    const auto phase = st.u8(kBowlPhase);
    const auto pixels = [&](int layer) { return Ref<std::int16_t>{w.layer(layer, 0x1c).p+2}; };
    const auto scroll = [&] {
        w.layer(high, 0x1c) += speed;
        w.layer(low, 0x1c) += speed;
    };
    switch (phase) {
        case 1:
            if (speed<0x40000) {
                speed += 0x200;
            } else {
                phase = 2;
                for (int y : {0x18, 0x88})
                    for (int layer : {low, high}) w.copy_tiles(layer, 0x318, y, layer, 0x318, 0, 8, 0x10);
            }
            scroll();
            break;
        case 2: scroll(); break;
        case 3:
            if (pixels(high)%256>4) {
                scroll();
                break;
            }
            phase = 4;
            [[fallthrough]];
        case 4:
            if (speed>0x10000) {
                speed -= 0x400;
                scroll();
                break;
            }
            phase = 5;
            [[fallthrough]];
        case 5:
            if (pixels(high)%256!=0) {
                scroll();
                break;
            }
            pixels(high) = 0;
            pixels(low) = static_cast<std::int16_t>(pixels(low)%256);
            w.each(kPlayer, true, [&](Ent p) {
                zone.i32(0x180+4*w.slot(p)) = 0x1000;
                zone.i32(0x1d0+4*w.slot(p)) = 0x10000000;
            });
            w.copy_tiles(low, 0x318, 0x40, w.layer_called("Scratch Low"), 0, 0, 0x28, 0x18);
            w.copy_tiles(high, 0x318, 0x40, w.layer_called("Scratch High"), 0, 0, 0x28, 0x18);
            phase = 6;
            [[fallthrough]];
        case 6:
            if (pixels(high)<0x1c0) {
                for (int layer : {high, low}) {
                    w.layer(layer, 0x1c) += speed;
                    w.layer(layer, 0x10) = -pixels(layer);
                }
                break;
            }
            w.signpost_drop(0x32c00000);
            if (w.first_act()) {
                zone.i32(0x18) = 1;
                set_state(zone, 8, kCNZActEnd);
            }
            phase = 0;
            break;
        default: break;
    }
    if (phase==0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x1a8)!=4||p.u64(0xf0)!=kClimbing) return;
        w.anim(p, 0x138, p.u16(0x190), 0x48, true, 0);
        set_state(p, 0xf0, kDropping);
    });
}

}  // namespace s3k_cnz
