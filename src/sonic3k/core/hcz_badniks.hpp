// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>

#include "hcz_flood.hpp"

namespace s3k_badniks {

using namespace s3k_raw;

constexpr int kSide = 0x56, kState = 0x60;
constexpr std::uint64_t kHammerDrop = 0x1e7c10, kInstaShield = 0x1f3ac0, kPlayerStatic = 0x15fa20;
constexpr std::uint64_t kInputP1 = 0x1e42a0, kInputP2 = 0x1e43f0, kInputAI = 0x1e3a90;
// The player's.
constexpr int kPInput = 0x290, kPUp = 0x2a8, kPJump = 0x2b8, kPBlink = 0x1cc;

constexpr int kPointerSprite = 0x78, kPointerTimer = 0x70, kPointerFrames = 0x14, kPointerSfx = 0x16;
constexpr std::uint64_t kPointerFire = 0x12b0f0, kPointerWait = 0x12b330, kPointerInit = 0x12b400, kPointerShot = 0x12b470;

constexpr int kBunPass = 0x70, kBunTimer = 0x74, kBunDarts = 0x78, kBunStart = 0x7c, kBunLeader = 0x84, kBunBody = 0x88,
              kBunWings = 0xa8, kBunFrames = 0x14;
constexpr std::uint64_t kBunDelay = 0x121e50, kBunLeave = 0x121f30, kBunInit = 0x121f90, kBunMini = 0x1220b0, kBunMoveTo = 0x1223b0;

constexpr int kKapuStart = 0x70, kKapuPlayer = 0x78, kKapuOffset = 0x80, kKapuPlayerSide = 0x88, kKapuShake = 0x8a, kKapuShakes = 0x8c,
              kKapuKey = 0x8e, kKapuBite = 0x90, kKapuSprite = 0x98, kKapuFrames = 0x14;
constexpr std::uint64_t kKapuHold = 0x129070, kKapuChase = 0x129320, kKapuFall = 0x1294e0, kKapuInit = 0x129510, kKapuJump = 0x129560;
constexpr std::uint64_t kHeldAI = 0x128c00, kHeldP1 = 0x128c60, kHeldP2 = 0x128ca0;   // the held player's inputs

constexpr int kPuffTimer = 0x70, kPuffStart = 0x74, kPuffStartSide = 0x7c, kPuffSprite = 0x80, kPuffFrames = 0xc;
constexpr std::uint64_t kPuffInit = 0x12cc20, kPuffMove = 0x12cd60;

constexpr int kYadAction = 0x70, kYadKept = 0x80, kYadTouch = 0x90, kYadHidden = 0xa0, kYadPart = 0xa4, kYadTimer = 0xa8, kYadPause = 0xac,
              kYadStart = 0xb8, kYadStartSide = 0xc0, kYadOther = 0xd0, kYadShellX = 0xd4, kYadShellY = 0xd8, kYadLaunch = 0xdc,
              kYadBody = 0xe0, kYadShell = 0x100, kYadFrames = 0x44, kYadLaunchSfx = 0x46, kYadSplashSfx = 0x48, kYadSplashes = 0x1c;
constexpr std::uint64_t kYadTurn = 0x12f8a0, kYadBodyTouch = 0x12fcd0, kYadShellTouch = 0x12fd90, kYadAniMove = 0x130050,
                        kYadEmerge = 0x130110, kYadInit = 0x130170, kYadMeander = 0x130300, kYadShellMove = 0x130460,
                        kYadShellWait = 0x1305e0, kYadTurning = 0x130700, kYadWaitEmerge = 0x130740, kYadWaitLaunch = 0x1308a0,
                        kYadWaitMeander = 0x130900, kYadEmber = 0x130930;
constexpr int kWaterType = 0x80, kWaterBox = 0xcc, kWaterCentre = 0x9a, kSplash = 6;

template <class B> inline Box box(B b, int off) {
    Box r;
    std::memcpy(&r, b.at(off), sizeof(r));
    return r;
}
template <class B> inline void box_put(B b, int off, Box v) { std::memcpy(b.at(off), &v, sizeof(v)); }
inline std::int32_t less(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b)); }
/** The distance as the originals take it: a-b, or b-a where that is negative. */
inline std::int32_t apart(std::int32_t a, std::int32_t b) { return less(a, b)>=0 ? less(a, b) : less(b, a); }
inline void step(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
inline bool flipped(Ent e) { return (e.u8(kSide) & 1)!=0; }
inline bool upside(Ent e) { return (e.u8(kSide) & 2)!=0; }

/** the active player nearest to @p e by the two distances' sum, the first of equals; else slot 0. */
template <class W> inline Ent nearest(Ent e, W& w) {
    Ent best = w.entity(0);
    std::int32_t least = 0x7fffffff;
    w.each(kPlayer, false, [&](Ent p) {
        const std::int32_t d = static_cast<std::int32_t>(static_cast<std::uint32_t>(apart(p.i32(8), e.i32(8)))+
                                                         static_cast<std::uint32_t>(apart(p.i32(0xc), e.i32(0xc))));
        if (d<least) {
            least = d;
            best = p;
        }
    });
    return best;
}

template <class W> inline int shot_touch(Ent p, Ent e, Box b, W& w) {
    if (p.i32(0x304)!=0) return 0;
    const Ent shield = w.entity(w.shield_slot()+p.u16(0x196));
    Box his = {};
    if (w.is(shield, kShield)&&shield.u64(0x68)==kInstaShield) his = w.player_box(0x115c);
    else if (w.is(shield, kShield)&&shield.i32(0x78)>0) his = w.player_box(0x1164);
    else his = w.own_box(p);
    return w.touch_boxes(e, b, p, his);
}

template <class W> inline void breakable(Ent e, Cls c, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, box(w.st(c), 4))==1) w.badnik_break(p, e, 1);
    });
}
/** Off the screen, and its start too. */
template <class W> inline bool gone(Ent e, int start, W& w) { return !w.on_screen_now(e)&&!w.start_on_screen(e, start); }
inline void go_home(Ent e, int start) {
    e.i32(8) = static_cast<std::int32_t>(e.i32(start));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(start+4));
}
/** Something of @p e in one of the pools the Water object marks (type 1). */
template <class W> inline bool in_pool(Ent e, Box b, W& w) {
    bool found = false;
    w.each(kWater, false, [&](Ent pool) {
        if (pool.u8(kWaterType)==1&&w.touch_boxes(pool, box(pool, kWaterBox), e, b)==1) found = true;
    });
    return found;
}

