// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "debris_fragments.hpp"
#include "mgz_act2.hpp"
#include "tile_platform.hpp"

namespace s3k_drill {

using namespace s3k_raw;
namespace mg = s3k_mgz;

constexpr std::uint64_t kInit = 0x16ea70, kDestroy = 0x16d920;
constexpr std::uint64_t kStageWait = 0x16e9a0, kStageBurst = 0x16e6d0, kStageHover = 0x16e7c0, kStageRise = 0x16e8a0;
constexpr std::uint64_t kAirWait = 0x16cff0, kAirDescend = 0x16c5b0, kAirHover = 0x16c870, kAirSlam = 0x16cdf0, kAirImpact = 0x16c920,
                        kAirCollapse = 0x16c510, kAirUnlodge = 0x16cee0, kAirRise = 0x16cd50, kAirBoss = 0x16cab0, kAirBegin = 0x16c250,
                        kAirStart = 0x16ce80, kAirFlown = 0x16c650, kFromAbove = 0x16c670, kFromBelow = 0x16c720, kFromLeft = 0x16c7d0,
                        kAfterFight = 0x16c230;
constexpr std::uint64_t kGroundWait = 0x16e630, kGroundThrow = 0x16e350, kGroundFollow = 0x16e470;
constexpr std::uint64_t kBackAttach = 0x16d860, kOpeningAttach = 0x16ec20, kAugerInit = 0x16d3f0, kAugerDrill = 0x16d110, kAugerOut = 0x16d530,
                        kFlyAway = 0x16df90;
// The players'.
constexpr std::uint64_t kPlayerStatic = 0x15fa20, kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0, kPlayerGlide = 0x1e9290, kPlayerSlide = 0x1e9930,
                        kPlayerDrop = 0x1e8fc0, kPlayerFlyBoss = 0x1e8540, kPlayerFly = 0x1e80b0, kPlayerCarried = 0x1e69b0, kPlayerHurt = 0x1eaa20,
                        kGravityNone = 0x1e31d0;

enum Type : int { kInStage, kAirShip, kGroundShip, kBack, kAuger, kOpening, kFarAway };
constexpr int kState = 0x68, kSprite = 0x78, kFrame = 0x80, kStart = 0x98, kBefore = 0xa0, kHealth = 0xa8, kBlink = 0xac, kCount = 0xb0, kFace = 0xb2,
              kParts = 0xb4, kPart = 0xba, kOff = 0xbc, kStays = 0xc0, kSafe = 0xc4, kAccel = 0xc8, kSpeed = 0xcc, kMost = 0xd0, kWay = 0xd4,
              kTurns = 0xd8, kMate = 0xe0, kEgg = 0xe8, kBeaten = 0xf0, kGone = 0xf1;
constexpr int kKind = 0x60, kSequence = 0x61, kAngle = 0x28, kSide = 0x56, kGroup = 0x57;
constexpr int kMateSlot = 0x7ce, kOpeningSlot = 0x7cf;
// The static: sprites, seven sounds, the first TilePlatform to fall, how far the players' lifted, Tails alone, the floor's delays.
constexpr int kSprites = 4, kSfxHit = 6, kSfxBreak = 8, kSfxClose = 0xa, kSfxThunk = 0xc, kSfxDrill = 0xe, kSfxDrillEnd = 0x10, kSfxFly = 0x12,
              kFallen = 0x14, kApart = 0x18, kTailsAlone = 0x1c, kDelays = 0x20;
constexpr int kDrillLoop = 0xaa7b;
constexpr int kCharacter = 0x1a8;   // the Player's
constexpr float kMusicSpeed = 0.0175f;

inline std::int32_t px(int v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16); }
inline Ent mate(Ent e) { return entity_at(e.u64(kMate)); }
inline Ent egg(Ent e) { return entity_at(e.u64(kEgg)); }
template <class W> inline int frames(W& w) { return w.st(kDrillMobile).u16(kSprites); }
template <class W> inline void show(Ent e, int animation, int frame, W& w) { w.anim(e, kSprite, frames(w), animation, true, frame); }
template <class W> inline void play(int sfx, W& w) { w.play(w.st(kDrillMobile).u16(sfx)); }
template <class W> inline int right_edge(W& w) { return w.screen(0)+w.screen(8); }
template <class W> inline int bottom_edge(W& w) { return w.screen(4)+w.screen(0xc); }
template <class W> inline int middle_x(W& w) { return w.screen(0)+w.screen(0x10); }
template <class W> inline int middle_y(W& w) { return w.screen(4)+w.screen(0x14); }
inline void place(Ent e, int x, int y) {
    e.i16(0xa) = static_cast<std::int16_t>(x);
    e.i16(0xe) = static_cast<std::int16_t>(y);
}
inline void copy_place(Ent to, int off, Ent from, int from_off) {
    to.i32(off) = from.i32(from_off);
    to.i32(off+4) = from.i32(from_off+4);
}
inline void hover_values(Ent e) {
    e.i32(kSpeed) = 0xc000;
    e.i32(kMost) = 0xc000;
    e.i32(kAccel) = 0x1000;
    e.i32(kWay) = 1;
    e.u8(kTurns) = 0;
}
struct Point {
    std::int32_t x, y;
};

/** where an auger's part @p n lies, 0 the tip. */
inline Point segment(Ent e, int n) {
    std::uint32_t x = e.u32(8), y = e.u32(0xc);
    const std::int32_t vx = e.i32(0x18), vy = e.i32(0x1c);
    const auto back = [](std::int32_t v, int step) { return static_cast<std::uint32_t>(v>=0 ? -step : step)<<16; };
    for (int i = 0; i<n; ++i) {
        const int step = i==0 ? -1 : e.i16(kPart)+0;
        y += back(vy, i==0 ? 7*step : step);
        if (vx!=0) x += back(vx, i==0 ? 3*step : step);
    }
    return {static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)};
}
inline void static_load(Static st) {
    std::memset(st.p, 0, 0x48);
    for (int off = 4; off<0x14; off += 2) st.u16(off) = 0xffff;
    constexpr int delays[10] = {10, 16, 2, 8, 14, 6, 0, 12, 18, 4};
    for (int i = 0; i<10; ++i) st.i32(kDelays+4*i) = delays[i];
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kDrillMobile);
    st.u16(kSprites) = w.sprites("DrillMobile.bin");
    constexpr const char* sounds[] = {"Stage/BossHit.wav", "Stage/LedgeBreak3.wav", "Stage/HullClose.wav", "Stage/ThunkThunk.wav",
                                      "Stage/Drill.wav", "Stage/DrillEnd.wav", "3K_MGZ/FlyAway.wav"};
    int off = kSfxHit;
    for (const char* s : sounds) {
        st.u16(off) = w.sfx(s);
        off += 2;
    }
    w.stop(st.u16(kSfxDrill));
    st.i32(kFallen) = -1;
    st.i32(kApart) = -1;
    st.i32(kTailsAlone) = 0;
    st.u8(2) = 1;
    w.badnik_class(kDrillMobile, 0, 0, 1);
}
template <class W> inline void static_update(W& w) {
    const int drill = w.st(kDrillMobile).u16(kSfxDrill);
    if (w.sfx_playing(drill)&&w.scene_state()==3) w.stop(drill);
}

