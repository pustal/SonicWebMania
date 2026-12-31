// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "flame_mobile.hpp"
#include "hcz_transition.hpp"

namespace s3k_screw {

using namespace s3k_raw;

constexpr std::uint64_t kWait = 0x14ca80, kFly = 0x14cb60, kHover = 0x14c960, kPatrol = 0x14c9e0, kBeatenWait = 0x14cba0, kFlee = 0x14d020;
constexpr std::uint64_t kArrived = 0x14bf70, kChoose = 0x14bd10, kRise = 0x14bc90, kRisen = 0x14bea0, kGoPatrol = 0x14bf00, kDrop = 0x14bcd0,
                        kBreak = 0x14bda0;
// The charges.
constexpr std::uint64_t kPodHeld = 0x14dd90, kPodNext = 0x14dcf0, kPodMove = 0x14de20, kPodMoved = 0x14d950, kPodRelease = 0x14d800;
constexpr std::uint64_t kChargeFall = 0x14dbb0, kChargeSink = 0x14daf0, kChargeTick = 0x14de80, kChargeGone = 0x14e080, kFire = 0x14d9b0;
// The screw.
constexpr std::uint64_t kScrewInit = 0x14ce40, kScrewIdle = 0x14cfb0, kScrewStart = 0x14cbd0, kScrewTurn = 0x14cf10, kScrewStop = 0x14ce70;
constexpr std::uint64_t kWhirl = 0x14e220, kWhirlFall = 0x14e4e0, kWhirlEnd = 0x14e100;
constexpr std::uint64_t kColGrow = 0x14e600, kColMove = 0x14e690, kColStand = 0x14e570, kColClose = 0x14e720;
constexpr std::uint64_t kColUp = 0x14e160, kColDown = 0x14e190, kColOver = 0x14e140, kSwim = 0x14e330;
constexpr std::uint64_t kBubbleIn = 0x14eb20, kBubble = 0x14eaa0, kBubbleOut = 0x14eba0;
// Others'.
constexpr std::uint64_t kLifted = 0x14e320, kPlayerAir = 0x1e63a0, kPlayerHurt = 0x1eaa20, kActEnd = 0x14b230, kTriggerBoss = 0x14b940;

constexpr int kNext = 0x70, kFrames = 0x80, kSprite = 0x88, kEgg = 0xa8, kHomeY = 0xb0, kWay = 0xb4, kCrossings = 0xb8, kTurn = 0xba, kUp = 0xbc,
              kSwingMax = 0xc0, kSwingStep = 0xc4, kBeaten = 0xc8, kGone = 0xc9, kPod = 0xd0, kPods = 0xd8, kPodSize = 0x38, kRelease = 0x180,
              kPodsMoved = 0x181;
constexpr int kPodAfter = 0x10, kPodTime = 0x20, kPodX = 0x24, kPodY = 0x28, kPodVX = 0x2c, kPodVY = 0x30;   // in a charge's part
constexpr int kScrew = 0x188, kScrewSprite = 0x1b0, kDelay = 0x1d0, kTurns = 0x1d2, kTurning = 0x1d3, kSpin = 0x1d4;
constexpr int kPlace = 0x1d8, kColumn = 0x1e8, kAfter = 0x1f8, kClosing = 0x208, kTopSprite = 0x210, kLast = 0x230, kTop = 0x238, kBottom = 0x240,
              kSpeedX = 0x244, kSpeedY = 0x248, kMovedX = 0x24c, kMovedY = 0x250, kPull = 0x258, kColSprite = 0x268, kFootSprite = 0x288;
constexpr int kHealth = 0x2a8, kFlash = 0x2ac, kHit = 0x2b0;
// The static: the sprites, the boxes (the boss, the screw's hurt, the whirl's top, the fire), the charges' places, two sounds.
constexpr int kSprites = 4, kBox = 6, kScrewBox = 0xe, kTopBox = 0x16, kFireBox = 0x1e, kPodPlaces = 0x28, kSfxBoom = 0x50, kSfxHit = 0x52;
// The Water's level, and the bubbles' time and owner.
constexpr int kLevel = 4, kWTimer = 0x9c, kWOwner = 0x88;

constexpr float kMusicSpeed = 0.0175f;

inline std::int16_t high(std::int32_t v) { return static_cast<std::int16_t>(static_cast<std::uint32_t>(v) >> 16); }
template <class W> inline int frames(W& w) { return w.st(kScrewMobile).u16(kSprites); }

inline void static_load(Static st) {
    std::memset(st.p, 0, 0x54);
    st.u16(kSprites) = 0xffff;
    constexpr std::int32_t places[10] = {0x230000, 0x60000, 0x1b0000, -0x20000, 0x130000, -0x20000, 0x42d00000, 0x7e00000, 0x47600000, 0x3600000};
    for (int i = 0; i<10; ++i) st.i32(kPodPlaces+4*i) = places[i];
    st.u32(kSfxBoom) = 0xffffffff;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kScrewMobile);
    st.u16(kSprites) = w.sprites("Boss.bin");
    st.u16(kSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kSfxBoom) = w.sfx("Stage/Explosion3.wav");
    constexpr std::int16_t boxes[16] = {-16, -16, 16, 16, -16, -4, 16, 4, -16, -6, 16, 6, -12, -56, 12, 8};
    for (int i = 0; i<16; ++i) st.i16(kBox+2*i) = boxes[i];
    st.u8(2) = 1;
    w.badnik_class(kScrewMobile, 0, 0, 1);
}