// Pointer.

template <class W> inline void pointer_create(Ent e, bool shot, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    if (w.in_editor()) return;
    const int frames = w.st(kPointer).u16(kPointerFrames);
    if (!shot) {
        e.u8(0x54) = 4;
        e.i32(0x20) = e.i32(0x24) = 0x400000;
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
        w.anim(e, kPointerSprite, frames, 0, true, 1);
        set_state(e, kState, kPointerInit);
    } else {
        e.u8(0x54) = 2;
        e.i32(0x20) = e.i32(0x24) = 0x200000;
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        w.anim(e, kPointerSprite, frames, 1, true, 0);
        set_state(e, kState, kPointerShot);
    }
}
/** a shot after 1, 16 and 31 frames, the rest after 121. */
template <class W> inline void pointer_fire(Ent e, W& w) {
    const Static st = w.st(kPointer);
    w.process(e, kPointerSprite);
    e.u8(kPointerTimer) += 1;
    const int t = e.u8(kPointerTimer);
    if (t==121) {
        e.u8(kPointerTimer) = 0;
        set_state(e, kState, kPointerWait);
    } else if (t==1||t==16||t==31) {
        Ent shot = w.create(kPointer, 1, e.i32(8), e.i32(0xc));
        shot.i32(8) += flipped(e) ? 0x100000 : -0x100000;
        shot.i32(0x18) = flipped(e) ? 0x20000 : -0x20000;
        shot.i32(0xc) += upside(e) ? 0x60000 : -0x60000;
        shot.i32(0x1c) = upside(e) ? 0x10000 : -0x10000;
        w.anim(e, kPointerSprite, st.u16(kPointerFrames), 0, true, 0);
        w.play(st.u16(kPointerSfx));
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, box(st, 4))!=1||!w.badnik_break(p, e, 0)) return;
        // The ledge it sat on, placed right before it, falls half a second later.
        const Ent ledge = w.entity(w.slot(e)-1);
        if (w.is(ledge, kCollapsingPlatform)) {
            ledge.u8(0x54) = 4;
            ledge.i32(0x98) = 30;
            ledge.i32(0x2a4) = static_cast<std::int32_t>(e.i32(8));
        }
        w.reset(e);
    });
    if (!w.on_screen_now(e)) {
        e.u8(kPointerTimer) = 0;
        e.u8(0x54) = 4;
    }
}
/** waits for a player less than 128 px to its left or right. */
template <class W> inline void pointer_wait(Ent e, W& w) {
    bool near = false;
    w.each(kPlayer, false, [&](Ent p) -> bool {
        near = apart(e.i16(0xa), p.i16(0xa))<0x80;
        return !near;
    });
    if (!near) return;
    set_state(e, kState, kPointerFire);
    pointer_fire(e, w);
}
/** the ledge before it stays away until it is broken. */
template <class W> inline void pointer_init(Ent e, W& w) {
    e.u8(0x54) = 2;
    const Ent ledge = w.entity(w.slot(e)-1);
    if (w.is(ledge, kCollapsingPlatform)) ledge.u8(0x54) = 0;
    set_state(e, kState, kPointerWait);
    pointer_wait(e, w);
}
template <class W> inline void pointer_shot(Ent e, W& w) {
    const Box b = box(w.st(kPointer), 0xc);
    if (!w.on_screen_now(e)) {
        w.reset(e);
        return;
    }
    step(e);
    w.process(e, kPointerSprite);
    const int layers = w.zone().u8(0x240);
    if (w.tile_collision(e, layers, 0, 0, 0, b.bottom*0x2000, true)||w.tile_collision(e, layers, 1, 0, b.right*0x2000, 0, true)||
        w.tile_collision(e, layers, 2, 0, 0, b.top*0x2000, true)||w.tile_collision(e, layers, 3, 0, b.left*0x2000, 0, true)) {
        w.reset(e);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        // A big bubble round a player turns it away as the bubble shield does.
        const std::uint8_t shield = p.u8(0xe8);
        if (w.in_bubble(p)) p.u8(0xe8) = 2;
        if (shot_touch(p, e, b, w)==1) w.projectile_hurt(p, e);
        p.u8(0xe8) = shield;
    });
}
template <class W> inline void pointer_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kPointerFire: pointer_fire(e, w); break;
        case kPointerWait: pointer_wait(e, w); break;
        case kPointerInit: pointer_init(e, w); break;
        case kPointerShot: pointer_shot(e, w); break;
        default: break;
    }
}
template <class W> inline void pointer_stage_load(W& w) {
    const Static st = w.st(kPointer);
    st.u16(kPointerFrames) = w.sprites_of("3K_HCZ/Pointer.bin");
    st.u16(kPointerSfx) = w.sfx("Stage/Shot.wav");
    box_put(st, 4, {-12, -9, 12, 12});
    box_put(st, 0xc, {-3, -3, 3, 3});
    w.badnik_class(kPointer, 1, 1, 1);
}
inline void pointer_static_load(Static st) {
    std::memset(st.p, 0, 0x14);
    st.u32(0x14) = 0xffffffff;
}