template <class W> inline void create(Ent e, int kind, W& w) {
    if (!w.in_game()) return;
    if (kind!=0) e.u8(kKind) = static_cast<std::uint8_t>(kind);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5b) = 1;
    copy_place(e, kStart, e, 8);
    e.u16(kHealth) = 8;
    e.i32(kOff) = 0;
    e.i32(kStays) = 0;
    const int group = w.zone().u8(0x25e);
    const auto into = [e](int g) { e.u8(kGroup) = static_cast<std::uint8_t>(g); };
    switch (e.i8(kKind)) {
        case kInStage:
            e.i32(kSafe) = 1;
            e.i32(kOff) = 1;
            [[fallthrough]];
        case kAirShip:
        case kGroundShip:
            into(group+1);
            set_state(e, kState, kInit);
            show(e, 0, 0, w);
            break;
        case kBack:
            into(group+1);
            set_state(e, kState, kBackAttach);
            show(e, 6, 0, w);
            e.i32(kWay) = 0;
            e.i32(kOff) = 1;
            break;
        case kAuger:
            e.u8(0x54) = 2;
            into(group);
            set_state(e, kState, kAugerInit);
            show(e, 0x11, 0, w);
            break;
        case kOpening:
            into(group-2);
            set_state(e, kState, kOpeningAttach);
            e.i32(kOff) = 1;
            break;
        case kFarAway:
            e.u8(0x5b) = 4;
            e.i32(0x10) = 0x200;
            e.i32(0x14) = 0x200;
            into(group);
            e.i32(kOff) = 1;
            e.i32(kSafe) = 1;
            e.u8(0x54) = 2;
            show(e, 0x19+((w.scene(kScenePlayers) & 0xff)==4), 0, w);
            set_state(e, kState, kFlyAway);
            break;
        default: break;
    }
}

// ------------------------------------------------------------------------------------------------------------- the drawing

template <class W> inline void draw(Ent e, W& w) {
    const Ent o = mate(e);
    const int odd = w.zone().i32(0x14c)%2;
    const bool blinks = (e.u8(kBlink) & 1)!=0||(o&&(o.u8(kBlink) & 1)!=0);
    const auto colours = [&](int bank) {
        if (!blinks) return;
        for (int i = 0xc0; i<0xd0; ++i) w.palette(0, i, w.palette_entry(bank, i));
    };
    const auto at = [&](Ent where, int animation, int frame) { w.draw_new(frames(w), animation, frame, where.i32(8), where.i32(0xc)); };
    const auto flame_below = [](int face) { return face==0||face==1||face==7; };
    colours(2);
    switch (e.i8(kKind)) {
        case kBack: {   // draws the vehicle
            w.draw_at(o, kSprite, e.i32(8), e.i32(0xc));
            const int face = o.i16(kFace);
            const bool flame = o.i16(kHealth)>0&&odd!=0;
            if (flame&&flame_below(face)) at(o, 5, face);
            at(o, 4, face);
            if (flame&&!flame_below(face)) at(o, 5, face);
            if (o.i16(kHealth)<=0) {
                at(o, 1, 1);
                at(o, 1, 0);
            }
            break;
        }
        case kInStage:
        case kAirShip:
        case kGroundShip: {   // draws the back
            const Ent ship = mate(o);
            const bool flame = e.i16(kHealth)>0&&odd!=0;
            o.u16(0xa) += ship.u8(kSide)==0 ? -20 : 20;
            const int face = ship.i16(kFace);
            if (flame&&flame_below(face)) at(o, 5, face);
            at(o, 4, face);
            if (flame&&!flame_below(face)) at(o, 5, face);
            copy_place(o, 8, o, kBefore);
            at(o, 1, 0);
            const int drill = o.i16(kFace);
            const auto draw_drill = [&] { at(o, static_cast<std::uint16_t>(drill+8), o.i32(kFrame)%3); };
            if (ship.u8(kKind)!=kGroundShip&&drill<=4) draw_drill();
            if (e.i16(kHealth)>0) at(o, 2, drill);
            if (ship.u8(kKind)!=kGroundShip&&drill>4) draw_drill();
            at(o, 1, 1);
            break;
        }
        case kAuger: {
            int far = 0;
            for (int n = 2; n<e.i16(kParts); ++n) {
                const Point p = segment(e, n);
                const int y = p.y>>16;
                if (y<=w.screen(4)||y>=bottom_edge(w)) continue;
                const int by = o.i32(0x18)==0 ? 0x32 : 0x2c;
                if (o.u8(kKind)==kGroundShip) {
                    if (o.i32(0x1c)>0&&o.i16(0xe)>y-by) far = 1;
                } else if (o.i32(0x1c)<0&&mate(o).i16(0xe)<y+by) {
                    far = 1;
                }
                w.draw_new(frames(w), 0xf, far, p.x, p.y);
            }
            at(e, static_cast<std::uint16_t>(e.i16(kFace)+0x11), e.i32(kFrame)%3);
            at(e, 0x10, e.i16(kFace));
            break;
        }
        case kOpening:
            if (mate(o).i16(kHealth)>0) at(o, 3, o.i16(kFace));
            break;
        case kFarAway: w.draw(e, kSprite); break;
        default: break;
    }
    colours(1);
}

// -------------------------------------------------------------------------------------------------------------- the helpers

/** up and down. */
inline void hover(Ent e) {
    const std::int32_t way = e.i32(kWay);
    if (way!=0) {
        e.i32(kSpeed) += e.i32(kAccel);
        if (e.i32(kSpeed)>=e.i32(kMost)) {
            e.i32(kWay) = 0;
            e.i32(kSpeed) -= e.i32(kAccel);
            e.u8(kTurns) += 1;
        }
    } else {
        e.i32(kSpeed) -= e.i32(kAccel);
        if (e.i32(kSpeed)<=-static_cast<std::int64_t>(e.i32(kMost))) {
            e.i32(kWay) = 1;
            e.i32(kSpeed) += e.i32(kAccel);
            e.u8(kTurns) += 1;
        }
    }
    e.i32(0x1c) = e.i32(kSpeed);
}
/** the way it goes, as an angle and as one of eight pictures. */
template <class W> inline void turn(Ent e, W& w) {
    const int kind = e.u8(kKind);
    if (kind==kFarAway) return;
    if (kind!=kBack) {
        const std::int32_t x = static_cast<std::int32_t>(e.u32(kBefore)-e.u32(8)), y = static_cast<std::int32_t>(e.u32(kBefore+4)-e.u32(0xc));
        const int a = w.atan2(x, y);
        e.i32(kAngle) = e.u8(kSide)!=0&&(kind==kAirShip||kind==kGroundShip) ? 0x18f-a : a;
    }
    const int eighth = static_cast<std::int16_t>((e.i32(kAngle)+1)%256/32)%8;
    e.i16(kFace) = static_cast<std::int16_t>(eighth<0 ? -eighth : eighth);
    if (kind<kBack) {
        if (e.i32(0x18)==0&&e.i32(0x1c)==0) e.i16(kFace) = 6;
    } else if (kind==kBack&&e.i16(kFace)>6) {
        e.i16(kFace) = 6;
    }
}
/** The Debris' way @p way. */
template <class W> inline void throw_piece(Ent d, int way, W& w) {
    const Static debris = w.st(kDebris);
    way = (way & 0xff)%38;
    const std::int64_t vx = debris.i32(s3k_fragments::kSpeeds+8*way);
    d.i32(0x18) = static_cast<std::int32_t>((d.u8(kSide) & 1)!=0 ? -vx : vx);
    d.i32(0x1c) = static_cast<std::int32_t>(debris.i32(s3k_fragments::kSpeeds+8*way+4));
}
/** A piece of the wreck. */
template <class W> inline Ent wreck(std::int32_t x, std::int32_t y, int animation, int frame, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    d.i32(s3k_fragments::kBlink) = 1;
    d.i32(s3k_fragments::kGravity) = 0x3800;
    w.anim(d, s3k_fragments::kSprite, frames(w), animation, true, frame);
    return d;
}
/** rubble where it goes through ground. */
template <class W> inline void rubble(Ent e, W& w) {
    const int kind = e.u8(kKind);
    if (kind==kInStage||kind==kAirShip) {
        const Shape f = w.frame_shape(frames(w), 2, mate(e).i16(kFace));
        const int side = e.u8(kSide)==0 ? 1 : -1;
        const auto x = static_cast<std::int32_t>(e.u32(8)+(static_cast<std::uint32_t>(side*(f.width/2+2)+f.x)<<16));
        const auto y = static_cast<std::int32_t>(e.u32(0xc)+(static_cast<std::uint32_t>(f.y/2+f.y-3)<<16));
        const Ent d = s3k_fragments::burst(w.st(kDebris).address(s3k_fragments::kTable), 10, x, y, 0x1c00, 1, 2, 0, 0, w);
        d.i32(s3k_fragments::kDelay) = 0;
        d.u8(kGroup) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
        d.i32(0x20) = static_cast<std::int32_t>(d.u32(0x20)<<2);
        d.i32(0x24) = static_cast<std::int32_t>(d.u32(0x24)<<2);
        d.i32(s3k_fragments::kAnimating) = 0;
    } else if (kind==kGroundShip||kind==kAuger) {
        for (int i = 0; i<9; ++i) {
            const int r = w.rand(0, 0x400);
            const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
            d.i32(s3k_fragments::kGravity) = 0x1c00;
            d.i32(s3k_fragments::kDelay) = 4*i;
            d.u8(0x5d) = 0;
            w.anim(d, s3k_fragments::kSprite, w.st(kDebris).u16(s3k_fragments::kSpritesFile), r & 3, true, 0);
            d.i32(s3k_fragments::kAnimating) = 0;
            d.i32(0x18) = ((r & 0x80)!=0 ? r : -r)*0x100;
            if (e.i16(0xe)>middle_y(w)) {
                const int up = static_cast<int>((static_cast<std::uint32_t>(r & 3)<<15)%0x1ff)+0x200;
                d.i32(0x1c) = ((up & 0x80)!=0 ? up : -up)*0x100;
            }
        }
    } else {
        return;
    }
    play(kSfxBreak, w);
}
/** Eggman laughs. */
template <class W> inline void laugh(Ent egg, W& w) {
    w.anim(egg, 0xb8, w.st(kEggMobile).u16((w.scene(kScenePlayers) & 0xff)==4 ? 8 : 6), 9, true, 0);
    egg.u8(0x140) = 1;
}
/** the bounds that held the players here are gone. */
template <class W> inline void release_markers(Ent e, W& w) {
    const int sequence = e.i8(kSequence);
    w.each(kBoundsMarker, true, [&](Ent m) {
        const std::int32_t parameter = m.i32(mg::kMarkParameter);
        if (parameter!=sequence&&parameter!=10*sequence) return;
        if (e.u8(kSide)==0 ? m.i32(0xa8)==0 : m.i32(0xa4)==0&&m.u8(0x90)<2) return;
        m.i32(0x20) = static_cast<std::int32_t>(m.u32(0x20)<<3);
        w.restore_marker(m, sequence!=3);
    });
}
/** off the screen, and small in the background. */
template <class W> inline void next_attack(Ent e, W& w) {
    e.u64(0x18) = 0;
    place(e, right_edge(w)+0x40, middle_y(w));
    set_state(e, kState, kAirFlown);
    const Ent far = w.create(kDrillMobile, kFarAway, e.i32(8), e.i32(0xc));
    place(far, right_edge(w)+0x20, middle_y(w));
    far.i16(kFace) = static_cast<std::int16_t>(w.rand(0, 3));
    far.i32(kWay) = 0;
    far.u64(kMate) = e.address();
    far.i32(0x44) = 1;
}