/** A charge at its place on the boss. */
template <class W> inline void pod_make(Ent e, int i, W& w) {
    const int p = kPods+kPodSize*i;
    for (int off = 0; off<0x20; off += 8) e.u64(p+off) = 0;
    e.u16(p+kPodTime) = 0;
    e.i32(p+kPodX) = static_cast<std::int32_t>(w.st(kScrewMobile).i32(kPodPlaces+8*i));
    e.i32(p+kPodY) = static_cast<std::int32_t>(w.st(kScrewMobile).i32(kPodPlaces+8*i+4));
    e.i32(p+kPodVX) = 0;   // the original leaves these to chance; they are set before they are used
    e.i32(p+kPodVY) = 0;
    set_state(e, p, kPodHeld);
}
template <class B> inline void clear_state(B e, int off) {
    e.u64(off) = 0;
    e.u64(off+8) = 0;
}
template <class W> inline void create(Ent e, W& w) {
    w.anim(e, kScrewSprite, frames(w), 2, true, 0);
    w.anim(e, kFootSprite, frames(w), 0xc, true, 0);
    if (!w.in_game()) return;
    e.i32(0x44) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.u8(0x5b) |= 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    clear_state(e, 0x60);
    set_state(e, 0x60, kWait);
    for (int i = 0; i<3; ++i) pod_make(e, i, w);
    clear_state(e, kScrew);
    set_state(e, kScrew, kScrewInit);
    e.u8(kHealth) = 8;
    clear_state(e, kColumn);
}
/** the scene's trigger makes the boss at its own place. */
template <class W> inline void trigger(W& w) {
    if (w.scene(kSceneMode34f8)==0) w.music_transition(4, kMusicSpeed);
    const Ent at = entity_at(w.st(kGenericTrigger).u64(0x110));
    w.create(kScrewMobile, 0, at.i32(8), at.i32(0xc));
}
/** Act 2's end, for the Zone. */
template <class W> inline void act_end(W& w) { w.create(kHCZ2Outro, 0, 0, 0); }

template <class W> inline void draw(Ent e, W& w) {
    const auto show = [&](int animation) { w.anim(e, kSprite, frames(w), animation, true, 0); };
    if (e.u8(kBeaten)==0) {
        show(3);
        for (int i = 0; i<3; ++i) {
            const int p = kPods+kPodSize*i;
            if (e.u64(p)==0) continue;
            const std::int64_t x = e.i32(p+kPodX);
            w.draw_at(e, kSprite, static_cast<std::int32_t>(e.i32(8)+((e.u8(0x56) & 1)!=0 ? -x : x)),
                      static_cast<std::int32_t>(static_cast<std::int64_t>(e.i32(0xc))+e.i32(p+kPodY)));
        }
    }
    if (e.u64(0x60)!=0&&e.u64(0x60)!=kFlee) {
        show(0);
        w.draw(e, kSprite);
    }
    if (e.u64(kScrew)!=0) {
        show(1);
        w.draw(e, kSprite);
        w.draw(e, kScrewSprite);
    }
    if (e.u64(kColumn)==0) return;
    const std::uint8_t side = e.u8(0x56);
    e.u8(0x56) = 0;
    const std::int32_t x = e.i32(kTop), level = w.st(kWater).i32(kLevel);
    const int height = e.i16(kBottom+2)-e.i16(kTop+6);
    const auto pieces = static_cast<std::int16_t>(height/16+(height>0&&height%16!=0));
    std::uint32_t y = static_cast<std::uint32_t>(level);
    for (int i = 0; i<pieces; ++i) {
        w.draw_new(frames(w), (i & 1)+0xe, e.i32(kColSprite+8), x, static_cast<std::int32_t>(y));
        y -= 0x100000;
    }
    w.draw_at(e, kFootSprite, x, level);
    w.draw_at(e, kTopSprite, x, e.i32(kTop+4));
    e.u8(0x56) = side;
}

