// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "icz_ice.hpp"

namespace s3k_icz {

// --- IceHazard ---
constexpr int kHazardSprites = 4, kHazardBreaks = 6, kHazardPieces = 8, kHazardDrift = 0x158, kHazardHalf = 0x200, kHazardWhole = 0x238, kHazardStatic = 0x2a8;
constexpr int kHazardType = 0x60, kHazardFrame = 0x64, kHazardWay = 0x68, kHazardState = 0x70, kHazardShown = 0x80, kHazardBox = 0xa0, kHazardStart = 0xa8;
constexpr std::uint64_t kHazardWaits = 0x226420, kHazardSpikes = 0x226b70, kHazardBursts = 0x226c90, kHazardPushes = 0x226d20, kHazardSnow = 0x226500,
                        kHazardSnows = 0x226660, kHazardFlake = 0x226af0;
constexpr int kSnowTime = 7, kDriftSpeed = 6;

// --- Stalactite ---
constexpr int kStalactiteSprites = 4, kStalactiteBreaks = 6, kStalactitePieces = 8, kStalactiteStatic = 0x158;
constexpr int kDropState = 0x60, kDropShown = 0x70, kDropStart = 0x90, kDropBox = 0x98, kDropRange = 0xa0, kDropRangeAt = 0xa8, kDropRangeSize = 0xb0,
              kDropGround = 0xb8, kDropAgain = 0xbc, kDropNoGround = 0xc0, kDropNoShield = 0xc4, kDropDelay = 0xc8, kDropAnimation = 0xcc, kDropWay = 0xce,
              kDropTimer = 0xd0;
constexpr std::uint64_t kDropHangs = 0x3aad70, kDropFalls = 0x3aa970, kDropStuck = 0x3aacd0, kDropThrown = 0x3aa8f0;
constexpr int kDropGravity = 0x3000, kHammerSound = 0x125e, kHammerTime = 0x1e;

// --- FrostBlower ---
constexpr int kFrostSprites = 4, kFrostBlows = 6, kFrostFreezes = 8, kFrostSteps = 0xc, kFrostStatic = 0x13c;
constexpr int kFrostRange = 0x60, kFrostTime = 0x68, kFrostWait = 0x6c, kFrostState = 0x70, kFrostShown = 0x80, kFrostBox = 0xa0, kFrostKind = 0xa8,
              kFrostTimer = 0xaa, kFrostNext = 0xac, kFrostLink = 0xae;
constexpr std::uint64_t kFrostStill = 0x222920, kFrostStarts = 0x2225b0, kFrostPauses = 0x2226f0, kFrostCloud = 0x2227b0;
constexpr int kFrostFirst = 0x28, kFrostLast = 0x10, kFrostReach = 0x52, kCloudSteps = 0x12, kCloudTime = 3;

/** The lump of ice and spikes that falls apart: as the blocks of a wall do. */
template <class W> inline Ent hazard_burst(Ent e, Cls c, int table, W& w) {
    const Ent d = burst(w.st(c).address(table), 12, e.i32(8), e.i32(0xc), kGravity, 0, 0, 2, 3, w);
    d.i32(s3k_fragments::kDelay) = 0;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
    return d;
}

/** The pieces both of them burst into: where those of the wall are, other pictures. */
inline void hazard_pieces(Static st, int at) {
    pieces(st, at, kWallPieces, 0x10000);
    for (int i = 0; i<12; ++i) st.i32(at+s3k_fragments::kFragmentSize*i) = i<6 ? 3 : 1;
}

// ---------------------------------------------------------------- IceHazard
inline void hazard_static_load(Static st) {
    std::memset(st.p, 0, kHazardStatic);
    st.i32(kHazardSprites) = -1;
    hazard_pieces(st, kHazardPieces);
    // The snow: places in pixels, speeds in the low 16 bits only.
    constexpr Piece drift[6] = {{4, -8, -8, 0xfd00, 0xfe00}, {4, 8, -8, 0xfc00, 0xfd00}, {4, -24, 0, 0xfc00, 0xfd80},
                                {4, -8, 0, 0xfd80, 0xfe00}, {4, 8, 0, 0xfe00, 0xfe80}, {4, 24, 0, 0xfe00, 0xff00}};
    constexpr Piece half[2] = {{4, 0, -8, 0xfd00, 0xfe00}, {4, 0, 8, 0xfc00, 0xfd00}};
    constexpr Piece whole[4] = {{4, -8, -8, 0xfd00, 0xfe00}, {4, 0, 8, 0xfc00, 0xfd00}, {4, 8, -8, 0xfc00, 0xfd80}, {4, 8, 8, 0xfd80, 0xfe00}};
    pieces(st, kHazardDrift, drift, 1);
    pieces(st, kHazardHalf, half, 1);
    pieces(st, kHazardWhole, whole, 1);
}
template <class W> inline void hazard_stage_load(W& w) {
    const Static st = w.st(kIceHazard);
    st.u16(kHazardSprites) = w.sprites("IceHazard.bin");
    st.u16(kHazardBreaks) = w.sfx("3K_ICZ/Freeze.wav");
}
template <class W> inline void hazard_create(Ent e, std::int64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.i8(kHazardType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = e.i8(kHazardType)==4 ? 2 : 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = e.i8(kHazardType)==3 ? 0x100000 : 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5b) = 1;
    keep_place(e, kHazardStart);
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kHazardWay));
    set_state(e, kHazardState, kHazardWaits);
    w.anim(e, kHazardShown, w.st(kIceHazard).u16(kHazardSprites), e.i8(kHazardType), true, e.i32(kHazardFrame));
    const Box b = w.hitbox(e, kHazardShown, 0);
    std::memcpy(e.at(kHazardBox), &b, sizeof(b));
}
/** What it is, by its type: spikes, a drift to either side, a drift on the ground, the source of the snow, a flake. */
template <class W> inline void hazard_waits(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    switch (e.i8(kHazardType)) {
        case 0:
            if (e.i32(kHazardShown+8)==2) e.u8(0x5d) = 0;
            set_state(e, kHazardState, kHazardSpikes);
            break;
        case 1:
            e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x261));
            set_state(e, kHazardState, kHazardPushes);
            break;
        case 2:
            e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260)+2);
            set_state(e, kHazardState, kHazardSnow);
            break;
        case 3:
            e.u8(0x5d) = 0;
            e.u8(0x54) = 2;
            set_state(e, kHazardState, kHazardSnows);
            break;
        case 4:
            e.u8(0x54) = 2;
            e.u8(0x5c) = 2;
            set_state(e, kHazardState, kHazardFlake);
            break;
        default: break;
    }
}
/** The third frame is unseen and hurts from above only; the second breaks when it hurts. */
template <class W> inline void hazard_spikes(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const Box b = w.box_at(e.address(kHazardBox));
        const int frame = e.i32(kHazardShown+8);
        if (frame==2) {
            if (w.check(kSolid, p, e, b)==4&&p.i32(0x50)==0) w.hit(p, e);
            return;
        }
        if (w.check(kBadnikTouch, p, e, b)==0) return;
        w.hit(p, e);
        if (frame!=1) return;
        set_state(e, kHazardState, kHazardBursts);
        w.play(w.st(kIceHazard).u16(kHazardBreaks));
    });
}
/** The snow of a drift flies the way the player goes. */
template <class W> inline void drift_burst(Ent e, Ent p, int table, int count, W& w) {
    const Ent d = burst(w.st(kIceHazard).address(table), count, e.i32(8), e.i32(0xc), kRiseGravity, 1, 2, 0, 0, w);
    d.i32(s3k_fragments::kDelay) = 1;
    d.i32(s3k_fragments::kStep) = 2;
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    d.u8(0x56) = static_cast<std::uint8_t>(p.u8(0x56));
}
template <class W> inline void hazard_pushes(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(e.address(kHazardBox)))==0) return true;
        const int way = e.u8(0x56)==1||e.u8(0x56)==3 ? -1 : 1;
        p.i32(0x18) = p.i32(0x34) = way*0x80000;
        if (p.u16(0x196)!=0) return true;
        if (w.has(kICZSetup)) {
            const bool half = e.i32(kHazardShown+8)!=0;
            drift_burst(e, p, half ? kHazardHalf : kHazardWhole, half ? 2 : 4, w);
        }
        w.reset(e);
        return false;
    });
}
/** Snow on the ground: who is slow becomes slower, who is fast or jumps scatters it. */
template <class W> inline void hazard_snow(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x50)==0||w.check(kTouch, p, e, w.box_at(e.address(kHazardBox)))==0) return true;
        const int speed = p.i16(0x36);
        if ((speed<0 ? -speed : speed)<kDriftSpeed&&p.u16(0x144)!=0x14) {
            p.i32(0x34) = p.i32(0x34)/2;
            return true;
        }
        drift_burst(e, p, kHazardDrift, 6, w);
        w.reset(e);
        return false;
    });
}
template <class W> inline void hazard_state(Ent e, std::uint64_t state, W& w);
/** Every seventh frame a flake, and one a screen to either side of it, right of and above the source. */
template <class W> inline void hazard_snows(Ent e, W& w) {
    if (w.zone().i32(0x14c)%kSnowTime!=0) return;
    if (e.u8(kHazardWay)!=0&&w.screen_place(0, 0)<e.i16(kHazardStart+2)) return;
    const auto word = [](std::int64_t v) { return static_cast<std::int16_t>(static_cast<std::uint16_t>(v)); };
    const auto pixels = [](std::int16_t v) { return static_cast<std::int32_t>(v)*0x10000; };
    const int ground = w.zone().u16(0x244), width = w.screen_size(0, 0);
    std::int16_t x = word(w.layer_width(ground)*16+width), y = word(w.layer_height(ground)*16+w.screen_size(0, 1));
    int screen = 0;
    w.each(kPlayer, false, [&](Ent p) {   // the leftmost and topmost of the players' screens
        if (p.u64(0x130)!=0) {
            if (w.screen_place(screen, 1)<y) y = word(w.screen_place(screen, 1));
            if (w.screen_place(screen, 0)<x) x = word(w.screen_place(screen, 0));
        }
        ++screen;
    });
    x = word(x+w.rand_zone(-3, 4));
    y = word(y+w.rand_zone(-6, 1)-8);
    const Ent n = w.create(kIceHazard, 4, pixels(x), pixels(y));
    n.i32(0x44) = 1;
    std::int32_t off = w.rand_zone(0, 0x1ff);
    if (off>width) off *= 4;
    const int height = n.i16(kHazardStart+6)-4;   // it also says what the flake is
    n.i16(0xe) = word(height);
    n.i16(0xa) = word(n.i16(kHazardStart+2)+off);
    n.i32(kHazardShown+8) = height & 3;
    if ((height & 1)==0) n.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    n.i32(0x18) = ((height & 0x3c)-0x20)*0x100;
    n.i16(0x1e) = 1;
    if (w.rand_zone(0, 2)!=0) n.i32(0x18) = -n.i32(0x18);
    const auto gone = [&](Ent o) { return o.i32(8)<e.i32(kHazardStart); };
    if (gone(n)||n.i32(0xc)>e.i32(kHazardStart+4)) {
        w.reset(n);
        return;
    }
    for (int side : {1, -1}) {
        const Ent o = w.create(kIceHazard, 4, pixels(word(x+side*width)), pixels(y));
        o.i32(0x44) = 0;
        for (int at : {8, 0xc, 0x18, 0x1c, kHazardShown+8}) o.i32(at) = static_cast<std::int32_t>(n.i32(at));
        o.u8(0x57) = static_cast<std::uint8_t>(n.u8(0x57));
        o.i16(0xa) = word(o.i16(0xa)+side*width);
        if (gone(o)) w.reset(o);
        hazard_state(o, next_state(o, kHazardState), w);
        if (side==1&&gone(o)) w.reset(o);
    }
}
template <class W> inline void hazard_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kHazardWaits: hazard_waits(e, w); break;
        case kHazardSpikes: hazard_spikes(e, w); break;
        case kHazardBursts:
            hazard_burst(e, kIceHazard, kHazardPieces, w);
            w.reset(e);
            break;
        case kHazardPushes: hazard_pushes(e, w); break;
        case kHazardSnow: hazard_snow(e, w); break;
        case kHazardSnows: hazard_snows(e, w); break;
        case kHazardFlake:
            e.i32(8) += e.i32(0x18);
            e.i32(0xc) += e.i32(0x1c);
            e.i32(0x2c) = (w.zone().i32(0x14c) & 1)*0x80+0x40;
            if (!w.start_on_screen(e, 8)) w.reset(e);
            break;
        default: break;
    }
}
template <class W> inline void hazard_update(Ent e, W& w) { hazard_state(e, next_state(e, kHazardState), w); }

