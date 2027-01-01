// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_flame_mobile {

using namespace s3k_raw;

constexpr std::uint64_t kInit = 0x272e70, kHover = 0x272dd0, kFlashWait = 0x272d60, kSplashWait = 0x273740, kMove = 0x2733a0;
constexpr std::uint64_t kExplode = 0x272d10, kRetreat = 0x273580;
constexpr std::uint64_t kEndRun = 0x272c20, kKnucklesEndRun = 0x2732d0, kKnucklesEndJump = 0x273150;
constexpr std::uint64_t kAppear = 0x271650, kGoHover = 0x271a10, kGoToBack = 0x271be0, kGoMove = 0x271ae0;
constexpr std::uint64_t kFallApart = 0x2737b0, kGoRetreat = 0x271400;
// An arm's states.
constexpr std::uint64_t kArmAim = 0x272650, kArmFire = 0x2723e0, kArmFold = 0x2725f0;
// The Debris' states.
constexpr std::uint64_t kBigSplash = 0x272b90, kMuzzle = 0x272ac0, kFlight = 0x2726b0;
// Other objects' states.
constexpr std::uint64_t kBridgeBurning = 0x26ea80, kBridgeDropLeft = 0x2deee0, kActEnd = 0x275ef0;

// The entity.
constexpr int kBody = 0x70, kFlame = 0x90, kEggman = 0xb0, kCockpit = 0xd0;   // the animators
constexpr int kNext = 0xf0, kWait = 0x100;
constexpr int kMarker = 0x104;                // the marker it is at (the slots after its own); 0xff before the first dive
constexpr int kFlash = 0x110, kHealth = 0x111;
constexpr int kBobUp = 0x112, kBobMax = 0x114, kBobStep = 0x118, kBobs = 0x11c;
constexpr int kHitTimer = 0x120, kBeaten = 0x124, kGone = 0x125;
constexpr int kArms = 0x128, kArmSize = 0x68;
constexpr int kArmTarget = 8, kArmAnim = 0x18, kArmBase = 0x38, kArmFrame = 0x40, kArmState = 0x58;
constexpr int kEggSlot = 0x1f8;
constexpr int kShot = 0x114, kShotOffsetX = 0x118, kShotOffsetY = 0x11c, kShotOwner = 0x128, kCount = 0x10c;

// The static.
constexpr int kSprites = 4, kSfxHit = 6, kSfxShot = 8, kSfxSplash = 0xa, kSfxBreak = 0xc, kArm = 0xe, kFlashGroups = 0xf, kSplashFlips = 0x1f;

constexpr float kMusicSpeed = 0.0175f;
constexpr int kBossMusic = 4;

inline void static_load(Static st) {
    st.i32(0) = 0;
    for (int i = 4; i<0xc; ++i) st.u8(i) = 0xff;
    st.u32(0xc) = 0x0200ffff;
    st.u32(0x10) = 0x02020302;
    st.u32(0x14) = 0x03020203;
    st.u32(0x18) = 0x02030202;
    st.u64(0x1c) = 0x20202;
    st.u64(0x24) = 0;
    st.u16(0x2c) = 1;
    st.u32(0x2e) = 0x100;
}

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kFlameMobile);
    st.u16(kSprites) = w.sprites("FlameMobile.bin");
    st.u16(kSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kSfxShot) = w.sfx("Stage/Shot.wav");
    st.u16(kSfxSplash) = w.sfx("Stage/Splash3.wav");
    st.u16(kSfxBreak) = w.sfx("Stage/LedgeBreak3.wav");
    w.badnik_class(kFlameMobile, 0, 0, 1);
}