// ------------------------------------------------------------------------------------------------------------- the body

/** A piece of it, thrown the Debris' way @p way. */
template <class W> inline void piece(Ent e, int animation, int way, W& w) {
    const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    w.anim(d, 0x70, frames(w), animation, true, 0);
    d.u64(0xf8) = 1;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    d.i32(0xf4) = 0x3800;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    const Static debris = w.st(kDebris);
    const std::int64_t vx = debris.i32(0x238+8*way);
    d.i32(0x18) = static_cast<std::int32_t>((d.u8(0x56) & 1)!=0 ? -vx : vx);
    d.i32(0x1c) = static_cast<std::int32_t>(debris.i32(0x23c+8*way));
}
template <class W> inline void hits(Ent e, W& w) {
    if (e.u8(kHit)==0)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, w.box_at(w.st(kScrewMobile).address(kBox)))==0||!w.boss_hit(p, e)) return;
            e.u8(kHealth) -= 1;
            e.u8(kHit) = 1;
            if (w.scene(kSceneOneHit)!=0) e.u8(kHealth) = 0;
        });
    if (e.u8(kHit)!=1) return;
    if (e.i8(kHealth)>0) {
        if (e.i32(kFlash)==0) {
            e.i32(kFlash) = 0x20;
            w.play(w.st(kScrewMobile).u16(kSfxHit));
        }
        for (int i = 10; i<13; ++i)
            w.palette(0, 0xe0+i, w.palette_entry(2, static_cast<std::uint8_t>(i+16*(e.i32(kFlash)%2))));
        e.i32(kFlash) -= 1;
        if (e.i32(kFlash)==0) e.u8(kHit) = 0;
        return;
    }
    set_state(e, 0x60, kBeatenWait);
    set_state(e, kNext, kBreak);
    e.u8(kBeaten) = 1;
    e.u16(kFrames) = 0x3f;
    if (w.scene(kSceneMode34f8)==0) w.stop_clock();
    else w.scene(kSceneBossRush) = static_cast<std::int32_t>((static_cast<std::uint32_t>(static_cast<std::int32_t>(w.scene(kSceneBossRush))) & ~0xff00u) | 0x400u);
    if (w.scene(kSceneMode3510)==2) w.music_fade(kMusicSpeed);
    else if (w.scene(kSceneMode34f8)==0) w.music_transition(0, kMusicSpeed);
    w.give_score(w.entity(0), 1000);
}
/** over the water with the screw on; Knuckles gets no rest from it. */
template <class W> inline void choose(Ent e, W& w) {
    e.u8(kSpin) = 1;
    if (w.scene(kScenePlayers)==4) {
        set_state(e, 0x60, kHover);
        set_state(e, kNext, kGoPatrol);
        e.u16(kFrames) = 0x1ff;
        return;
    }
    set_state(e, 0x60, kFly);
    set_state(e, kNext, kRise);
    e.i32(0x1c) = 0x8000;
    e.u16(kFrames) = 0x9f;
}
/** What comes after the body's time. */
template <class W> inline void run_next(Ent e, W& w) {
    switch (next_state(e, kNext)) {
        case kArrived: {
            set_state(e, 0x60, kHover);
            e.i32(kHomeY) = static_cast<std::int32_t>(e.i32(0xc));
            set_state(e, kNext, kChoose);
            e.i32(kWay) = -0x10000;
            e.u16(kTurn) = 0x9f;
            e.u16(kFrames) = 0x3f;
            e.u8(kUp) = 0;
            e.i32(0x1c) = 0xc000;
            e.i32(kSwingMax) = 0xc000;
            e.i32(kSwingStep) = 0x1000;
            const Ent egg = entity_at(e.u64(kEgg));   // Eggman laughs
            w.anim(egg, 0xb8, w.st(kEggMobile).u16(w.scene(kScenePlayers)==4 ? 8 : 6), 9, true, 0);
            egg.u8(0x140) = 1;
            break;
        }
        case kChoose: choose(e, w); break;
        case kRise:
            e.i32(0x1c) = -0x10000;
            e.u16(kFrames) = 0x4f;
            set_state(e, kNext, kRisen);
            break;
        case kRisen:
            set_state(e, 0x60, kHover);
            e.u16(kFrames) = 0xff;
            set_state(e, kNext, kGoPatrol);
            e.i32(0xc) = static_cast<std::int32_t>(e.i32(kHomeY));
            break;
        case kGoPatrol:
            set_state(e, 0x60, kPatrol);
            e.i32(0x18) = static_cast<std::int32_t>(e.i32(kWay));
            e.u8(kSpin) = 0;
            e.u16(kFrames) = 0xbf;
            set_state(e, kNext, kDrop);
            e.u8(kCrossings) = 8;
            break;
        case kDrop:   // another charge, eight times
            e.u8(kCrossings) -= 1;
            e.u16(kFrames) = 0x5f;
            if (e.i8(kCrossings)>=0) {
                e.u8(kRelease) = 1;
            } else {
                e.i32(kWay) = static_cast<std::int32_t>(e.i32(0x18));
                e.i32(0x18) = 0;
                choose(e, w);
            }
            break;
        case kBreak:
            piece(e, 0, 3, w);
            set_state(e, 0x60, kFlee);
            if (w.scene(kSceneMode34f8)==0&&w.second_act()) set_state(w.zone(), 8, kActEnd);
            break;
        default: break;
    }
}
template <class W> inline void run_later(Ent e, W& w) {
    e.u16(kFrames) -= 1;
    if (e.i16(kFrames)<0) run_next(e, w);
}
inline void move(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
/** comes down as the first player is below it. */
template <class W> inline void wait(Ent e, W& w) {
    if (w.entity(0).i32(8)<e.i32(8)) return;
    e.i32(0x1c) = 0x8000;
    e.u16(kFrames) = 0xef;
    set_state(e, kNext, kArrived);
    const Ent egg = w.create(kEggMobile, 0, e.i32(8), e.i32(0xc));
    egg.u64(0xd8) = e.address();
    egg.u64(0xe0) = e.address(kBeaten);
    egg.u64(0xe8) = e.address(kGone);
    egg.u64(0x138) = e.address(kFlash);
    egg.u64(0xf8) = 0;
    e.u64(kEgg) = egg.address();
    w.anim(egg, 0x78, w.st(kEggMobile).u16(4), 0, true, 1);
    set_state(e, 0x60, kFly);
    egg.u8(0x142) = 1;
    egg.i32(0x44) = 1;
}
/** the vehicle off the screen to the right: the way is open. */
template <class W> inline void flee(Ent e, W& w) {
    if (entity_at(e.u64(kEgg)).i16(0xa)<=w.screen(0)+0x20+w.screen(8)) return;
    if (w.scene(kSceneMode34f8)==0) {
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(0xa8)!=0) w.release_lock(m, 1);
        });
        w.each(kCapsule, true, [](Ent c) { c.i32(0x1d0) = 0; });
    } else {
        w.next_scene();
        w.each(kPlayer, false, [](Ent p) { s3k_transition::park(p); });
        w.create(kHCZ2Outro, 0, 0, 0);
    }
    set_state(e, 0x60, 0);
}
template <class W> inline void body(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
        case kWait: wait(e, w); break;
        case kPatrol:
        case kHover:
            s3k_flame_mobile::swing(e.i32(0x1c), e.u8(kUp), e.i32(kSwingMax), e.i32(kSwingStep));
            if (e.u64(0x60)==kPatrol) {
                move(e);
                run_later(e, w);
                e.u16(kTurn) -= 1;
                if (e.i16(kTurn)>=0) break;
                e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)^1);
                e.i32(0x18) = static_cast<std::int32_t>(-static_cast<std::int64_t>(e.i32(0x18)));
                e.u16(kTurn) = 0x13f;
                break;
            }
            [[fallthrough]];
        case kFly:
            move(e);
            [[fallthrough]];
        case kBeatenWait: run_later(e, w); break;
        case kFlee: flee(e, w); break;
        default: break;
    }
}