// Bunbun. The body's animation: 0 the big one, 1 the small one it tows.

template <class W> inline void bunbun_create(Ent e, W& w) {
    const int frames = w.st(kBunbun).u16(kBunFrames);
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.i32(kBunStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kBunStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(kSide) = 0;
    e.u8(0x5b) = 1;
    e.i32(0x2c) = 0x80;
    e.i32(kBunTimer) = 16;
    e.i32(kBunDarts) = -1;
    w.anim(e, kBunBody, frames, 0, true, 0);
    w.anim(e, kBunWings, frames, 2, true, 0);
    set_state(e, kState, kBunInit);
}
/** the wings half see-through. */
template <class W> inline void bunbun_draw(Ent e, W& w) {
    w.draw(e, kBunBody);
    e.u8(0x5c) = 2;
    w.draw(e, kBunWings);
    e.u8(0x5c) = 0;
}
/** back to its start once that is off the screen as well; a small one is gone. */
template <class W> inline void bunbun_off(Ent e, W& w) {
    if (!gone(e, kBunStart, w)) return;
    if (e.u16(kBunBody+0xc)!=0) {
        w.reset(e);
        return;
    }
    go_home(e, kBunStart);
    bunbun_create(e, w);
}
template <class W> inline bool bunbun_bounce(Ent e, int axis, W& w) {
    const Ref<std::int32_t> v = e.i32(0x18+4*axis);
    const int layers = w.zone().u8(0x240), ahead = v>0 ? 0x90000 : -0x90000;
    const auto hits = [&](int side) {
        return axis==0 ? w.tile_collision(e, layers, 0, 0, ahead, side, false) : w.tile_collision(e, layers, 0, 0, side, ahead, false);
    };
    const bool one = hits(-0x80000), two = hits(0x80000);
    if (!one&&!two) return false;
    v = less(0, v);
    return true;
}
/** Towards @p to by @p speed up a frame, up to 2 px, over the water and (unless passThrough) off the tiles. */
inline void bunbun_fly(Ent e, Ent to, int speed) {
    const auto pull = [&](int axis) {
        const bool ahead = to.i32(8+4*axis)>=e.i32(8+4*axis);
        const Ref<std::int32_t> v = e.i32(0x18+4*axis);
        v += ahead ? speed : -speed;
        v = ahead ? std::min<std::int32_t>(v, 0x20000) : std::max<std::int32_t>(v, -0x20000);
        return ahead;
    };
    e.u8(kSide) = pull(0);
    pull(1);
}
template <class W> inline void bunbun_turns(Ent e, W& w) {
    if (e.i32(0x1c)>0&&e.i32(0xc)>less(w.st(kWater).i32(4), 0x80000)) e.i32(0x1c) = less(0, e.i32(0x1c));
    if (e.i32(kBunPass)!=0) return;
    const int first = apart(e.i32(0x18), 0)>apart(e.i32(0x1c), 0) ? 0 : 1;
    if (!bunbun_bounce(e, first, w)) bunbun_bounce(e, 1-first, w);
}
/** hovers; then a dart of 96 frames, or, as they are used up, away. */
template <class W> inline void bunbun_delay(Ent e, W& w) {
    const bool due = e.i32(kBunTimer)==0;
    e.i32(kBunTimer) -= 1;
    if (due) {
        const bool last = e.i32(kBunDarts)==0;
        e.i32(kBunDarts) -= 1;
        if (!last) {
            e.i32(0x1c) = -0x10000;
            e.i32(kBunTimer) = 0x60;
            set_state(e, kState, kBunMoveTo);
        } else {
            e.i16(0x1a) = static_cast<std::int16_t>(w.rand(-2, 3));
            e.i16(0x1e) = static_cast<std::int16_t>(w.rand(-2, 3));
            if ((e.i32(0x18)|e.i32(0x1c))==0) e.i32(0x18) = -0x20000;
            e.i32(0x1c) = -0x20000;   // up in any case
            set_state(e, kState, kBunLeave);
        }
    }
    w.process(e, kBunWings);
    breakable(e, kBunbun, w);
    bunbun_off(e, w);
}
template <class W> inline void bunbun_leave(Ent e, W& w) {
    step(e);
    w.process(e, kBunWings);
    if (e.u16(kBunBody+0xc)==0) breakable(e, kBunbun, w);
    bunbun_off(e, w);
}
/** the small one is made. */
template <class W> inline void bunbun_init(Ent e, W& w) {
    const int frames = w.st(kBunbun).u16(kBunFrames);
    e.u8(0x54) = 2;
    e.i32(0x18) = e.i32(0x1c) = 0;
    Ent mini = w.create(kBunbun, 1, e.i32(8), e.i32(0xc));
    w.anim(mini, kBunBody, frames, 1, true, 0);
    w.anim(mini, kBunWings, frames, 3, true, 0);
    mini.u8(0x54) = 2;
    mini.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    mini.u16(kBunLeader) = static_cast<std::uint16_t>(w.slot(e));
    mini.i32(kBunPass) = static_cast<std::int32_t>(e.i32(kBunPass));
    mini.i32(0x44) = 1;
    set_state(mini, kState, kBunMini);
    set_state(e, kState, kBunDelay);
    bunbun_delay(e, w);
}
/** after its leader, or a big one near it; without one away. A leader back at its start makes another. */
template <class W> inline void bunbun_mini(Ent e, W& w) {
    step(e);
    Ent leader = w.entity(e.u16(kBunLeader));
    bool follows = w.is(leader, kBunbun);
    if (!follows) {
        const Static st = w.st(kBunbun);
        e.u16(kBunLeader) = 0;
        w.each(kBunbun, false, [&](Ent o) -> bool {
            if (o.u16(kBunBody+0xc)!=0||w.touch_boxes(o, box(st, 4), e, box(st, 0xc))!=1) return true;
            e.u16(kBunLeader) = static_cast<std::uint16_t>(w.slot(o));
            leader = o;
            follows = true;
            return false;
        });
    }
    if (follows) {
        bunbun_fly(e, leader, 0x2000);
        bunbun_turns(e, w);
    } else {
        e.i32(0x18) = w.rand(-2, 3)*0x10000;
        e.i32(0x1c) = w.rand(-2, 3)*0x10000;
        if ((e.i32(0x18)|e.i32(0x1c))==0) e.i32(0x18) = e.i32(0x1c) = -0x20000;
        set_state(e, kState, kBunLeave);
    }
    w.process(e, kBunWings);
    if (e.u16(kBunLeader)!=0&&leader.u64(kState)==kBunInit) w.reset(e);
}
template <class W> inline void bunbun_move_to(Ent e, W& w) {
    step(e);
    bunbun_fly(e, nearest(e, w), 0x1000);
    bunbun_turns(e, w);
    const bool due = e.i32(kBunTimer)==0;
    e.i32(kBunTimer) -= 1;
    if (due) {
        e.i32(kBunTimer) = w.rand(0, 32);
        set_state(e, kState, kBunDelay);
        e.i32(0x18) = e.i32(0x1c) = 0;
        e.u8(kSide) = 0;
    }
    w.process(e, kBunWings);
    breakable(e, kBunbun, w);
    bunbun_off(e, w);
}
template <class W> inline void bunbun_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kBunDelay: bunbun_delay(e, w); break;
        case kBunLeave: bunbun_leave(e, w); break;
        case kBunInit: bunbun_init(e, w); break;
        case kBunMini: bunbun_mini(e, w); break;
        case kBunMoveTo: bunbun_move_to(e, w); break;
        default: break;
    }
}
template <class W> inline void bunbun_stage_load(W& w) {
    const Static st = w.st(kBunbun);
    st.u16(kBunFrames) = w.sprites("Bunbun.bin");
    box_put(st, 4, {-8, -8, 8, 8});
    box_put(st, 0xc, {-64, -64, 64, 64});
    w.badnik_class(kBunbun, 1, 1, 1);
}
inline void frames14_static_load(Static st) {   // Kapukapu's too
    std::memset(st.p, 0, 0x14);
    st.u16(0x14) = 0xffff;
}

