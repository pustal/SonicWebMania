// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "lbz_beam_rocket.hpp"

namespace s3k_lbz {

constexpr std::uint64_t kArmInit = 0x24fd30, kArmFalls = 0x250460, kArmPasses = 0x250e50, kArmPatrols = 0x250330, kArmDrops = 0x24edc0, kArmGrabs = 0x24fb00,
                        kArmSlams = 0x250d10, kArmRecoils = 0x250840, kArmBeaten = 0x24ebe0, kArmBreaks = 0x24e290, kArmWatches = 0x24ef10,
                        kArmSky = 0x24e820, kArmCreeps = 0x24e770, kArmVisits = 0x24fee0, kArmCarries = 0x250010;
// The entity. The sprites: its own, whose frame changes as it is drawn, the fist, the arm's hand, Eggman, his vehicle.
constexpr int kArmState = 0x60, kArmParts = 0x70, kArmFist = 0x90, kArmHand = 0xb0, kArmEggman = 0xd0, kArmMobile = 0xf0, kArmBlink = 0x114,
              kArmHealth = 0x118, kArmTimer = 0x11c, kArmCount = 0x120, kArmElbow = 0x124, kArmHandAt = 0x12c, kArmReach = 0x134, kArmTracks = 0x138,
              kArmMoves = 0x139, kArmWay = 0x13a, kArmRise = 0x13c, kArmHover = 0x140, kArmHoverBy = 0x144, kArmHoverDown = 0x148, kArmFlame = 0x149,
              kArmPhase = 0x150, kArmDebris = 0x154, kArmDebrisAt = 0x158, kArmLost = 0x15c, kArmLaughed = 0x15d, kArmOff = 0x160;
constexpr int kArmAngle = 0x28, kArmFade = 0x2c, kArmShut = 0x30;
constexpr int kArmSprites = 4, kEggSprites = 6, kArmSfxHit = 8, kArmSfxGrab = 0xa, kArmSfxSlam = 0xc, kArmSfxSpring = 0xe, kArmSfxImpact = 0x10,
              kArmSfxDrop = 0x12, kArmSfxBlast = 0x14, kArmSfxAway = 0x16;
constexpr std::int32_t kArmSpeed = 0x30000;
constexpr std::uint64_t kAirState = 0x1e63a0, kStandState = 0x1ea160, kNoGravityState = 0x1e31d0;

inline void arm_static_load(Static st) {
    st.u32(0) = 0;
    std::memset(st.at(4), 0xff, 0x14);
}
template <class W> inline void arm_stage_load(W& w) {
    const Static st = w.st(kBigArm);
    st.u16(kArmSprites) = w.sprites("BigArm.bin");
    st.u16(kEggSprites) = w.sprites("DeatheggMini.bin");
    st.u16(kArmSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kArmSfxGrab) = w.sfx("Global/Grab.wav");
    st.u16(kArmSfxSlam) = w.sfx("Stage/ThunkThunk.wav");
    st.u16(kArmSfxSpring) = w.sfx("Global/Spring3.wav");
    st.u16(kArmSfxDrop) = w.sfx("Stage/Drop.wav");
    st.u16(kArmSfxImpact) = w.sfx("Stage/Impact3.wav");
    st.u16(kArmSfxBlast) = w.sfx("Stage/Explosion3.wav");
    st.u16(kArmSfxAway) = w.sfx("3K_MGZ/FlyAway.wav");
    st.u8(2) = 1;
    w.badnik_class(kBigArm, 0, 0, 1);
}
/** @p data: not the boss but what its explosions creep along with. */
template <class W> inline void arm_create(Ent e, bool data, W& w) {
    e.u8(0x5d) = 0;
    e.u8(0x54) = data ? 1 : 0;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = 1;
    if (data) {
        set_state(e, kArmState, kArmCreeps);
        return;
    }
    e.u8(0x5b) = 1;
    w.anim(e, kArmParts, w.st(kBigArm).u16(kArmSprites), 0, false, 0);
    if (w.in_game()) set_state(e, kArmState, kArmInit);
}
/** The arm is drawn once more, before the players. */
template <class W> inline void arm_static_update(W& w) {
    w.each(kBigArm, true, [&](Ent e) { w.draw_list(static_cast<std::uint8_t>(w.zone().u8(0x261)+1), e); });
}
template <class W> inline void arm_draw(Ent e, W& w) {
    const auto colours = [&](int row) {
        for (int i = 0; i<16; ++i) w.palette(0, 0x90+i, w.palette_entry(3, row+i));
    };
    const auto part = [&](int frame, std::int32_t x, std::int32_t y) {
        e.i32(kArmParts+8) = frame;
        w.draw_at(e, kArmParts, x, y);
    };
    const bool bright = (e.u8(kArmBlink) & 1)!=0;
    const std::int8_t health = e.i8(kArmHealth);
    const std::int32_t x = e.i32(8), y = e.i32(0xc), hand_x = e.i32(kArmHandAt), hand_y = e.i32(kArmHandAt+4), elbow_x = e.i32(kArmElbow),
                       elbow_y = e.i32(kArmElbow+4);
    const auto near_arm = [&] {
        part(4, elbow_x, elbow_y);
        part(5, hand_x, hand_y);
        w.draw_at(e, kArmHand, hand_x, hand_y);
    };
    if (bright) colours(0x70);
    if (w.draw_group()==w.zone().u8(0x261)+1) {
        if (e.u8(0x57)!=1&&health>=0) near_arm();
    } else {
        if (health>=0) {
            const std::int32_t reach = e.i32(kArmReach), fist_x = wrap(e.u8(0x56)==0 ? std::int64_t{hand_x}+reach : std::int64_t{hand_x}-reach);
            part(6, fist_x, hand_y);
            w.draw_at(e, kArmFist, fist_x, hand_y);
            part(8, elbow_x, elbow_y);
            if (e.u8(kArmFlame)==1&&(w.zone().u8(0x14c) & 1)!=0) part(7, x, y);
        }
        if (health>=-1) part(3, x, y);
        w.draw(e, kArmEggman);
        w.draw(e, kArmMobile);
        if (health>=-1) part(0, x, y);
        if (e.u8(0x57)==1&&health>0) near_arm();
    }
    if (bright) colours(0x60);
}

// --- What the states share ---
template <class W> inline void arm_piece(Ent e, int frame, int group, std::int32_t x, std::int32_t y, int speed, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    w.anim(d, 0x70, w.st(kBigArm).u16(kArmSprites), 0, true, frame);
    d.i32(0xf4) = 0x3800;
    d.i32(0xf8) = 1;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    d.u8(0x57) = static_cast<std::uint8_t>(group);
    s3k_fragments::speed(d, speed, w);
    d.i32(0x18) += e.i32(0x18);
    d.i32(0x1c) += e.i32(0x1c);
}
inline void arm_moves(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
/** The elbow and the hand by the arm's angle. */
template <class W> inline void arm_bends(Ent e, W& w) {
    const int a = e.i32(kArmAngle), upper = (a+0x2b) & 0xff, lower = (a+0x40+a/3) & 0xff, side = e.u8(0x56)==0 ? 1 : -1;
    e.i32(kArmElbow) = wrap(std::int64_t{e.i32(8)}+side*(0x190000+w.cos256(upper)*std::int64_t{0x1400}));
    e.i32(kArmHandAt) = wrap(std::int64_t{e.i32(kArmElbow)}+side*w.cos256(lower)*std::int64_t{0x1100});
    e.i32(kArmElbow+4) = wrap(std::int64_t{e.i32(0xc)}-0x60000+w.sin256(upper)*std::int64_t{0x1400});
    e.i32(kArmHandAt+4) = wrap(std::int64_t{e.i32(kArmElbow+4)}+w.sin256(lower)*std::int64_t{0x1600});
}
template <class W> inline void arm_face(Ent e, W& w) { em::expressions(e, kArmEggman, e.address(kArmLost), e.address(kArmBlink), kArmLaughed, w); }
inline bool held(Ent p) { return p.u64(0xf0)==kHeldStill; }
/** The player hangs in the hand. */
inline void arm_holds(Ent e, Ent p) {
    p.i32(8) = static_cast<std::int32_t>(e.i32(kArmHandAt));
    p.i32(0xc) = static_cast<std::int32_t>(e.i32(kArmHandAt+4));
    p.i16(0xa) += e.u8(0x56)!=0 ? 0x4c : -0x4c;
}
template <class W> inline void arm_struck(Ent e, W& w) {
    if (w.scene(kSceneOneHit)!=0) e.u8(kArmHealth) = 0;
    e.u8(kArmLost) = 1;
    e.i32(kArmBlink) = 2;
    s3k_flame_mobile::explosion_spawner(e, e.i16(0xa)*0x10000, (e.i16(0xe)+8)*0x10000, w.zone().u8(0x25f), 0x18, 0x18, 0x96, 3, 2, w);
    e.i32(kArmTimer) = 0;
    set_state(e, kArmState, kArmBeaten);
    w.stop_clock();
    w.give_score(w.entity(0), 1000);
    if (w.scene(kSceneMode3510)==2) w.music_fade(kTrackFades);   // and two achievements
}
template <class W> inline void arm_grabs(Ent e, Ent p, W& w) {
    const Static st = w.st(kBigArm);
    arm_holds(e, p);
    set_state(p, 0xf0, kHeldStill);
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    set_state(p, 0x120, kNoGravityState);
    p.u64(0x18) = 0;
    p.i32(0x34) = 0;
    w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
    e.i32(kArmTimer) = 0;
    w.play(st.u16(kArmSfxGrab));
    e.u16(kArmTracks) = 0;
    set_state(e, kArmState, kArmGrabs);
}
/** Each player against the vehicle, its jet and the hand. The entity goes to the hand's place for that and stays there for the next
 *  player, as in the original. */
template <class W> inline void arm_players(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) -> bool {
        if (held(p)||e.i32(kArmBlink)!=0) return true;
        if (w.check(kBadnikTouch, p, e, {-24, -26, 24, 16})!=0) {
            if (!w.boss_hit(p, e)) return true;
            e.u8(kArmHealth) -= 1;
            if (w.scene(kSceneOneHit)!=0||e.i8(kArmHealth)<=0) {
                arm_struck(e, w);
                return false;
            }
            e.i32(kArmBlink) = 0x20;
            w.play(w.st(kBigArm).u16(kArmSfxHit));
            return true;
        }
        bool hurt = w.check(kTouch, p, e, {-24, -56, 32, -40})!=0;
        if (!hurt) {
            e.i32(8) = static_cast<std::int32_t>(e.i32(kArmHandAt));
            e.i32(0xc) = static_cast<std::int32_t>(e.i32(kArmHandAt+4));
            const std::uint64_t state = e.u64(kArmState);
            if (p.i32(0x20c)==0&&state!=kArmRecoils&&state!=kArmDrops&&w.touch_default(p, e, {-92, -20, -60, 26})!=0) {
                arm_grabs(e, p, w);
                return true;
            }
            hurt = w.check(kTouch, p, e, {-48, -11, 10, 11})!=0;
        }
        if (hurt) w.check_hit(p, e);
        return true;
    });
}
template <class W> inline void arm_shared(Ent e, W& w) {
    constexpr int kLowest = 0x30;
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    if (e.u8(kArmTracks)!=0) {   // the hand after the player's height
        const int hand = e.i16(kArmHandAt+6), player = w.entity(0).i16(0xe);
        if (hand>player&&e.i32(kArmAngle)<kLowest) e.i32(kArmAngle) += 1;
        else if (hand<player&&e.i32(kArmAngle)>0) e.i32(kArmAngle) -= 1;
    }
    if (e.u8(kArmMoves)!=0) {
        w.process(e, kArmFist);
        w.process(e, kArmHand);
    }
    arm_bends(e, w);
    e.i32(kArmHandAt) += e.i32(kArmOff);
    e.i32(kArmHandAt+4) += e.i32(kArmOff+4);
    w.process(e, kArmEggman);
    if (e.i32(kArmBlink)>0) e.i32(kArmBlink) -= 1;
    arm_face(e, w);
    arm_players(e, w);
    e.i32(8) = x;
    e.i32(0xc) = y;
}