// ---------------------------------------------------------------------------------------------------------- the charges

/** one falls. */
template <class W> inline void pod_release(Ent e, int p, W& w) {
    const bool flip = (e.u8(0x56) & 1)!=0;
    const std::int64_t x = e.i32(p+kPodX);
    const Ent d = w.create(kDebris, 2, static_cast<std::int32_t>(e.i32(8)+(flip ? -x : x)),
                           static_cast<std::int32_t>(static_cast<std::int64_t>(e.i32(0xc))+e.i32(p+kPodY)));
    set_state(d, 0x60, kChargeFall);
    d.i32(0x18) = flip ? -0x10000 : 0x10000;
    d.i32(0xf4) = 0x1c00;
    w.anim(d, 0x70, frames(w), 3, true, 0);
    d.i32(0xfc) = 0;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    d.u16(0xf0) = 6;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    set_state(e, p, 0);
    e.u8(kRelease) = 0;
}
template <class W> inline void pod(Ent e, int i, W& w) {
    const int p = kPods+kPodSize*i;
    switch (next_state(e, p)) {
        case kPodHeld:
            if (e.u8(kRelease)==0) return;
            if (i!=0) {
                set_state(e, p, kPodNext);
                return;
            }
            set_state(e, p, kPodMove);
            e.u16(p+kPodTime) = 3;
            set_state(e, p+kPodAfter, kPodRelease);
            e.u16(p+kPodVX+2) = 1;
            e.u16(p+kPodVY+2) = 0;
            break;
        case kPodNext:   // the first one is off: up to its place
            if (e.u8(kRelease)!=0) return;
            e.u16(p+kPodTime) = 7;
            set_state(e, p, kPodMove);
            set_state(e, p+kPodAfter, kPodMoved);
            e.u16(p+kPodVX+2) = 1;
            e.u16(p+kPodVY+2) = i==1;
            break;
        case kPodMove:
            e.u16(p+kPodX+2) += e.u16(p+kPodVX+2);
            e.u16(p+kPodY+2) += e.u16(p+kPodVY+2);
            e.u16(p+kPodTime) -= 1;
            if (e.i16(p+kPodTime)>=0) return;
            switch (next_state(e, p+kPodAfter)) {
                case kPodMoved:
                    set_state(e, p, kPodHeld);
                    if (i==1) e.u8(kPodsMoved) = 1;
                    break;
                case kPodRelease: pod_release(e, p, w); break;
                default: break;
            }
            break;
        default: break;
    }
}
template <class W> inline void pods(Ent e, W& w) {
    for (int i = 0; i<3; ++i) {
        e.u8(kPod) = static_cast<std::uint8_t>(i);
        pod(e, i, w);
    }
    if (e.u8(kPodsMoved)==0) return;
    for (int to = kPods; to<kPods+2*kPodSize; to += kPodSize) {   // the others up by one
        const int from = to+kPodSize;
        for (int off = 0; off<0x20; off += 8) e.u64(to+off) = static_cast<std::uint64_t>(e.u64(from+off));
        e.u16(to+kPodTime) = static_cast<std::uint16_t>(e.u16(from+kPodTime));
        for (int off = kPodX; off<=kPodVY; off += 4) e.i32(to+off) = static_cast<std::int32_t>(e.i32(from+off));
    }
    pod_make(e, 2, w);
    e.u8(kPodsMoved) = 0;
}