// Kapukapu.

template <class W> inline void kapukapu_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260)+1);
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.i32(kKapuStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kKapuStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(0x5b) = 1;
    w.anim(e, kKapuSprite, w.st(kKapukapu).u16(kKapuFrames), 0, true, 0);
    set_state(e, kState, kKapuInit);
}
/** The held player's own inputs back. */
inline void kapukapu_inputs(Ent p) {
    const std::uint64_t input = p.u64(kPInput);
    if (input==kHeldP1) set_state(p, kPInput, kInputP1);
    else if (input==kHeldP2) set_state(p, kPInput, kInputP2);
    else if (input==kHeldAI) set_state(p, kPInput, kInputAI);
}
template <class W> inline void kapukapu_off(Ent e, W& w) {
    if (!gone(e, kKapuStart, w)) return;
    go_home(e, kKapuStart);
    if (e.u64(kKapuPlayer)!=0) kapukapu_inputs(entity_at(e.u64(kKapuPlayer)));
    e.u8(kKapuBite) = 0;
    e.i32(0x44) = 0;
    kapukapu_create(e, w);
}
/** it drops. */
template <class W> inline void kapukapu_drop(Ent e, W& w) {
    w.anim(e, kKapuSprite, w.st(kKapukapu).u16(kKapuFrames), 1, true, 0);
    e.i32(0x18) = e.u8(kSide)!=0 ? -0x20000 : 0x20000;
    e.i32(0x1c) = -0x20000;
    set_state(e, kState, kKapuFall);
}
template <class W> inline void kapukapu_release(Ent e, Ent p, W& w) {
    e.u64(kKapuPlayer) = 0;
    kapukapu_inputs(p);
    kapukapu_drop(e, w);
}
/** destroyed by an attack; else it bites the first player whose middle it touches, blinking or not (the timer
 * is 1 meanwhile, so that no hit comes of it). */