// --- How it comes in ---
/** From the other side, its flame on and its arm behind the player. */
template <class W> inline void arm_enters(Ent e, W& w) {
    const int side = e.u8(0x56);
    e.u8(0x56) = static_cast<std::uint8_t>(side^1);
    e.i16(0xa) = static_cast<std::int16_t>(side==1 ? w.screen(0)+0x60+w.screen(8) : w.screen(0)-0x70);
    e.u16(kArmTracks) = 0x101;
    e.u8(kArmFlame) = 1;
    e.i32(kArmReach) = 0;
    e.i32(0x18) = e.u8(0x56)!=0 ? kArmSpeed : -kArmSpeed;
}
template <class W> inline std::int32_t arm_patrol_time(W& w) { return w.rand(0, 0x80)+0xc4; }
/** at the screen's top, to and fro there. */
template <class W> inline void arm_to_patrol(Ent e, W& w) {
    arm_enters(e, w);
    e.i16(0xe) = static_cast<std::int16_t>(w.screen(4)+8);
    e.i32(kArmAngle) = kArmShut;
    e.i32(kArmTimer) = arm_patrol_time(w);
    set_state(e, kArmState, kArmPatrols);
}
/** past the player, at one of four heights. */
template <class W> inline void arm_to_pass(Ent e, W& w) {
    constexpr struct { int y; std::int32_t speed; } ways[4] = {{104, 0}, {24, 0x20000}, {168, -0x20000}, {136, 0}};
    const int way = w.rand(0, 4);
    e.u8(kArmWay) = static_cast<std::uint8_t>(way);
    arm_enters(e, w);
    e.i16(0xe) = static_cast<std::int16_t>(ways[way & 3].y+w.screen(4));
    e.i32(kArmAngle) = 0;
    e.i32(0x1c) = ways[way & 3].speed;
    e.u16(kArmRise) = 0x800;
    e.i32(kArmTimer) = w.screen(8)/3+0xd0;
    set_state(e, kArmState, kArmPasses);
}
/** Two passes, four for Knuckles, then to and fro. */
template <class W> inline bool arm_passed(Ent e, W& w) { return e.u8(kArmCount)==((w.scene(kScenePlayers) & 0xff)==4 ? 4 : 2); }
template <class W> inline void arm_next(Ent e, bool patrol, W& w) {
    if (!patrol) {
        arm_to_pass(e, w);
        return;
    }
    e.u8(kArmCount) = 0;
    arm_to_patrol(e, w);
}