/** on the ground; it burns down, then the column of fire. */
template <class W> inline void charge_tick(Ent d, W& w) {
    const Static st = w.st(kScrewMobile);
    const std::int32_t level = w.st(kWater).i32(kLevel);
    d.u16(0x84) = static_cast<std::uint16_t>(d.u16(0xf0));
    w.process(d, 0x70);
    if (d.i32(0x78)==2) {
        d.u16(0xf0) -= 1;
        d.i32(0x78) = 0;
    }
    if (d.u16(0xf0)!=0) return;
    for (int i = 4; i>=0; --i) {
        const Ent o = w.create(kDebris, 1, d.i32(8), static_cast<std::int32_t>(static_cast<std::int64_t>(level)-(i << 20)));
        o.u64(0x18) = 0;
        w.anim(o, 0x70, st.u16(kSprites), 0x10+i, false, 0);
        o.i32(0xfc) = 1;
        set_state(o, 0x60, kFire);
        o.u8(0x5d) = 0;
        o.i32(0x10c) = 2*i;
        if (i==0) d.u16(0xf0) = static_cast<std::uint16_t>(w.slot(o));
    }
    w.play(st.u16(kSfxBoom));
    const Ent x = w.create(kExplosion, 1, d.i32(8), d.i32(0xc));
    x.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    x.i32(0xac) = 1;
    set_state(d, 0x60, kChargeGone);
    d.i32(0xc) = level;
    w.anim(d, 0x70, st.u16(kSprites), 0xc, false, 0);
}
/** The Debris' states; false for another's. */
template <class W> inline bool debris_state(Ent d, std::uint64_t callback, W& w) {
    const Static st = w.st(kScrewMobile);
    switch (callback) {
        case kChargeFall:
        case kChargeSink: {
            w.debris_move(d);
            const std::int32_t level = w.st(kWater).i32(kLevel);
            if (callback==kChargeFall&&d.i32(0xc)>=level) {
                const Ent s = w.create(kWater, 6, d.i32(8), level);
                w.anim(s, 0x108, st.u16(kSprites), 0xd, true, 0);
                set_state(d, 0x60, kChargeSink);
            }
            const std::int32_t x = d.i32(8), y = d.i32(0xc);
            move(d);   // where it will be
            if (w.tile_collision(d, (1 << w.zone().u8(0x244)) & 0xffff, 0, 0, 0, 0x80000, true)) {
                set_state(d, 0x60, kChargeTick);
                d.u64(0x18) = 0;
            } else {
                d.i32(8) = x;
                d.i32(0xc) = y;
            }
            return true;
        }
        case kChargeTick: charge_tick(d, w); return true;
        case kChargeGone:
            w.process(d, 0x70);
            if (!w.is(w.entity(d.u16(0xf0)), kDebris)) w.reset(d);
            return true;
        case kFire:
            if (d.i32(0x10c)>0) {   // not yet
                d.i32(0x10c) -= 1;
                return true;
            }
            d.u8(0x5d) = 1;
            w.process(d, 0x70);
            if (d.i32(0x78)==d.u8(0x88)) {
                w.reset(d);
                return true;
            }
            w.each(kPlayer, false, [&](Ent p) {
                if (p.u64(0xf0)==kPlayerAir&&w.touch_default(p, d, w.box_at(st.address(kFireBox)))!=0) p.i32(0x1c) = -0x80000;
            });
            return true;
        default: return false;
    }
}