template <class W> inline void kapukapu_touch(Ent e, W& w) {
    const Static st = w.st(kKapukapu);
    w.each(kPlayer, false, [&](Ent p) -> bool {
        if (w.check(kBadnikTouch, p, e, box(st, 4))!=1) return true;
        const std::int32_t blink = p.i32(kPBlink);
        p.i32(kPBlink) = 1;
        if (!w.badnik_break(p, e, 1)&&w.check(kTouch, p, e, box(st, 0xc))==1) {
            e.u64(kKapuPlayer) = p.address();
            for (int i : {0, 4}) e.i32(kKapuOffset+i) = less(e.i32(8+i), p.i32(8+i)) & ~0xffff;
            e.u8(kKapuPlayerSide) = static_cast<std::uint8_t>(p.u8(kSide));
            // The first player is held. A second one's and a sidekick's inputs are set to what they are.
            const std::uint64_t input = p.u64(kPInput);
            if (input==kInputP1) set_state(p, kPInput, kHeldP1);
            else if (input==kInputP2||input==kInputAI) set_state(p, kPInput, input);
            e.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)+1);
            e.i32(0x44) = 1;
            set_state(e, kState, kKapuHold);
        }
        p.i32(kPBlink) = blink;
        return false;
    });
}
/** holds on; a ring a second, a hit without one; six turns of left and right, each in 64 frames, shake it off. */
template <class W> inline void kapukapu_hold(Ent e, W& w) {
    const int frames = w.st(kKapukapu).u16(kKapuFrames);
    if (w.zone().i32(0x14c)%4==0) w.anim(e, kKapuSprite, frames, e.u16(kKapuSprite+0xc)^1, true, 0);
    if (e.u64(kKapuPlayer)==0) {
        kapukapu_drop(e, w);
        return;
    }
    const Ent p = entity_at(e.u64(kKapuPlayer));
    if (p.u16(0x144)==0xf) {   // hurt
        kapukapu_release(e, p, w);
        return;
    }
    e.u8(kKapuBite) += 1;
    if (e.u8(kKapuBite)>=60) {
        e.u8(kKapuBite) = 0;
        if (p.i32(0xd0)==0||p.i32(0x20c)==1) {
            w.hurt(p);
            p.i32(0x18) = p.i32(8)>e.i32(8) ? 0x20000 : -0x20000;
            kapukapu_release(e, p, w);
            return;
        }
        p.i32(0xd0) -= 1;
        w.ring_sound();
    }
    e.i32(8) = less(e.i32(kKapuOffset), less(0, p.i32(8)));
    e.i32(0xc) = less(e.i32(kKapuOffset+4), less(0, p.i32(0xc)));
    if (p.u8(kSide)!=e.u8(kKapuPlayerSide)) e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide)^1);
    e.u8(kKapuPlayerSide) = static_cast<std::uint8_t>(p.u8(kSide));
    const int left = p.i32(0x2b0)==1, right = p.i32(0x2b4)==1;
    if (e.u16(kKapuKey)==0) {
        if (left||right) {
            e.u16(kKapuKey) = left ? 1 : 2;
            e.u16(kKapuShake) = 64;
        }
    } else if (e.u16(kKapuShake)==0) {
        e.i32(kKapuShakes) = 0;   // the key too
    } else {
        e.u16(kKapuShake) -= 1;
        const int key = left|right<<1;
        if (key!=0&&key!=3&&key!=e.u16(kKapuKey)) {
            e.u16(kKapuShakes) += 1;
            e.u16(kKapuKey) = static_cast<std::uint16_t>(key);
            if (e.u16(kKapuShakes)>=6) kapukapu_release(e, p, w);
        }
    }
    kapukapu_off(e, w);
}
template <class W> inline void kapukapu_chase(Ent e, W& w) {
    w.process(e, kKapuSprite);
    const Ent p = nearest(e, w);
    const Ref<std::int32_t> vx = e.i32(0x18), vy = e.i32(0x1c);
    if (e.i32(8)<p.i32(8)) {
        vx += 0x800;
        if (vx>0x20000) vx = 0x20000;
    } else {
        vx += -0x800;
        if (vx<-0x20000) vx = -0x20000;
    }
    e.i32(0xc) += e.i32(0xc)<p.i32(0xc) ? 0x2000 : -0x2000;
    e.u8(kSide) = vx>0;
    if (vy>0) vy = std::max(vy-0x3800, 0);
    step(e);
    if (e.i32(0xc)<w.st(kWater).i32(4)&&!in_pool(e, w.water_centre(), w)) {   // out of the water: a leap
        vx = e.u8(kSide)!=0 ? 0x20000 : -0x20000;
        vy = -0x40000;
        set_state(e, kState, kKapuJump);
    }
    kapukapu_touch(e, w);
    kapukapu_off(e, w);
}
template <class W> inline void kapukapu_jump(Ent e, W& w) {
    w.process(e, kKapuSprite);
    step(e);
    e.i32(0x1c) += 0x1800;
    if (e.i32(0xc)>=w.st(kWater).i32(4)) set_state(e, kState, kKapuChase);
    else
        w.each(kWater, false, [&](Ent pool) {
            if (pool.u8(kWaterType)==1&&w.touch_boxes(pool, box(pool, kWaterBox), e, w.water_centre())==1) set_state(e, kState, kKapuChase);
        });
    kapukapu_touch(e, w);
    kapukapu_off(e, w);
}
template <class W> inline void kapukapu_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kKapuHold: kapukapu_hold(e, w); break;
        case kKapuInit:
            e.u8(0x54) = 2;
            e.i32(0x18) = -0x10000;
            set_state(e, kState, kKapuChase);
            [[fallthrough]];
        case kKapuChase: kapukapu_chase(e, w); break;
        case kKapuFall:
            step(e);
            e.i32(0x1c) += 0x3800;
            kapukapu_off(e, w);
            break;
        case kKapuJump: kapukapu_jump(e, w); break;
        default: break;
    }
}
template <class W> inline void held_input(Ent p, std::uint64_t held, W& w) {
    w.run_input(p, held==kHeldP1 ? kInputP1 : held==kHeldP2 ? kInputP2 : kInputAI);
    if (held==kHeldP1&&p.u64(0xf0)==kPlayerStatic) return;
    p.i32(kPUp) = p.i32(kPUp+4) = 0;
    p.i32(kPJump) = p.i32(kPJump+4) = 0;
    if (held==kHeldAI&&p.u64(kPInput)==kInputP2) set_state(p, kPInput, kHeldP2);
    if (held==kHeldP2&&p.u64(kPInput)==kInputAI) set_state(p, kPInput, kHeldAI);
}
template <class W> inline void kapukapu_stage_load(W& w) {
    const Static st = w.st(kKapukapu);
    st.u16(kKapuFrames) = w.sprites("Kapukapu.bin");
    box_put(st, 4, {-8, -12, 2, 12});
    box_put(st, 0xc, {-1, -1, 1, 1});
    w.badnik_class(kKapukapu, 1, 1, 1);
}

