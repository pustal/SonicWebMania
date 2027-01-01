// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_bumpers.hpp"
#include "debris_fragments.hpp"
#include "egg_mobile.hpp"
#include "lbz_space.hpp"

namespace s3k_lbz {

namespace em = s3k_egg_mobile;
using s3k_cnz::wrap;

constexpr std::uint64_t kShooterInit = 0x24abc0, kShooterWaits = 0x24a4c0, kShooterRises = 0x24a4e0, kShooterOpens = 0x24a210, kShooterOpen = 0x24a470,
                        kShooterCloses = 0x24a0f0, kShooterBack = 0x249e30, kDriverComes = 0x24a7b0, kDriverSits = 0x24a930,
                        kShooterBall = 0x249e80, kShooterEnds = 0x24a5f0;
constexpr int kShooterType = 0x60, kShooterState = 0x68, kShooterSprite = 0x78, kShooterBox = 0x98, kShooterHome = 0xa0, kShooterOff = 0xa8,
              kShooterOther = 0xb0, kShooterShot = 0xb4, kShooterFlash = 0xb8, kShooterHealth = 0xbc, kShooterTimer = 0xbe, kShooterBeaten = 0xc0,
              kDriverLaughed = 0xc2;
// The static: the sprites, the sounds, the eight shots in a row, the fragments of a ball.
constexpr int kShooterSprites = 4, kShooterHit = 6, kShooterFires = 8, kShooterLaser = 0xa, kShooterShots = 0xc, kShooterPieces = 0x14;
constexpr int kHatchType = 0x80, kHatchAngle = 0x28, kHatchPart = 3, kHatchHome = 0xa8;
constexpr int kBossTrack = 4;

inline void shooter_static_load(Static st) {
    for (int i = 0; i<0xf4; ++i) st.u8(i) = 0;
    st.u64(kShooterSprites) = ~std::uint64_t{0};
    constexpr std::uint8_t shots[8] = {0, 2, 1, 2, 0, 1, 2, 1};
    for (int i = 0; i<8; ++i) st.u8(kShooterShots+i) = shots[i];
    constexpr std::int32_t pieces[8][5] = {{4, 0xf8, 0xf8, 0xfd00, 0xfd00}, {5, 8, 0xf8, 0x300, 0xfd00}, {6, 0xf8, 8, 0xfd00, 0xfe00}, {7, 8, 8, 0x300, 0xfe00},
                                           {0, 0xf0, 0xf0, 0xfc00, 0xfc00}, {1, 0x10, 0xf0, 0x400, 0xfc00}, {2, 0xf0, 0x10, 0xfc00, 0xfd00},
                                           {3, 0x10, 0x10, 0x400, 0xfd00}};
    for (int i = 0; i<8; ++i) {
        const int at = kShooterPieces+0x1c*i;
        st.i32(at) = 4;
        for (int k = 0; k<5; ++k) st.i32(at+4+4*k) = pieces[i][k];
    }
}
template <class W> inline void shooter_stage_load(W& w) {
    const Static st = w.st(kBallShooter);
    st.u16(kShooterSprites) = w.sprites("BallShooter.bin");
    st.u16(kShooterHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kShooterFires) = w.sfx("Stage/CannonFire.wav");
    st.u16(kShooterLaser) = w.sfx("Stage/LaserFire.wav");
    w.badnik_class(kBallShooter, 0, 0, 1);
}
/** @p data the type, 0 as the scene says. */
template <class W> inline void shooter_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kShooterType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x1000000;
    e.i32(0x24) = 0x1000000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    for (int off : {0, 4}) e.i32(kShooterHome+off) = static_cast<std::int32_t>(e.i32(8+off));
    e.i16(kShooterHealth) = 8;
    set_state(e, kShooterState, kShooterInit);
}
/** The cannon in bright colours while a hit blinks, its thread of three parts behind it. */
template <class W> inline void shooter_draw(Ent e, W& w) {
    if (e.u8(kShooterType)!=0) {
        w.draw(e, kShooterSprite);
        return;
    }
    const auto colours = [&](int row) {
        for (int i = 0; i<16; ++i) w.palette(0, 0xc0+i, w.palette_entry(3, row+i));
    };
    const bool bright = (e.u8(kShooterFlash) & 1)!=0;
    if (bright) colours(0x30);
    if (e.u64(kShooterState)!=kShooterEnds) {
        for (int i = 0; i<3; ++i) w.draw_new(w.st(kBallShooter).u16(kShooterSprites), 1, i, e.i32(8), static_cast<std::int32_t>(e.u32(0xc)+e.u32(kShooterOff+4)));
    }
    w.draw(e, kShooterSprite);
    if (bright) colours(0x20);
}