// --- Its states ---
template <class W> inline void arm_init(Ent e, W& w) {
    const Static st = w.st(kBigArm);
    e.u8(0x54) = 2;
    w.palette_copy(6, 0x40, 0, 0x90, 0x10);
    w.anim(e, kArmEggman, em::eggman(w), 8, true, 0);
    w.anim(e, kArmMobile, w.st(kEggMobile).u16(4), 0, true, 1);
    w.anim(e, kArmFist, st.u16(kArmSprites), 2, true, 0);
    w.anim(e, kArmHand, st.u16(kArmSprites), 1, true, 0);
    e.u8(kArmHealth) = 8;
    w.layer_group(w.ground_layer(), 2);
    set_state(e, kArmState, kArmFalls);
    w.anim(e, kArmEggman, em::eggman(w), 9, true, 0);
    e.u8(kArmLaughed) = 1;
}
/** The sky's colours, @p by further dark. */
template <class W> inline void arm_sky(Ent e, int by, W& w) {
    e.i32(kArmFade) += by;
    w.palette_copy(6, 0x5b, 4, 0xbb, 4);
    w.palette_copy(6, 0x8b, 5, 0xbb, 0x10);
    w.palette_fade(0, 4, 5, e.i32(kArmFade), 0xbb, 0xbe);
}
template <class W> inline void arm_falls(Ent e, W& w) {
    const bool story = e.i32(kArmKind)==1;
    if (story&&e.i32(kArmFade)<0x100) {
        arm_sky(e, 4, w);
        return;
    }
    e.i32(0xc) += e.i32(0x1c);
    e.i32(0x1c) += 0x1c00;
    w.process(e, kArmFist);
    w.process(e, kArmHand);
    arm_bends(e, w);
    w.process(e, kArmEggman);
    if (e.i16(0xe)<=w.screen(0xc)+0x80+w.screen(4)) return;
    e.i32(kArmTimer) += 1;
    if (e.i32(kArmTimer)<0xc4) return;
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)^1);
    e.i32(kArmTimer) = 0;
    e.u8(kArmFlame) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260)-1);
    arm_to_pass(e, w);
    w.each(kBoundsMarker, true, [&](Ent m) { w.reset(m); });
    w.each(kBGSwitch, true, [&](Ent s) { w.reset(s); });
    if (story) w.each(kGenericTrigger, true, [&](Ent t) { w.reset(t); });
}
template <class W> inline void arm_passes(Ent e, W& w) {
    switch (e.u8(kArmWay)) {
        case 1: case 4: e.i32(0x1c) -= 0x400; break;
        case 2:
            e.i32(0x1c) += e.u16(kArmRise);
            if (e.i32(0x1c)==0) e.u16(kArmRise) = 0x200;
            break;
        default: break;
    }
    arm_moves(e);
    e.i32(kArmTimer) -= 1;
    if (e.i32(kArmTimer)<=0) {
        e.u8(kArmCount) += 1;
        arm_next(e, arm_passed(e, w), w);
    }
    arm_shared(e, w);
    if (e.u8(kArmHealth)==0||e.i32(kArmBlink)==0) return;
    e.u8(kArmCount) += 1;   // hit: this pass is over
    e.i32(kArmTimer) = 0x40;
    set_state(e, kArmState, kArmGrabs);
}
template <class W> inline void arm_patrols(Ent e, W& w) {
    e.i32(8) += e.i32(0x18);
    const bool upper = e.i16(0xe)<w.screen(0x14)+w.screen(4), middle = e.i16(0xe)==w.screen(0x14)+w.screen(4);
    const int limit = w.screen(8)/2-(upper||middle ? 0x4c : 0x2c), off = e.i16(0xa)-w.screen(0x10)-w.screen(0);
    const std::int32_t vx = e.i32(0x18);
    if ((vx>0&&off>=limit)||(vx<0&&off<=-limit)) {
        e.i32(0x18) = -vx;
        e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)^1);
    }
    e.i32(kArmTimer) -= 1;
    if (e.i32(kArmTimer)==0) {
        e.i32(0x18) = 0;
    } else if (e.i32(kArmTimer)<=-0x20) {
        if (upper) {
            e.i32(0x1c) = 0;
            e.i32(0x14c) = 0x1c00;
            e.u8(kArmPhase) = 0;
            e.i32(kArmTimer) = 0;
            e.u16(kArmTracks) = 0x100;
            e.u8(kArmFlame) = 0;
            set_state(e, kArmState, kArmDrops);
        } else {
            e.i32(kArmTimer) = 0x40;
            set_state(e, kArmState, kArmGrabs);
        }
    }
    arm_shared(e, w);
}
/** Down, up again and down into the middle, then to and fro there. */
template <class W> inline void arm_drops(Ent e, W& w) {
    const auto falls = [&](int by, int height) {
        e.i32(0x1c) += by;
        e.i32(0xc) += e.i32(0x1c);
        return e.i32(0x1c)>0&&e.i16(0xe)>w.screen(4)+height;
    };
    switch (e.u8(kArmPhase)) {
        case 0:
            if (!falls(0x2000, 0xc8)) break;
            e.u8(kArmFlame) = 1;
            e.u8(kArmPhase) += 1;
            break;
        case 1:
            e.i32(0x1c) -= 0x8000;
            e.i32(0xc) += e.i32(0x1c);
            if (e.i32(0x1c)<0&&e.i16(0xe)<w.screen(4)+0xe8) e.u8(kArmPhase) += 1;
            break;
        case 2:
            if (falls(0x4000, 0xd8)) e.u8(kArmPhase) += 1;
            break;
        case 3:
            e.i32(kArmTimer) += 1;
            if (e.i32(kArmTimer)<0x20) break;
            e.i32(kArmTimer) = arm_patrol_time(w);
            e.i32(0x18) = e.u8(0x56)!=0 ? kArmSpeed : -kArmSpeed;
            set_state(e, kArmState, kArmPatrols);
            break;
        default: break;
    }
    arm_shared(e, w);
}
/** With the player in its hand, or hit: up and away, then it comes down with him, or in again without. */
template <class W> inline void arm_grab(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (held(p)) {
        if (e.i16(kArmReach+2)<8) e.i16(kArmReach+2) += 2;
        if ((w.zone().u8(0x14c) & 1)!=0) {   // the fists close: back from the first frames, on through the others
            for (int off : {kArmFist+8, kArmHand+8}) {
                const std::int32_t frame = e.i32(off);
                if (frame!=0) e.i32(off) = frame<=3 ? frame-1 : (frame+1)%6;
            }
        }
    }
    const std::int32_t time = e.i32(kArmTimer);
    bool waits = time<0x40;
    if (!waits) {
        e.i16(0xe) -= 4;
        e.i16(0xa) += e.u8(0x56)!=0 ? 3 : -3;
        if (e.i16(0xe)<=w.screen(4)-0xf4) {
            if (held(p)) {
                const int side = e.u8(0x56);
                e.i16(0xe) = static_cast<std::int16_t>(w.screen(4)-0x60);
                e.u8(0x56) = static_cast<std::uint8_t>(side^1);
                e.i16(0xa) = static_cast<std::int16_t>(side==1 ? w.screen(0)-0x60+w.screen(8) : w.screen(0)+0x60);
                e.i32(kArmAngle) = 0;
                e.u8(kArmFlame) = 0;
                set_state(e, kArmState, kArmSlams);
            } else if (time<0xb8) {
                waits = true;
            } else {
                arm_next(e, arm_passed(e, w), w);
            }
        }
    }
    if (waits) e.i32(kArmTimer) = time+1;
    arm_shared(e, w);
    if (!held(p)) return;
    arm_holds(e, p);
    p.i16(0xe) -= 1;
}
template <class W> inline void arm_slams(Ent e, W& w) {
    e.i16(0xe) += 8;
    arm_shared(e, w);
    const Ent p = w.entity(0);
    if (!held(p)) return;
    arm_holds(e, p);
    p.i16(0xe) -= 1;
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    e.i32(8) = static_cast<std::int32_t>(p.i32(8));
    e.i32(0xc) = static_cast<std::int32_t>(p.i32(0xc));
    if (w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0xf0000, true)) {
        w.shake(0, 0, 5, 2, 2);
        e.i32(kArmTimer) = 0;
        set_state(e, kArmState, kArmRecoils);
        w.play(w.st(kBigArm).u16(kArmSfxSlam));
    }
    e.i32(8) = x;
    e.i32(0xc) = y;
}
/** The blow goes through it, then it lets go of him and jumps back. */
template <class W> inline void arm_recoils(Ent e, W& w) {
    e.i32(kArmTimer) += 1;
    const std::int32_t time = e.i32(kArmTimer);
    if (time>=1&&time<=4) {
        e.i16(0xe) += 4;
        e.i16(kArmOff+6) -= 4;
    }
    if (time==0x10) {
        const Ent p = w.entity(0);
        if (!w.check_hit(p, e)) {
            set_state(p, 0xf0, kAirState);
            p.i32(0x50) = 0;
            p.i32(0x1c) = -0x40000;
            w.play(w.st(kBigArm).u16(kArmSfxSpring));
        }
        e.i32(0x18) = e.u8(0x56)!=0 ? -0x40000 : 0x40000;
        e.i32(0x1c) = -0x60000;
    } else if (time>0x10&&time<0x50) {
        if (e.i16(kArmOff+6)<=0) {
            e.i16(kArmOff+6) += 4;
            if (e.i16(kArmOff+6)>=0) e.i32(kArmOff+4) = 0;
        }
        arm_moves(e);
        e.i32(0x1c) += 0x3800;
    } else if (time>=0x104) {
        const bool patrol = e.u8(kArmCount)==0;
        e.u8(kArmCount) = 0;
        arm_next(e, patrol, w);
    }
    arm_shared(e, w);
}
template <class W> inline void arm_beaten(Ent e, W& w) {
    e.i32(kArmTimer) += 1;
    if (e.i32(kArmTimer)>=0x3c) {
        e.u8(kArmHealth) -= 1;
        e.i32(kArmTimer) = 0;
        // to the middle of the screen
        const int off = e.i16(0xa)-w.screen(0)-w.screen(0x10);
        const std::int32_t vx = wrap(std::int64_t{off<0 ? -off : off}*0x10000)/53;
        e.i32(0x18) = off>0 ? -vx : vx;
        e.i32(0x1c) = -0x50000;
        const Ent p = w.entity(0);
        if (held(p)) set_state(p, 0xf0, kAirState);
        const auto piece = [&](int frame, int group, int at, int speed) { arm_piece(e, frame, group, e.i32(at), e.i32(at+4), speed, w); };
        const int group = e.u8(0x57);
        piece(6, 1, kArmHandAt, 2);
        piece(0xf, 1, kArmHandAt, 2);
        piece(4, group, kArmElbow, 5);
        piece(5, group, kArmHandAt, 3);
        piece(0xe, group, kArmHandAt, 3);
        set_state(e, kArmState, kArmBreaks);
    }
    arm_face(e, w);
}

}  // namespace s3k_lbz
