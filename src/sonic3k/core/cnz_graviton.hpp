// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_act2.hpp"
#include "drill_mobile.hpp"

namespace s3k_cnz {

constexpr std::uint64_t kGravInit = 0x20a390, kGravBegin = 0x209770, kGravFollow = 0x209940, kGravDropped = 0x2098b0, kGravToBall = 0x209b40,
                        kGravPrepare = 0x209bc0, kGravWindUp = 0x209db0, kGravAttack = 0x2097f0, kGravWindDown = 0x209cd0, kGravGetBall = 0x209a80,
                        kGravRise = 0x209c50, kGravDestroy = 0x209e40, kGravHeld = 0x2095e0, kGravFalls = 0x209630;
constexpr int kGravKind = 0x60, kGravState = 0x68, kGravSprite = 0x78, kGravCore = 0x98, kGravHome = 0xb8, kGravPlace = 0xc0, kGravCount = 0xc8,
              kGravHits = 0xca, kGravFlash = 0xcc, kGravStill = 0xd0, kGravGain = 0xd4, kGravSpeed = 0xd8, kGravMost = 0xdc, kGravWay = 0xe0,
              kGravTurns = 0xe4, kGravMate = 0xe8, kGravEgg = 0xec, kGravBeaten = 0xf0, kGravGone = 0xf1;
constexpr int kGravTurn = 0x1a;   // how fast it turns: the pixels of its speed, which it does not have then
constexpr int kGravFrames = 4, kGravSfxHit = 6, kGravSfxImpact = 8, kGravSfxDrop = 0xa, kGravSfxZap = 0xc, kGravSfxClack = 0xe,
              kGravBeamFront = 0x10, kGravBeamBack = 0x30;
constexpr std::int32_t kGravArm = 0xb00;   // how far its magnets are, times 1024
constexpr std::uint64_t kCNZStill = 0x15fa20;

template <class W> inline Static graviton(W& w) { return w.st(kGravitonMobile); }
template <class W> inline Ent grav_mate(Ent e, W& w) { return w.entity(e.u16(kGravMate)); }

inline void grav_static_load(Static st) {
    st.i32(0) = 0;
    for (int off = 4; off<0x10; off += 4) st.i32(off) = -1;
    for (int off = 0x10; off<0x50; off += 4) st.i32(off) = 0;
}
template <class W> inline void grav_stage_load(W& w) {
    const Static st = graviton(w);
    st.u16(kGravFrames) = w.sprites("GravitonMobile.bin");
    st.u16(kGravSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kGravSfxImpact) = w.sfx("Stage/Impact3.wav");
    st.u16(kGravSfxDrop) = w.sfx("Stage/Drop.wav");
    st.u16(kGravSfxZap) = w.sfx("Stage/Zap.wav");
    st.u16(kGravSfxClack) = w.sfx("Stage/Clack.wav");
    w.anim_static(kGravitonMobile, kGravBeamFront, st.u16(kGravFrames), 5, true, 0);
    w.anim_static(kGravitonMobile, kGravBeamBack, st.u16(kGravFrames), 6, true, 0);
    w.badnik_class(kGravitonMobile, 0, 0, 1);
}
template <class W> inline void grav_static_update(W& w) {
    w.process_static(kGravitonMobile, kGravBeamFront);
    w.process_static(kGravitonMobile, kGravBeamBack);
}
template <class W> inline void grav_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kGravKind) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(kGravHome) = e.i32(8);
    e.i32(kGravHome+4) = e.i32(0xc);
    e.i16(kGravHits) = 8;
    e.i32(kGravFlash) = 0;
    e.i32(kGravStill) = 0;
    set_state(e, kGravState, kGravInit);
}