// ------------------------------------------------------------------------------------------------------------ the screw

/** One more frame of it; true at the last one, from where it starts over. */
template <class W> inline bool screw_frame(Ent e, W& w) {
    e.u16(kScrewSprite+0x14) = static_cast<std::uint16_t>(e.u16(kDelay));
    w.process(e, kScrewSprite);
    if (e.i32(kScrewSprite+8)!=e.u16(kScrewSprite+0x16)-1) return false;
    e.i32(kScrewSprite+8) = e.u8(kScrewSprite+0x18);
    return true;
}
/** The whirl begins, with twenty bubbles. */
template <class W> inline void whirl_start(Ent e, W& w) {
    set_state(e, kPlace, kWhirl);
    set_state(e, kColumn, kColGrow);
    w.anim(e, kTopSprite, frames(w), 9, false, 0);
    w.anim(e, kColSprite, frames(w), 0xe, false, 0);
    e.i32(kTop) = static_cast<std::int32_t>(e.i32(8));
    const std::int32_t level = w.st(kWater).i32(kLevel);
    e.i32(kBottom) = static_cast<std::int32_t>(level-0x80000LL);
    e.i32(kTop+4) = static_cast<std::int32_t>(level-0x80000LL);
    set_state(e, kPull, kSwim);
    for (int i = 0; i<20; ++i) {
        const Ent b = w.create(kWater, 7, e.i32(kTop), w.st(kWater).i32(kLevel));
        set_state(b, 0x60, kBubbleIn);
        const int down = w.rand(0, 0xffff) & 0x1f;
        b.i16(0xa) += static_cast<std::int8_t>(w.rand(0, 0xffff));
        b.i16(0xe) += down;
        w.anim(b, 0x108, frames(w), 0x15, true, down & 3);
        b.i32(kWTimer) = 0x1f;
        b.u8(0x5c) = 0;
        b.u64(kWOwner) = e.address();
    }
}
template <class W> inline void screw(Ent e, W& w) {
    const int sound = w.st(kHCZLargeFan).u16(8);
    switch (next_state(e, kScrew)) {
        case kScrewInit: set_state(e, kScrew, kScrewIdle); break;
        case kScrewIdle:
            if (e.u8(kSpin)==0) return;
            set_state(e, kScrew, kScrewStart);
            w.play_loop(sound, 0xb868);
            e.u16(kDelay) = 8;
            e.u8(kTurns) = 8;
            e.u8(kTurning) = 1;
            break;
        case kScrewStart:   // faster and faster
            if (!screw_frame(e, w)) return;
            if (e.u16(kDelay)>1) {
                e.u16(kDelay) -= 1;
                return;
            }
            e.u8(kTurns) -= 1;
            if (e.i8(kTurns)>=0) return;
            whirl_start(e, w);
            set_state(e, kScrew, kScrewTurn);
            break;
        case kScrewTurn:
            screw_frame(e, w);
            if (e.u8(kSpin)!=0) return;
            set_state(e, kScrew, kScrewStop);
            w.stop(sound);
            break;
        case kScrewStop:
            if (!screw_frame(e, w)) return;
            if (e.u16(kDelay)<8) {
                e.u16(kDelay) += 1;
                return;
            }
            set_state(e, kScrew, kScrewIdle);
            e.u8(kTurning) = 0;
            break;
        default: break;
    }
}
template <class W> inline void screw_part(Ent e, W& w) {
    if (e.u64(kScrew)==0) return;
    screw(e, w);
    if (e.u8(kTurning)!=0)
        w.each(kPlayer, false, [&](Ent p) {
            Box b = w.box_at(w.st(kScrewMobile).address(kScrewBox));
            const auto by = static_cast<std::int16_t>(high(static_cast<std::int32_t>(e.u32(0xc)+0x180000u))-e.i16(0xe));
            b.top = static_cast<std::int16_t>(b.top+by);
            b.bottom = static_cast<std::int16_t>(b.bottom+by);
            if (w.check(kTouch, p, e, b)!=0) w.hit(p, e);
        });
    if (e.u64(0x60)!=0&&e.u64(0x60)!=kFlee) return;
    set_state(e, kScrew, 0);   // it falls off
    e.u8(kSpin) = 0;
    w.stop(w.st(kHCZLargeFan).u16(8));
    piece(e, 2, 0, w);
    piece(e, 1, 1, w);
}

