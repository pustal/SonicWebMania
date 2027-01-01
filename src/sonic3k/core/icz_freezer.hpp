// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "drill_mobile.hpp"
#include "icz_frost.hpp"

namespace s3k_freezer {

using namespace s3k_icz;

// The entity. A pair of values is x and y.
constexpr int kType = 0x60, kState = 0x68, kShown = 0x78, kStart = 0x98, kBox = 0xa0, kHits = 0xa8, kPinch = 0xaa, kTimer = 0xac, kTurn = 0xae,
              kArmTimer = 0xb0, kArm = 0xb4, kGain = 0xbc, kSpeed = 0xc0, kMost = 0xc4, kWay = 0xc8, kTurns = 0xcc, kLink = 0xd0, kEgg = 0xd4,
              kBeaten = 0xd8, kGone = 0xd9;
constexpr int kArmUp = 0x50;       // of the boss: the arm goes up, else down
constexpr int kArmMoves = 0x14;    // of the boss: 1 while the arm goes up: the joint is drawn elsewhere
constexpr int kTurned = 0x30;      // of the frost: it goes to the side its maker looks to
// The static.
constexpr int kSprites = 4, kSfxHit = 6, kSfxBlow = 8, kSfxFreeze = 0xa, kFlash = 0xc, kPattern = 0x184, kStatic = 0x198;
constexpr int kMachine = 0, kFrost = 1;
constexpr std::uint64_t kWaits = 0x2488a0, kBegins = 0x248170, kLetsOut = 0x248a90, kRoams = 0x248b20, kLower = 0x248e20, kRoamsLower = 0x248ca0,
                        kDestroyed = 0x248230, kFreezes = 0x248530, kFollows = 0x248100;
constexpr std::uint64_t kFreezerActEnd = 0x228500, kPlayerGround = 0x1ea160;
constexpr std::int32_t kArmMost = 0x430000, kJoint = 0x250000;

/** The clouds of one blow: where each is, its animation and when it comes. */
struct Blow {
    int count, places, animations, times, way;
};
enum BlowKind : int { kDownwards, kSideways, kDownwardsTurned, kAhead };
constexpr int kByPattern = -1;
constexpr Blow kBlows[4] = {{0x10, 0x14, 0x4c, 0x5c, 0x78}, {0x7c, 0x80, 0xb0, 0xbc, 0xd4}, {0xd8, 0xdc, 0x114, 0x124, 0x140}, {0x144, 0x148, 0x168, 0x170, 0x180}};

inline void freezer_static_load(Static st) {
    std::memset(st.p, 0, kStatic);
    st.i32(kSprites) = -1;
    st.i32(kSfxBlow) = -1;
    constexpr int count[4] = {7, 6, 7, 4};
    constexpr std::int8_t places[4][7][2] = {{{-28, 4}, {-36, 8}, {-52, 12}, {-64, 4}, {-72, 4}, {-64, 20}, {-80, 20}},
                                             {{-4, 40}, {-4, 52}, {-8, 60}, {-16, 64}, {0, 60}, {8, 64}, {}},
                                             {{28, 4}, {36, 8}, {52, 12}, {64, 4}, {72, 4}, {64, 20}, {80, 20}},
                                             {{32, 2}, {40, -2}, {44, 6}, {48, 2}, {}, {}, {}}};
    constexpr std::uint8_t animations[4][7] = {{5, 5, 5, 6, 6, 6, 6}, {5, 5, 6, 6, 6, 6, 0}, {5, 5, 5, 6, 6, 6, 6}, {4, 4, 4, 4, 0, 0, 0}};
    for (int k = 0; k<4; ++k) {
        const Blow& b = kBlows[k];
        st.u8(b.count) = static_cast<std::uint8_t>(count[k]);
        st.u8(b.way) = k==kDownwardsTurned;
        for (int i = 0; i<count[k]; ++i) {
            for (int a = 0; a<2; ++a) st.i32(b.places+8*i+4*a) = places[k][i][a]*0x10000;
            st.u16(b.animations+2*i) = animations[k][i];
            st.i32(b.times+4*i) = i==0 ? 1 : 3*i;
        }
    }
    constexpr std::uint8_t pattern[17] = {16, 0, 1, 2, 1, 0, 1, 2, 1, 0, 1, 0, 1, 2, 1, 1, 2};   // their number, and how it blows in turn
    std::memcpy(st.p+kPattern, pattern, sizeof(pattern));
}
template <class W> inline void freezer_stage_load(W& w) {
    const Static st = w.st(kFreezerMobile);
    st.u16(kSprites) = w.sprites("FreezerMobile.bin");
    st.u16(kSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kSfxBlow) = w.sfx("3K_ICZ/FrostBlower.wav");
    st.u16(kSfxFreeze) = w.sfx("3K_ICZ/Freeze.wav");
    st.i32(kFlash) = 0;
    w.badnik_class(kFreezerMobile, 0, 0, 1);
}
/** Hit, its colours are the bright ones in every second frame. */
template <class W> inline void freezer_static_update(W& w) {
    const int bank = (w.st(kFreezerMobile).i32(kFlash) & 1)!=0 ? 5 : 4;
    for (int i = 0xe0; i<0xf0; ++i) w.palette(0, i, w.palette_entry(bank, i));
}
template <class W> inline void freezer_create(Ent e, std::int64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kType) = static_cast<std::uint8_t>(data);
    const bool frost = e.u8(kType)!=kMachine;
    e.u8(0x54) = frost ? 2 : 4;
    e.u8(0x5d) = !frost;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5b) = 1;
    keep_place(e, kStart);
    w.anim(e, kShown, w.st(kFreezerMobile).u16(kSprites), frost ? 4 : 0, true, 0);
    if (!frost) {
        e.i16(kHits) = 8;
        e.i16(kPinch) = 2;
        const Box b = w.hitbox(e, kShown);
        std::memcpy(e.at(kBox), &b, sizeof(b));
    }
    set_state(e, kState, frost ? kFreezes : kWaits);
}