/** the floor over the nearest FXTileModifier falls, in columns. */
template <class W> inline void drop_floor(Ent e, W& w) {
    const Ent m = mg::nearest_modifier(e, w);
    if (!m) return;
    const auto down = static_cast<std::uint32_t>(static_cast<std::uint16_t>(m.u16(0xce)<<3))<<16;
    const auto y = static_cast<std::int32_t>(m.u32(0xc)+down);
    for (int odd = 0; odd<2; ++odd) {
        std::uint32_t x = m.u32(8)+(odd!=0 ? 0x300000u : 0x100000u), from = odd!=0 ? 0x300000 : 0x100000;
        for (int i = 0; i<m.i16(0xca)/2; ++i) {
            if (i%2!=odd) continue;
            const Ent t = w.create(kTilePlatform, 0, static_cast<std::int32_t>(x), y);
            t.i32(0xbc) = w.st(kDrillMobile).i32(kDelays+4*((i+4)%10));
            t.i32(0xf4) = 0x200000;
            t.i32(0xf8) = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint16_t>(m.u16(0xce)<<4))<<16);
            t.u32(0x98) = from;
            t.u32(0x9c) = down;
            t.u8(0x95) = 1;
            t.i32(0x80) = 0x13;
            t.u8(0x54) = 2;
            s3k_tile_platform::create(t, w);
            t.u8(kGroup) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-2);
            x += 0x400000;
            from += 0x400000;
        }
    }
    m.i32(mg::kModOn) = 1;
}

// ----------------------------------------------------------------------------------------------- what becomes of the players

/** The bounds below lie @p shift bits of the stage's height deep and do nothing. */
template <class W> inline void open_bottom(int shift, W& w) {
    const auto zone = w.zone();
    for (int i = 0, n = w.player_count(); i<n; ++i) {
        const auto h = static_cast<std::uint32_t>(w.layer_height(zone.u16(0x244)))<<shift;
        zone.i32(0x1d0+4*i) = static_cast<std::int32_t>(h);
        zone.i32(0x1c0+4*i) = static_cast<std::int32_t>(h<<16);
        zone.i32(0x210+4*i) = 0;
    }
}
/** with the falling floor they fall too, and wait below the screen. */
template <class W> inline void fall_along(W& w) {
    open_bottom(5, w);
    const Static st = w.st(kDrillMobile);
    w.each(kTilePlatform, false, [&](Ent t) {
        if (t.i32(0xbc)!=0) return;
        if (st.i32(kFallen)<0) st.i32(kFallen) = w.slot(t);
        t.i32(0x1c) += 0x700;
    });
    const Ent first = st.i32(kFallen)<0 ? Ent{} : w.entity(st.i32(kFallen));
    w.each(kPlayer, false, [&](Ent p) {
        const std::uint64_t state = p.u64(0xf0);
        if (p.i32(0x50)==0&&state!=kPlayerGround) {
            if (state!=kPlayerAir) {
                p.i32(0x1ac) = 0;
                p.i32(0x2c4) = 0;
                if (state==kPlayerGlide||state==kPlayerSlide) {
                    p.i32(0x18) = p.i32(0x18)/2;
                    w.anim(p, 0x138, p.u16(0x190), 0x48, true, 0);
                    set_state(p, 0xf0, kPlayerDrop);
                } else if (state!=kPlayerDrop) {
                    w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
                    if (p.i32(kCharacter)!=2) p.u16(0x148) = static_cast<std::uint16_t>(p.u16(0x148)>>2);
                    set_state(p, 0xf0, kPlayerAir);
                }
            }
        } else if (p.u64(0x290)!=s3k_transition::kNoInput&&first) {
            const int apart = p.i16(0xe)-first.i16(0xae);
            st.i32(kApart) = apart<0 ? -apart : apart;
            p.i32(0x34) = 0;
            p.u64(0x18) = 0;
            p.i32(0x370) = 1;
            set_state(p, 0xf0, kPlayerGround);
            w.anim(p, 0x138, p.u16(0x190), 0x1b, true, 0);
            if (p.i32(kCharacter)==1||p.i32(kCharacter)==4) p.u8(kSide) = p.u8(kSide)==0;
            s3k_transition::park(p);
        }
        const int bottom = bottom_edge(w);
        if (p.i16(0xe)<=bottom||p.i16(0xe)<=bottom+0x20) return;
        p.i16(0xe) = static_cast<std::int16_t>(bottom+0x20);
        p.u64(0x18) = 0;
        set_state(p, 0x120, kGravityNone);
        set_state(p, 0xf0, kPlayerStatic);
        p.u8(0x54) = 0;
        place(p, w.screen(0)+0x40, w.screen(4)-0x40);
    });
}