/** The boss' colours, or the bright ones of a hit. */
template <class W> inline void colours(bool bright, W& w) {
    constexpr std::uint8_t at[7] = {0xc0, 0xe4, 0xee, 0xed, 0xea, 0xe7, 0xe9};
    constexpr std::uint32_t normal[7] = {0, 0x202020, 0x202060, 0x4020a0, 0x600000, 0x800000, 0xc04000};
    constexpr std::uint32_t hit[7] = {0xe0e0e0, 0xa0a0a0, 0x808080, 0x606060, 0xc0c0c0, 0xa0a0a0, 0xa0a0a0};
    for (int i = 0; i<7; ++i) w.palette(0, at[i], bright ? hit[i] : normal[i]);
}

template <class W> inline void create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.u8(0x5b) = 1;
    if (!w.in_game()) {
        w.anim(e, kBody, w.st(kFlameMobile).u16(kSprites), 0, true, 3);
        e.u8(0x5d) = 1;
        return;
    }
    set_state(e, 0x60, kInit);
    colours(false, w);
}

template <class W> inline void draw(Ent e, W& w) {
    const std::int32_t side = e.u8(0x56)==0 ? 0x140000 : -0x140000;
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    auto arm = [&](int i, std::int32_t at) {
        w.draw_at(e, kArms+kArmSize*i+kArmAnim, at, y-0x40000);
        w.draw_at(e, kArms+kArmSize*i+kArmBase, at, y-0x40000);
    };
    arm(0, x-side);
    w.draw_at(e, kEggman, x, y-0x140000);
    w.draw_at(e, kCockpit, x, y-0x140000);
    w.draw(e, kBody);
    w.draw(e, kFlame);
    arm(1, x+side);
}

/** A splash: a Debris at the boss' place. */
template <class W> inline void splash(Ent e, int length, std::int32_t vy, W& w) {
    const Ent d = w.create(kDebris, 3, e.i32(8), e.i32(0xc));
    if (vy!=0) d.i32(0x1c) = vy;
    d.u8(kShot) = static_cast<std::uint8_t>(length);
    d.u8(0x57) = 4;
    d.u8(0x56) = e.u8(0x56);
    w.anim(d, 0x70, w.st(kFlameMobile).u16(kSprites), 7, true, 0);
    set_state(d, 0x60, kBigSplash);
    d.i32(0x44) = 1;
}
/** The body and the arms at rest. */
template <class W> inline void rest(Ent e, W& w) {
    const int sprites = w.st(kFlameMobile).u16(kSprites);
    w.anim(e, kBody, sprites, 0, true, 0);
    w.anim(e, kArms+kArmAnim, sprites, 1, true, 0);
    w.anim(e, kArms+kArmSize+kArmAnim, sprites, 1, true, 0);
}

/** a piece of the boss (a Debris of type 2), mirrored with it. */
template <class W>
inline void piece(Ent e, std::int32_t x, std::int32_t y, std::int32_t vx, std::int32_t vy, int animation, int frame, int group, W& w) {
    const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    const bool flip = e.u8(0x56)!=0;
    d.u8(0x57) = static_cast<std::uint8_t>(group);
    d.u8(0x56) = e.u8(0x56);
    d.i32(8) += flip ? -x : x;
    d.i32(0xc) += y;
    d.i32(0x18) = flip ? -vx : vx;
    d.i32(0x1c) = vy;
    d.i32(0xf4) = 0x3800;
    w.anim(d, 0x70, w.st(kFlameMobile).u16(kSprites), animation, true, frame);
    d.i32(0xf8) = 1;
    d.i32(0x44) = 1;
}

/** an Explosion that makes others around @p parent. */
template <class W>
inline Ent explosion_spawner(Ent parent, std::int32_t x, std::int32_t y, int group, int range_x, int range_y, int frames, int interval,
                             int type, W& w) {
    const Ent s = w.create(kExplosion, 7, x, y);
    s.u16(0x96) = static_cast<std::uint16_t>(range_y);
    s.u16(0xaa) = static_cast<std::uint16_t>(frames);
    s.u16(0xa8) = static_cast<std::uint16_t>(interval);
    s.u64(0x88) = parent.address();
    s.u8(0x57) = static_cast<std::uint8_t>(group);
    s.u8(0x85) = static_cast<std::uint8_t>(type);
    s.u16(0x92) = static_cast<std::uint16_t>(range_x);
    s.i32(0x44) = 1;
    return s;
}