// Puff.

template <class W> inline void puff_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x54) = 4;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.i32(kPuffStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kPuffStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(kPuffStartSide) = static_cast<std::uint8_t>(e.u8(kSide));
    e.u8(0x5b) = 1;
    w.anim(e, kPuffSprite, w.st(kPuff).u16(kPuffFrames), 0, true, 0);
    set_state(e, kState, kPuffInit);
}
/** a quarter px a frame, turning every 256, up and down on a sine. */
template <class W> inline void puff_move(Ent e, W& w) {
    const Static st = w.st(kPuff);
    e.i32(8) += e.i32(0x18);
    e.u16(kPuffTimer) -= 1;
    if (e.u16(kPuffTimer)==0) {
        e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide)^1);
        e.i32(0x18) = less(0, e.i32(0x18));
        e.u16(kPuffTimer) = 0x100;
    }
    e.i32(0xc) += w.sin256(e.i32(0x28))*32;
    e.i32(0x28) = (e.i32(0x28)+2) & 0xff;
    w.process(e, kPuffSprite);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, box(st, 4))!=1) return;
        // Blown up (its third frame) it hurts whoever is not invincible, blinking or dropping as Mighty.
        if (e.i32(kPuffSprite+8)==2&&p.i32(0x1c4)==0&&p.i32(kPBlink)==0&&p.u64(0xf0)!=kHammerDrop) w.hit(p, e);
        else w.badnik_break(p, e, 1);
    });
    if (!gone(e, kPuffStart, w)) return;
    go_home(e, kPuffStart);
    e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kPuffStartSide));
    puff_create(e, w);
}
/** out of the water it is gone. */
template <class W> inline void puff_init(Ent e, W& w) {
    bool wet = false;
    w.each(kWater, false, [&](Ent pool) -> bool {
        wet = pool.u8(kWaterType)==1&&w.touch_boxes(pool, box(pool, kWaterBox), e, box(w.st(kPuff), 4))==1;
        return !wet;
    });
    if (!wet&&e.i32(0xc)<w.st(kWater).i32(4)) {
        w.reset(e);
        return;
    }
    e.u8(0x54) = 2;
    e.u16(kPuffTimer) = 0x80;
    e.i32(0x18) = e.u8(kSide)!=0 ? 0x4000 : -0x4000;
    set_state(e, kState, kPuffMove);
    puff_move(e, w);
}
template <class W> inline void puff_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kState);
    if (state==kPuffInit) puff_init(e, w);
    else if (state==kPuffMove) puff_move(e, w);
}
template <class W> inline void puff_stage_load(W& w) {
    const Static st = w.st(kPuff);
    st.u16(kPuffFrames) = w.sprites("Puff.bin");
    box_put(st, 4, {-16, -6, 16, 6});
    w.badnik_class(kPuff, 1, 1, 1);
}
inline void puff_static_load(Static st) {
    std::memset(st.p, 0, 0xc);
    st.u16(kPuffFrames) = 0xffff;
}