/** Back into the fight from below: Tails flying. */
template <class W> inline void fly_again(Ent p, W& w) {
    for (int off : {0x2a8, 0x2c4, 0x2b8}) p.i32(off) = 1;
    w.fly(p);
    set_state(p, 0xf0, kPlayerFlyBoss);
    for (int off : {0x1c, 0x2a8, 0x2c4, 0x2b8}) p.i32(off) = 0;
}
template <class W> inline void ready_again(Ent p, int y, W& w) {
    p.u8(0x54) = 2;
    p.i16(0xe) = static_cast<std::int16_t>(y);
    p.i32(0x370) = 0;
    p.i32(0x50) = 0;
    p.u64(0x18) = 0;
    p.i32(0x34) = 0;
    p.i32(0x30c) = 1;
    for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
    w.restore_input(p);
    p.u8(kSide) = 0;
}
/** nobody falls deeper than below the screen; with @p fetch, once both are there, Tails brings his leader back. */
template <class W> inline void hold_players(bool fetch, W& w) {
    const Ent leader = w.entity(0);
    const int top = w.screen(4), limit = bottom_edge(w)+0x60;
    const auto hold = [limit](Ent p) {
        p.u64(0x18) = 0;
        p.i16(0xe) = static_cast<std::int16_t>(limit);
    };
    if (w.st(kDrillMobile).i32(kTailsAlone)!=0) {
        const auto in = [leader](std::uint64_t state) { return leader.u64(0xf0)==state; };
        const bool flies = in(kPlayerFlyBoss)||in(kPlayerFly);
        if (!flies&&!in(kPlayerCarried)&&!in(kPlayerHurt)) hold(leader);
        if (!fetch||(leader.i16(0xe)<limit&&leader.i16(0xe)>top)||flies) return;
        ready_again(leader, limit-0x30, w);
        fly_again(leader, w);
        return;
    }
    const Ent partner = w.entity(1);
    w.each(kPlayer, true, [&](Ent p) {
        if (p.i16(0xe)>limit&&p.u64(0xf0)!=kPlayerFlyBoss&&p.u64(0xf0)!=kPlayerCarried) hold(p);
    });
    if (!fetch) return;
    const int y = leader.i16(0xe), other = partner.i16(0xe);
    if (!(y>=limit&&other>=limit)&&!(y<=top&&other<=top)) return;
    if (partner.u64(0xf0)==kPlayerFlyBoss) return;
    w.each(kPlayer, true, [&](Ent p) {
        ready_again(p, limit-0x30, w);
        if (p.u16(0x196)==1) {
            fly_again(p, w);
        } else {
            partner.i32(8) = p.i32(8);
            p.u16(0xe) += 0xe;
            set_state(p, 0xf0, kPlayerAir);
        }
    });
}
template <class W> inline void in_flight(bool fetch, W& w) {
    open_bottom(4, w);
    hold_players(fetch, w);
}

// ------------------------------------------------------------------------------------------------------ the boss is hit

template <class W> inline void beaten(Ent e, W& w) {
    const Ent back = mate(e);
    e.i32(kBlink) = 0;
    e.u64(0x18) = 0;
    e.i16(kCount) = 0;
    e.u8(kBeaten) = 1;
    for (const Ent half : {e, back}) {
        half.i32(kOff) = 1;
        half.i32(kStays) = 1;
    }
    set_state(e, kState, kDestroy);
    const auto off_back = [&](int animation, int frame, int way) {
        const Ent d = wreck(back.i32(8), back.i32(0xc), animation, frame, w);
        d.u8(kSide) = back.u8(kSide);
        throw_piece(d, way, w);
        d.i32(0x18) = static_cast<std::int32_t>(-static_cast<std::int64_t>(d.i32(0x18)));
        return d;
    };
    off_back(2, back.i16(kFace), 0).i32(s3k_fragments::kAnimating) = 0;
    int way = 1;
    if (e.u8(kKind)==kAirShip) {
        off_back(static_cast<std::uint16_t>(back.i16(kFace)+8), back.i32(kFrame)%3, 1);
        e.u8(0x5d) = 0;
        way = 2;
    }
    w.each(kDrillMobile, false, [&](Ent a) {
        if (a.u8(kKind)!=kAuger) return;
        const auto part = [&](std::int32_t x, std::int32_t y, int animation, int frame, int direction) {
            const Ent d = wreck(x, y, animation, frame, w);
            throw_piece(d, direction, w);
            d.i32(0x1c) = static_cast<std::int32_t>(2*static_cast<std::int64_t>(d.i32(0x1c)));
            d.i32(s3k_fragments::kAnimating) = 0;
        };
        for (int i = 0; i<a.i16(kParts); ++i) {
            const Point p = segment(a, i);
            part(p.x, p.y, 0xf, 0, way++);
        }
        part(a.i32(8), a.i32(0xc), 0x10, a.i16(kFace), way+1);
        part(a.i32(8), a.i32(0xc), static_cast<std::uint16_t>(a.i16(kFace)+0x11), a.i32(kFrame)%3, way+2);
        w.reset(a);
    });
}
template <class W> inline void collide(Ent e, W& w) {
    const int kind = e.u8(kKind);
    if ((kind==kAirShip||kind==kGroundShip)&&e.i16(kHealth)<=0) return;
    if (e.i32(kBlink)>0) e.i32(kBlink) -= 1;
    if (e.i32(kOff)!=0||kind==kOpening) return;
    const int sprites = frames(w);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kPlayerStatic) return;
        const auto hurts = [&](Box b) {
            if (w.check(kTouch, p, e, b)!=0) w.hit(p, e);
        };
        const Box body = w.hitbox(e, kSprite);
        bool struck = false;
        if (kind<=kGroundShip&&e.i32(kBlink)<=0) {
            if (w.check(kBadnikTouch, p, e, body)!=0) {
                struck = true;
                if (w.boss_hit(p, e)) {
                    e.i16(kHealth) -= 1;
                    e.i32(kBlink) = 0x20;
                    if (w.scene(kSceneOneHit)!=0) e.i16(kHealth) = 0;
                    if (e.i16(kHealth)>0||e.i32(kSafe)!=0) {
                        if (e.i16(kHealth)<=0) e.i16(kHealth) = 1;
                        play(kSfxHit, w);
                    } else {
                        beaten(e, w);
                    }
                }
            }
            if (e.u64(kState)==kDestroy) {
                if (w.scene(kSceneMode34f8)==0) w.stop_clock();
                else w.scene(kSceneBossRush) = static_cast<std::int32_t>((static_cast<std::uint32_t>(static_cast<std::int32_t>(w.scene(kSceneBossRush))) & ~0xff00u) | 0x600u);
                w.give_score(w.entity(0), 1000);
                struck = true;
            }
        }
        if (kind<=kBack&&!struck) {
            const Ent o = mate(e);
            if (kind==kBack) e.u16(0xa) += o.u8(kSide)==0 ? -20 : 20;
            const Box flame = w.frame_box(sprites, 5, kind==kBack ? o.i16(kFace) : e.i16(kFace));
            if (o.i32(kBlink)==0&&w.check(kTouch, p, e, flame)!=0) w.fire_hurt(p, e);
            if (kind==kBack) {
                copy_place(e, 8, e, kBefore);
                if (o.u8(kKind)!=kGroundShip) hurts(w.frame_box(sprites, static_cast<std::uint16_t>(e.i16(kFace)+8), 0));
            }
        }
        if (kind<kAuger) return;
        hurts(w.frame_box(sprites, static_cast<std::uint16_t>(e.i16(kFace)+0x11), 0));
        const Box part = w.frame_box(sprites, 0xf, 0);
        const std::int32_t x = e.i32(8), y = e.i32(0xc);
        for (int i = 0; i<e.i16(kParts); ++i) {
            const Point at = segment(e, i);
            e.i32(8) = at.x;
            e.i32(0xc) = at.y;
            if (e.i16(0xe)>w.screen(4)&&e.i16(0xe)<bottom_edge(w)) hurts(part);
            e.i32(8) = x;
            e.i32(0xc) = y;
        }
    });
}