/** The fight's bounds: a little right of the scene the boss came up in. */
template <class W> inline void widen(W& w) {
    const auto zone = w.zone();
    zone.i32(0x150) += 0x60;
    zone.i32(0x160) = zone.i32(0x150)+0x1e0;
}

/** The last hit: score, the vehicle's parts taken over by the boss, all Debris but its shots gone. */
template <class W> inline void beaten(Ent e, W& w) {
    const Static egg = w.st(kEggMobile);
    w.give_score(w.entity(0), 1000);
    if (e.i32(kEggSlot)!=0) w.reset(w.entity(e.i32(kEggSlot)));
    w.anim(e, kEggman, egg.u16(w.scene(kScenePlayers)==4 ? 8 : 6), 0xc, true, 0);
    w.anim(e, kFlame, w.st(kFlameMobile).u16(kSprites), 2, true, 3);
    w.anim(e, kCockpit, egg.u16(4), 0, true, 1);
    set_state(e, kArms+kArmState, 0);
    set_state(e, kArms+kArmSize+kArmState, 0);
    w.each(kDebris, false, [&](Ent d) {
        if (d.u64(0x60)!=kFlight) w.reset(d);
    });
    e.u8(kBeaten) = 1;
    set_state(e, 0x60, kExplode);
    explosion_spawner(e, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x18, 0x18, 0xa0, 3, 2, w);
    if (e.u8(kMarker)==0xff) widen(w);
    if (w.scene(kSceneMode34f8)==0) w.stop_clock();
    else w.scene(kSceneBossRush) = static_cast<std::int32_t>((static_cast<std::uint32_t>(w.scene(kSceneBossRush))&~0xff00u)|0x200u);
}

/** the hits, after each of the main states. */
template <class W> inline void check_hits(Ent e, W& w) {
    if (e.u8(kHealth)==0) return;
    if (e.i32(kHitTimer)>0) {
        e.i32(kHitTimer) -= 1;
        colours((e.i32(kHitTimer)&1)!=0, w);
    }
    if (e.i32(0x4c)!=1) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i32(kHitTimer)!=0||w.check(kBadnikTouch, p, e, Box{-24, -24, 24, 24})==0||!w.boss_hit(p, e)) return;
        e.u8(kHealth) -= 1;
        if (w.scene(kSceneOneHit)!=0) e.u8(kHealth) = 0;
        if (e.u8(kHealth)!=0) {
            e.i32(kHitTimer) = 0x20;
            w.play(w.st(kFlameMobile).u16(kSfxHit));
        } else {
            beaten(e, w);
        }
    });
}

template <class W> inline void init(Ent e, W& w) {
    const int sprites = w.st(kFlameMobile).u16(kSprites);
    w.anim(e, kBody, sprites, 0, true, 3);
    for (int i = 0; i<2; ++i) {
        w.anim(e, kArms+kArmSize*i+kArmAnim, sprites, 1, true, 3);
        w.anim(e, kArms+kArmSize*i+kArmBase, sprites, 3, true, 2);
    }
    if (w.screen(0)<e.i16(0xa)) return;
    const auto zone = w.zone();
    e.u8(0x54) = 2;
    zone.i32(0x150) = e.i16(0xa);
    zone.i32(0x160) = e.i16(0xa)+w.screen(8);
    zone.i32(0x1e0) = 1;
    zone.i32(0x1f0) = 1;
    e.u8(kHealth) = 8;
    e.i32(0x4c) = 0;
    if (w.scene(kSceneMode34f8)==0) w.music_transition(kBossMusic, kMusicSpeed);
    e.u16(0xa) += 0x20;
    e.u8(0x56) = 1;
    e.u8(0x57) = 1;
    e.u8(kMarker) = 0xff;
    e.i32(kWait) = 0x58;
    set_state(e, kNext, kAppear);
    set_state(e, 0x60, kSplashWait);
    w.each(kEggMobile, true, [&](Ent egg) {
        egg.u64(0xe0) = e.address(kBeaten);
        egg.u64(0xd8) = e.address();
        egg.u64(0xe8) = e.address(kGone);
        egg.u64(0x138) = e.address(kHitTimer);
        egg.u64(0xf8) = 0;
        egg.i32(0x44) = 1;
        w.anim(egg, 0x78, w.st(kEggMobile).u16(4), 0, true, 1);
        egg.u16(0xfe) = static_cast<std::uint16_t>(-20);
        e.i32(kEggSlot) = w.slot(egg);
        return false;
    });
}

