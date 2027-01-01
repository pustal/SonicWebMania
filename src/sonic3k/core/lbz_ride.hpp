// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "egg_mobile.hpp"
#include "lbz_act_end.hpp"
#include "lbz_space.hpp"

namespace s3k_lbz {

namespace em = s3k_egg_mobile;

constexpr std::uint64_t kRideWaits = 0x1ca7a0, kRideRises = 0x1ca550, kRideFlies = 0x1ca0c0, kRideAlone = 0x1ca370, kRideStruck = 0x1c9c30,
                        kKeepsStill = 0x1e31d0, kInputPlayer = 0x1e42a0;
constexpr int kRideState = 0x60, kRideFlame = 0x72, kRideTimer = 0x70, kRideHeight = 0xfc, kRideMostX = 0x10000;
constexpr int kRideCrash = 0x16, kRideStarts = 0x14;

inline bool is_ride(Ent e) { return e.u8(em::kType)==1; }

template <class W> inline void ride_create(Ent e, W& w) {
    if (em::create_common(e, w, true)) set_state(e, kRideState, kRideWaits);
}

// --- Who is in it ---
inline void sit_at(Ent p, Ent e, std::int32_t side) {
    p.u32(8) = e.u32(8)+static_cast<std::uint32_t>(e.u8(0x56)!=0 ? -side : side);
    p.u32(0xc) = e.u32(0xc)-0x120000;
}
/** whoever comes down on it sits in it; whether the first player does. */
template <class W> inline bool ride_catches(Ent e, W& w) {
    bool taken = false;
    w.each(kPlayer, true, [&](Ent p) {
        if (p.i32(0x1c)<0||w.touch_default(p, e, {-27, -22, 27, 20})!=1) return;
        if (p.u64(0xf0)!=kHeldStill) p.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x261));
        set_state(p, 0xf0, kHeldStill);
        set_state(p, 0x120, kKeepsStill);
        p.u64(0x18) = 0;
        p.i32(0x34) = 0;
        p.u8(0x56) = e.u8(0x56)^1;
        sit_at(p, e, p.i32(0x1a8)==2 ? 0x20000 : 0x40000);
        p.i32(0x48) = 1;
        w.anim(p, 0x138, p.u16(0x190), 0, true, 0);
        if (p.i32(0x20c)!=0) return;
        if (p.u64(0x130)!=0) {   // his camera stays close
            entity_at(p.u64(0x130)).i32(0xbc) = 1;
            entity_at(p.u64(0x130)).i32(0xb8) = 0x40000;
        }
        taken = true;
    });
    return taken;
}
/** Those in it look ahead; who jumps leaves it. */
template <class W> inline void ride_jumps(Ent e, W& w) {
    w.each(kPlayer, true, [&](Ent p) {
        if (p.u64(0xf0)!=kHeldStill) return;
        if (p.i32(0x2b8)==1) {
            w.jump(p);
            set_state(e, kRideState, kRideAlone);
        }
        p.u8(0x56) = e.u8(0x56)^1;
    });
}