// ----------------------------------------------------------------------------------------------- the encounters on the way

template <class W> inline void init(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    const Ent back = w.entity(kMateSlot);
    e.u64(kMate) = back.address();
    w.reset_to(back, kDrillMobile);
    copy_place(back, 8, e, 8);
    create(back, kBack, w);
    back.u64(kMate) = e.address();
    if (e.u8(kSequence)==2||e.u8(kSequence)==3) {
        e.u8(kSide) = 1;
        back.u8(kSide) = 1;
    }
    const Ent eggman = w.create(kEggMobile, 0, e.i32(8), e.i32(0xc));
    eggman.u64(0xd8) = e.address();
    eggman.u64(0xe0) = e.address(kBeaten);
    eggman.u64(0xe8) = e.address(kGone);
    eggman.u64(0x138) = e.address(kBlink);
    eggman.u64(0xf8) = 0;
    eggman.i32(0x44) = 1;
    e.u64(kEgg) = eggman.address();
    eggman.u8(kGroup) = e.u8(kGroup);
    eggman.i16(0xfa) = -6;
    eggman.i16(0xfe) = 4;
    eggman.i32(0x100) = 0x4c;
    w.anim(eggman, 0x78, w.st(kEggMobile).u16(4), 1, true, 0);
    switch (e.i8(kKind)) {
        case kInStage: set_state(e, kState, kStageWait); break;
        case kAirShip:
            e.i32(kSafe) = 1;
            set_state(e, kState, kAirWait);
            break;
        case kGroundShip:
            back.i32(kOff) = 0;
            set_state(e, kState, kGroundWait);
            break;
        default: break;
    }
}
template <class W> inline void stage_wait(Ent e, W& w) {
    const auto zone = w.zone();
    if (e.u8(kSide)!=0 ? w.screen(0)>zone.i32(0x150) : right_edge(w)<zone.i32(0x160)) return;
    e.i16(kCount) = 0x7f;
    const Static setup = w.st(kMGZSetup);
    setup.i16(mg::kSetupPhase) = e.i8(kSequence);
    mg::rumble(w);
    w.music_transition(4, kMusicSpeed);
    set_state(e, kState, kStageBurst);
}
template <class W> inline void stage_burst(Ent e, W& w) {
    if (e.i16(kCount)>0) {
        e.i16(kCount) -= 1;
        if (e.i16(kCount)!=0) return;
        e.i32(kOff) = 0;
        e.i16(0x1e) = -8;
        mate(e).i32(kOff) = 0;
        rubble(e, w);
        laugh(egg(e), w);
    }
    if (e.i32(0x1c)<0) {
        e.i32(0x1c) += 0x4000;
        if (e.i32(0x1c)>=0) {
            e.i32(0x1c) = 0;
            set_state(e, kState, kStageHover);
            hover_values(e);
        }
    }
    w.process(mate(e), kSprite);
}
template <class W> inline void stage_hover(Ent e, W& w) {
    hover(e);
    const Ent back = mate(e);
    if (e.i8(kTurns)>6||(e.i32(kBlink)!=0&&e.i8(kTurns)>0)) {
        e.i16(0x1e) = -4;
        e.i16(kCount) = 0;
        show(back, back.u16(kSprite+0xc), back.i32(kFrame)%3+w.loop_index(back, kSprite), w);
        set_state(e, kState, kStageRise);
    }
    w.process(back, kSprite);
}
template <class W> inline void stage_rise(Ent e, W& w) {
    e.u16(kCount) += 1;
    w.process(mate(e), kSprite);
    if (e.i32(kOff)==0&&w.tile_collision(e, w.zone().u8(0x240), 2, 0, 0, px(w.hitbox(e, kSprite).top-e.i16(0x1e)), false)) {
        e.i32(kOff) = 1;
        rubble(e, w);
        w.music_ref(0x258) = -1;
        w.music_restore(kMusicSpeed);
    }
    if (e.i16(kCount)<0x7f) return;
    release_markers(e, w);
    set_state(e, kState, 0);
}

// -------------------------------------------------------------------------------------------------------- the boss in the air