/** out of the water, before the fall; Eggman laughs. */
template <class W> inline void appear(Ent e, W& w) {
    e.u8(0x57) = 3;
    e.i32(0x4c) = 1;
    e.i32(kWait) = 0x20;
    set_state(e, kNext, kGoHover);
    splash(e, 4, 0, w);
    rest(e, w);
    e.u8(kFlash) = 0x10;
    w.play(w.st(kFlameMobile).u16(kSfxSplash));
    e.u8(0x5d) = 1;
    const Ent egg = w.entity(e.i32(kEggSlot));
    w.anim(egg, 0xb8, w.st(kEggMobile).u16(w.scene(kScenePlayers)==4 ? 8 : 6), 9, true, 0);
    egg.u8(0x140) = 1;
}

template <class W> inline void go_hover(Ent e, W&) {
    e.u8(kBobUp) = 1;
    e.i32(kBobMax) = 0xc000;
    e.i32(kBobStep) = 0x1000;
    e.u8(kBobs) = 10;
    e.i32(0x1c) = 0;
    const int marker = e.u8(kMarker);
    for (int i = 0; i<2; ++i) {
        const int arm = kArms+kArmSize*i;
        e.i32(arm) = i==0 ? 0x70 : 0x20;
        e.u8(arm+kArmTarget) = marker==1||marker==4 ? 3 : 4;   // level at the outer markers, else down
        set_state(e, arm+kArmState, kArmAim);
    }
    set_state(e, 0x60, kHover);
}

/** a speed swinging between -max and max; true as it turns. */
inline bool swing(Ref<std::int32_t> speed, Ref<std::uint8_t> up, std::int32_t max, std::int32_t step) {
    if (up==0) {
        speed += -step;
        if (speed>-max) return false;
        up = 1;
        speed += step;
    } else {
        speed += step;
        if (speed<max) return false;
        up = 0;
        speed += -step;
    }
    return true;
}

template <class W> inline void hover(Ent e, W& w) {
    if (swing(e.i32(0x1c), e.u8(kBobUp), e.i32(kBobMax), e.i32(kBobStep))) e.u8(kBobs) -= 1;
    if (e.i8(kBobs)<=0) {
        e.i32(kWait) = 0x20;
        set_state(e, kNext, kGoToBack);
        set_state(e, 0x60, kFlashWait);
    }
    e.i32(0xc) += e.i32(0x1c);
    check_hits(e, w);
}

/** down behind the fall. */
template <class W> inline void go_to_back(Ent e, W& w) {
    set_state(e, 0x60, kFlashWait);
    e.i32(kWait) = 0x20;
    set_state(e, kNext, kGoMove);
    e.u8(kFlash) = 0;
    splash(e, 0x12, -0x20000, w);
    w.play(w.st(kFlameMobile).u16(kSfxSplash));
    e.u8(0x57) = 1;
    e.i32(0x4c) = 0;
}