template <class W> inline Ent shooter_of(Ent e, W& w) { return w.entity(e.u16(kShooterOther)); }
/** The cannon, if there is one: it and @p e know each other's slots. */
template <class W, class F> inline void find_shooter(W& w, F f) {
    w.each(kBallShooter, true, [&](Ent base) {
        if (base.u8(kShooterType)!=0) return true;
        f(base);
        return false;
    });
}
template <class W> inline void shooter_init(Ent e, W& w) {
    const auto sprites = [&](int off) { return w.st(kEggMobile).u16(off); };
    const auto own = [&](int animation) { w.anim(e, kShooterSprite, w.st(kBallShooter).u16(kShooterSprites), animation, true, 0); };
    e.u8(0x54) = 2;
    switch (e.i8(kShooterType)) {
        case 0:
            own(0);
            set_state(e, kShooterState, kShooterWaits);
            break;
        case 1:
            w.anim(e, kShooterSprite, sprites(4), 3, true, 0);
            set_state(e, kShooterState, kShooterBack);
            find_shooter(w, [&](Ent base) {
                e.i32(kShooterOther) = w.slot(base);
                e.u8(0x57) = static_cast<std::uint8_t>(base.u8(0x57)-2);
                for (int off : {0, 4}) e.u32(kShooterOff+off) = e.u32(8+off)-base.u32(8+off);
            });
            break;
        case 2:
            e.u8(0x54) = 4;
            w.anim(e, kShooterSprite, em::eggman(w), 5, true, 0);
            set_state(e, kShooterState, kDriverComes);
            find_shooter(w, [&](Ent base) {
                base.i32(kShooterOther) = w.slot(e);
                e.i32(kShooterOther) = w.slot(base);
                e.u8(0x57) = static_cast<std::uint8_t>(base.u8(0x57)-1);
            });
            break;
        case 3:
            own(2);
            set_state(e, kShooterState, kShooterBall);
            break;
        default: break;
    }
    const Box b = w.hitbox(e, kShooterSprite);
    std::memcpy(e.at(kShooterBox), &b, sizeof(b));
}
inline void shooter_moves(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}