// ---------------------------------------------------------------- Stalactite
inline void stalactite_static_load(Static st) {
    std::memset(st.p, 0, kStalactiteStatic);
    st.i32(kStalactiteSprites) = -1;
    hazard_pieces(st, kStalactitePieces);
}
template <class W> inline void stalactite_stage_load(W& w) {
    const Static st = w.st(kStalactite);
    st.u16(kStalactiteSprites) = w.sprites("Stalactite.bin");
    st.u16(kStalactiteBreaks) = w.sfx(w.is_folder("3K_LRZ1")||w.is_folder("3K_LRZ2") ? "Stage/Shoot.wav" : "Stage/Impact3.wav");
}
/** @p state: the one to begin with, or 0. */
template <class W> inline void stalactite_create(Ent e, std::uint64_t state, W& w) {
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x5b) = 1;
    if (!w.in_game()) return;
    keep_place(e, kDropStart);
    w.anim(e, kDropShown, w.st(kStalactite).u16(kStalactiteSprites), e.u16(kDropAnimation), true, 0);
    const Box b = w.hitbox(e, kDropShown, 0);
    const Box range{static_cast<std::int16_t>(e.i16(kDropRangeAt+2)), static_cast<std::int16_t>(e.i16(kDropRangeAt+6)),
                    static_cast<std::int16_t>(e.i16(kDropRangeSize+2)), static_cast<std::int16_t>(e.i16(kDropRangeSize+6))};
    std::memcpy(e.at(kDropBox), &b, sizeof(b));
    std::memcpy(e.at(kDropRange), &range, sizeof(range));
    set_state(e, kDropState, state!=0 ? state : kDropHangs);
    e.i32(kDropTimer) = static_cast<std::int32_t>(e.i32(kDropDelay));
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kDropWay));
}
/** Amy swinging her hammer: it does not hurt her. The angle from it to her, or -1. */
template <class W> inline int amy_angle(Ent e, Ent p, W& w) {
    const int animation = p.u16(0x144);
    if (p.i32(0x1a8)!=16||(animation!=4&&animation!=0xf&&animation!=0x14&&animation!=0x46)||e.i32(kDropNoShield)!=0) return -1;
    if (p.i32(0x368)==0) {
        w.play(w.player_sfx(kHammerSound));
        p.i32(0x368) = kHammerTime;
    }
    return w.atan2(low32(static_cast<std::int64_t>(p.i32(8))-e.i32(8)), low32(static_cast<std::int64_t>(p.i32(0xc))-e.i32(0xc)));
}
template <class W> inline void drop_hangs(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int hurts = e.u8(kDropWay)<2 ? 4 : 1;   // its tip
        if (e.i32(kDropRangeSize+4)==0&&w.check(kSolid, p, e, w.box_at(e.address(kDropBox)))==hurts) {
            const int angle = amy_angle(e, p, w);
            if (angle<0) {
                w.hit(p, e);
            } else {
                p.i32(0x18) = w.cos256(angle)*0x300;
                p.i32(0x1c) = w.sin256(angle)*0x400;
            }
        }
        if (p.i32(0x20c)!=1&&w.touch_default(p, e, w.box_at(e.address(kDropRange)))) set_state(e, kDropState, kDropFalls);
    });
}
template <class W> inline void drop_falls(Ent e, W& w) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    if (e.i32(kDropTimer)==0) {
        e.i32(0x1c) += kDropGravity;
    } else {
        e.i32(kDropTimer) -= 1;
        const bool still = e.i32(kDropTimer)!=0;
        e.i16(0xa) = static_cast<std::int16_t>(e.i16(kDropStart+2)+(still ? shaken(w) : 0));
        if (still) return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(e.address(kDropBox)))==0) return;
        const int angle = amy_angle(e, p, w);
        if (angle<0) {
            w.hit(p, e);
            return;
        }
        e.i32(0x18) = w.cos256(angle)*-0x300;
        e.i32(0x1c) = w.sin256(angle)*-0x400;
        set_state(e, kDropState, kDropThrown);
    });
    const std::int32_t foot = low32((static_cast<std::int64_t>(e.i16(kDropBox+6))-e.i32(kDropGround))*0x10000);
    if (e.i32(kDropNoGround)==0&&w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, foot, true)) {
        e.u64(0x18) = 0;
        e.u8(0x54) = 1;
        set_state(e, kDropState, kDropStuck);
        w.play(w.st(kStalactite).u16(kStalactiteBreaks));
        if (w.has(kICZSetup)) hazard_burst(e, kStalactite, kStalactitePieces, w);
    }
    if (!w.on_screen_now(e)) w.reset(e);
}
template <class W> inline void stalactite_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kDropHangs: drop_hangs(e, w); break;
        case kDropFalls: drop_falls(e, w); break;
        case kDropStuck:
            w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, w.box_at(e.address(kDropBox))); });
            break;
        case kDropThrown:
            e.u8(0x5d) = e.u8(0x5d)==0;
            w.process(e, kDropShown);
            e.i32(8) += e.i32(0x18);
            e.i32(0xc) += e.i32(0x1c);
            e.i32(0x1c) += kGravity;
            if (!w.on_screen(e)) w.reset(e);
            break;
        default: break;
    }
}
template <class W> inline void stalactite_update(Ent e, W& w) {
    stalactite_state(e, next_state(e, kDropState), w);
    if (e.u8(0x54)!=1||e.i32(kDropAgain)==0||e.u64(kDropState)!=kDropStuck||e.i32(kDropRangeSize+4)==0) return;
    if (w.on_screen(e)||w.start_on_screen(e, kDropStart)) return;
    back_to_start(e, kDropStart);
    e.i32(kDropTimer) = static_cast<std::int32_t>(e.i32(kDropDelay));
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kDropWay));
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    set_state(e, kDropState, kDropHangs);
}