/** to another of the four markers. */
template <class W> inline void go_move(Ent e, W& w) {
    const std::uint8_t last = e.u8(kMarker);
    if (last==0xff) widen(w);
    do e.u8(kMarker) = static_cast<std::uint8_t>(w.rand(1, 5));
    while (e.u8(kMarker)==last);
    const Ent marker = w.entity(w.slot(e)+e.u8(kMarker));
    const std::int32_t dx = marker.i32(8)-e.i32(8), dy = marker.i32(0xc)-e.i32(0xc);
    e.i32(0x18) = dx>>7;
    if (dx>>7!=0) e.u8(0x56) = dx>0;
    e.i32(0x1c) = dy>>7;
    e.i32(kWait) = 0x80;
    set_state(e, 0x60, kMove);
}

template <class W> inline void move(Ent e, W& w) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    e.i32(kWait) -= 1;
    if (e.i32(kWait)<0) {
        e.u8(0x56) = e.u8(kMarker)<3;   // the left ones look right
        w.play(w.st(kFlameMobile).u16(kSfxSplash));
        splash(e, 4, 0, w);
        rest(e, w);
        w.anim(e, kFlame, w.st(kFlameMobile).u16(kSprites), 2, true, 0);
        e.i32(0x4c) = 1;
        e.u8(0x57) = 3;
        e.i32(kWait) = 0x20;
        set_state(e, kNext, kGoHover);
        set_state(e, 0x60, kSplashWait);
    }
}

/** both flames' barrels fall off. */
template <class W> inline void fall_apart(Ent e, W& w) {
    piece(e, -0x140000, -0x40000, -0x30000, -0x30000, 1, 3, e.u8(0x57)-1, w);
    piece(e, 0x140000, -0x40000, 0x30000, -0x30000, 1, 3, e.u8(0x57), w);
    for (int i = 0; i<2; ++i) {
        w.anim(e, kArms+kArmSize*i+kArmAnim, 0xffff, 0, false, 0);
        w.anim(e, kArms+kArmSize*i+kArmBase, 0xffff, 0, false, 0);
    }
    e.i32(kWait) = 0x20;
    set_state(e, kNext, kGoRetreat);
}

/** the body breaks into six; Eggman's vehicle falls away. */
template <class W> inline void go_retreat(Ent e, W& w) {
    if (w.scene(kSceneMode3510)==2) w.music_fade(kMusicSpeed);
    else if (w.scene(kSceneMode34f8)==0) w.music_transition(0, kMusicSpeed);
    const Static debris = w.st(kDebris);
    for (int i = 0; i<6; ++i) piece(e, 0, 0, debris.i32(0x238+8*i), debris.i32(0x23c+8*i), 0x10, i, e.u8(0x57), w);
    w.anim(e, kBody, 0xffff, 0, false, 0);
    e.i32(0x1c) = -0x40000;
    set_state(e, 0x60, kRetreat);
}

template <class W> inline void retreat(Ent e, W& w) {
    e.i32(0xc) += e.i32(0x1c);
    e.i32(0x1c) += 0x3800;
    if (e.i16(0xe)<w.screen(0xc)+0x220+w.screen(4)) return;
    bool ends = true;
    if (w.scene(kSceneMode34f8)==0) {
        const auto x = static_cast<std::int16_t>(w.screen(8)/2+w.screen(0));
        const Ent capsule = w.create_with(kCapsule, 1, x*0x10000, static_cast<std::int16_t>(w.screen(4))*0x10000);
        capsule.u16(0xe) += -(w.frame_height(capsule, 0x150)/2);
        capsule.u16(0xe) += -w.frame_height(capsule, 0x1b0);
        capsule.i32(0x1d8) = 1;
        ends = w.second_act();
    } else {
        w.next_scene();
    }
    if (ends) {
        const auto zone = w.zone();
        zone.i32(0x18) = 1;
        set_state(zone, 8, kActEnd);
    }
    const Ent bridge = w.entity(w.slot(e)+0xc);
    if (w.is(bridge, kDrawBridge)) {
        set_state(bridge, 0x60, kBridgeDropLeft);
        w.play(w.st(kDrawBridge).u16(8));
    }
    e.u8(0x5d) = 0;
    set_state(e, 0x60, 0);
}