// --- The cannon ---
template <class W> inline void shooter_rises(Ent e, W& w) {
    e.i32(0xc) += -0x4000;
    e.i16(kShooterOff+6) -= 1;   // the thread turns
    if (e.i16(kShooterOff+6)<=-4) e.i16(kShooterOff+6) = 0;
    const std::int32_t top = wrap(std::int64_t{e.i32(kShooterHome+4)}-0x380000);
    if (e.i32(0xc)>top) return;
    e.i16(kShooterOff+6) = 0;
    e.i32(0xc) = top;
    e.i16(kShooterTimer) = 2;
    set_state(e, kShooterState, kShooterOpens);
    w.each(kInvisibleBlock, false, [](Ent b) {   // the cannon's own, as high as it is now
        if (b.i32(0x84)==0) return true;
        b.i16(0xe) += (b.u8(0x61) << 4)-0x30;
        return false;
    });
}
/** The hatch's parts turn by @p way to @p end; whether the first one is there. */
template <class W> inline bool hatch_turns(int way, std::int32_t end, std::int32_t& x, std::int32_t& y, W& w) {
    int count = 0;
    bool done = false;
    w.each(kPlatformClass, false, [&](Ent part) {
        if (part.i32(kHatchType)!=kHatchPart) return;
        part.i32(kHatchAngle) += way;
        if (w.zone().i32(0x14c)%16==0) part.i32(kHatchAngle) += way;
        const std::int32_t angle = part.i32(kHatchAngle);
        if (way>0 ? angle>=end : angle<=end) {
            part.i32(kHatchAngle) = end;
            if (count==0) {
                done = true;
                x = part.i32(8);
                y = part.i32(0xc);
            }
        }
        ++count;
    });
    return done;
}
template <class W> inline void shooter_opens(Ent e, W& w) {
    const std::int16_t wait = e.i16(kShooterTimer);
    e.i16(kShooterTimer) += 1;
    if (wait<0x11) return;
    std::int32_t x = 0, y = 0;
    if (!hatch_turns(1, 0x100, x, y, w)) return;
    e.i16(kShooterTimer) = 0;
    set_state(e, kShooterState, kShooterOpen);
    const Static st = w.st(kBallShooter);
    const Ent ball = w.create(kBallShooter, 3, x, y);
    const int way = st.u8(kShooterShots+e.u8(kShooterShot));
    e.u8(kShooterShot) += 1;
    ball.i32(kShooterOther) = way;
    ball.i32(0x48) = 1;
    ball.u16(0x59) = 0;
    ball.u8(0x58) = static_cast<std::uint8_t>(w.zone().u8(0x240));
    ball.u64(0x18) = 0;
    if (way<3) {
        constexpr struct { std::int16_t y, vx, vy; } ways[3] = {{-0x18, -6, -2}, {-0x18, -4, -1}, {0x18, -4, 0}};
        ball.i16(0xa) += 8;
        ball.i16(0xe) += ways[way].y;
        ball.i16(0x1a) = ways[way].vx;
        ball.i16(0x1e) = ways[way].vy;
    }
    if (e.u8(kShooterShot)>=8) e.u8(kShooterShot) = 0;
    w.play(st.u16(kShooterFires));
}
template <class W> inline void shooter_closes(Ent e, W& w) {
    std::int32_t x = 0, y = 0;
    if (!hatch_turns(-1, 0xc0, x, y, w)) return;
    e.i16(kShooterTimer) = 0;
    set_state(e, kShooterState, kShooterOpens);
}
inline void shooter_open(Ent e) {
    const std::int16_t wait = e.i16(kShooterTimer);
    e.i16(kShooterTimer) += 1;
    if (wait<0x7f) return;
    e.i16(kShooterTimer) = 0;
    set_state(e, kShooterState, kShooterCloses);
}
/** the cannon falls off the screen and takes the others with it; a ball bursts. */
template <class W> inline void shooter_ends(Ent e, W& w) {
    if (e.u8(kShooterType)==0) {
        shooter_moves(e);
        e.i32(0x1c) += 0x1c00;
        const std::int16_t frame = e.i16(kShooterTimer);
        if (frame==0x3c) {
            w.music_ref(0x258) = -1;
            w.music_restore(kTrackFades);
        }
        e.i16(kShooterTimer) += 1;
        if (frame<0xa0) return;
        w.reset(e);
        w.each(kBallShooter, true, [&](Ent other) { w.reset(other); });
    } else if (e.u8(kShooterType)==3) {
        const Static st = w.st(kBallShooter);
        w.st(kDebris).u16(s3k_fragments::kSpritesUsed) = static_cast<std::uint16_t>(st.u16(kShooterSprites));
        const Ent burst = s3k_fragments::burst(st.address(kShooterPieces), 8, e.i32(8), e.i32(0xc), 0x3800, 1, 2, 0, 1, w);
        burst.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        w.reset(e);
        w.play(st.u16(kShooterHit));
    }
}