// --- Its states ---
inline void ride_hovers(Ent e) {
    const auto speed = e.i32(0x1c);
    const std::int32_t by = e.i32(em::kHoverBy), most = e.i32(em::kHoverMost);
    const bool up = e.u8(em::kHoverUp)!=0;
    speed += up ? by : -std::int64_t{by};
    if (up ? speed<most : speed>wrap(-std::int64_t{most})) return;
    e.u8(em::kHoverUp) = up ? 0 : 1;
    speed -= up ? by : -std::int64_t{by};
}
/** Against a wall it stops, loudly if it was fast. */
template <class W> inline void ride_walls(Ent e, W& w) {
    const std::int32_t speed = e.i32(0x18);
    if (speed==0) return;
    const bool right = speed>0;
    e.u8(0x56) = right;
    if (!w.tile_collision(e, w.zone().u8(0x240), right ? 1 : 3, 0, right ? 0x1b0000 : -0x1b0000, 0, true)) return;
    if (right ? speed>=0x20000 : speed<=-0x20000) w.play(w.st(kEggMobile).u16(kRideCrash));
    e.i32(0x18) = 0;
}
template <class W> inline void ride_steers(Ent e, Ent p) {
    const auto speed = e.i32(0x18);
    e.u8(kRideFlame) = 0;
    for (int side : {-1, 1}) {
        if (p.i32(side<0 ? 0x2b0 : 0x2b4)!=1) continue;
        speed += side*0xc00;
        if (side<0 ? speed>0 : speed<0) speed += side*0x1200;   // turns quickly
        else if (side<0 ? speed<-kRideMostX : speed>kRideMostX) speed = side*kRideMostX;
        e.u8(kRideFlame) = 1;
        return;
    }
    if (p.u64(0x290)!=kInputPlayer) {   // somebody else plays: on to the right after a while
        e.i16(kRideTimer) += 1;
        if (e.i16(kRideTimer)>=0x4b) p.i32(0x2b4) = 1;
    }
    if (speed<0) speed = std::min(speed+0xc00, 0);
    else if (speed>0) speed = std::max(speed-0xc00, 0);
}
template <class W> inline void ride_waits(Ent e, W& w) {
    if (!ride_catches(e, w)) return;
    w.play(w.st(kEggMobile).u16(kRideStarts));
    set_state(e, kRideState, kRideRises);
    em::hover_starts(e);
    e.u16(kRideTimer) = 0x3c;
}
template <class W> inline void ride_rises(Ent e, W& w) {
    e.i16(0xe) -= 1;
    const Ent first = w.entity(0);
    if (w.can_act(first)) {
        first.u32(8) = static_cast<std::uint32_t>(e.u32(8));
        first.u32(0xc) = e.u32(0xc)-0x120000;
        first.u64(0x18) = 0;
        first.i32(0x1b0) = 0;
        w.anim(first, 0x138, first.u16(0x190), 0, true, 0);
    }
    ride_catches(e, w);
    e.i16(kRideTimer) -= 1;
    if (e.i16(kRideTimer)==0x1e) {   // the way up and to the left is free
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(kMarkerId)!=2) return;
            if (m.u8(0x90)==3) m.i32(kMarkerOff) = 1;
            else if (m.u8(0x90)<2&&m.i32(kMarkerOff)==0) w.release_lock(m, 1);
        });
        w.each(kPlayer, true, [&](Ent p) {
            for (int off : {0x170, 0x1b0}) w.zone().i32(off+4*p.u16(0x196)) = 0;
        });
        w.each(kInvisibleBlock, false, [&](Ent b) {
            if (b.i32(0x68)!=0&&b.i32(8)>e.i32(8)) w.reset(b);
        });
    }
    if (e.i16(kRideTimer)>0) return;
    e.u8(kRideFlame) = 1;
    set_state(e, kRideState, kRideFlies);
}
template <class W> inline void ride_flies(Ent e, W& w) {
    ride_hovers(e);
    knux_moves(e);
    const Ent first = w.entity(0);
    if (w.can_act(first)) {
        ride_steers<W>(e, first);
        ride_walls(e, w);
    }
    ride_catches(e, w);
    ride_jumps(e, w);
}
template <class W> inline void ride_alone(Ent e, W& w) {
    ride_hovers(e);
    knux_moves(e);
    e.u8(kRideFlame) = 0;
    ride_walls(e, w);
    if (ride_catches(e, w)) set_state(e, kRideState, kRideFlies);
    ride_jumps(e, w);
}
template <class W> inline void ride_struck(Ent e, W& w) {
    knux_moves(e);
    e.i32(0x1c) += 0x1c00;
    ride_catches(e, w);
    e.u8(kRideFlame) = 0;
    w.each(kPlayer, true, [&](Ent p) {
        if (p.u64(0xf0)!=kHeldStill) return;
        p.i32(0x2b4) = 0;
        p.u8(0x56) = e.u8(0x56)^1;
    });
    if (e.i32(0x1c)<=0||e.i32(0xc)<e.i32(kRideHeight)) return;
    e.u64(0x18) = 0;
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(kRideHeight));
    e.i16(kRideTimer) = -0x195;
    set_state(e, kRideState, kRideFlies);
}
/** They jump out one after the other, the music and the BeamRocket begin, and it flies out of the view. */
template <class W> inline void ride_arrives(Ent e, W& w) {
    ride_hovers(e);
    knux_moves(e);
    e.i16(kRideTimer) += 1;
    w.each(kPlayer, true, [&](Ent p) {
        if (p.u64(0xf0)!=kHeldStill) return;
        p.u64(0x18) = 0;
        p.i32(0x34) = 0;
        sit_at(p, e, 0x40000);
        p.i32(0x4c) = 1;
        const bool leader = p.i32(0x20c)==0;
        if (e.i16(kRideTimer)==(leader ? 0x30 : 0x40)) {
            if (leader) {
                const Static st = w.st(kLBZSetup);
                st.i32(kScroll) = -0x3800;
                st.i32(kScrollTo) = -0x3800;
                st.i32(kScrollBy) = -0xc0;
                w.each(kKnuckles, true, [&](Ent k) { w.reset(k); });
            }
            w.jump(p);
            p.i32(0x18) = -0x10000;
            w.restore_input(p);
        }
        p.u8(0x56) = e.u8(0x56)^1;
    });
    if (e.i16(kRideTimer)==0xb0) {
        w.music_transition(4, kTrackFades);
        w.each(kBeamRocket, true, [&](Ent r) { rocket_shows(r, w); });
    }
    e.i32(0xc) += -0x2200;
    if (!w.on_screen(e)) w.reset(e);
}
template <class W> inline void ride_update(Ent e, W& w) {
    if (e.u64(em::kOwner)==0) {
        w.reset(e);
        return;
    }
    switch (next_state(e, kRideState)) {
        case kRideWaits: ride_waits(e, w); break;
        case kRideRises: ride_rises(e, w); break;
        case kRideFlies: ride_flies(e, w); break;
        case kRideAlone: ride_alone(e, w); break;
        case kRideStruck: ride_struck(e, w); break;
        case kMobileArrives: ride_arrives(e, w); break;
        default: break;
    }
    if (e.i32(em::kHitTimer)>0) e.i32(em::kHitTimer) -= 1;
    em::update_sprites(e, w);
}