/** the Knuckles nearest to @p e. */
template <class W> inline Ent nearest_knuckles(Ent e, W& w) {
    Ent found;
    std::int32_t least = 0x7fffffff;
    w.each(kKnuckles, true, [&](Ent k) {
        const std::int32_t dx = k.i32(8)-e.i32(8), dy = k.i32(0xc)-e.i32(0xc);
        const std::int32_t distance = (dx<0 ? -dx : dx)+(dy<0 ? -dy : dy);
        if (distance<least) {
            least = distance;
            found = k;
        }
    });
    return found;
}
/** Where the players stop, on the bridge before Knuckles. */
template <class W> inline std::int32_t stop_at(W& w) {
    const Ent k = nearest_knuckles(w.entity(0), w);
    return k.i16(0xda)-k.i8(0x105)*16;
}
/** A player stopped at @p target, the others behind. */
inline bool stopped(Ent p, std::int32_t target) {
    const std::int32_t x = target-24*p.u16(0x196);
    if (p.i16(0xa)<x) return false;
    p.u16(0xa) = static_cast<std::uint16_t>(x);
    p.i32(0x18) = 0;
    p.i32(0x34) = 0;
    return true;
}

template <class W> inline void end_run(Ent, W& w) {
    const std::int32_t target = stop_at(w);
    w.each(kPlayer, false, [&](Ent p) {
        if (stopped(p, target)) p.i32(0x2b4) = 0;
    });
}
template <class W> inline void knuckles_end_run(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (!stopped(p, stop_at(w))) return;
    for (int i = 0x2a8; i<0x2c0; i += 8) p.u64(i) = 0;
    p.i32(0x2b8) = 1;
    p.i32(0x2bc) = 1;
    set_state(e, 0x60, kKnucklesEndJump);
}
template <class W> inline void knuckles_end_jump(Ent e, W& w) {
    const Ent p = w.entity(0);
    p.i32(0x2b8) = 0;
    if (p.i32(0x50)!=0||p.i32(0x1c)<0) return;
    p.i32(0x2bc) = 0;
    w.anim(p, 0x138, p.u16(0x190), 0x48, false, 0);
    w.each(kDrawBridge, false, [&](Ent b) { set_state(b, 0x60, 0); });
    w.each(kBoundsMarker, true, [&](Ent b) { b.i32(0xb0) = 1; });
    const auto zone = w.zone();
    zone.i32(0x180) += 0x3e0;
    zone.i32(0x1c0) = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(zone.i32(0x180)))<<16);
    set_state(e, 0x60, 0);
}

/** The state after the wait. */
template <class W> inline void run_next(Ent e, W& w) {
    switch (next_state(e, kNext)) {
    case kAppear: appear(e, w); break;
    case kGoHover: go_hover(e, w); break;
    case kGoToBack: go_to_back(e, w); break;
    case kGoMove: go_move(e, w); break;
    case kFallApart: fall_apart(e, w); break;
    case kGoRetreat: go_retreat(e, w); break;
    }
}
template <class W> inline void flash_wait(Ent e, W& w) {
    const int i = e.u8(kFlash);
    if (i<0x10) {
        e.u8(0x57) = static_cast<std::uint8_t>(w.st(kFlameMobile).u8(kFlashGroups+i)-1);
        e.u8(kFlash) = static_cast<std::uint8_t>(i+1);
    }
    e.i32(kWait) -= 1;
    if (e.i32(kWait)==0) run_next(e, w);
    check_hits(e, w);
}
template <class W> inline void splash_wait(Ent e, W& w) {
    e.i32(kWait) -= 1;
    if (e.i32(kWait)==0) run_next(e, w);
    if (e.u64(kNext)==kGoHover) w.process(e, kBody);
    check_hits(e, w);
}