// --- A ball ---
template <class W> inline void ball_rolls(Ent e, W& w) {
    w.process(e, kShooterSprite);
    e.i16(kShooterTimer) += 1;
    if (e.i16(kShooterTimer)<0x10) {
        shooter_moves(e);
        return;
    }
    Box b;
    std::memcpy(&b, e.at(kShooterBox), sizeof(b));
    w.movement(e, b, b);
    if (e.i32(0x50)==0) {
        e.i32(0x1c) += 0x2000;
        return;
    }
    const bool high = e.i32(kShooterOther)==0;   // bursts where it lands, the others at a wall
    if (w.tile_collision(e, w.zone().u8(0x240), 3, 0, 0x100000, 0, false)||high) {
        set_state(e, kShooterState, kShooterEnds);
        next_state(e, kShooterState);
        shooter_ends(e, w);
    }
    e.i32(0x34) += (w.sin256(e.i32(0x28))*5*0x1000) >> 8;
    const std::int32_t speed = e.i32(0x34);
    if (e.i16(kShooterTimer)%4!=0||(speed<0 ? wrap(-std::int64_t{speed}) : speed)<0x25555) return;
    const Box at = w.hitbox(e, kShooterSprite);   // dust where it skids
    const int edge = speed<0 ? at.right : at.left;
    const std::int32_t x = wrap(std::int64_t{e.i32(8)}+(edge+edge/2)*0x10000), y = wrap(std::int64_t{e.i32(0xc)}+at.bottom*0x10000);
    const Ent dust = w.create(kDebris, 2, x, y);
    w.anim(dust, 0x70, w.st(kBallShooter).u16(kShooterSprites), 3, true, 0);
    dust.i16(0x1e) = -2;
    dust.i32(0xf4) = -0xe00;
}

// --- Eggman ---
template <class W> inline void driver_comes(Ent e, W& w) {
    if (w.music().i32(0x24c)!=kBossTrack||w.screen(0)+w.screen(8)<w.zone().i32(0x160)) {
        e.i32(0x1c) = 0;
        e.i32(0x18) = -0x18000;
        e.i32(0x50) = 1;
        return;
    }
    w.process(e, kShooterSprite);
    if (e.i32(0x50)==0) e.i32(0x1c) += 0x1c00;
    shooter_moves(e);
    const Ent base = shooter_of(e, w);
    if (e.i32(0xc)>=base.i32(0xc)) {
        e.i32(0xc) = static_cast<std::int32_t>(base.i32(0xc));
        e.u64(kShooterOff) = 0;
        e.i16(kShooterOff+6) += 0x14;
        set_state(e, kShooterState, kDriverSits);
        e.i16(kShooterTimer) = 0;
        e.u8(0x54) = 2;
        return;
    }
    if (e.i32(0x50)==0||e.i32(8)>wrap(std::int64_t{base.i32(8)}+0x400000)) return;
    w.anim(e, kShooterSprite, em::eggman(w), 7, true, 0);
    e.i16(0xe) += -4;
    e.i32(0x1c) = wrap(std::int64_t{e.i32(0x18)}-0x4000);
    e.i32(0x50) = 0;
}
/** The view goes on by two pixels: the bounds of a marker and all of the players'. */
template <class W> inline void view_goes_on(Ent marker, W& w) {
    marker.i16(0xa) += -2;
    const auto zone = w.zone();
    for (int i = 0; i<w.player_count(); ++i) {
        for (int off : {0x178, 0x154, 0x164}) marker.i32(off+4*i) = 0;
        for (int off : {0x190, 0x1a0}) zone.i32(off+4*i) += -0x20000;
        for (int off : {0x150, 0x160}) zone.i32(off+4*i) += -2;
        w.apply_marker(marker, w.entity(i), true);
    }
}
template <class W> inline void driver_sits(Ent e, W& w) {
    e.i16(kShooterTimer) += 1;
    const Ent base = shooter_of(e, w);
    for (int off : {0, 4}) e.u32(8+off) = base.u32(8+off)+e.u32(kShooterOff+off);
    e.u8(0x57) = static_cast<std::uint8_t>(base.u8(0x57)-1);
    w.process(e, kShooterSprite);
    em::expressions(e, kShooterSprite, base.address(kShooterBeaten), base.address(kShooterFlash), kDriverLaughed, w);
    if (e.i16(kShooterTimer)<0x18) {
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(kMarkerId)==2) view_goes_on(m, w);
        });
    } else if (e.i16(kShooterTimer)==0x19) {
        w.play(w.st(kEggMobile).u16(0x14));
        set_state(base, kShooterState, kShooterRises);
        w.anim(e, kShooterSprite, em::eggman(w), 9, true, 0);
        e.u8(kDriverLaughed) = 1;
    }
}