// --- Knuckles ---
constexpr std::uint64_t kGuardStarts = 0x182ab0, kGuardWaits = 0x182b90, kGuardTurns = 0x1826c0, kGuardHits = 0x182840, kGuardHangs = 0x182730,
                        kGuardSwings = 0x182ba0, kGuardFalls = 0x1829d0, kGuardTouch = 0x17c070;
constexpr int kGuardBox = 0xe0, kGuardHome = 0xd8, kGuardPunch = 0xa, kEggScroll = 0x34;

/** Of his scene in Act 2; the player's own, too, whose way the first trigger starts. */
inline bool is_guard_knux(Ent e) { return e.u8(0x104)==5&&e.u8(0x105)==1; }

template <class W> inline void guard_create(Ent e, W& w) {
    e.u8(0x5b) = 1;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    for (int off : {0, 4}) {
        e.i32(0x20+off) = 0x400000;
        e.i32(kGuardHome+off) = static_cast<std::int32_t>(e.i32(8+off));
    }
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    e.u8(0x56) = 1;
    e.i32(kKnuxTimer) = 0;
    e.u64(0xec) = 8;
    set_state(e, kKnuxState, kGuardStarts);
    set_state(e, 0x70, kGuardTouch);
    w.anim(e, kBomb, w.st(kDecoration).u16(4), 0, true, 0);
    if (w.in_game()) w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxSprites), 0, true, 0);
}
/** How far the part @p slow of what he hangs on swings. */
template <class W> inline std::int32_t guard_swing(Ent e, int slow, W& w) {
    const std::int32_t t = e.i32(kKnuxTimer);
    return wrap(std::int64_t{t/slow+8}*w.cos256((3*t-0x40) & 0xff)*0x100+e.i32(kGuardHome));
}
/** He and the four pieces under him. */
template <class W> inline void guard_draw(Ent e, W& w) {
    std::int32_t x = e.i32(8), y = e.i32(0xc);
    if (e.i32(0x10)==0) w.draw(e, kKnuxSprite);
    const auto side = static_cast<std::uint8_t>(e.u8(0x56));
    const std::uint64_t state = e.u64(kKnuxState);
    e.u8(0x56) = 0;
    if (state!=kGuardFalls) {
        constexpr int slow[4] = {0, 24, 40, 104};
        for (int i = 0; i<4; ++i) {
            y = wrap(std::int64_t{y}+(i==0 ? 0x240000 : 0x200000));
            if (i!=0&&state==kGuardSwings) x = guard_swing(e, slow[i], w);
            w.draw_at(e, kBomb, x, y);
        }
    }
    e.u8(0x56) = side;
}
template <class W> inline void egg_shakes(W& w) { w.shake(0, 0, w.rand_zone(-3, 1), 2, 2); }
/** the Death Egg rises, faster and faster; the EggMobile keeps its height against it. */
template <class W> inline void egg_rises(Ent e, W& w) {
    e.i32(kEggScroll) = e.i32(kEggScroll)<0x3800 ? e.i32(kEggScroll)+0x58 : 0x3800;
    egg_shakes(w);
    for (int layer : {4, 5}) {
        w.layer(layer, 0x1c) += e.i32(kEggScroll);
        w.layer(layer, 0x10) = -static_cast<std::int16_t>(w.layer(layer, 0x1c) >> 16);
    }
    w.each(kEggMobile, false, [&](Ent m) {
        if (m.i32(0x18)>0) m.i32(0xc) += -0x2200;
        if ((w.scene(kScenePlayers) & 0xff)==4&&m.i32(8)<wrap(std::int64_t{e.i32(kGuardHome)}-0x600000)) m.i32(0xc) += 0x2200;
    });
}
template <class W> inline void guard_starts(Ent e, W& w) {
    const Box b{0x10, -0x400, 0x4f, 0x400};
    std::memcpy(e.at(kGuardBox), &b, sizeof(b));
    int i = 0;
    w.each(kPlayer, false, [&](Ent) {   // no further than here
        w.zone().i32(0x1a0+4*i) = static_cast<std::int32_t>(e.i32(8));
        w.zone().i32(0x1f0+4*i) = 1;
        ++i;
    });
    set_state(e, kKnuxState, kGuardWaits);
}
template <class W> inline void guard_hits(Ent e, W& w) {
    const Static st = w.st(kKnuckles);
    w.process(e, kKnuxSprite);
    if (w.frame_char(e, kKnuxSprite, e.i32(kKnuxSprite+8))==0x31) {
        w.play(st.u16(kGuardPunch));
        w.play(w.st(kEggMobile).u16(0x12));
        w.each(kEggMobile, false, [](Ent m) {
            m.i32(kRideHeight) = static_cast<std::int32_t>(m.i32(0xc));
            m.i32(0x18) = -0x20000;
            m.i32(0x1c) = -0x1a000;
            set_state(m, kRideState, kRideStruck);
            m.i32(em::kHitTimer) = 0x20;
            m.u8(em::kBlinks) = 1;
        });
    }
    if (e.i32(kKnuxSprite+8)!=w.frame_count(e, kKnuxSprite)-1) return;
    w.anim(e, kKnuxSprite, st.u16(kKnuxScenes), 0, true, 0);
    set_state(e, kKnuxState, kGuardHangs);
}
template <class W> inline void guard_hangs(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    e.i32(kKnuxTimer) += 1;
    if (e.i32(kKnuxTimer)<0x78) return;
    e.u8(0x56) = 0;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxSprites), 0x19, true, 0);
    w.set_frame(e, kKnuxSprite, w.loop_index(e, kKnuxSprite));
    set_state(e, kKnuxState, kGuardSwings);
    e.i32(kKnuxTimer) = 0;
    for (int off : {0, 4}) e.i32(kGuardHome+off) = static_cast<std::int32_t>(e.i32(8+off));
    s3k_soundboard::add(w.st(kSoundboard), kDeathEggRumble, kNothing, w);
}
template <class W> inline void guard_swings(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    if (e.i32(kKnuxTimer)<0x40) egg_shakes(w);
    else egg_rises(e, w);
    e.i32(kKnuxTimer) += 1;
    e.i32(8) = guard_swing(e, 16, w);
    if (e.i32(kKnuxTimer)<0x100) return;
    e.i32(0x18) = 0x20000;
    e.i32(0x1c) = -0x10000;
    e.u8(0x56) = 1;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxSprites), 0x16, true, 0);
    set_state(e, kKnuxState, kGuardFalls);
    for (int i = 0; i<4; ++i) {
        const Ent d = w.create(kDebris, 2, e.i16(0xa)*0x10000, wrap(std::int64_t{e.i16(0xe)+0x24+0x20*i}*0x10000));
        w.anim(d, 0x70, w.st(kDecoration).u16(4), 0, true, 0);
        d.i32(0x18) = 0x20000-0x6000*i;
        d.i32(0x1c) = 0;
        d.i32(0xf4) = 0x3800;
        d.i32(0x44) = 1;
        d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x261)+1);
    }
}
template <class W> inline void guard_falls(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    knux_moves(e);
    e.i32(0x1c) += 0x3800;
    const Static water = w.st(kWater);
    const std::int32_t level = water.i32(4);
    if (e.i32(kGuardHome+4)<level&&e.i32(0xc)>=level) {
        w.play(water.u16(0xa2));
        w.create(kWater, 6, e.i32(8), level);
        w.music_ref(0x258) = -1;
        w.music_restore(kTrackFades);
        e.i32(kGuardHome+4) = static_cast<std::int32_t>(e.i32(0xc));
    }
    egg_rises(e, w);
    e.i32(kKnuxTimer) += 1;
}
/** who flies by is stopped; at the first time Knuckles strikes. */
template <class W> inline void guard_touches(Ent e, W& w) {
    Box b;
    std::memcpy(&b, e.at(kGuardBox), sizeof(b));
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, b)==0||p.u64(0xf0)!=kHeldStill) return;
        p.i32(0x18) = 0;
        p.u8(0x56) = 0;
        if (p.i32(0x1ac)<0x3c) p.i32(0x1ac) = 0x3d;
        if (e.u64(kKnuxState)!=kGuardWaits) return;
        e.u8(0x54) = 2;
        set_state(e, kKnuxState, kGuardTurns);
    });
}
template <class W> inline void guard_update(Ent e, W& w) {
    switch (next_state(e, kKnuxState)) {
        case kGuardStarts: guard_starts(e, w); break;
        case kGuardTurns:
            w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxScenes), 5, true, 0);
            set_state(e, kKnuxState, kGuardHits);
            break;
        case kGuardHits: guard_hits(e, w); break;
        case kGuardHangs: guard_hangs(e, w); break;
        case kGuardSwings: guard_swings(e, w); break;
        case kGuardFalls: guard_falls(e, w); break;
        case kDeathEggScene:
            w.process(e, kKnuxSprite);
            egg_rises(e, w);
            e.i32(kKnuxTimer) += 1;
            break;
        default: break;
    }
    if (next_state(e, 0x70)==kGuardTouch) guard_touches(e, w);
}
template <class W> inline s3k_soundboard::Sound egg_rumble(W& w) {
    s3k_soundboard::Sound s{};
    w.each(kKnuckles, false, [&](Ent) { s.on = true; });
    s.sfx = w.st(kKnuckles).u16(0xe);
    s.loop = s.on ? 0x18187 : 0;
    return s;
}

}  // namespace s3k_lbz