/** an arm waits, then takes aim. */
inline void arm_aim(Ent e, int arm) {
    e.i32(arm) -= 1;
    if (e.i32(arm)!=0) return;
    const int frame = e.i32(arm+kArmFrame), target = e.u8(arm+kArmTarget);
    if (frame!=target) {
        e.i32(arm) = 4;
        e.i32(arm+kArmFrame) = frame<target ? frame+1 : frame-1;
        return;
    }
    set_state(e, arm+kArmState, kArmFire);
}
/** fires at the sixth frame, against Knuckles a second time. */
template <class W> inline void arm_fire(Ent e, int i, W& w) {
    const int arm = kArms+kArmSize*i;
    const std::int32_t timer = e.i32(arm);
    e.i32(arm) = timer+1;
    if (timer!=5&&timer!=0x37) return;
    const bool flip = e.u8(0x56)!=0;
    const std::int32_t side = (flip ? 0 : 1)==i ? 0x140000 : -0x140000;
    const Ent d = w.create(kDebris, 3, e.i32(8), e.i32(0xc));
    const int frame = e.i32(arm+kArmFrame);
    if (frame==3||frame==4) {
        const bool level = frame==3;
        const std::int32_t x = level ? 0x320000 : 0x100000;
        d.i32(kShotOffsetX) = (flip ? x : -x)+side;
        d.i32(kShotOffsetY) = (level ? 0x240000 : 0x300000)-0x40000;
        d.i32(0x18) = !level ? 0 : flip ? 0x30000 : -0x30000;
        d.i32(0x1c) = 0x30000;
        d.u8(kShot) = level ? 0 : 1;
        w.anim(d, 0x70, w.st(kFlameMobile).u16(kSprites), level ? 0xc : 0xd, false, 0);
    }
    d.u8(0x57) = e.u8(0x57);
    d.u64(kShotOwner) = e.address();
    d.u8(0x56) = e.u8(0x56);
    d.i32(0x44) = 1;
    d.i32(0xf8) = 1;
    d.u8(0x54) = 2;
    set_state(d, 0x60, kMuzzle);
    if (w.scene(kScenePlayers)!=4) e.i32(arm) = 0x66;
    else if (e.i32(arm)!=0x38) return;
    set_state(e, arm+kArmState, kArmFold);
}
/** back to the resting frame. */
inline void arm_fold(Ent e, int arm) {
    e.i32(arm) -= 1;
    if (e.i32(arm)>0) return;
    const int frame = e.i32(arm+kArmFrame);
    if (frame!=2) {
        e.i32(arm) = 4;
        e.i32(arm+kArmFrame) = frame<2 ? frame+1 : frame-1;
        return;
    }
    set_state(e, arm+kArmState, 0);
}

template <class W> inline void update(Ent e, W& w) {
    for (int off : {kBody, kArms+kArmAnim, kArms+kArmSize+kArmAnim, kEggman, kFlame}) w.process(e, off);
    switch (next_state(e, 0x60)) {
    case kInit: init(e, w); break;
    case kHover: hover(e, w); break;
    case kFlashWait: flash_wait(e, w); break;
    case kSplashWait: splash_wait(e, w); break;
    case kMove: move(e, w); break;
    case kExplode:
        e.i32(kWait) = 0x2a;
        set_state(e, kNext, kFallApart);
        set_state(e, 0x60, kSplashWait);
        break;
    case kRetreat: retreat(e, w); break;
    case kEndRun: end_run(e, w); break;
    case kKnucklesEndRun: knuckles_end_run(e, w); break;
    case kKnucklesEndJump: knuckles_end_jump(e, w); break;
    }
    for (int i = 0; i<2; ++i) {
        w.st(kFlameMobile).u8(kArm) = static_cast<std::uint8_t>(i);
        const int arm = kArms+kArmSize*i;
        switch (next_state(e, arm+kArmState)) {
        case kArmAim: arm_aim(e, arm); break;
        case kArmFire: arm_fire(e, i, w); break;
        case kArmFold: arm_fold(e, arm); break;
        }
    }
    if (e.i32(kEggSlot)!=0) {
        const Ent egg = w.entity(e.i32(kEggSlot));
        egg.u8(0x57) = e.u8(0x57);
        egg.u8(0x5d) = e.u8(0x5d);
    }
}