// --- Update ---
template <class W> inline void shooter_run(Ent e, W& w) {
    switch (next_state(e, kShooterState)) {
        case kShooterInit: shooter_init(e, w); break;
        case kShooterWaits: e.u64(kShooterOff) = 0; break;
        case kShooterRises: shooter_rises(e, w); break;
        case kShooterOpens: shooter_opens(e, w); break;
        case kShooterOpen: shooter_open(e); break;
        case kShooterCloses: shooter_closes(e, w); break;
        case kShooterBack: {
            const Ent base = shooter_of(e, w);
            for (int off : {0, 4}) e.u32(8+off) = base.u32(8+off)+e.u32(kShooterOff+off);
            break;
        }
        case kDriverComes: driver_comes(e, w); break;
        case kDriverSits: driver_sits(e, w); break;
        case kShooterBall: ball_rolls(e, w); break;
        case kShooterEnds: shooter_ends(e, w); break;
        default: break;
    }
}
/** The last hit: the cannon flies apart, its hatch too, and the way on is free. */
template <class W> inline void shooter_beaten(Ent e, W& w) {
    const Static st = w.st(kBallShooter);
    e.i32(kShooterFlash) = 0;
    e.i16(kShooterTimer) = 0;
    e.u8(kShooterBeaten) = 1;
    e.u64(0x18) = 0;
    e.i16(0x1e) = -2;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
    s3k_flame_mobile::explosion_spawner(e, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x80, 3, 2, w);
    set_state(e, kShooterState, kShooterEnds);
    w.each(kBallShooter, true, [](Ent ball) {
        if (ball.u8(kShooterType)==3) set_state(ball, kShooterState, kShooterEnds);
    });
    w.give_score(w.entity(0), 1000);
    w.each(kInvisibleBlock, false, [&](Ent b) { w.reset(b); });
    const auto piece = [&](std::int32_t x, std::int32_t y, int frame) {
        const Ent d = w.create(kDebris, 2, x, y);
        w.anim(d, 0x70, st.u16(kShooterSprites), 5, true, frame);
        return d;
    };
    for (int i = 0; i<9; ++i) {
        const Ent d = piece(e.i32(8), e.i32(0xc), i);
        d.i32(0xf4) = 0x3800;
        d.i32(0xf8) = 1;
        s3k_fragments::speed(d, i%3, w);
        d.i16(0x1e) = -2;
    }
    int vx = -4;
    w.each(kPlatformClass, false, [&](Ent part) {
        if (part.i32(kHatchType)!=kHatchPart) return;
        const Ent d = piece(part.i32(kHatchHome), part.i32(kHatchHome+4), 0);
        d.i32(0x78) = d.u16(0x86)-1;
        d.i32(0xf4) = 0x3800;
        d.i32(0xf8) = 1;
        d.i32(0x18) = vx*0x10000;
        d.i32(0x1c) = -0x20000;
        vx = vx==-2 ? 2 : vx+2;
        w.reset(part);
    });
    w.each(kBoundsMarker, false, [&](Ent m) {
        if (m.i32(kMarkerId)!=2&&m.i32(kMarkerId)!=3) return;
        if (m.u8(0x90)==0&&m.i32(kMarkerOff)==0) {
            m.i32(0xa4) = 0;
            w.open_lock(m, 1);
        } else {
            m.i32(kMarkerOff) = 0;
        }
    });
}
template <class W> inline void shooter_update(Ent e, W& w) {
    shooter_run(e, w);
    Box b;
    std::memcpy(&b, e.at(kShooterBox), sizeof(b));
    if (e.u8(kShooterType)==3) {
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, b)!=0) w.hit(p, e);
        });
        return;
    }
    if (e.u8(kShooterType)!=0||e.i16(kShooterHealth)<=0) return;
    if (e.i32(kShooterFlash)>0) e.i32(kShooterFlash) -= 1;
    const std::uint64_t state = e.u64(kShooterState);
    if (state==kShooterRises||state==kShooterWaits) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i32(kShooterFlash)>0||w.check(kBadnikTouch, p, e, b)==0||!w.boss_hit(p, e)) return;
        e.i16(kShooterHealth) -= 1;
        e.i32(kShooterFlash) = 0x20;
        if (w.scene(kSceneOneHit)!=0) e.i16(kShooterHealth) = 0;
        if (e.i16(kShooterHealth)>0) w.play(w.st(kBallShooter).u16(kShooterHit));
        else shooter_beaten(e, w);
    });
}

}  // namespace s3k_lbz