template <class W> inline void into_group(Ent e, int back, W& w) {
    const std::uint8_t group = w.zone().u8(0x25e);
    e.u8(kGroup) = group;
    egg(e).u8(kGroup) = group;
    mate(e).u8(kGroup) = w.zone().u8(back);
}
/** The music for the boss has come. */
template <class W> inline bool music_there(W& w) {
    const std::int32_t track = w.music().i32(0x24c);
    return track==3||track==4||w.scene(kSceneMode34f8)!=0;
}
template <class W> inline void air_wait(Ent e, W& w) {
    if (right_edge(w)<w.zone().i32(0x160)) return;
    into_group(e, 0x25f, w);
    const float part = static_cast<float>(static_cast<std::int32_t>(w.screen(8)))*0.003125f;
    e.i32(8) = static_cast<std::int32_t>(static_cast<std::uint32_t>(px(w.screen(0)))-static_cast<std::uint32_t>(static_cast<std::int32_t>((part+part)*part*part*-5242880.0f)));
    e.i16(0xe) = static_cast<std::int16_t>(w.screen(4)-0x30);
    mate(e).i32(kOff) = 0;
    set_state(e, kState, kAirDescend);
    if (w.scene(kSceneMode34f8)==0) w.music_transition(4, kMusicSpeed);
}
template <class W> inline void air_descend(Ent e, W& w) {
    if (!music_there(w)) return;
    e.i32(0x1c) = 0x8000;
    const int y = w.screen(4)+0x2f;
    if (e.i16(0xe)<y) return;
    e.i16(0xe) = static_cast<std::int16_t>(y);
    e.i16(0x1e) = 0;
    hover_values(e);
    set_state(e, kState, kAirHover);
}
template <class W> inline void air_hover(Ent e, W& w) {
    hover(e);
    const Ent back = mate(e);
    if (e.i8(kTurns)==3) {
        if (-static_cast<std::int64_t>(e.i32(0x1c))>4*static_cast<std::int64_t>(e.i32(kSpeed))) back.i32(kAngle) += 8;
    } else if (e.i8(kTurns)>=4) {
        back.i32(kAngle) += 8;
        if (e.i32(0x1c)>=0) {
            e.i32(0x1c) = 0;
            set_state(e, kState, kAirSlam);
            laugh(egg(e), w);
        }
    }
    if (back.i32(kAngle)>=0x80) back.i32(kAngle) = 0x80;
}
template <class W> inline void air_slam(Ent e, W& w) {
    const Ent back = mate(e);
    w.process(back, kSprite);
    if (back.i32(kFrame)!=w.frame_count(back, kSprite)-1) return;
    e.i32(kWay) = 0;
    set_state(e, kState, kAirImpact);
    e.i16(0x1e) = 4;
    copy_place(e, kStart, e, 8);
}
/** The rubble @p down px below it. */
template <class W> inline void rubble_below(Ent e, std::int32_t down, W& w) {
    const std::int32_t y = e.i32(0xc);
    e.i32(0xc) += down;
    rubble(e, w);
    e.i32(0xc) = y;
}
template <class W> inline void air_impact(Ent e, W& w) {
    const int layers = w.zone().u8(0x240);
    if (w.tile_collision(e, layers, 0, 0, 0, 0x480000, false)&&e.i32(kWay)==0) {
        rubble_below(e, 0x400000, w);
        e.i32(kWay) = 1;
        into_group(e, 0x25f, w);
    }
    if (w.tile_collision(e, layers, 0, 0, 0, 0x1c0000, false)) {
        e.i32(0x1c) = 0;
        e.i16(kCount) = 0;
        set_state(e, kState, kAirCollapse);
        play(kSfxThunk, w);
        w.shake(0, 0, 16, 1, 1);
    }
    w.process(mate(e), kSprite);
}
template <class W> inline void air_collapse(Ent e, W& w) {
    e.u16(kCount) += 1;
    if (e.u16(kCount)==0x1c) {
        e.i16(kCount) = 0;
        drop_floor(e, w);
        w.play_loop(w.st(kDrillMobile).u16(kSfxDrill), kDrillLoop);
        set_state(e, kState, kAirUnlodge);
        w.st(kMGZSetup).u16(mg::kSetupPhase) = mg::kPhaseCollapse;
    }
    w.process(mate(e), kSprite);
}
template <class W> inline void air_unlodge(Ent e, W& w) {
    const Ent back = mate(e);
    e.u16(kCount) += 1;
    if (e.u16(kCount)==0x24) {
        show(back, 7, 0, w);
        e.i16(0x1e) = -4;
    }
    const int y = e.i16(kStart+6)+0x11;
    if (e.i16(0xe)<y) {
        for (const Ent part : {e, back, egg(e)}) part.u8(kGroup) += 6;
        if (w.scene(kSceneMode3510)==3) {
            const std::uint8_t players = w.zone().u8(0x262);
            if (back.u8(kGroup)>=players) back.u8(kGroup) = static_cast<std::uint8_t>(players-1);
        }
        e.i16(0xe) = static_cast<std::int16_t>(y);
        e.i32(0x1c) = 0;
        e.i16(kCount) = 0;
        set_state(e, kState, kAirRise);
    }
    w.process(back, kSprite);
    fall_along(w);
}
template <class W> inline void air_rise(Ent e, W& w) {
    const Ent back = mate(e);
    e.u16(kCount) += 1;
    if (e.i16(kCount)>=0x7c) {
        back.i32(kAngle) += 8;
        if (back.i32(kAngle)>0xe0) back.i32(kAngle) = 0xe0;
    }
    if (e.i16(kCount)>=0xbc) {
        e.i16(0x1e) = -4;
        set_state(e, kState, kAirBoss);
    }
    w.process(back, kSprite);
    fall_along(w);
}
template <class W> inline void air_boss(Ent e, W& w) {
    fall_along(w);
    const Ent back = mate(e);
    w.process(back, kSprite);
    if (e.i16(0xe)>=w.screen(4)-0x60) return;
    w.each(kTilePlatform, false, [&](Ent t) { w.reset(t); });
    w.each(kGenericTrigger, false, [&](Ent t) { w.reset(t); });
    const Static setup = w.st(kMGZSetup), st = w.st(kDrillMobile);
    setup.i32(mg::kSetupSpeed) = 0;
    st.i32(kFallen) = -1;
    setup.u16(mg::kSetupPhase) = mg::kPhaseFlight;
    e.i32(kSafe) = 0;
    e.u64(0x18) = 0;
    e.u8(kSide) = 1;
    e.i16(kCount) = 0;
    back.u8(kTurns) = 0;
    show(back, 6, 0, w);
    place(e, right_edge(w)+0x30, middle_y(w));
    hover_values(e);
    set_state(e, kState, kAirBegin);
    into_group(e, 0x25e, w);
    w.stop(st.u16(kSfxDrill));
    play(kSfxDrillEnd, w);
}
template <class W> inline void air_begin(Ent e, W& w) {
    const Static st = w.st(kDrillMobile);
    in_flight(false, w);
    e.u16(kCount) += 1;
    if (e.i16(kCount)==0x20) {
        const std::int32_t who = w.scene(kScenePlayers);
        if ((who & 0xfe)==2) {
            st.i32(kTailsAlone) = 1;
        } else if (who>>8<=0) {   // nobody with him: Tails comes
            const Ent p = w.entity(1);
            w.reset_to(p, kPlayer);
            p.i32(kCharacter) = 2;
            w.new_player(p);
        }
        hold_players(true, w);
        w.each(kPlayer, true, [&](Ent p) { p.i16(0xa) = static_cast<std::int16_t>(w.screen(0)+0x38); });
    } else if (e.i16(kCount)>0x20) {
        hold_players(true, w);
    }
    if (e.i16(kCount)>=0x20&&e.i16(kCount)<=0x6f) {
        bool first = true, lifted = false;
        w.each(kPlayer, false, [&](Ent p) {
            if (first) {
                if ((p.u64(0xf0)==kPlayerCarried||st.i32(kTailsAlone)!=0)&&p.i32(0x1c)<=0&&p.i16(0xe)>bottom_edge(w)) lifted = true;
            }
            first = false;
            if (!lifted) return;
            p.i32(0x18) = 0x10000;
            p.u8(kSide) = 0;
        });
    }
    if (e.i16(kCount)>=0x80) {
        e.u16(0xa) -= 3;
        e.i16(0x1a) = 2;
        if (e.i16(0xa)<w.entity(0).i16(0xa)) set_state(e, kState, kAirStart);
    }
    hover(e);
}
template <class W> inline void air_start(Ent e, W& w) {
    in_flight(true, w);
    hover(e);
    if (e.i16(0xa)>right_edge(w)+0x50) next_attack(e, w);
}
/** The three attacks, each once the way is free. */
template <class W> inline void air_attack(Ent e, W& w) {
    in_flight(true, w);
    e.u16(kCount) += 1;
    if (e.i16(kCount)<0x40) return;
    const std::uint64_t state = e.u64(kState);
    const Ent back = mate(e);
    e.u64(0x18) = 0;
    if (state==kFromLeft) {
        e.i16(0x1a) = 2;
        back.i32(kAngle) = 0xe0;
    } else {
        e.u16(0xa) -= 2;
        e.i32(8) -= 0x8000;
        e.i16(0x1a) = 3;
        e.i16(0x1e) = state==kFromAbove ? 2 : -2;
        back.i32(kAngle) = state==kFromAbove ? 0x80 : 0;
    }
    w.process(back, kSprite);
    if (state==kFromLeft ? e.i16(0xa)>right_edge(w)+0x50 : state==kFromAbove ? e.i16(0xe)>bottom_edge(w)+0x50 : e.i16(0xe)<w.screen(4)-0x50)
        next_attack(e, w);
}
/** small, in the background; where it leaves the screen the vehicle comes from. */
template <class W> inline void fly_away(Ent e, W& w) {
    const auto wide = static_cast<float>(static_cast<std::int32_t>(w.screen(8)));
    const auto most = static_cast<std::int32_t>(-20971520.0f/wide);
    const int route = e.i16(kFace);
    if (e.i32(kWay)==0) {
        e.i32(kWay) = 1;
        e.i16(0x1a) = -4;
        play(kSfxFly, w);
        if (route==0) {
            e.i16(0x1e) = 4;
        } else if (route==1) {
            e.i16(0x1e) = -4;
        } else if (route==2) {
            e.i16(0x1e) = -3;
            e.u16(0xe) -= 16;
            e.i32(0x18) = static_cast<std::int32_t>(wide*-837.8181762695312f);
        }
    }
    const Ent ship = mate(e);
    const auto send = [&](std::uint64_t state, int x, int y) {
        ship.i16(kCount) = 0;
        mate(ship).i32(kFrame) = 0;
        ship.u64(0x18) = 0;
        place(ship, x, y);
        set_state(ship, kState, state);
        set_state(e, kState, kDestroy);
    };
    if (route==0||route==1) {
        e.i32(0x10) -= 4;
        e.i32(0x1c) += route==0 ? -0x1c00 : 0x1c00;
        e.i32(0x18) += static_cast<std::int32_t>(873813.375f/wide);
        if (route==0 ? e.i16(0xe)<w.screen(4)-0x30 : e.i16(0xe)>bottom_edge(w)+0x30)
            send(route==0 ? kFromAbove : kFromBelow, middle_x(w), route==0 ? w.screen(4)-0x50 : bottom_edge(w)+0x50);
    } else if (route==2) {
        e.i32(0x10) -= (w.zone().i32(0x14c) & 1)!=0 ? 4 : 3;
        e.i32(0x1c) += 0xe00;
        e.i32(0x18) += static_cast<std::int32_t>(wide*3.6571431159973145f);
        if (e.i32(0x1c)>0) e.i32(0x1c) -= 0xe0;
        if (e.i16(0xa)<w.screen(0)-0x30) send(kFromLeft, w.screen(0)-0x50, middle_y(w));
    }
    if (e.i32(0x10)<0x40) e.i32(0x10) = 0x40;
    e.i32(0x14) = e.i32(0x10);
    if (e.i32(0x18)>most) e.i32(0x18) = most;
    w.process(e, kSprite);
}