inline void grav_hover(Ent e) {
    const bool up = e.i32(kGravWay)!=0;
    const auto speed = e.i32(kGravSpeed);
    const std::int32_t gain = e.i32(kGravGain), most = e.i32(kGravMost);
    speed += up ? gain : -gain;
    if (up ? speed>=most : speed<=-most) {
        e.i32(kGravWay) = !up;
        speed -= up ? gain : -gain;
        e.u8(kGravTurns) += 1;
    }
    e.i32(0x1c) = static_cast<std::int32_t>(speed);
}
/** Where one of the four magnets is, seen from @p at and mirrored as @p e. */
struct Arm {
    std::int32_t x, y;
};
template <class W> inline Arm grav_arm(Ent at, bool left, int i, W& w) {
    const std::int64_t off = static_cast<std::int64_t>(w.sin1024(i*0x100+at.i32(0x28)))*(left ? -kGravArm : kGravArm);
    return {static_cast<std::int32_t>(at.u32(8)+static_cast<std::uint32_t>(off)), static_cast<std::int32_t>(at.u32(0xc)+0x80000u)};
}
/** not through a lightning shield, nor who is hurt or dies already. */
template <class W> inline void grav_blow(Ent p, Ent e, W& w) {
    const std::uint64_t state = p.u64(0xf0);
    if (p.u8(0xe8)==4||state==0x1eaa20||state==0x1e7ac0||state==0x1e7f80||p.i32(0x1c4)!=0||p.i32(0x1cc)!=0) return;
    p.i32(0x18) = p.i32(8)<=e.i32(8) ? -0x20000 : 0x20000;
    w.hurt(p);
}
/** The machine's hits. */
template <class W> inline void grav_hit(Ent e, W& w) {
    e.i16(kGravHits) -= 1;
    e.i32(kGravFlash) = 0x20;
    if (w.scene(kSceneOneHit)!=0) e.i16(kGravHits) = 0;
    if (e.i16(kGravHits)>0) {
        w.play(graviton(w).u16(kGravSfxHit));
        return;
    }
    e.i32(kGravFlash) = 0;
    e.u64(0x18) = 0;
    e.i16(kGravCount) = 0;
    e.u8(kGravBeaten) = 1;
    w.stop_clock();
    w.give_score(w.entity(0), 1000);
    set_state(e, kGravState, kGravDestroy);
    if (w.scene(kSceneMode3510)==2) w.music_fade(0.0175f);   // and two achievements
}
/** How far a player is drawn to the ball: to the left at least half a pixel a frame, more the wider the room. */
template <class W> inline void grav_pull(Ent p, Ent ball, W& w) {
    const auto left = static_cast<std::uint32_t>(w.zone().i32(0x190)), right = static_cast<std::uint32_t>(w.zone().i32(0x1a0));
    const std::uint32_t at = p.u32(8), to = ball.u32(8);
    const auto far = [](std::uint32_t v) { return static_cast<std::int32_t>(v)<0 ? 0u-v : v; };
    if (p.i32(8)>ball.i32(8)) {
        const std::int32_t by = static_cast<std::int32_t>(far(left-to)+right-at)/192;
        p.i32(8) = static_cast<std::int32_t>(at-static_cast<std::uint32_t>(by<0x8000 ? 0x8000 : by));
    } else {
        const std::int32_t by = static_cast<std::int32_t>(far(right-to)+at-left)/192;
        p.i32(8) = static_cast<std::int32_t>(at+static_cast<std::uint32_t>(by< -0x8000 ? -0x8000 : by));
    }
}
template <class W> inline void grav_players(Ent e, W& w) {
    if (e.i32(kGravFlash)>0) e.i32(kGravFlash) -= 1;
    const Ent mate = grav_mate(e, w);
    const auto at_arms = [&](Ent p, const Box& box, auto blow) {
        const std::int32_t x = e.i32(8), y = e.i32(0xc);
        for (int i = 0; i<4; ++i) {
            const Arm arm = grav_arm(e, e.u8(0x56)!=0, i, w);
            e.i32(8) = arm.x;
            e.i32(0xc) = arm.y;
            if (w.check(kTouch, p, e, box)!=0) blow();
            e.i32(8) = x;
            e.i32(0xc) = y;
        }
    };
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kCNZStill) return true;
        if (e.u8(kGravKind)!=0) {
            if (mate.u64(kGravState)==kGravDestroy) return false;
            if (w.check(kTouch, p, e, w.hitbox(e, kGravSprite))!=0) w.hit(p, e);
            return true;
        }
        const Box body = w.hitbox(e, kGravSprite);
        if (e.i16(kGravHits)>0&&e.i32(kGravFlash)==0&&w.check(kBadnikTouch, p, e, body)!=0&&w.boss_hit(p, e)) grav_hit(e, w);
        Box box = w.frames_box(graviton(w).u16(kGravFrames), 1);
        if (e.i32(kGravFlash)==0) at_arms(p, box, [&] { w.hit(p, e); });
        if (e.u64(kGravState)!=kGravAttack) return true;
        grav_pull(p, mate, w);
        box.top = box.bottom;
        box.bottom = static_cast<std::int16_t>(box.bottom+0x400);
        at_arms(p, box, [&] { grav_blow(p, e, w); });
        return true;
    });
}