// ---------------------------------------------------------------- what the boss does
/** it blows one of its four ways, or with kByPattern the next one of its pattern. Down it blows only with its platform,
 * which it has as long as it does. */
template <class W> inline void freezer_blow(Ent e, int which, W& w) {
    const Static st = w.st(kFreezerMobile);
    const int kind = which>=0 ? which : st.u8(kPattern+1+e.i16(kTurn));
    const Blow& b = kBlows[kind];
    const int count = st.u8(b.count), sprites = st.u16(kSprites);
    const Ent platform = w.entity(e.u16(kLink));
    const bool looks = e.u8(0x56)!=0;
    for (int i = 0; i<count; ++i) {
        std::int32_t x = st.i32(b.places+8*i), y = st.i32(b.places+8*i+4);
        int way = e.u8(0x56);
        if (kind==kDownwards||kind==kDownwardsTurned) {   // from the platform's underside
            const int top = w.hitbox(platform, 0xd0, 1).top;
            y = low32(std::int64_t{y}+(w.frame_height(platform, 0xd0, sprites)/2+(top<0 ? -top : top)/2)*0x10000+e.i32(kArm+4));
            way = st.u8(b.way)+(i>count/2 ? 2 : 0);
        } else if (kind==kSideways) {
            if (!looks) x = -x;
            way = (i>count/2)==looks;
        }
        const Ent f = w.create(kFreezerMobile, kFrost, 0, 0);
        f.i32(0x44) = 1;
        f.i32(kLink) = w.slot(e);
        w.anim(f, kShown, sprites, st.u16(b.animations+2*i), true, 0);
        const Box box = w.hitbox(f, kShown);
        std::memcpy(f.at(kBox), &box, sizeof(box));
        f.i16(kTimer) = static_cast<std::int16_t>(st.i32(b.times+4*i));
        f.i32(kArm) = x;
        f.i32(kArm+4) = y;
        f.u8(0x56) = static_cast<std::uint8_t>(way);
        f.i32(kTurned) = kind==kAhead;
        f.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    }
    if (which<0) {
        e.i16(kTurn) += 1;
        if (e.i16(kTurn)>st.u8(kPattern)) e.i16(kTurn) = 0;   // one too far, where it blows down once more
    }
    if (kind!=kAhead) w.play(st.u16(kSfxBlow));
}
inline void freezer_hover(Ent e) {
    const bool down = e.i32(kWay)!=0;
    const std::int64_t gain = down ? static_cast<std::int64_t>(e.i32(kGain)) : -static_cast<std::int64_t>(e.i32(kGain));
    e.i32(kSpeed) += gain;
    if (down ? e.i32(kSpeed)>=e.i32(kMost) : e.i32(kSpeed)<=-e.i32(kMost)) {
        e.i32(kWay) = !down;
        e.i32(kSpeed) -= gain;
        e.u8(kTurns) += 1;
    }
    e.i32(0x1c) = static_cast<std::int32_t>(e.i32(kSpeed));
}
inline void freezer_hover_begins(Ent e) {
    e.i32(kSpeed) = e.i32(kMost) = 0xc000;
    e.i32(kGain) = 0x1000;
    e.i32(kWay) = 1;
    e.u8(kTurns) = 0;
}
/** the arm a pixel further; true at its end. */
inline bool freezer_arm(Ent e, bool up) {
    e.i16(kArm+6) += up ? -1 : 1;
    e.i32(kArmMoves) = up;
    const std::int32_t at = e.i32(kArm+4);
    if (up ? at>=0 : at<kArmMost) return false;
    e.i32(kArm+4) = up ? 0 : kArmMost;
    return true;
}
/** To the left and right, 0x40 px from the edges. */
template <class W> inline void freezer_roam(Ent e, W& w) {
    const bool right = e.u8(0x56)!=0;
    e.i32(8) += right ? 0x8000 : -0x8000;
    const std::int32_t edge = (right ? w.screen(8)-0x40+w.screen(0) : w.screen(0)+0x40)*0x10000;
    if (right ? e.i32(8)>=edge : e.i32(8)<=edge) {
        e.i32(8) = edge;
        e.u8(0x56) = !right;
    }
    freezer_hover(e);
    e.i16(kTimer) += 1;
}
/** Two hits left: it blows ahead all the time, and now and then to both sides. */
template <class W> inline void freezer_blows_low(Ent e, W& w) {
    if (w.zone().i32(0x14c)%24==0) freezer_blow(e, kAhead, w);
    if (e.i16(kTimer)<0x40) return;
    freezer_blow(e, kSideways, w);
    e.i16(kTimer) = 0;
}
/** Down by half a pixel to @p above over the screen's bottom; true once there. */
template <class W> inline bool freezer_sinks(Ent e, int above, W& w) {
    e.i32(0xc) += 0x8000;
    const std::int32_t line = (w.screen(0xc)-above+w.screen(4))*0x10000;
    if (e.i32(0xc)<line) return false;
    e.i32(0xc) = line;
    return true;
}
/** A piece of the wreck. */
template <class W> inline Ent freezer_piece(Ent e, std::int32_t x, std::int32_t y, int animation, int frame, int way, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    w.anim(d, s3k_fragments::kSprite, w.st(kFreezerMobile).u16(kSprites), animation, true, frame);
    d.i32(s3k_fragments::kGravity) = kGravity;
    d.i32(s3k_fragments::kBlink) = 1;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    s3k_drill::throw_piece(d, way, w);
    return d;
}
/** The platform breaks off its arm. */
template <class W> inline void freezer_breaks(Ent e, W& w) {
    e.i32(0x1c) = 0;
    set_state(e, kState, kLower);
    for (int i = 0; i<2; ++i) {
        std::int32_t down = e.i32(kArm+4);
        if (i==0) down = std::min(down, kJoint);
        const Ent d = freezer_piece(e, low32(std::int64_t{e.i32(kArm)}+e.i32(8)), low32(std::int64_t{down}+e.i32(0xc)), i+2, 0, i, w);
        d.i32(s3k_fragments::kAnimating) = 0;
        d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+6);
        const std::int64_t vx = d.i32(0x18);
        d.i32(0x18) = low32(vx*(e.u8(0x56)==0 ? -2 : 2));
        d.i32(0x1c) = low32(std::int64_t{d.i32(0x1c)}*(i+1));
        if (e.i32(kLink)!=0) w.reset(w.entity(e.i32(kLink)));
    }
}
template <class W> inline void freezer_beaten(Ent e, W& w) {
    w.st(kFreezerMobile).i32(kFlash) = 0;
    e.i16(kTimer) = 0;
    e.u64(0x18) = 0;
    e.u8(kBeaten) = 1;
    set_state(e, kState, kDestroyed);
    w.stop_clock();
    w.give_score(w.entity(0), 1000);
    const Ent d = freezer_piece(e, e.i32(8), e.i32(0xc), 1, 1, 0, w);
    d.i32(s3k_fragments::kAnimating) = 0;
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+6);
    d.i32(0x18) = low32(std::int64_t{d.i32(0x18)}*-2);
    d.i32(0x1c) = low32(std::int64_t{d.i32(0x1c)}*2);
    w.each(kIceHazard, false, [&](Ent h) {   // no more snow
        if (h.u8(0x60)==3) w.reset(h);
    });
}
template <class W> inline void freezer_collide(Ent e, W& w) {
    if (e.i16(kHits)<=0) return;
    const Static st = w.st(kFreezerMobile);
    const auto flash = st.i32(kFlash);
    if (flash>0) flash -= 1;
    w.each(kPlayer, false, [&](Ent p) {
        if (flash>0||w.check(kBadnikTouch, p, e, w.box_at(e.address(kBox)))==0||!w.boss_hit(p, e)) return;
        flash = 0x20;
        e.i16(kHits) -= 1;
        if (w.scene(kSceneOneHit)!=0) e.i16(kHits) = 0;
        if (e.i16(kHits)==e.i16(kPinch)) freezer_breaks(e, w);
        if (e.i16(kHits)>0) w.play(st.u16(kSfxHit));
        else freezer_beaten(e, w);
    });
}