// ------------------------------------------------------------------------------------------------------------ the whirl

/** out of it again. */
template <class W> inline void let_go(Ent p, W& w) {
    w.run_gravity(p);
    set_state(p, 0xf0, kPlayerAir);
    w.anim(p, 0x138, p.u16(0x190), 5, false, 0);
}
/** who touches it below its top goes round in it, and up. */
template <class W> inline void pull(Ent e, W& w) {
    const bool on = e.u8(kBeaten)==0;
    w.each(kPlayer, false, [&](Ent p) -> bool {
        const bool lifted = p.u64(0xf0)==kLifted;
        if (!on) {
            if (lifted) let_go(p, w);
            return true;
        }
        if (p.i32(0x1cc)!=0||p.u64(0xf0)==kPlayerHurt) return true;
        const int dx = e.i16(kLast+2)-e.i16(0xa), dy = e.i16(kLast+6)-e.i16(0xe);
        const auto px = [](int v) { return static_cast<std::int16_t>(v); };
        const Box b{px(dx-12), px(dy), px(dx+12), px(dy+w.st(kWater).u16(kLevel+2)-e.u16(kLast+6)+0x20)};
        if (w.touch_default(p, e, b)==0) {
            if (lifted) let_go(p, w);
        } else if (lifted) {
            const auto off = static_cast<std::int16_t>(p.u16(0xa)-e.u16(kLast+2));
            if (off<-0xb||off>0xb) {   // too far from the middle: him, and nobody after him
                let_go(p, w);
                return false;
            }
            p.u16(0x1e) = 0xfffe;
            p.i32(0x18) += off<0 ? 0x8000 : -0x8000;
        } else {
            set_state(p, 0xf0, kLifted);
            w.anim(p, 0x138, p.u16(0x190), 0x17, true, 0);
            p.i32(0x34) = 0;
            p.i32(0x18) = 0;
            p.i32(0x1c) = -0x20000;
            p.i32(0x50) = 0;
            set_state(p, 0x100, 0);
        }
        return true;
    });
}
/** in the water the players drift to it. */
template <class W> inline void swim(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i16(0xe)>w.st(kWater).i16(kLevel+2)+8&&p.u64(0xf0)!=0) p.i32(8) += p.i16(0xa)<e.i16(kLast+2) ? 0x20000 : -0x20000;
    });
    pull(e, w);
    if (e.u8(kSpin)!=0) return;
    set_state(e, kPull, 0);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kLifted) let_go(p, w);
    });
}
/** who stands on its top goes along. */
template <class W> inline void carry(Ent e, W& w) {
    if (e.u64(kColumn)==0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.u64(kColumn)==kColStand) return;
        Box b = w.box_at(w.st(kScrewMobile).address(kTopBox));
        const int dx = e.i16(kLast+2)-e.i16(0xa), dy = e.i16(kLast+6)-e.i16(0xe), side = e.u8(0x56);
        const auto px = [](int v) { return static_cast<std::int16_t>(v); };
        b = {px(b.left+dx), px(b.top+dy), px(b.right+dx), px(b.bottom+dy)};
        if ((side & 1)!=0) b = {px(-b.right), b.top, px(-b.left), b.bottom};
        if ((side & 2)!=0) b = {b.left, px(-b.bottom), b.right, px(-b.top)};
        if (w.check(kPlatform, p, e, b)==0) return;
        const Ref<std::int32_t> x = w.stood(p.u16(0x196), 0), y = w.stood(p.u16(0x196), 1);
        if (x!=0) {
            p.i32(8) = x;
            p.i32(0xc) = y;
        } else {
            x = p.i32(8);
            y = p.i32(0xc);
        }
        w.move(p, e.i16(kMovedX+2)*0x10000, e.i16(kMovedY+2)*0x10000, 0);
        if (e.i32(0x1c)<=0) p.i32(0x21c) |= 1;
    });
}
template <class W> inline void column_after(Ent e, W& w) {
    switch (next_state(e, kAfter)) {
        case kColUp: set_state(e, kColumn, kColStand); break;
        case kColDown:
            set_state(e, kColumn, kColClose);
            e.i16(kClosing) = 0xf;
            e.i32(kSpeedX) = 0;
            w.anim(e, kTopSprite, frames(w), 0xa, false, 0);
            set_state(e, kAfter, kColOver);
            break;
        case kColOver: set_state(e, kColumn, 0); break;
        case kWhirlEnd:
            set_state(e, kPlace, 0);
            set_state(e, kColumn, 0);
            break;
        default: break;
    }
}
/** its top moves, until it is 0x50 px above the water or back in it. */
template <class W> inline void column_move(Ent e, W& w) {
    e.i32(kTop) += e.i32(kSpeedX);
    e.i32(kTop+4) += e.i32(kSpeedY);
    w.process(e, kTopSprite);
    const auto above = static_cast<std::int32_t>(e.u32(kBottom)-e.u32(kTop+4));
    if (above<0||(e.i32(kSpeedY)<=0&&high(above)>0x50)) column_after(e, w);
}
template <class W> inline void column(Ent e, W& w) {
    switch (next_state(e, kColumn)) {
        case kColGrow:
            w.process(e, kTopSprite);
            if (e.i32(kTopSprite+8)!=e.u16(kTopSprite+0x16)-1) return;
            set_state(e, kColumn, kColMove);
            e.i32(kSpeedY) = -0x10000;
            set_state(e, kAfter, kColUp);
            break;
        case kColMove: column_move(e, w); break;
        case kColStand:
            w.process(e, kTopSprite);
            if (e.u8(kSpin)!=0) return;
            set_state(e, kColumn, kColMove);
            e.i32(kSpeedY) = 0x8000;
            e.i32(kSpeedX) = e.i32(0x18)>0 ? 0x8000 : -0x8000;
            set_state(e, kAfter, kColDown);
            break;
        case kColClose:
            w.process(e, kTopSprite);
            e.u16(kClosing) -= 1;
            if (e.i16(kClosing)<0) column_after(e, w);
            break;
        default: break;
    }
}
template <class W> inline void whirl(Ent e, W& w) {
    const std::uint64_t callback = next_state(e, kPlace);
    if (callback==kWhirlFall) column_move(e, w);
    if (callback!=kWhirl) return;
    for (int i = 0; i<8; i += 4) {
        e.u32(kLast+i) = e.u32(kTop+i) & 0xffff0000u;
        e.u32(kMovedX+i) = 0u-e.u32(kLast+i);
    }
    column(e, w);
    for (int i = 0; i<8; i += 4) e.i32(kMovedX+i) += e.u32(kTop+i) & 0xffff0000u;
    carry(e, w);
    if (next_state(e, kPull)==kSwim) swim(e, w);
    w.process(e, kColSprite);
    if (e.u8(kBeaten)==0) return;
    e.i32(kSpeedY) = 0x10000;
    set_state(e, kPlace, kWhirlFall);
    set_state(e, kAfter, kWhirlEnd);
}
/** The bubbles' states; false for another's. */
template <class W> inline bool water_state(Ent b, std::uint64_t callback, W& w) {
    if (callback!=kBubbleIn&&callback!=kBubble&&callback!=kBubbleOut) return false;
    const Ent owner = entity_at(b.u64(kWOwner));
    if (callback==kBubble&&owner.u8(kSpin)==0) {
        set_state(b, 0x60, kBubbleOut);
        b.i32(kWTimer) = 0x1f;
        return true;
    }
    b.i32(0x18) += static_cast<std::int16_t>(b.u16(0xa)-owner.u16(0xa))<0 ? 0x8000 : -0x8000;
    b.i32(8) += b.i32(0x18);
    if (callback==kBubble) return true;
    const std::int32_t t = b.i32(kWTimer);   // it blinks in and out
    b.u8(0x5d) = ~t & 1;
    b.i32(kWTimer) -= 1;
    if (b.i32(kWTimer)>=0) return true;
    if (callback==kBubbleOut) {
        w.reset(b);
        return true;
    }
    b.u8(0x5d) = 1;
    set_state(b, 0x60, kBubble);
    return true;
}

template <class W> inline void update(Ent e, W& w) {
    body(e, w);
    if (e.u8(kBeaten)==0) hits(e, w);
    e.u8(kGone) = e.u64(0x60)==kFlee;
    screw_part(e, w);
    if (e.u8(kBeaten)==0) pods(e, w);
    whirl(e, w);
    w.process(e, kFootSprite);
}
template <class W> inline void static_update(W& w) {
    const int sound = w.st(kHCZLargeFan).u16(8);
    if (w.scene_state()==3&&w.sfx_playing(sound)) w.stop(sound);
}

}  // namespace s3k_screw