template <class W> inline void big_splash(Ent d, W& w) {
    d.i32(0xc) += d.i32(0x1c);
    d.i32(0x1c) += d.i32(kCount)<4 ? 0x1800 : 0x10000;
    if (d.i32(kCount)>=d.i8(kShot)) {
        w.reset(d);
        return;
    }
    w.process(d, 0x70);
    d.u8(0x56) = w.st(kFlameMobile).u8(kSplashFlips+d.i32(kCount));
    d.i32(kCount) += 1;
}

template <class W> inline void muzzle(Ent d, W& w) {
    d.u8(0x5d) = d.u8(0x5d)!=1;
    const Ent owner = entity_at(d.u64(kShotOwner));
    d.i32(0xc) = static_cast<std::int32_t>(owner.i32(0xc)+static_cast<std::int64_t>(d.i32(kShotOffsetY)));
    d.i32(8) = static_cast<std::int32_t>(owner.i32(8)+static_cast<std::int64_t>(d.i32(kShotOffsetX)));
    w.process(d, 0x70);
    if (d.i32(0x78)<d.u16(0x86)-1) return;
    const Static st = w.st(kFlameMobile);
    w.anim(d, 0x70, st.u16(kSprites), d.u8(kShot)==1 ? 0xa : 8, false, 0);
    d.u8(0x5d) = 1;
    set_state(d, 0x60, kFlight);
    w.play(st.u16(kSfxShot));
}

template <class W> inline void flight(Ent d, W& w) {
    d.i32(8) += d.i32(0x18);
    d.i32(0xc) += d.i32(0x1c);
    w.process(d, 0x70);
    const int kind = d.i8(kShot);
    if (kind>=0&&kind<=2&&(w.zone().i32(0x14c)&3)==0) {
        const Ent trail = w.create(kDebris, 1, d.i32(8), d.i32(0xc));
        if (kind!=1) trail.i32(8) += d.u8(0x56)==0 ? 0x180000 : -0x180000;
        if (kind!=2) trail.i32(0xc) += -0x180000;
        if (kind==2) trail.u8(0x56) = d.u8(0x56);
        trail.u8(0x57) = 5;
        trail.i32(0xfc) = 1;
        trail.i32(0x44) = 1;
        trail.i32(kCount) = 0xd;
        w.anim(trail, 0x70, w.st(kFlameMobile).u16(kSprites), kind==0 ? 0xe : 0xf, false, 0);
        trail.u8(0x54) = 2;
    }
    if (kind==0) {
        if (w.tile_collision(d, w.zone().u8(0x240), 0, 0, 0, 0xc0000, false)) {
            d.u8(kShot) = 2;
            d.i32(0x1c) = 0;
            w.anim(d, 0x70, w.st(kFlameMobile).u16(kSprites), 9, false, 0);
        }
    } else if (kind==1) {
        const Ent bridge = w.entity(w.slot(entity_at(d.u64(kShotOwner)))+5);
        if (w.is(bridge, kBossBridge)&&bridge.u64(0x60)!=kBridgeBurning) {
            bridge.i32(0xb0) = -12;
            bridge.u8(0x54) = 2;
            set_state(bridge, 0x60, kBridgeBurning);
        }
    }
    w.each(kPlayer, true, [&](Ent p) {
        if (w.check(kTouch, p, d, Box{-12, -12, 12, 12})!=0) w.fire_hurt(p, d);
    });
    if (!w.on_screen_now(d)) w.reset(d);
}

}  // namespace s3k_flame_mobile