// ----------------------------------------------------------------------------------------------------- the boss on the ground

/** An auger of the @p width'th part (of 256) of the screen, at its lower or upper edge. */
template <class W> inline std::int32_t across(int part, W& w) {
    return static_cast<std::int32_t>(static_cast<float>(static_cast<std::int32_t>(w.screen(8)))*-204.8000030517578f*static_cast<float>(part));
}
template <class W> inline void ground_wait(Ent e, W& w) {
    if (right_edge(w)<w.zone().i32(0x160)) return;
    w.layer_group(w.layer_called("BG Front"), 0);
    e.i16(kCount) = 0x43;
    set_state(e, kState, kGroundThrow);
}
template <class W> inline void ground_throw(Ent e, W& w) {
    if (music_there(w)) e.u16(kCount) -= 1;
    if (e.i16(kCount)>0) return;
    const int part = w.rand(0, 0x100)-0x80;
    e.u8(kSide) = part<=0;
    const auto x = static_cast<std::int32_t>(static_cast<std::uint32_t>(px(w.screen(0)))-static_cast<std::uint32_t>(across(part+0xa8, w)));
    const Ent a = w.create(kDrillMobile, kAuger, x, px(w.screen(4)+0x10));
    a.u64(kMate) = e.address();
    a.i32(0x44) = 1;
    set_state(e, kState, 0);
}
/** along the auger, through the ground or the ceiling. */
template <class W> inline void ground_follow(Ent e, W& w) {
    e.u16(kCount) += 1;
    const int count = e.i16(kCount), vy = e.i16(0x1e);
    if (count<=3) {
        if (e.i32(0x18)!=0) {
            e.i32(8) += e.i32(0x18);
            e.i32(0xc) += e.i32(0x1c);
        }
        e.i32(kWay) = 0;
    } else if (count==0x23) {
        const std::int32_t y = e.i32(0xc);
        e.i32(0xc) = e.i32(kStart+4);
        if (vy>0) e.u16(0xe) += 0x10;
        rubble(e, w);
        e.i32(0xc) = y;
        e.i32(kStays) = 0;
    } else if (count>=0x46) {
        if (e.i32(kWay)==0) {
            const std::int32_t down = px(vy>0 ? 42 : -42);
            if (w.tile_collision(e, w.zone().u8(0x240), vy>0 ? 0 : 2, 0, 0, down, false)) {
                const std::int32_t y = e.i32(0xc);
                e.i32(0xc) += down;
                rubble(e, w);
                copy_place(e, kStart, e, 8);
                e.i32(0xc) = y;
                e.i32(kWay) = 1;
            }
        } else if (vy<=0) {
            e.i16(kCount) = 0xbb;
            set_state(e, kState, kGroundThrow);
        }
    }
    if (vy<=0||e.i32(0x18)>=0||e.i32(0x1c)<=0||e.u8(kSide)!=1) return;
    e.u8(kSide) = 0;
    mate(e).i32(kAngle) -= 0x41;
}

template <class W> inline void auger_init(Ent e, W& w) {
    const int x = e.i16(0xa), y = e.i16(0xe);
    const bool up = y>middle_y(w);
    e.u8(0x54) = 2;
    e.i32(0x1c) = 0x40000;
    e.i16(kParts) = 0x20;
    e.i16(kPart) = 0x14;
    if (up) {
        e.i16(kParts) = 0x10;
        e.i16(0x1e) = -4;
    }
    e.i32(0x18) = 0;
    if (w.rand(0, 2)!=0) e.i16(0x1a) = x>middle_x(w) ? -4 : 4;
    copy_place(e, kBefore, e, 8);
    e.u16(0xe) += up ? -16 : 16;
    rubble(e, w);
    copy_place(e, 8, e, kBefore);
    set_state(e, kState, kAugerDrill);
    e.i16(kCount) = 0;
}
/** The vehicle comes along the auger @p a, at the end of its shaft. */
inline void follow_auger(Ent ship, Ent a, int count) {
    const Point end = segment(a, a.i16(kParts)-2);
    ship.i32(8) = end.x;
    ship.i32(0xc) = end.y;
    ship.u64(0x18) = 0;
    ship.i16(0x1a) = static_cast<std::int16_t>(a.i16(0x1a)/2);
    ship.i16(0x1e) = static_cast<std::int16_t>(a.i16(0x1e)/2);
    ship.i32(kStays) = 1;
    ship.i16(kCount) = static_cast<std::int16_t>(count);
}
template <class W> inline int auger_angle(Ent a, W& w) {
    return w.atan2(static_cast<std::int32_t>(a.u32(kBefore)-a.u32(8)), static_cast<std::int32_t>(a.u32(kBefore+4)-a.u32(0xc)));
}
template <class W> inline void auger_drill(Ent e, W& w) {
    e.u16(kCount) += 1;
    if (e.i32(0x1c)>0) {   // down: the next one comes up
        if (e.i16(kCount)>=0x57) {
            const int n = across(w.rand(0, 0x100)+0x28, w)/2;
            auto x = static_cast<std::uint32_t>(px(w.screen(0)))-static_cast<std::uint32_t>(n);
            if (e.i16(0xa)<middle_x(w)) x += static_cast<std::uint32_t>(px(w.screen(0x10)));
            const Ent a = w.create(kDrillMobile, kAuger, static_cast<std::int32_t>(x), px(bottom_edge(w)-8));
            a.u64(kMate) = e.address();
            a.i32(0x44) = 1;
            set_state(e, kState, kAugerOut);
        }
    } else if (e.i16(kCount)>0x2f) {   // up: the vehicle follows the first one
        e.i16(kCount) = 0;
        e.i32(kStays) = 1;
        mate(e).i32(kStays) = 1;
        w.shake(0, 0, 3, 1, 1);
        play(kSfxClose, w);
        set_state(e, kState, kAugerOut);
        const Ent a = mate(e), ship = mate(a);
        follow_auger(ship, a, 0);
        copy_place(ship, kStart, a, kStart);
        const Ent back = mate(ship);
        back.i32(kAngle) = auger_angle(a, w);
        if (a.i32(0x18)!=0) {
            ship.u16(0xe) -= 14;
            if (ship.u8(kSide)==0) back.i32(kAngle) -= 0x3f;
        } else {
            back.i32(kAngle) = 0x80;
            ship.u16(0xa) += ship.u8(kSide)==0 ? -12 : 12;
        }
        set_state(ship, kState, kGroundFollow);
    }
    turn(e, w);
    w.process(e, kSprite);
}
template <class W> inline void auger_out(Ent e, W& w) {
    const Ent o = mate(e);
    /** The auger ends where the vehicle has come to. */
    const auto shorten = [e](auto passed) {
        for (int i = 0; i<e.i16(kParts); ++i)
            if (passed(segment(e, i).y)) e.i16(kParts) = static_cast<std::int16_t>(i);
    };
    if (o.u8(kKind)==kGroundShip) {
        if (o.i32(0x1c)>0) shorten([o](std::int32_t y) { return o.i32(0xc)>y; });
        turn(e, w);
        return;
    }
    const Ent ship = mate(o);
    if (ship.i32(kWay)!=0&&e.i32(kWay)==0) {
        e.u16(kCount) += 1;
        if (e.i16(kCount)>0x67) {
            follow_auger(ship, e, 0x22);
            const Ent back = mate(ship);
            back.i32(kAngle) = auger_angle(e, w);
            if (e.i32(0x18)!=0) {
                ship.u8(kSide) = ship.i16(0xa)>middle_x(w);
                ship.u16(0xe) -= 22;
                if (ship.u8(kSide)==0) back.i32(kAngle) -= 0x40;
            } else {
                ship.u16(0xe) -= 36;
                back.i32(kAngle) = 0;
                ship.u16(0xa) += ship.u8(kSide)==0 ? -22 : 22;
            }
            set_state(ship, kState, kGroundFollow);
            ship.i32(kWay) = 0;
            e.i32(kWay) = 1;
        }
    }
    if (ship.i32(0x1c)<0) {
        shorten([ship](std::int32_t y) { return ship.i32(0xc)<y; });
        if (e.i16(kParts)<=1) {
            set_state(e, kState, kDestroy);
            set_state(o, kState, kDestroy);
            return;
        }
    }
    turn(e, w);
}