// The states.

/** Once the boss' music plays and the camera has come to the room's end. */
template <class W> inline void grav_init(Ent e, W& w) {
    const Static st = graviton(w);
    const bool ball = e.u8(kGravKind)!=0;
    e.u8(0x5d) = 0;
    e.u8(0x54) = 2;
    e.i32(0x44) = 1;
    if (ball) {
        e.u8(0x5d) = 1;
        e.u8(0x57) = static_cast<std::uint8_t>(grav_mate(e, w).u8(0x57)-1);
        w.anim(e, kGravSprite, st.u16(kGravFrames), 3, true, 0);
        set_state(e, kGravState, kGravHeld);
        return;
    }
    const int track = w.music().i32(0x24c);
    if ((track!=3&&track!=4)||w.screen(0)+w.screen(8)<w.zone().i32(0x160)) return;
    e.i16(0xa) += 0x40;
    const Ent mate = w.create(kGravitonMobile, 1, e.i32(8), e.i32(0xc));
    e.i32(kGravMate) = w.slot(mate);
    mate.i32(kGravMate) = w.slot(e);
    const Ent egg = w.create(kEggMobile, 0, e.i32(8), e.i32(0xc));
    egg.u64(0xd8) = e.address();
    egg.u64(0xe0) = e.address(kGravBeaten);
    egg.u64(0xe8) = e.address(kGravGone);
    egg.u64(0x138) = e.address(kGravFlash);
    egg.u64(0xf8) = 0;
    e.i32(kGravEgg) = w.slot(egg);
    egg.i16(0xfe) = -8;
    egg.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    egg.i32(0x44) = 1;
    e.i16(kGravTurn) = -1;
    e.u8(0x5d) = 1;
    w.anim(e, kGravSprite, st.u16(kGravFrames), 0, true, 0);
    w.anim(e, kGravCore, st.u16(kGravFrames), 4, true, 0);
    e.i32(kGravSpeed) = 0xc000;
    e.i32(kGravMost) = 0xc000;
    e.i32(kGravGain) = 0x1000;
    e.i32(kGravWay) = 1;
    e.u8(kGravTurns) = 0;
    set_state(e, kGravState, kGravBegin);
}
template <class W> inline void grav_follow(Ent e, W& w) {
    const Ent mate = grav_mate(e, w), p = w.entity(0);
    const auto vx = e.i32(0x18);
    const bool right = vx>=0;
    e.u8(0x56) = right;
    if (right ? e.i16(0xa)>=p.i16(0xa)+0x10 : e.i16(0xa)<=p.i16(0xa)-0x10) vx = static_cast<std::int32_t>(-static_cast<std::int64_t>(vx));
    e.i16(kGravCount) += 1;
    if (e.i16(kGravCount)>=181) {
        set_state(e, kGravState, kGravDropped);
        e.i16(kGravCount) = 0;
        vx = 0;
        mate.i32(0x1c) = 0;
        mate.i32(0x18) = p.i32(8)>mate.i32(8) ? 0x10000 : -0x10000;
        mate.i16(kGravCount) = 0;
        set_state(mate, kGravState, kGravFalls);
        w.play(graviton(w).u16(kGravSfxDrop));
    }
    grav_hover(e);
}
template <class W> inline void grav_falls(Ent e, W& w) {
    const auto vx = e.i32(0x18), vy = e.i32(0x1c);
    e.i32(8) += vx;
    e.i32(0xc) += vy;
    const auto zone = w.zone();
    const auto left = static_cast<std::int32_t>(zone.u32(0x150)<<16), right = static_cast<std::int32_t>(zone.u32(0x160)<<16);
    const std::int32_t x = e.i32(8);
    const auto turn = [&] { vx = static_cast<std::int32_t>(-static_cast<std::int64_t>(vx)); };
    if (x<left&&vx<0) turn();
    if (x>right&&vx>0) turn();
    const Box box = w.hitbox(e, kGravSprite);
    if (!w.tile_collision(e, zone.u8(0x240), 0, 1, 0, box.bottom*0x10000, true)) {
        vy += 0x3800;
        return;
    }
    w.play(graviton(w).u16(kGravSfxImpact));
    const int contacts = e.i16(kGravCount);
    e.i16(kGravCount) += 1;
    if (contacts<7) {
        vy = -(vy >> 1);
        return;
    }
    e.i16(kGravCount) = 0;
    set_state(e, kGravState, 0);
    e.u64(0x18) = 0;
}
template <class W> inline void grav_attack(Ent e, W& w) {
    const int angle = e.i16(kGravTurn)+e.i32(0x28);
    if (angle>=0x400) e.i16(kGravCount) += 1;
    e.i32(0x28) = angle & 0x3ff;
    if (e.i16(kGravCount)==3) {
        e.i16(kGravCount) = 0;
        e.i32(0x28) = 0;
        set_state(e, kGravState, kGravWindDown);
    }
    if (w.zone().i32(0x14c)%16==0) w.play(graviton(w).u16(kGravSfxZap));
    w.process(e, kGravCore);
}
template <class W> inline void grav_wind_up(Ent e, W& w) {
    const int turn = e.i16(kGravTurn), angle = (e.i32(0x28)+(turn & 0xffff)) & 0x3ff;
    e.i32(0x28) = angle;
    if (turn<12) {
        if (angle==0x100||angle==0x300) e.i16(kGravTurn) = static_cast<std::int16_t>(turn+4);
    } else if (angle==0x200) {
        e.i16(kGravCount) = 0;
        e.i32(0x28) = 0;
        set_state(e, kGravState, kGravAttack);
    }
    w.process(e, kGravCore);
}
template <class W> inline void grav_wind_down(Ent e, W& w) {
    const int turn = e.u16(kGravTurn), angle = (e.i32(0x28)+turn) & 0x3ff;
    e.i32(0x28) = angle;
    if (turn==12&&angle>=0x300) e.i16(kGravTurn) = 8;
    else if (turn==8&&angle==0x100) e.i16(kGravTurn) = 4;
    else if (turn==4&&angle==0x200) e.i16(kGravTurn) = 0;
    else if (turn==0) {
        e.i16(kGravCount) += 1;
        if (e.i16(kGravCount)>=0x40) {
            e.i32(0x28) = 0;
            e.i16(kGravCount) = 0;
            e.i32(kGravPlace) = e.i32(8);
            e.i32(kGravPlace+4) = e.i32(0xc);
            set_state(e, kGravState, kGravGetBall);
        }
    }
    w.process(e, kGravCore);
}
template <class W> inline void grav_get_ball(Ent e, W& w) {
    const Ent mate = grav_mate(e, w);
    e.i16(0xe) += 1;
    const auto over = static_cast<std::int32_t>(mate.u32(0xc)-0x140000u);
    if (e.i32(0xc)>=over) {
        e.i32(0xc) = over;
        set_state(mate, kGravState, kGravHeld);
        set_state(e, kGravState, kGravRise);
        w.play(graviton(w).u16(kGravSfxClack));
    }
    if (e.i32(kGravCore+8)!=0) w.process(e, kGravCore);
}
/** A piece of the wreck. */
template <class W> inline void grav_piece(std::int32_t x, std::int32_t y, int animation, int frame, int way, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    w.anim(d, s3k_fragments::kSprite, graviton(w).u16(kGravFrames), animation, true, frame);
    d.i32(s3k_fragments::kGravity) = 0x3800;
    d.i32(s3k_fragments::kBlink) = 1;
    s3k_drill::throw_piece(d, 2*way, w);
}
/** The frame of a magnet at @p angle, of as many as its animation has. */
inline int grav_frame(int angle, int frames) { return (angle & 0x3ff)/(0x400/frames)%frames; }
template <class W> inline void grav_burst(Ent e, Ent mate, Ent egg, W& w) {
    const int frames = graviton(w).u16(kGravFrames);
    knux_music(w);
    w.anim(egg, 0x78, w.st(kEggMobile).u16(4), 0, true, 0);
    e.u8(kGravGone) = 1;
    w.anim(e, kGravSprite, frames, 7, true, 0);
    const int count = w.frame_count(e, kGravSprite);
    for (int i = 0; i<count-2; ++i) grav_piece(e.i32(8), e.i32(0xc), 7, i, i+11, w);
    for (int i = 2; i<count; ++i) grav_piece(mate.i32(8), mate.i32(0xc), 7, i, i, w);
    w.anim(e, kGravSprite, frames, 1, true, 0);
    for (int i = 3; i>=0; --i) {
        const Arm arm = grav_arm(e, e.u8(0x56)!=0, i, w);
        grav_piece(arm.x, arm.y, 1, grav_frame(i*0x100+e.i32(0x28), w.frame_count(e, kGravSprite)), i+11, w);
    }
    e.u8(0x5d) = 0;
    mate.u8(0x54) = 0;
}
template <class W> inline void grav_destroy(Ent e, W& w) {
    const Ent mate = grav_mate(e, w), egg = w.entity(e.u16(kGravEgg));
    e.i32(kGravFlash) = 0;
    if (e.u8(kGravKind)!=0) return;
    const int time = e.u16(kGravCount);
    e.i16(kGravCount) += 1;
    if (time==0x40) {
        grav_burst(e, mate, egg, w);
        return;
    }
    if (e.i16(kGravCount)<=0x40||egg.i16(0xa)<=w.screen(8)+0x20+w.screen(0)) return;
    if (w.second_act()) {
        w.zone().i32(0x18) = 1;
        set_state(w.zone(), 8, kCNZOutro);
    }
    w.each(kBoundsMarker, false, [&](Ent m) { m.i32(0xa4) = 2; });
    w.each(kBoundsMarker, false, [&](Ent m) {
        if (m.i32(0x1a0)!=1) {
            m.i32(0xb0) = 0;
            return;
        }
        m.i32(0x20) = static_cast<std::int32_t>(m.u32(0x20)<<3);
        w.open_lock(m, 1);
    });
    e.u8(0x54) = 0;
}
template <class W> inline void grav_state(Ent e, W& w) {
    const Static st = graviton(w);
    const auto follows = [&](Ent of) { return e.i32(8)<of.i32(8); };
    switch (next_state(e, kGravState)) {
        case kGravInit: grav_init(e, w); break;
        case kGravBegin:
            e.i16(kGravCount) += 1;
            if (e.i16(kGravCount)>=0x80) {
                e.i16(kGravCount) = 0;
                set_state(e, kGravState, kGravFollow);
                s3k_drill::laugh(w.entity(e.u16(kGravEgg)), w);
            }
            grav_hover(e);
            break;
        case kGravFollow: grav_follow(e, w); break;
        case kGravDropped: {
            const Ent mate = grav_mate(e, w);
            if (mate.u64(kGravState)==0) {
                const bool right = follows(mate);
                e.i32(0x1c) = 0;
                e.i32(0x18) = right ? 0x10000 : -0x10000;
                e.u8(0x56) = right;
                set_state(e, kGravState, kGravToBall);
            }
            grav_hover(e);
            break;
        }
        case kGravToBall: {
            const std::int32_t to = grav_mate(e, w).i32(8);
            if (e.i32(0x18)>0 ? e.i32(8)>=to : e.i32(8)<=to) {
                e.i32(0x18) = 0;
                e.i32(8) = to;
                set_state(e, kGravState, kGravPrepare);
            }
            grav_hover(e);
            break;
        }
        case kGravPrepare: {
            const std::int32_t before = e.i32(0x1c);
            grav_hover(e);
            if (before>=0||e.i32(0x1c)<0) break;
            e.i32(kGravStill) = 1;
            e.i16(kGravTurn) = 4;
            set_state(e, kGravState, kGravWindUp);
            w.anim(e, kGravCore, st.u16(kGravFrames), 4, true, 0);
            break;
        }
        case kGravWindUp: grav_wind_up(e, w); break;
        case kGravAttack: grav_attack(e, w); break;
        case kGravWindDown: grav_wind_down(e, w); break;
        case kGravGetBall: grav_get_ball(e, w); break;
        case kGravRise:
            e.i16(0xe) -= 1;
            if (e.i32(0xc)>e.i32(kGravPlace+4)) break;
            e.i32(0xc) = e.i32(kGravPlace+4);
            e.i16(kGravTurn) = follows(w.entity(0)) ? 1 : -1;
            e.i32(kGravStill) = 0;
            set_state(e, kGravState, kGravFollow);
            break;
        case kGravDestroy: grav_destroy(e, w); break;
        case kGravHeld: {
            const Ent mate = grav_mate(e, w);
            e.u64(0x18) = 0;
            e.i32(8) = mate.i32(8);
            e.i32(0xc) = mate.i32(0xc);
            e.i16(0xe) += 0x14;
            break;
        }
        case kGravFalls: grav_falls(e, w); break;
        default: break;
    }
}
template <class W> inline void grav_update(Ent e, W& w) {
    grav_state(e, w);
    const std::uint64_t state = e.u64(kGravState);
    if (state==kGravDestroy||state==kGravInit) return;
    if (e.u8(kGravKind)!=0) {
        e.u8(0x56) = grav_mate(e, w).u8(0x56);
    } else if (e.i32(kGravStill)==0) {
        e.i32(8) += e.i32(0x18);
        e.i32(0xc) += e.i32(0x1c);
    }
    if (e.u8(0x5d)==1) grav_players(e, w);
}
/** The machine is drawn with the magnets before it, the ball, one group below, with those behind. */
template <class W> inline void grav_draw(Ent e, W& w) {
    const Ent mate = grav_mate(e, w);
    const bool ball = e.u8(kGravKind)!=0, flash = ((e.i32(kGravFlash)|mate.i32(kGravFlash)) & 1)!=0;
    const Ent machine = ball ? mate : e;
    const int frames = graviton(w).u16(kGravFrames);
    const auto colours = [&](int bank) {
        for (int i = 0xc0; flash&&i<0xd0; ++i) w.palette(0, i, w.palette_entry(bank, i));
    };
    colours(3);
    if (!ball) w.draw(e, kGravSprite);
    const int count = w.frames_count(frames, 1);
    for (int i = 0; i<4; ++i) {
        const int angle = (i*0x100+machine.i32(0x28)) & 0x3ff;
        if (ball ? angle<0x100||angle>0x300 : angle>0x100&&angle<0x300) continue;
        const Arm arm = grav_arm(machine, e.u8(0x56)!=0, i, w);
        w.draw_new(frames, 1, grav_frame(angle, count), arm.x, arm.y);
        w.draw_new(frames, 2, machine.i32(kGravCore+8), arm.x, arm.y);
        if (machine.u64(kGravState)==kGravAttack) w.draw_static(kGravitonMobile, ball ? kGravBeamBack : kGravBeamFront, arm.x, arm.y);
    }
    if (ball) {
        w.draw(e, kGravSprite);
        w.draw_at(mate, kGravCore, e.i32(8), e.i32(0xc));
    }
    colours(2);
}