// ---------------------------------------------------------------- its states
template <class W> inline void freezer_waits(Ent e, W& w) {
    e.u8(0x5d) = 0;
    e.u8(0x54) = 2;
    const int track = w.music().i32(0x24c);
    if ((track!=3&&track!=4)||w.screen(0)+w.screen(8)<w.zone().i32(0x160)) return;
    e.i16(0xa) += w.screen(8)-0x140;
    const Ent egg = w.create(kEggMobile, 0, e.i32(8), e.i32(0xc));
    egg.u64(0xd8) = e.address();
    egg.u64(0xe0) = e.address(kBeaten);
    egg.u64(0xe8) = e.address(kGone);
    egg.u64(0x138) = w.st(kFreezerMobile).address(kFlash);
    egg.u64(0xf8) = 0;
    egg.i32(0x44) = 1;
    egg.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    e.i32(kEgg) = w.slot(egg);
    e.u64(0x18) = 0;
    e.u8(0x5d) = 1;
    freezer_hover_begins(e);
    set_state(e, kState, kBegins);
    const Ent platform = w.create(kPlatformClass, 0, e.i32(8), e.i32(0xc));
    platform.i32(0x44) = 1;
    e.i32(kLink) = w.slot(platform);
    platform.u16(0x9e) = static_cast<std::uint16_t>(w.slot(e));
    w.anim(platform, 0xd0, w.st(kFreezerMobile).u16(kSprites), 3, true, 0);
    platform.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    platform.i32(0x80) = 0x13;
    platform.u8(0x95) = 6;
    set_state(platform, 0x60, kFollows);
    set_state(platform, 0x70, 0x1a8eb0);   // solid, and its underside hurts
}
/** of the Platform. */
template <class W> inline void freezer_platform_follows(Ent platform, W& w) {
    const Ent e = w.entity(platform.u16(0x9e));
    for (int k : {0, 4}) {
        platform.i32(0xa8+k) = low32(std::int64_t{e.i32(8+k)}+e.i32(kArm+k));
        platform.i32(0x18+k) = static_cast<std::int32_t>(e.i32(0x18+k));
    }
}
/** it lies still for a second, bursts, and once Eggman has fled the act is over. */
template <class W> inline void freezer_destroyed(Ent e, W& w) {
    const Ent egg = w.entity(e.u16(kEgg));
    const Static st = w.st(kFreezerMobile);
    st.i32(kFlash) = 0;
    if (e.u8(kType)!=kMachine) return;
    const int was = e.i16(kTimer);
    e.i16(kTimer) += 1;
    if (was==0x40) {
        constexpr float speed = 0.0175f;
        if (w.scene(kSceneMode3510)==2) w.music_fade(speed);
        else w.music_transition(0, speed);
        w.anim(egg, 0x78, w.st(kEggMobile).u16(4), 0, true, 0);
        e.u8(kGone) = 1;
        w.anim(e, kShown, st.u16(kSprites), 7, true, 0);
        for (int i = w.frame_count(e, kShown); i>=0; --i) freezer_piece(e, e.i32(8), e.i32(0xc), 7, i, i+0xd, w);
        e.u8(0x5d) = 0;
        return;
    }
    if (e.i16(kTimer)<=0x40||egg.i16(0xa)<=w.screen(8)+0x20+w.screen(0)) return;
    if (w.second_act()) {
        w.zone().i32(0x18) = 1;
        set_state(w.zone(), 8, kFreezerActEnd);
    }
    w.each(kBoundsMarker, false, [](Ent m) { m.i32(0xa4) = 2; });
    w.each(kBoundsMarker, false, [&](Ent m) {
        const int parameter = m.i32(0x1a0);
        if (parameter==5) {   // the way to the Capsule
            m.i32(0x20) = low32(std::int64_t{m.i32(0x20)}*8);
            w.open_lock(m, 1);
        } else if (parameter==6) {
            m.i32(0xb0) = 0;
        }
    });
    e.u8(0x54) = 0;
}
/** a cloud waits for its turn, and freezes while it is there. */
template <class W> inline void freezer_frost(Ent e, W& w) {
    if (e.i16(kTimer)>0) {
        e.i16(kTimer) -= 1;
        if (e.i16(kTimer)!=0) return;
        e.u8(0x5d) = 1;
    }
    const Ent from = w.entity(e.u16(kLink));
    std::int64_t x = e.i32(kArm);
    if (e.i32(kTurned)!=0) {
        e.u8(0x56) = static_cast<std::uint8_t>(from.u8(0x56));
        if (e.u8(0x56)!=0) x = -x;
    }
    e.i32(8) = low32(from.i32(8)+x);
    e.i32(0xc) = low32(std::int64_t{from.i32(0xc)}+e.i32(kArm+4));
    const Box b = w.box_at(e.address(kBox));
    w.each(kPlayer, false, [&](Ent p) {
        if (w.frame_id(e, kShown)!=0x30||p.i32(0x1c4)!=0||p.i32(0x1cc)!=0) return;
        const std::uint64_t state = p.u64(0xf0);
        if (state==kPlayerFrozen||state==s3k_cnz::kDying||state==s3k_cnz::kHurt||w.check(kTouch, p, e, b)==0) return;
        if (p.i32(0xd0)<-1&&p.i32(0x20c)==0) w.hit(p, e);
        else frost_freeze(p, w.st(kFreezerMobile).u16(kSfxFreeze), w);
    });
    w.process(e, kShown);
    if (e.i32(kShown+8)==w.frame_count(e, kShown)-1) w.reset(e);
}
template <class W> inline void freezer_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kWaits: freezer_waits(e, w); break;
        case kBegins: {
            if (!freezer_sinks(e, 0xb6, w)) break;
            set_state(e, kState, kLetsOut);
            e.i16(kTimer) = 0;
            freezer_hover_begins(e);
            const Ent egg = w.entity(e.u16(kEgg));   // Eggman laughs
            w.anim(egg, 0xb8, w.st(kEggMobile).u16((w.scene(kScenePlayers) & 0xff)==4 ? 8 : 6), 9, true, 0);
            egg.u8(0x140) = 1;
            break;
        }
        case kLetsOut: {
            const int was = e.i16(kTimer);
            e.i16(kTimer) += 1;
            if (was>=0x38&&freezer_arm(e, false)) {
                set_state(e, kState, kRoams);
                e.i16(kTimer) = 0;
                e.i16(kArmTimer) = 0;
                e.u64(0x10) = 0;
            }
            freezer_hover(e);
            break;
        }
        case kRoams:
            freezer_roam(e, w);
            if (e.i16(kTimer)>=0x40) {
                freezer_blow(e, kByPattern, w);
                e.i16(kTimer) = 0;
            }
            if ((w.scene(kScenePlayers) & 0xff)!=4) break;   // for Knuckles alone the arm goes up and down
            e.i16(kArmTimer) += 1;
            if (e.i16(kArmTimer)<0x40||!freezer_arm(e, e.i32(kArmUp)==0)) break;
            e.i16(kArmTimer) = 0;
            e.i32(kArmUp) = e.i32(kArmUp)==0;
            break;
        case kLower:
            e.i16(kTimer) += 1;
            freezer_blows_low(e, w);
            if (!freezer_sinks(e, 0x76, w)) break;
            freezer_hover_begins(e);
            set_state(e, kState, kRoamsLower);
            break;
        case kRoamsLower:
            freezer_roam(e, w);
            freezer_blows_low(e, w);
            break;
        case kDestroyed: freezer_destroyed(e, w); break;
        case kFreezes: freezer_frost(e, w); break;
        default: break;
    }
}
template <class W> inline void freezer_update(Ent e, W& w) {
    freezer_state(e, next_state(e, kState), w);
    for (int k : {0, 4}) e.i32(8+k) += e.i32(0x18+k);
    const std::uint64_t state = e.u64(kState);
    if (state!=kDestroyed&&state!=kWaits&&e.u8(0x5d)==1) freezer_collide(e, w);
}
template <class W> inline void freezer_draw(Ent e, W& w) {
    if (e.u8(kType)==kFrost) {
        w.draw(e, kShown);
        return;
    }
    const int sprites = w.st(kFreezerMobile).u16(kSprites);
    const bool pinch = e.i16(kHits)<=e.i16(kPinch);
    if (!pinch) {   // the joint of its arm
        std::int32_t y = e.i32(kArm+4);
        y = e.i32(kArmMoves)==0 ? std::min(y, kJoint) : std::max(low32(std::int64_t{y}-0x1d0000), 0);
        w.draw_new(sprites, 2, 0, low32(std::int64_t{e.i32(kArm)}+e.i32(8)), low32(std::int64_t{y}+e.i32(0xc)));
    }
    w.draw(e, kShown);
    if (e.u8(kBeaten)==0) w.draw_new(sprites, 1, pinch, e.i32(8), e.i32(0xc));
}

/** behind the results the way is free to the right and down to the stage's ground, for the walk into the next zone. */
template <class W> inline void freezer_act_end(W& w) {
    w.music_play(0, true);
    w.each(kPlayer, false, [&](Ent p) {
        w.restore_input(p);
        set_state(p, 0xf0, kPlayerGround);
    });
    w.each(kBoundsMarker, false, [&](Ent m) {
        if (m.i32(0x1a0)==6) {
            m.i32(0x20) = low32(std::int64_t{m.i32(0x20)}*8);
            w.open_lock(m, 1);
        }
        m.i32(0xb0) = 0;
        w.reset(m);
    });
    const auto zone = w.zone();
    for (int i = 0; i<w.player_count(); ++i) {
        const int ground = w.layer_height(w.ground_layer())*16;
        zone.i32(0x180+4*i) = ground;
        zone.i32(0x1c0+4*i) = low32(std::int64_t{ground}*0x10000);
        zone.i32(0x210+4*i) = 1;
    }
}

}  // namespace s3k_freezer