// --------------------------------------------------------------------------------------------------------------- the end

template <class W> inline void destroy(Ent e, W& w) {
    const int kind = e.u8(kKind);
    if (kind!=kAirShip&&kind!=kGroundShip) {
        w.reset(e);
        return;
    }
    e.u16(kCount) += 1;
    if (e.u16(kCount)==0x41) {
        if (w.scene(kSceneMode3510)==2) {
            w.music_fade(kMusicSpeed);
            w.stop(w.player_sfx(0x1264));
        } else if (w.scene(kSceneMode34f8)==0) {
            w.music_transition(0, kMusicSpeed);
        }
        w.anim(egg(e), 0x78, w.st(kEggMobile).u16(4), 0, true, 0);
        e.u8(kGone) = 1;
        show(e, 0x1b, 0, w);
        for (int i = 0; i<w.frame_count(e, kSprite); ++i) {
            const Ent d = wreck(e.i32(8), e.i32(0xc), 0x1b, i, w);
            d.u8(kSide) = e.u8(kSide);
            throw_piece(d, i+10, w);
            d.i32(s3k_fragments::kAnimating) = 0;
        }
        for (int i = 0; i<2; ++i) {
            const Ent d = wreck(e.i32(8), e.i32(0xc), 4, e.i16(kFace), w);
            d.u8(kSide) = e.u8(kSide);
            const bool left = (e.u8(kSide)!=0)!=(i!=0);
            d.i16(0x1e) = -2;
            d.i16(0x1a) = left ? -3 : 3;
            if (i!=0) d.u16(0xa) += e.u8(kSide)==0 ? -20 : 20;
            d.i32(s3k_fragments::kAnimating) = 0;
        }
        w.each(kDrillMobile, false, [](Ent o) { o.u8(0x5d) = 0; });
        e.u8(kSide) = 0;
    } else if (e.i16(kCount)>0x40&&egg(e).i16(0xa)>right_edge(w)) {
        const auto zone = w.zone();
        const bool normal = w.scene(kSceneMode34f8)==0;
        const auto end_act = [&](std::uint64_t end) {
            if (!w.second_act()) return;
            zone.i32(0x18) = 1;
            set_state(zone, 8, end);
        };
        const auto end_now = [&](std::uint64_t end) {
            w.next_scene();
            set_state(zone, 8, end);
            if (next_state(zone, 8)!=end) return;
            if (end==mg::kEndInAir) mg::end_in_air(w);
            else mg::end_on_ground(w);
        };
        if (kind==kGroundShip) {
            if (normal) end_act(mg::kEndOnGround);
            w.each(kBoundsMarker, false, [](Ent m) { m.i32(0xa4) = 2; });
            release_markers(e, w);
            if (!normal) end_now(mg::kEndOnGround);
            e.u8(0x54) = 0;
        } else {
            if (normal) {
                const Ent capsule = w.create_with(kCapsule, 1, px(w.screen(8)/2+w.screen(0)), px(w.screen(4)));
                capsule.u16(0xe) += -(w.frame_height(capsule, 0x150)/2);
                capsule.u16(0xe) += -w.frame_height(capsule, 0x1b0);
                capsule.i32(0x1d4) = capsule.i32(0x1d4)/2;
                capsule.i32(0x1d8) = 1;
                w.no_victory() = 1;
                end_act(mg::kEndInAir);
            } else {
                end_now(mg::kEndInAir);
            }
            set_state(e, kState, kAfterFight);
        }
    }
    if (kind==kAirShip) in_flight(true, w);
}

// ------------------------------------------------------------------------------------------------------- the parts, Update

template <class W> inline void back_attach(Ent e, W& w) {
    if (e.i32(kWay)==0) {
        const Ent opening = w.entity(kOpeningSlot);
        w.reset_to(opening, kDrillMobile);
        copy_place(opening, 8, e, 8);
        create(opening, kOpening, w);
        opening.u64(kMate) = e.address();
        e.i32(kWay) = 1;
    }
    const Ent ship = mate(e);
    e.u8(0x54) = ship.u8(0x54);
    copy_place(e, 8, ship, 8);
    e.u8(kSide) = ship.u8(kSide);
}
inline void opening_attach(Ent e) {
    const Ent back = mate(e);
    if (!back||back.u64(kMate)==0) {
        set_state(e, kState, kDestroy);
        return;
    }
    e.u8(0x54) = back.u8(0x54);
    copy_place(e, 8, back, 8);
    e.u8(kSide) = back.u8(kSide);
    e.u8(kGroup) = static_cast<std::uint8_t>(mate(back).u8(kGroup)-1);
}

template <class W> inline void run_state(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kInit: init(e, w); break;
        case kDestroy: destroy(e, w); break;
        case kStageWait: stage_wait(e, w); break;
        case kStageBurst: stage_burst(e, w); break;
        case kStageHover: stage_hover(e, w); break;
        case kStageRise: stage_rise(e, w); break;
        case kAirWait: air_wait(e, w); break;
        case kAirDescend: air_descend(e, w); break;
        case kAirHover: air_hover(e, w); break;
        case kAirSlam: air_slam(e, w); break;
        case kAirImpact: air_impact(e, w); break;
        case kAirCollapse: air_collapse(e, w); break;
        case kAirUnlodge: air_unlodge(e, w); break;
        case kAirRise: air_rise(e, w); break;
        case kAirBoss: air_boss(e, w); break;
        case kAirBegin: air_begin(e, w); break;
        case kAirStart: air_start(e, w); break;
        case kAirFlown:
        case kAfterFight: in_flight(true, w); break;
        case kFromAbove:
        case kFromBelow:
        case kFromLeft: air_attack(e, w); break;
        case kGroundWait: ground_wait(e, w); break;
        case kGroundThrow: ground_throw(e, w); break;
        case kGroundFollow: ground_follow(e, w); break;
        case kBackAttach: back_attach(e, w); break;
        case kOpeningAttach: opening_attach(e); break;
        case kAugerInit: auger_init(e, w); break;
        case kAugerDrill: auger_drill(e, w); break;
        case kAugerOut: auger_out(e, w); break;
        case kFlyAway: fly_away(e, w); break;
        default: break;
    }
}
template <class W> inline void update(Ent e, W& w) {
    if (e.i8(kKind)<=kBack&&e.u64(kMate)==0&&e.u64(kState)!=kInit) {
        e.u8(0x54) = 0;
        return;
    }
    if (e.u64(kState)!=kDestroy) run_state(e, w);
    if (e.i32(kStays)==0) {
        copy_place(e, kBefore, e, 8);
        e.i32(8) += e.i32(0x18);
        e.i32(0xc) += e.i32(0x1c);
    }
    if (e.u64(kState)==kDestroy) {
        run_state(e, w);
        return;
    }
    turn(e, w);
    collide(e, w);
    if (e.u8(0x54)!=2||e.u8(kKind)!=kInStage||e.u64(kState)!=0||w.on_screen(e)) return;
    e.u8(0x54) = 0;
    mate(e).u8(0x54) = 0;
    egg(e).u8(0x54) = 0;
}

}  // namespace s3k_drill
