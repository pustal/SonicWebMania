// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "egg_mobile.hpp"
#include "lbz_hammer.hpp"

namespace s3k_lbz {

namespace em = s3k_egg_mobile;

constexpr std::uint64_t kLiftTakes = 0x1c9970, kLiftWaits = 0x1c9820, kLiftFlees = 0x1c9720, kLiftNears = 0x1c9650, kLiftRises = 0x1c9470,
                        kLiftSinks = 0x1c9320, kLiftLeaves = 0x1c93f0, kLiftBack = 0x1c9ad0;
constexpr int kLiftState = 0x60, kLiftHome = 0x108, kLiftHits = 0x11c, kLiftHitOn = 0x124, kLiftCrate = 0x128, kLiftOffset = 0x12c;
constexpr int kLiftHitSound = 0x12, kLiftDropSound = 0x18;

inline bool is_lift(Ent e) { return e.u8(em::kType)==2||e.u8(em::kType)==3; }

inline void lift_hovers(Ent e) {
    const auto speed = e.i32(0x1c);
    const std::int32_t by = e.i32(em::kHoverBy), most = e.i32(em::kHoverMost);
    const bool up = e.u8(em::kHoverUp)!=0;
    speed += up ? by : -by;
    if (up ? speed<most : speed>-most) return;
    e.u8(em::kHoverUp) = up ? 0 : 1;
    speed -= up ? by : -by;
}
inline void lift_moves(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
/** The crate goes along, if there is one. */
template <class W> inline bool lift_carries(Ent e, W& w) {
    if (e.i32(kLiftCrate)==0) return false;
    const Ent crate = w.entity(e.i32(kLiftCrate));
    crate.i32(8) = e.i32(8)+e.i32(kLiftOffset);
    crate.i32(0xc) = e.i32(0xc)+e.i32(kLiftOffset+4);
    return true;
}
/** Eggman laughs at the player. */
template <class W> inline void lift_laughs(Ent e, W& w) {
    w.anim(e, em::kEggman, em::eggman(w), 9, true, 0);
    e.u8(em::kLaughed) = 1;
}
/** What @p f is for: each crate below. */
template <class W, class F> inline void crates_below(Ent e, W& w, F f) {
    w.each(kLatchCrate, true, [&](Ent crate) {
        if (crate.i32(0xc)>e.i32(0xc)&&crate.i16(0xa)>=e.i16(0xa)-0x20&&crate.i16(0xa)<=e.i16(0xa)+0x20) f(crate);
    });
}

template <class W> inline void lift_takes(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(kLiftCrate) = 0;
    e.i32(kLiftOffset) = 0;
    e.i32(kLiftOffset+4) = 0;
    crates_below(e, w, [&](Ent crate) {
        e.i32(kLiftCrate) = w.slot(crate);
        e.i32(kLiftOffset) = crate.i32(8)-e.i32(8);
        e.i32(kLiftOffset+4) = crate.i32(0xc)-e.i32(0xc);
        e.i16(kLiftHome+6) += 0x20;
        set_state(crate, kCrateState, 0);
    });
    if (e.u8(em::kType)!=2) {
        set_state(e, kLiftState, kLiftNears);
        return;
    }
    e.u32(0x24) = e.u32(0x24) << 2;
    const std::int32_t half = e.i32(0x20)/2;
    e.i32(0x20) = half+half/2;
    set_state(e, kLiftState, kLiftWaits);
}
template <class W> inline void lift_waits(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (p.i16(0xe)>=e.i16(0xe)+0x60) return;
    if (p.i32(0xc)>e.i32(0xc)&&(p.i16(0xa)<e.i16(0xa)-0x60||p.i32(0x50)==0)) return;
    e.i32(0x18) = 0;
    e.i32(0x1c) = -0x20000;
    set_state(e, kLiftState, kLiftFlees);
    lift_laughs(e, w);
}
template <class W> inline void lift_flees(Ent e, W& w) {
    lift_moves(e);
    e.i32(0x1c) += -0x1c00;
    if (e.i32(0x1c)<-0x40000) e.i32(0x1c) = -0x40000;
    const bool carries = lift_carries(e, w);
    const Ent crate = w.entity(e.i32(kLiftCrate));
    if (w.on_screen(e)||(carries&&w.on_screen(crate))) return;
    w.reset(e);
    if (!carries) return;
    crate.i32(0x44) = 0;
    w.reset(crate);
}
template <class W> inline void lift_rises(Ent e, W& w) {
    lift_moves(e);
    std::int32_t x = e.i32(8), y = e.i32(0xc);
    w.each(kTwinHammer, false, [&](Ent hammer) {
        x = hammer.i32(8);
        y = hammer.i32(0xc);
    });
    if (!lift_carries(e, w)) return;
    const Ent crate = w.entity(e.i32(kLiftCrate));
    if (crate.i32(0xc)>y) return;
    crate.i32(8) = x;
    crate.i32(0xc) = y;
    e.u8(0x57) = static_cast<std::uint8_t>(crate.u8(0x57));
    e.i32(0x18) = 0x20000;
    e.i32(0x1c) = 0x20000;
    em::hover_starts(e);
    set_state(e, kLiftState, kLiftSinks);
    e.u8(0x72) = 1;
    w.play(w.st(kEggMobile).u16(kLiftDropSound));
    lift_laughs(e, w);
}
template <class W> inline void lift_sinks(Ent e, W& w) {
    lift_hovers(e);
    lift_moves(e);
    e.i32(0xc) += 0x18000;
    if (e.i32(kLiftCrate)!=0) {
        const Ent crate = w.entity(e.i32(kLiftCrate));
        if (e.i32(0xc)>=crate.i32(0xc)+0x100000) {
            set_state(crate, kCrateState, kCrateWaits);
            crate.i32(kCrateFromSide) = 1;
            e.i32(kLiftCrate) = 0;
        }
    }
    if (e.i32(0xc)>=e.i32(kLiftHome+4)) set_state(e, kLiftState, kLiftLeaves);
}
template <class W> inline void lift_back(Ent e, W& w) {
    if (w.on_screen(e)||w.start_on_screen(e, kLiftHome)) return;
    e.i32(8) = e.i32(kLiftHome);
    e.i32(0xc) = e.i32(kLiftHome+4);
    e.u8(0x54) = 4;
    e.u64(0x18) = 0;
    em::hover_starts(e);
    e.i32(kLiftHits) = 0;
    e.i32(em::kHitTimer) = 0;
    e.u8(kLiftHitOn) = 1;
    set_state(e, kLiftState, kLiftTakes);
}
template <class W> inline void lift_run(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kLiftTakes: lift_takes(e, w); break;
        case kLiftWaits:
            e.u8(0x54) = 2;
            lift_hovers(e);
            lift_moves(e);
            lift_carries(e, w);
            lift_waits(e, w);
            break;
        case kLiftFlees: lift_flees(e, w); break;
        case kLiftNears:
            e.u8(0x54) = 2;
            lift_hovers(e);
            lift_moves(e);
            lift_carries(e, w);
            if (w.entity(0).i16(0xa)<e.i16(0xa)-0x60) break;
            e.i32(0x18) = 0;
            e.i32(0x1c) = -0x30000;
            set_state(e, kLiftState, kLiftRises);
            break;
        case kLiftRises: lift_rises(e, w); break;
        case kLiftSinks: lift_sinks(e, w); break;
        case kLiftLeaves:
            lift_hovers(e);
            lift_moves(e);
            if (!w.on_screen(e)) w.reset(e);
            break;
        case kLiftBack: lift_back(e, w); break;
        default: break;
    }
}
template <class W> inline void lift_hits(Ent e, W& w) {
    if (e.i32(em::kHitTimer)>0) {
        e.i32(em::kHitTimer) -= 1;
        if (e.i32(em::kHitTimer)>0) return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kInCup||w.check(kBadnikTouch, p, e, w.hitbox(e, em::kBody))==0||!w.boss_hit(p, e)) return;
        e.i32(kLiftHits) += 1;
        if (e.i32(kLiftHits)<0xff) {
            w.play(w.st(kEggMobile).u16(kLiftHitSound));
            e.i32(em::kHitTimer) = 0x20;
            return;
        }
        const auto group = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        const std::int32_t x = e.i32(8), y = e.i32(0xc);
        w.create(kExplosion, 1, x, y).u8(0x57) = group;
        w.create_with(kAnimals, 2, x, y);
        if (w.scene(kScenePlay)!=3) {
            const Ent bonus = w.create(kScoreBonus, 0, x, y);
            bonus.u8(0x57) = group;
            bonus.i32(0x70) = 0;
            w.give_score(w.entity(0), 100);
        }
        if (e.u8(0x5e)==1) w.play(w.st(kExplosion).u16(0x10));
        e.u8(kLiftHitOn) = 0;
        e.u8(0x5d) = 0;
        set_state(e, kLiftState, kLiftBack);
    });
}
template <class W> inline void lift_create(Ent e, W& w) {
    if (!em::create_common(e, w)) return;
    if ((w.scene(kScenePlayers) & 0xff)==4) {
        crates_below(e, w, [&](Ent crate) { w.reset(crate); });
        w.reset(e);
        return;
    }
    e.u8(kLiftHitOn) = 1;
    set_state(e, kLiftState, kLiftTakes);
    lift_run(e, next_state(e, kLiftState), w);
}
template <class W> inline void lift_update(Ent e, W& w) {
    if (e.u64(em::kOwner)==0) {
        w.reset(e);
        return;
    }
    lift_run(e, next_state(e, kLiftState), w);
    if (e.u8(kLiftHitOn)!=0) lift_hits(e, w);
    else if (e.i32(em::kHitTimer)>0) e.i32(em::kHitTimer) -= 1;
    em::update_sprites(e, w);
}

}  // namespace s3k_lbz