// ---------------------------------------------------------------- FrostBlower
inline void frost_static_load(Static st) {
    st.i32(0) = 0;
    st.i32(8) = 0xffff;
    st.i32(kFrostSprites) = -1;
    // Each step of a cloud: how far down, which frame, how far it strays.
    constexpr std::int32_t steps[19][3] = {{0x10, 0x16, 3}, {0x10, 0x16, 3}, {0x14, 0x16, 3}, {0x18, 0x16, 3}, {0x1c, 0x16, 7}, {0x22, 0x17, 7}, {0x26, 0x17, 7},
                                           {0x2e, 0x17, 7}, {0x32, 0x17, 7}, {0x3c, 0x18, 7}, {0x40, 0x18, 0xf}, {0x4d, 0x19, 0xf}, {0x52, 0x19, 0xf},
                                           {0x4b, 0x19, 0xf}, {0x44, 0x19, 0xf}, {0x42, 0x19, 0xf}, {0x3e, 0x18, 0xf}, {0x3b, 0x17, 0xf}, {0x38, 0x16, 0xf}};
    for (int i = 0; i<19; ++i) {
        for (int k = 0; k<3; ++k) st.i32(kFrostSteps+16*i+4*k) = steps[i][k];
        st.i32(kFrostSteps+16*i+12) = 0;
    }
}
template <class W> inline void frost_stage_load(W& w) {
    const Static st = w.st(kFrostBlower);
    st.u16(kFrostSprites) = w.sprites("FrostBlower.bin");
    st.u16(kFrostBlows) = w.sfx("3K_ICZ/FrostBlower.wav");
    st.u16(kFrostFreezes) = w.sfx("3K_ICZ/Freeze.wav");
}
template <class W> inline void frost_create(Ent e, std::int64_t data, W& w) {
    e.u8(0x5d) = 1;
    if (!w.in_game()) return;
    if (data!=0) e.i8(kFrostKind) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5b) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.i32(0x20) = e.i32(0x24) = 0x100000;
    w.anim(e, kFrostShown, w.st(kFrostBlower).u16(kFrostSprites), e.i8(kFrostKind), true, 0);
    const Box b = w.hitbox(e, kFrostShown, 0);
    std::memcpy(e.at(kFrostBox), &b, sizeof(b));
    e.i16(kFrostTimer) = 0;
    if (e.u8(kFrostKind)==0) {
        e.i16(kFrostNext) = 1;
        set_state(e, kFrostState, kFrostStill);
        return;
    }
    e.i16(kFrostNext) = 2;
    e.u8(0x54) = 2;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    set_state(e, kFrostState, kFrostCloud);
}
/** Is the first player below it and near enough? Without a range he always is. */
template <class W> inline bool frost_near(Ent e, W& w) {
    const Ent p = w.entity(0);
    const std::int32_t x = e.i32(8), y = e.i32(0xc), px = p.i32(8), py = p.i32(0xc), range = e.i32(kFrostRange);
    if (range==0) return true;
    if (px<x ? px<=low32(static_cast<std::int64_t>(x)-range) : px>=low32(static_cast<std::int64_t>(x)+range)) return false;
    return py>y&&py<low32(static_cast<std::int64_t>(y)+e.i32(kFrostRange+4));
}
template <class W> inline void frost_state(Ent e, std::uint64_t state, W& w) {
    const auto still = [&] {
        e.i16(kFrostTimer) = 0;
        set_state(e, kFrostState, kFrostStill);
    };
    const auto count = [&] {
        const int timer = e.i16(kFrostTimer);
        e.i16(kFrostTimer) += 1;
        return timer;
    };
    switch (state) {
        case kFrostStill:
            if (!frost_near(e, w)) break;
            e.u8(0x54) = 2;
            e.i16(kFrostTimer) = 0;
            e.i16(kFrostNext) = 1;
            w.play(w.st(kFrostBlower).u16(kFrostBlows));
            set_state(e, kFrostState, kFrostStarts);
            break;
        case kFrostStarts:   // a cloud every other frame
            if (!frost_near(e, w)) {
                still();
                break;
            }
            e.i16(kFrostNext) -= 1;
            if (e.i16(kFrostNext)==0) {
                const Ent n = w.create(kFrostBlower, 1, e.i32(8), e.i32(0xc));
                e.u16(kFrostLink) = static_cast<std::uint16_t>(w.slot(n));
                n.u16(kFrostLink) = static_cast<std::uint16_t>(w.slot(e));
                e.i16(kFrostNext) = 2;
            }
            if (count()>=e.i32(kFrostTime)) set_state(e, kFrostState, kFrostPauses);
            break;
        case kFrostPauses:
            if (!frost_near(e, w)||count()>=low32(static_cast<std::int64_t>(e.i32(kFrostTime))+e.i32(kFrostWait))) still();
            break;
        case kFrostCloud: {
            e.i16(kFrostNext) -= 1;
            if (e.i16(kFrostNext)>0) {
                e.u8(0x5d) = 0;
                break;
            }
            e.i16(kFrostTimer) += 1;
            e.i16(kFrostNext) = kCloudTime;
            e.u8(0x5d) = 1;
            if (e.i16(kFrostTimer)>=kCloudSteps) {
                w.reset(e);
                break;
            }
            const Ent from = w.entity(e.u16(kFrostLink));
            const Static st = w.st(kFrostBlower);
            const int step = kFrostSteps+16*e.i16(kFrostTimer), stray = st.i32(step+8);
            w.anim(e, kFrostShown, st.u16(kFrostSprites), 1, true, st.i32(step+4)-0x16);
            const int x = w.rand_zone(0, stray+1)-(stray>>1), y = (stray & x)-(stray>>1)+st.i32(step);
            e.i32(8) = low32(static_cast<std::int64_t>(from.i32(8))+x*0x10000);
            e.i32(0xc) = low32(static_cast<std::int64_t>(from.i32(0xc))+y*0x10000);
            break;
        }
        default: break;
    }
}
/** The player is thrown back in a lump of ice, with the sound @p sfx. */
template <class W> inline void frost_freeze(Ent p, int sfx, W& w) {
    const Ent ice = w.create(kBreakableIce, 0, p.i32(8), p.i32(0xc));
    ice.i16(0x1a) = -2;
    if (p.u8(0x56)==1) ice.i32(0x18) = -ice.i32(0x18);
    ice.i16(0x1e) = -4;
    ice.u8(kIceCount) = static_cast<std::uint8_t>(p.u8(0x196));
    p.i32(0x34) = 0;
    p.u64(0x18) = 0;
    p.i32(0x50) = 0;
    set_state(p, 0xf0, kPlayerFrozen);
    w.anim(p, 0x138, p.u16(0x190), kFrozenAnimation, true, 0);
    set_state(p, 0x120, s3k_cnz::kNoGravity);
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    ice_update(ice, w);
    w.play(sfx);
}
/** whom it reaches. */
template <class W> inline void frost_act(Ent e, W& w) {
    if (e.u8(kFrostKind)!=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        Box b = w.box_at(e.address(kFrostBox));
        if (p.u64(0xf0)!=kPlayerFrozen&&w.check(kTouch, p, e, b)!=0) w.hit(p, e);
        const int timer = e.i16(kFrostTimer);
        if (timer>=kFrostFirst&&timer<=low32(static_cast<std::int64_t>(e.i32(kFrostTime))-kFrostLast+e.i32(kFrostWait)))
            b.bottom = static_cast<std::int16_t>(b.bottom+kFrostReach);   // as far as it blows
        const std::uint64_t state = p.u64(0xf0);
        if (p.i32(0x1c4)!=0||p.i32(0x1cc)!=0||state==kPlayerFrozen||state==s3k_cnz::kDying||state==s3k_cnz::kHurt) return;
        if (w.check(kTouch, p, e, b)==0) return;
        if (p.i32(0xd0)<-1&&p.i32(0x20c)==0) w.hit(p, e);
        else frost_freeze(p, w.st(kFrostBlower).u16(kFrostFreezes), w);
    });
}
template <class W> inline void frost_update(Ent e, W& w) {
    frost_state(e, next_state(e, kFrostState), w);
    frost_act(e, w);
}

}  // namespace s3k_icz