template <class W> inline void yadorin_create(Ent e, int part, W& w) {
    const int frames = w.st(kYadorinJet).u16(kYadFrames);
    e.u8(0x120) = 0;
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.i32(kYadStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kYadStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(kYadStartSide) = static_cast<std::uint8_t>(e.u8(kSide));
    e.u8(0x5b) = 1;
    if (part!=0) e.i32(kYadPart) = part;
    switch (e.i32(kYadPart)) {
        case 0:
            w.anim(e, kYadBody, frames, 0, false, 0);
            set_state(e, kState, kYadInit);
            set_state(e, kYadTouch, kYadBodyTouch);
            break;
        case 1:
            e.u8(0x54) = 2;
            w.anim(e, kYadBody, frames, 1, false, 0);
            w.anim(e, kYadShell, frames, 3, false, 0);
            set_state(e, kState, kYadShellWait);
            set_state(e, kYadTouch, kYadShellTouch);
            break;
        case 2:
            e.u8(0x54) = 2;
            w.anim(e, kYadBody, frames, 4, false, 0);
            set_state(e, kState, kYadEmber);
            break;
        default: break;
    }
}
template <class W> inline void yadorin_draw(Ent e, W& w) {
    w.draw(e, kYadBody);
    w.draw(e, kYadShell);
}
/** its action at an edge or a wall: a turn 15 frames later. */
inline void yadorin_turn(Ent e) {
    if (e.u64(kState)!=kYadTurning) {
        std::memcpy(e.at(kYadKept), e.at(kState), 16);
        set_state(e, kState, kYadTurning);
    }
    e.i32(kYadTimer) = 15;
}
/** -1 towards the left as it is drawn, else 1: where a flipped part of it lies. */
inline int yadorin_way(Ent e) { return flipped(e) ? -1 : 1; }
/** The shell's place on @p crab. */
inline void yadorin_shell_at(Ent e, Ent crab) {
    e.i32(8) = static_cast<std::int32_t>(crab.i32(8));
    e.i32(0xc) = static_cast<std::int32_t>(crab.i32(0xc));
    e.i32(8) += static_cast<std::int64_t>(yadorin_way(crab))*e.i32(kYadShellX);
    e.i32(0xc) += upside(crab) ? -static_cast<std::int64_t>(e.i32(kYadShellY)) : static_cast<std::int64_t>(e.i32(kYadShellY));
    e.u8(kSide) = static_cast<std::uint8_t>(crab.u8(kSide));
    e.u8(0x57) = static_cast<std::uint8_t>(crab.u8(0x57)-1);
}
/** towards the first player, half a px a frame, with its shell. */
template <class W> inline void yadorin_init(Ent e, W& w) {
    e.u8(0x54) = 2;
    e.i32(kYadPause) = 0x80;
    e.i32(kYadTimer) = 0x40;
    if (w.entity(0).i32(8)<e.i32(8)) {
        e.i32(0x18) = -0x8000;
        e.u8(kSide) &= 0xfe;
    } else {
        e.i32(0x18) = 0x8000;
        e.u8(kSide) |= 1;
    }
    const bool hidden = e.i32(kYadHidden)==1;
    if (hidden) e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25c)+1);
    set_state(e, kState, hidden ? kYadWaitEmerge : kYadMeander);
    set_state(e, kYadAction, kYadTurn);
    if (hidden) e.i32(0x4c) = 0;
    e.u8(kYadLaunch) = 0;
    Ent shell = w.create(kYadorinJet, 1, e.i32(8), e.i32(0xc));
    e.u16(kYadOther) = static_cast<std::uint16_t>(w.slot(shell));
    shell.u16(kYadOther) = static_cast<std::uint16_t>(w.slot(e));
    shell.i16(kYadShellX+2) = -4;
    yadorin_shell_at(shell, e);
    shell.i32(0x44) = 1;
}
/** Along the ground by its speed; where it ends, steps or a wall, back and its action. @p up: its time is not over. */
template <class W> inline void yadorin_walk(Ent e, bool timed, W& w) {
    w.process(e, kYadBody);
    step(e);
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    const bool ground = w.tile_grip(e, w.zone().u8(0x240), 0, 0, e.i32(0x18), 0x100000, 0x18);
    bool on = true;
    if (timed) {
        on = e.i32(kYadTimer)>0;
        e.i32(kYadTimer) -= 1;
    }
    const int down = static_cast<std::int16_t>(e.u16(0xe)-(static_cast<std::uint32_t>(y)>>16));
    if (on&&ground&&down>=-1&&down<=11) return;
    e.i32(8) = x;
    e.i32(0xc) = y;
    if (next_state(e, kYadAction)==kYadTurn) yadorin_turn(e);
}
/** a player behind it, less than 96 px away along x: it turns, and its shell takes off 15 frames later. */
template <class W> inline void yadorin_meander(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (apart(e.i16(0xa), p.i16(0xa))<0x60&&(flipped(e) ? p.i32(8)>e.i32(8) : p.i32(8)<e.i32(8))) {
        set_state(e, kState, kYadWaitLaunch);
        e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide)^1);
        e.i32(kYadTimer) = 15;
        e.i32(0x18) = flipped(e) ? 0x20000 : -0x20000;
        return;
    }
    yadorin_walk(e, true, w);
}
/** up on its jet, an ember every fourth frame; before the crab after 6. */
template <class W> inline void yadorin_shell_move(Ent e, W& w) {
    step(e);
    w.process(e, kYadShell);
    if (e.u8(0x57)==w.zone().u8(0x25e)) {
        e.i32(kYadTimer) += 1;
        if (e.i32(kYadTimer)>5) e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    }
    if ((w.zone().u8(0x14c) & 3)==0) {
        Ent ember = w.create(kYadorinJet, 2, less(e.i32(8), flipped(e) ? -0x40000 : 0x40000), less(e.i32(0xc), upside(e) ? 0x140000 : -0x140000));
        ember.i16(0xe) += 4;
        ember.i16(0xa) += w.rand(-4, 4);
        ember.i16(0xe) += w.rand(-4, 4);
        ember.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide));
        ember.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    }
    if (!w.on_screen_now(e)) w.reset(e);
}
/** on the crab's back, gone with it. */
template <class W> inline void yadorin_shell_wait(Ent e, W& w) {
    const Ent crab = w.entity(e.u16(kYadOther));
    if (!w.is(crab, kYadorinJet)||crab.u8(0x54)!=2) {
        w.reset(e);
        return;
    }
    yadorin_shell_at(e, crab);
    if (crab.u8(kYadLaunch)==0) return;
    e.i32(0x18) = flipped(crab) ? -0x10000 : 0x10000;
    e.i32(0x1c) = -0x40000;
    w.play(w.st(kYadorinJet).u16(kYadLaunchSfx));
    set_state(e, kState, kYadShellMove);
}
/** hidden until the first player is less than 96 px away along x; then out with five splashes. */
template <class W> inline void yadorin_wait_emerge(Ent e, W& w) {
    if (apart(e.i16(0xa), w.entity(0).i16(0xa))>=0x60) return;
    const Static st = w.st(kYadorinJet);
    set_state(e, kState, kYadEmerge);
    e.i32(kYadTimer) = 3;
    for (int i = 0; i<5; ++i) {
        Ent splash = w.create(kWater, kSplash, e.i32(8), e.i32(0xc));
        const std::int64_t dx = st.i32(kYadSplashes+8*i), dy = st.i32(kYadSplashes+4+8*i);
        splash.i32(8) += yadorin_way(e)*dx;
        splash.i32(0xc) += upside(e) ? -dy : dy;
        splash.u64(0x88) = 1;
        w.anim(splash, 0x108, st.u16(kYadFrames), 2, true, 0);
    }
    w.play(st.u16(kYadSplashSfx));
    e.i32(0x4c) = 1;
}
inline bool yadorin_over(Ent e) {
    e.i32(kYadTimer) -= 1;
    return e.i32(kYadTimer)<0;
}
template <class W> inline void yadorin_touch(Ent e, std::uint64_t state, W& w) {
    const Static st = w.st(kYadorinJet);
    if (state==kYadBodyTouch)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, box(st, 4))==1&&w.badnik_break(p, e, 0)) w.reset(e);
        });
    else if (state==kYadShellTouch)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, box(st, 0xc))==1) w.hit(p, e);
        });
}
template <class W> inline void yadorin_off(Ent e, W& w) {
    if (!gone(e, kYadStart, w)) return;
    go_home(e, kYadStart);
    e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kYadStartSide));
    e.u8(0x54) = 4;
    set_state(e, kState, kYadInit);
    if (e.i32(kYadHidden)==1) {
        e.i32(0x4c) = 0;
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25c)+1);
    }
}
template <class W> inline void yadorin_update(Ent e, W& w) {
    const bool crab = e.i32(kYadPart)==0;
    switch (next_state(e, kState)) {
        case kYadInit: yadorin_init(e, w); break;
        case kYadMeander: yadorin_meander(e, w); break;
        case kYadAniMove: yadorin_walk(e, false, w); break;
        case kYadShellMove: yadorin_shell_move(e, w); break;
        case kYadShellWait: yadorin_shell_wait(e, w); break;
        case kYadWaitEmerge: yadorin_wait_emerge(e, w); break;
        case kYadEmerge:
            if (!yadorin_over(e)) break;
            set_state(e, kState, kYadWaitMeander);
            e.i32(kYadTimer) = 15;
            e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
            break;
        case kYadWaitMeander:
            if (yadorin_over(e)) set_state(e, kState, kYadMeander);
            break;
        case kYadWaitLaunch:
            if (!yadorin_over(e)) break;
            set_state(e, kState, kYadAniMove);
            e.u8(kYadLaunch) = 1;
            e.u16(kYadBody+0x10) = static_cast<std::uint16_t>(3*e.u16(kYadBody+0x10));   // the crab runs three times as fast
            break;
        case kYadTurning:
            if (!yadorin_over(e)) break;
            std::memcpy(e.at(kState), e.at(kYadKept), 16);
            e.i32(0x18) = less(0, e.i32(0x18));
            e.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide)^1);
            e.i32(kYadTimer) = static_cast<std::int32_t>(e.i32(kYadPause));
            break;
        case kYadEmber:
            w.process(e, kYadBody);
            if (e.i32(kYadBody+8)==e.u16(kYadBody+0x16)-1) w.reset(e);
            break;
        default: break;
    }
    yadorin_touch(e, next_state(e, kYadTouch), w);
    if (crab) yadorin_off(e, w);
}
template <class W> inline void yadorin_stage_load(W& w) {
    const Static st = w.st(kYadorinJet);
    st.u16(kYadFrames) = w.sprites("YadorinJet.bin");
    box_put(st, 4, {-12, -12, 12, 12});
    box_put(st, 0xc, {-5, -31, 9, 2});
    box_put(st, 0x14, {-128, -512, 128, 512});
    st.u16(kYadLaunchSfx) = w.sfx("Stage/Launch.wav");
    st.u16(kYadSplashSfx) = w.sfx("Stage/Splash.wav");
    w.badnik_class(kYadorinJet, 1, 1, 1);
}
/** where the splashes are. */
inline void yadorin_static_load(Static st) {
    std::memset(st.p, 0, 0x4c);
    const int at[10] = {4, -8, -6, 0, 6, 0, 8, 0, -8, 0};
    for (int i = 0; i<10; ++i) st.i32(kYadSplashes+4*i) = at[i]*0x10000;
    for (int off : {kYadFrames, kYadLaunchSfx, kYadSplashSfx}) st.u16(off) = 0xffff;
}

}  // namespace s3k_badniks