// S3K_CNZ2Outro.

constexpr std::uint64_t kBeamRise = 0x23d840, kBeamWiden = 0x23d7f0;
constexpr std::uint64_t kStepCannon = 0x23d470, kStepInside = 0x23d5d0, kStepFire = 0x23d6a0, kStepUp = 0x23d700, kStepDone = 0x23d060;
constexpr std::uint64_t kStepFree = 0x23d1c0, kStepPlace = 0x23d270, kStepWait = 0x23d070, kStepLift = 0x23d0e0, kStepAway = 0x23d170,
                        kStepStay = 0xf0ca0;
constexpr int kOutType = 0xa0, kOutWide = 0xa4, kOutState = 0xb0, kOutEdge = 0x60, kOutBeam = 0x80;
constexpr int kOutSfxCharge = 4, kOutSfxLift = 6, kOutFrames = 8, kOutCannon = 0xa, kOutLaser = 0xe;   // the static's

template <class W> inline void outro_stage_load(W& w) {
    const Static st = w.st(kCNZ2Outro);
    st.u16(kOutSfxCharge) = w.sfx("Stage/Charge.wav");
    st.u16(kOutSfxLift) = w.sfx("Stage/Elevator.wav");
    st.u16(kOutFrames) = w.sprites_of("3K_CNZ/Laser.bin");
}
template <class W> inline void outro_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kOutType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 2;
    if (e.u8(kOutType)==1) {
        e.u8(0x5d) = 0;
    } else if (e.u8(kOutType)==2) {
        const int frames = w.st(kCNZ2Outro).u16(kOutFrames);
        e.u8(0x5d) = 1;
        e.u8(0x5b) |= 5;
        e.i32(0x10) = 0x200;
        e.i32(0x14) = 0;
        e.u8(0x57) = w.zone().u8(0x260);
        w.anim(e, kOutEdge, frames, 0, true, 0);
        w.anim(e, kOutBeam, frames, 0, true, 1);
        set_state(e, kOutState, kBeamRise);
    } else {
        e.u8(0x54) = 0;
    }
}
template <class W> inline void outro_update(Ent e, W& w) {
    if (e.u8(kOutType)==1) {
        constexpr std::uint64_t knuckles[6] = {kStepFree, kStepPlace, kStepWait, kStepLift, kStepAway, kStepStay};
        constexpr std::uint64_t others[5] = {kStepCannon, kStepInside, kStepFire, kStepUp, kStepDone};
        if (w.entity(0).i32(0x1a8)==4) ae::sequence_start(e, knuckles, w);
        else ae::sequence_start(e, others, w);
        const Ent seq = w.entity(ae::kSequenceSlot);
        if (seq.u16(0x3e)!=0) seq.u8(ae::kSkip) = 0;
        e.u8(0x54) = 0;
        return;
    }
    switch (next_state(e, kOutState)) {
        case kBeamRise:
            e.i32(0x14) += 0x10;
            if (e.i32(0x14)<=0x400) break;
            e.i32(0x14) = 0x2000;
            e.i32(kOutBeam+8) = 2;
            e.i32(kOutWide) = 1;
            set_state(e, kOutState, kBeamWiden);
            break;
        case kBeamWiden:
            if ((w.zone().i32(0x14c) & 1)!=0) e.i32(kOutWide) += 1;
            e.i32(0x10) = static_cast<std::int32_t>(e.u32(kOutWide)<<9);
            if (e.i32(kOutWide)>=17) set_state(e, kOutState, 0);
            break;
        default: break;
    }
}
template <class W> inline void outro_draw(Ent e, W& w) {
    if ((w.zone().i32(0x14c) & 1)==0) return;
    const bool rises = e.u64(kOutState)==kBeamRise;
    if (!rises) e.u8(0x56) = 0;
    w.draw(e, kOutBeam);
    if (rises) return;
    const std::uint32_t wide = e.u32(kOutWide)<<16;
    const std::int32_t scale = e.i32(0x10);
    e.i32(0x10) = 0x200;
    w.draw_at(e, kOutEdge, static_cast<std::int32_t>(e.u32(8)-wide), e.i32(0xc));
    e.u8(0x56) = 1;
    w.draw_at(e, kOutEdge, static_cast<std::int32_t>(e.u32(8)+wide), e.i32(0xc));
    e.i32(0x10) = scale;
}
template <class W> inline void outro_free(W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        w.restore_input(p);
        set_state(p, 0xf0, ae::kPlayerGround);
    });
}
template <class W> inline void outro_fade(W& w) {
    w.fade_out(10, 0);
    w.music_fade(0.0175f);
}
/** Knuckles has come to the place of the type 0, and the laser starts there. */
template <class W> inline bool outro_place(W& w) {
    const Ent p = w.entity(0);
    const Static st = w.st(kCNZ2Outro);
    Ent place{nullptr};
    w.each(kCNZ2Outro, true, [&](Ent e) {
        if (e.u8(kOutType)==0) place = e;
        return e.u8(kOutType)!=0;
    });
    if (place.p==nullptr||p.i32(8)<place.i32(8)) return false;
    p.i32(8) = place.i32(8);
    if (p.u16(0x144)==0x47) {
        set_state(p, 0xf0, 0x1e8fc0);
        w.anim(p, 0x138, p.u16(0x190), 0x48, true, 0);
    }
    if (p.u64(0xf0)!=ae::kPlayerGround) return false;
    p.u64(0x18) = 0;
    p.i32(0x34) = 0;
    no_input(p);
    set_state(p, 0xf0, kCNZStill);
    set_state(p, 0x120, 0x1e31d0);
    w.anim(p, 0x138, p.u16(0x190), 0, false, 0);
    p.i32(0x48) = 0;
    w.play(st.u16(kOutSfxCharge));
    st.u16(kOutLaser) = static_cast<std::uint16_t>(w.slot(w.create(kCNZ2Outro, 2, place.i32(8), place.i32(0xc))));
    return true;
}
/** As run_step (cnz_act2.hpp), for these. */
template <class W> inline bool run_outro_step(std::uint64_t step, Ent seq, bool& done, W& w) {
    const Ent p = w.entity(0);
    const Static st = w.st(kCNZ2Outro);
    const auto zone = w.zone();
    const int timer = seq.i32(ae::kStepTimer);
    switch (step) {
        case kStepCannon:
            outro_free(w);
            st.u16(kOutCannon) = static_cast<std::uint16_t>(w.slot(w.create(kCannon, 0, 0x4b200000, 0x2a80000)));
            w.music_play(0, true);
            w.each(kBoundsMarker, false, [&](Ent m) { w.release_lock(m, 1); });
            done = true;
            break;
        case kStepInside:
            done = (w.entity(st.u16(kOutCannon)).u8(kCanInside) & 1<<w.slot(p))!=0;
            if (!done) break;
            no_input(p);
            zone.i32(0x180) = zone.i32(0x170)+w.screen(0xc);
            zone.i32(0x210) = 1;
            zone.i32(0x1f0) = 0;
            break;
        case kStepFire:
            done = timer>=192&&w.entity(st.u16(kOutCannon)).u8(0x80)==6;
            if (done) p.i32(0x2b8) = 1;
            break;
        case kStepUp:
            done = p.i16(0xe)<=w.screen(4)+0x20;
            if (!done) break;
            outro_fade(w);
            p.i32(0x2b8) = 0;
            break;
        case kStepDone: done = true; break;
        case kStepFree:
            outro_free(w);
            w.each(kPlayer, false, [&](Ent) { zone.i32(0x160) = 0x4b00; });
            done = true;
            break;
        case kStepPlace: done = outro_place(w); break;
        case kStepWait:
            done = timer>32;
            if (done) w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
            break;
        case kStepLift:
            p.i32(0xc) -= 0x8000;
            done = w.entity(st.u16(kOutLaser)).i32(kOutWide)>=17&&timer>100;
            if (!done) break;
            p.u8(0x5d) = 0;
            w.play(st.u16(kOutSfxLift));
            break;
        case kStepAway:
            p.i16(0xe) -= 16;
            done = p.i16(0xe)<0x800;
            if (done) outro_fade(w);
            break;
        case kStepStay: done = false; break;
        default: return false;
    }
    return true;
}
/** once the act's end is over. */
template <class W> inline void outro_begin(W& w) { w.create(kCNZ2Outro, 1, 0, 0); }

}  // namespace s3k_cnz
