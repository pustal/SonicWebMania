// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "lbz_act_end.hpp"
#include "lbz_big_arm.hpp"

namespace s3k_lbz {

constexpr std::uint64_t kEggFalls = 0x24f610, kEggmanFlees = 0x24f790, kEggmanDrawn = 0x24e070, kBombFalls = 0x24e110, kBombBurns = 0x2509b0;
constexpr std::uint64_t kAfterResults = 0x24cd70, kAfterCapsule = 0x24cb60, kHUDLeaves = 0x1cfb80, kCheers = 0x1ec7a0, kFollowsLeader = 0x1e3a90;
constexpr int kActClearSlot = 0x10, kSkyBelow = 4, kSkyAbove = 5, kDebrisTimer = 0x10c, kFleesIn = 0x134, kFleesX = 0x118, kFleesY = 0x11c;
constexpr std::int32_t kAnywhere = 0x1fff0000, kSkySpeed = 0x3800;

/** The player cannot move, the other one follows him. */
template <class W> inline void egg_parks(W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        no_input(p);
        if (p.i32(0x20c)==0) return;
        set_state(p, 0x290, kFollowsLeader);
        w.no_join() = 1;
    });
}
inline void egg_anywhere(Ent d) {
    d.i32(0x20) = kAnywhere;
    d.i32(0x24) = kAnywhere;
    d.i32(0x44) = 1;
}

// --- BigArm falls apart ---
template <class W> inline void egg_creeper(std::int32_t vx, W& w) {
    const Ent c = w.create(kBigArm, 1, (w.screen(0x10)+w.screen(0))*0x10000, (w.screen(0xc)-0x20+w.screen(4))*0x10000);
    c.i32(0x18) = vx;
    s3k_flame_mobile::explosion_spawner(c, c.i32(8), c.i32(0xc), w.zone().u8(0x25f), 0x10, 0x10, 0xd2, 4, 2, w);
}
template <class W> inline void egg_begins(Ent e, W& w) {
    set_state(e, kArmState, kArmWatches);
    egg_creeper(-0x18000, w);
    egg_creeper(0x18000, w);
    egg_parks(w);
}
template <class W> inline void arm_breaks(Ent e, W& w) {
    const bool story = e.i32(kArmKind)==1;
    arm_moves(e);
    e.i32(0x1c) += kSkySpeed;
    if (e.u8(kArmHealth)==0xff&&e.i32(0x1c)>0&&w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0xf0000, true)) {
        e.u8(kArmHealth) -= 1;
        e.i32(kArmTimer) = 0;
        e.i32(0x50) = 0;
        e.i32(0x18) = e.i32(0x18)>>1;
        e.i32(0x1c) = -0x30000;
        w.shake(0, 0, 5, 2, 2);
        w.play(w.st(kBigArm).u16(kArmSfxHit));
        constexpr int pieces[5][2] = {{9, 0}, {10, 1}, {11, 5}, {12, 4}, {13, 2}};
        for (const auto& p : pieces) arm_piece(e, p[0], e.u8(0x57), e.i32(8), e.i32(0xc), p[1], w);
        if (story) {
            egg_begins(e, w);
            return;
        }
    }
    if (e.i16(0xe)<=w.screen(0xc)+0xc0+w.screen(4)) return;
    if (e.i32(kArmKind)!=0) {
        egg_begins(e, w);
        return;
    }
    e.i32(kArmTimer) += 1;
    if (e.i32(kArmTimer)==0x1e) w.music_transition(0, kTrackFades);
    if (e.i32(kArmTimer)<0x5a) return;
    e.i32(kArmTimer) = 0;
    w.next_act() = 0;
    w.scene(kSceneTakeover) = 0;
    const Ent capsule = w.create_with(kCapsule, 1, static_cast<std::int16_t>(w.screen(8)/2+w.screen(0))*0x10000, static_cast<std::int16_t>(w.screen(4))*0x10000);
    capsule.u16(0xe) += -(w.frame_height(capsule, 0x150)/2);
    capsule.u16(0xe) += -w.frame_height(capsule, 0x1b0);
    capsule.i32(0x1d8) = 1;
    if (w.second_act()) {
        w.zone().i32(0x18) = 1;
        set_state(w.zone(), 8, kAfterCapsule);
    }
    set_state(e, kArmState, 0);
}
/** to 125 px beside the screen's middle, then up. */
template <class W> inline void arm_creeps(Ent e, W& w) {
    constexpr int kFar = 0x7d;
    arm_moves(e);
    const int middle = w.screen(0x10)+w.screen(0);
    const auto stops = [&](int x) {
        e.i16(0xa) = static_cast<std::int16_t>(x);
        e.i32(0x18) = 0;
        e.i32(0x1c) = -0x18000;
    };
    if (e.i16(0xa)<middle-kFar) stops(middle-kFar);
    if (e.i16(0xa)>middle+kFar) stops(middle+kFar);
}

// --- The Death Egg ---
/** Player 1 walks to the screen's middle and looks up. */
template <class W> inline void egg_watched(W& w) {
    const Ent p = w.entity(0);
    const int middle = w.screen(0x10)+w.screen(0), x = p.i16(0xa);
    if (x<middle&&p.i32(0x2b0)!=1) {
        p.i32(0x2b4) = 1;
    } else if (x>middle&&p.i32(0x2b4)!=1) {
        p.i32(0x2b0) = 1;
    } else {
        p.i32(0x18) = 0;
        p.i32(0x34) = 0;
        no_input(p);
        p.i32(0x2a8) = 1;
        p.i16(0xa) = static_cast<std::int16_t>(middle);
        p.u8(0x56) = 0;
    }
    const Ent mate = w.entity(1);
    if (!w.is(mate, kPlayer)) return;
    for (int i = 0; i<16; ++i) w.player_key(0x118c+2+8*i) = static_cast<std::uint16_t>(p.i16(0xa)-0x10);   // the way he follows
    if (mate.i32(0x18)==0) mate.u8(0x56) = 0;
}
/** One of its small pieces falls from the screen's top, later and later. */
template <class W> inline void egg_rains(Ent e, W& w) {
    e.i32(kArmDebrisAt) += 1;
    const std::int32_t every = e.i32(kArmDebris);
    if (e.i32(kArmDebrisAt)<every) return;
    e.i32(kArmDebrisAt) = 0;
    e.i32(kArmDebris) = every+2;
    const int y = w.screen(4)-0x10, x = w.rand_zone(0, w.screen(8)+1)+w.screen(0);
    const Ent d = w.create(kDebris, 2, x*0x10000, y*0x10000);
    const int frame = w.rand_zone(0, 5);
    w.anim(d, 0x70, w.st(kBigArm).u16(kEggSprites), 2, true, frame);
    d.u8(0x56) = static_cast<std::uint8_t>(w.rand_zone(0, 4));
    d.i32(0xf4) = kSkySpeed;
    d.u8(0x57) = static_cast<std::uint8_t>(w.rand_zone(1, w.zone().u8(0x25e)+1));
}
template <class W> inline void egg_burns(W& w) {
    const int half = w.screen(0x10)/2, group = w.zone().u8(0x25f);
    for (int x : {8+half, w.screen(0x10)-8+half})
        s3k_flame_mobile::explosion_spawner(Ent{nullptr}, (w.screen(0)+x)*0x10000, (w.screen(4)+0x10)*0x10000, group, half, 0x10, 0xf0, 3, 2, w);
}
/** The Death Egg itself and six flames. */
template <class W> inline void egg_appears(W& w) {
    const int sprites = w.st(kBigArm).u16(kEggSprites);
    w.layer_group(w.ground_layer(), 0x10);
    const std::int32_t x = (w.screen(0)+0x60+w.screen(0x10))*0x10000, y = (w.screen(4)-0x30)*0x10000;
    const Ent egg = w.create(kDebris, 2, x, y);
    w.anim(egg, 0x70, sprites, 0, true, 0);
    set_state(egg, 0x60, kEggFalls);
    egg.u8(0x57) = 1;
    egg_anywhere(egg);
    constexpr struct { int frame, turned, x, y; std::int32_t vy; } parts[6] = {{0, 0, -0x10, 0x28, 0x1400}, {0, 0, -0x70, 0x10, 0x1800},
                                                                                {1, 0, -0x48, 0x28, 0x1c00}, {1, 1, 0x18, 0x10, 0x2000},
                                                                                {1, 2, -0x24, -8, 0x2400},   {1, 3, -0x50, 0x1c, 0x2800}};
    for (const auto& p : parts) {
        const Ent d = w.create(kDebris, 1, x+p.x*0x10000, y+p.y*0x10000);
        w.anim(d, 0x70, sprites, 1, true, p.frame);
        d.u8(0x56) = static_cast<std::uint8_t>(p.turned);
        d.i32(0x1c) = p.vy;
        d.u8(0x57) = 1;
        egg_anywhere(d);
    }
}
template <class W> inline void arm_watches(Ent e, W& w) {
    egg_watched(w);
    if (e.i16(0xe)<w.screen(0xc)+0xc0+w.screen(4)) {
        arm_moves(e);
        e.i32(0x1c) += kSkySpeed;
    }
    if (e.i32(kArmTimer)>=0xf0&&e.i32(kArmTimer)<0x258) egg_rains(e, w);
    e.i32(kArmTimer) += 1;
    const std::int32_t time = e.i32(kArmTimer);
    const Static setup = w.st(kLBZSetup);
    if (time==0xd2) {
        egg_burns(w);
    } else if (time==0x12c) {
        if (w.has(kLBZSetup)) {
            setup.i32(0x38) = 0xc000;
            setup.i32(0x30) = 0xe0;
        }
    } else if (time==0x258) {
        setup.i32(0x40) = 1;
    } else if (time>0x1b8&&time<0x33e) {
        e.i32(0x1c) += 0xe0;
        if (e.i32(0x1c)>kSkySpeed) e.i32(0x1c) = kSkySpeed;
        w.layer(kSkyAbove, 0x1c) += e.i32(0x1c);
        if (time==0x302) egg_appears(w);
    } else if (time==0x3ac) {
        e.i32(kArmTimer) = 0;
        w.music_track(6, "3K/Victory.ogg", 0xb00e7);
        w.music_transition(6, kTrackFades);
        w.no_music() = 1;
        set_state(e, kArmState, kArmSky);
        w.palette_copy(6, 0x40, 0, 0x90, 0x10);
    }
}
/** it burns. */
template <class W> inline void egg_falls(Ent e, W& w) {
    e.i32(0xc) += 0x1c00;
    e.i32(kFleesY) += 1;
    if ((e.u8(kFleesY) & 0xf)!=0) return;
    const int sprites = w.st(kBigArm).u16(kEggSprites), dy = w.rand_zone(-12, 13), dx = w.rand_zone(-12, 13);
    const std::int32_t x = e.i32(8)+dx*0x10000, y = e.i32(0xc)+dy*0x10000;
    const Ent flame = w.create(kDebris, 1, x, y);
    w.anim(flame, 0x70, sprites, 3, true, 0);
    flame.u8(0x57) = 2;
    const Ent smoke = w.create(kDebris, 1, x, y);
    w.anim(smoke, 0x70, sprites, 4, true, 0);
    smoke.i32(0x1c) = -0x4000;
    smoke.i32(kDebrisTimer) = 0x80;
    smoke.u8(0x57) = 2;
}

// --- The results and the sky ---
template <class W> inline void arm_to_sky(Ent e, W& w) {
    if (e.i32(kArmFade)>0) {
        arm_sky(e, -4, w);
        return;
    }
    if (e.i32(kArmTimer)==0) {
        w.each(kPlayer, false, [&](Ent p) {
            set_state(p, 0xf0, kCheers);
            set_state(p, 0x100, 0);
            set_state(p, 0x110, 0);
            w.anim(p, 0x138, p.u16(0x190), 0x1f, true, 0);
        });
    }
    e.i32(kArmTimer) += 1;
    const std::int32_t time = e.i32(kArmTimer);
    if (time==0x69) {
        w.next_act() = 0;
        w.scene(kSceneTakeover) = 0;
        w.long_wait() = 1;
        w.reset_slot(kActClearSlot, kActClear);
        set_state(w.zone(), 8, kAfterResults);
    } else if (time==0x276) {   // until the results are over and Eggman is there
        if (e.i32(0x38)==0) {
            e.i32(0x1c) = 0;
            e.i32(0xc) = static_cast<std::int32_t>(w.zone().u32(0x170) << 16);
            e.u8(0x5d) = 0;
            e.i32(0x38) = 1;
        }
        bool flees = false;
        w.each(kDebris, true, [&](Ent d) { flees |= d.u64(0x60)==kEggmanFlees; });
        if (flees) w.music_transition(0, kTrackFades);
        else e.i32(kArmTimer) -= 1;
    } else if (time==0x50a) {
        w.set_scene("Presentation & Menus", "Halfway");
        w.fade_out(10, 0);
    } else if (time>0x4ce) {
        if (e.i32(0x1c)>-0x30000) e.i32(0x1c) -= 0x1c00;
        const std::int32_t vy = e.i32(0x1c);
        e.i32(0xc) += vy;
        w.each(kDebris, true, [&](Ent d) { d.i32(0xc) += vy/2+vy/4; });
        w.zone().i32(0x170) = e.i16(0xe);
        w.zone().i32(0x180) = w.screen(0xc)+e.i16(0xe);
        w.screen(4) = e.i16(0xe);
    }
}
template <class W> inline void after_results(W& w) {
    w.each(kHUD, false, [](Ent h) { set_state(h, 0x60, kHUDLeaves); });
    const Ent d = w.create(kDebris, 2, (w.screen(0)+0x14+w.screen(0x10))*0x10000, (w.screen(4)+0x120)*0x10000);
    w.anim(d, 0x70, w.st(kBigArm).u16(kEggSprites), (w.scene(kScenePlayers) & 0xff)==4 ? 6 : 5, true, 0);
    set_state(d, 0x60, kEggmanFlees);
    set_state(d, 0x138, kEggmanDrawn);
    egg_anywhere(d);
    d.i32(kFleesIn) = 0x20;
    d.u8(0x56) = 1;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x261));
    d.u8(0x54) = 2;
    d.i32(0x18) = -0x80000;
    d.i32(0x1c) = -0x4a000;
    d.u8(0x5b) = 5;
    d.i32(0x10) = 0x300;
    d.i32(0x14) = 0x300;
    d.u8(0x5d) = 0;
}
/** The players turn after him. */
template <class W> inline void fleeing_watched(Ent e, W& w) {
    const int time = e.i32(kDebrisTimer)-0xf;
    w.each(kPlayer, false, [&](Ent p) {
        const int frame = p.i32(0x36c)!=0 ? std::clamp(time/20, 0, 0x13) : 0xb-std::clamp(time/10, 0, 9);
        w.anim(p, 0x138, p.u16(0x190), 0x29, true, frame);
    });
}
template <class W> inline void eggman_flees(Ent e, W& w) {
    if (e.i32(kFleesIn)>0) {
        e.i32(kFleesIn) -= 1;
        if (e.i32(kFleesIn)!=0) return;
        w.play(w.st(kBigArm).u16(kArmSfxAway));
        w.each(kPlayer, false, [&](Ent p) { w.anim(p, 0x138, p.u16(0x190), 0x29, true, 1); });
        e.u8(0x5d) = 1;
    }
    if (e.i32(0x18)<0x8000) e.i32(0x18) += 0x2800;
    if (e.i32(0x1c)<0x4000) e.i32(0x1c) += 0xc00;
    if (e.i32(0x18)>0) {
        w.layer_group(kSkyBelow, 3);
        e.u8(0x57) = 2;
    }
    e.i32(kDebrisTimer) += 1;
    e.i32(kFleesX) += e.i32(0x18);
    e.i32(kFleesY) += e.i32(0x1c);
    const int off = 100/(e.i32(kDebrisTimer)+4);
    e.i32(8) = e.i32(kFleesX)-off;
    e.i32(0xc) = e.i32(kFleesY)-off;
    const int by = (e.i32(0x10)>0x1c0 ? 3 : 0);
    for (int scale : {0x14, 0x10}) e.i32(scale) -= e.i32(0x10)-by>0 ? by+1 : by;
    if (e.i32(0x10)<0x100) {   // to the falling Death Egg's height
        w.each(kDebris, true, [&](Ent d) {
            if (d.u64(0x60)!=kEggFalls) return;
            const std::int32_t to = d.i32(0xc), y = e.i32(kFleesY);
            if (e.i32(0xc)>to+0x40000) e.i32(kFleesY) = std::max(y-0x4000, to);
            else if (y<to) e.i32(kFleesY) = std::min(y+0x4000, to);
        });
    }
    w.process(e, 0x70);
    fleeing_watched(e, w);
}
/** him, and every other frame his vehicle's flame. */
template <class W> inline void fleeing_draw(Ent e, W& w) {
    w.draw(e, 0x70);
    if ((w.zone().u8(0x14c) & 1)==0) return;
    const int animation = static_cast<std::uint16_t>(e.u16(0x7c)-((w.scene(kScenePlayers) & 0xff)==4 ? 1 : 0)+2);
    w.draw_new(w.st(kBigArm).u16(kEggSprites), animation, e.i32(0x78), e.i32(8), e.i32(0xc));
}

// --- The other way ---
template <class W> inline void after_capsule(W& w) {
    w.each(kBigArm, true, [&](Ent e) {
        set_state(e, kArmState, kArmVisits);
        w.anim(e, kArmParts, 0xffff, 0, true, 0);
        e.i16(0xa) = static_cast<std::int16_t>(w.screen(0)+0x3c);
        e.i16(0xe) = static_cast<std::int16_t>(w.screen(4)-0x30);
        e.u8(0x56) = 1;
        e.u8(kArmHoverDown) = 1;
        e.i32(kArmHover) = 0xc000;
        e.i32(kArmHoverBy) = 0x1000;
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        e.i32(0x1c) = 0;
    });
    w.each(kPlayer, false, [&](Ent p) {
        set_state(p, 0xf0, kStandState);
        set_state(p, 0x100, kAirState);
        set_state(p, 0x110, kStandState);
    });
    egg_parks(w);
}
/** Player 1 walks to the screen's left first. */
template <class W> inline void arm_visits(Ent e, W& w) {
    const Ent p = w.entity(0);
    const std::int32_t vx = p.i32(0x18);
    const int place = w.screen(0)+0x54;
    if (p.i16(0xa)<=place&&vx>=0) {
        p.i32(0x2b4) = 1;
        return;
    }
    if (p.i16(0xa)>place&&vx<=0) {
        p.i32(0x2b0) = 1;
        return;
    }
    p.i32(0x18) = 0;
    p.i32(0x34) = 0;
    no_input(p);
    p.i32(0x2a8) = 1;
    p.u8(0x56) = 1;
    p.i16(0xa) = static_cast<std::int16_t>(place);
    w.anim(e, kArmEggman, em::eggman(w), 8, true, 0);
    set_state(e, kArmState, kArmCarries);
}
inline void arm_hovers(Ent e) {
    std::int32_t vy = e.i32(0x1c);
    std::uint8_t down = e.u8(kArmHoverDown);
    e.i16(0xa) += 2;
    s3k_fire_breath::hover(vy, down, e.i32(kArmHover), e.i32(kArmHoverBy));
    e.i32(0x1c) = vy;
    e.u8(kArmHoverDown) = down;
    e.i32(0xc) += vy;
}
template <class W> inline void arm_drops_bomb(Ent e, W& w) {
    const Static st = w.st(kBigArm);
    const Ent bomb = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    w.anim(bomb, 0x70, st.u16(kArmSprites), 3, false, 0);
    set_state(bomb, 0x60, kBombFalls);
    bomb.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    bomb.u8(0x54) = 4;
    egg_anywhere(bomb);
    w.play(st.u16(kArmSfxDrop));
    w.anim(e, kArmEggman, em::eggman(w), 9, true, 0);
    e.u8(kArmLaughed) = 1;
}
template <class W> inline void arm_carries(Ent e, W& w) {
    const std::int32_t time = e.i32(kArmTimer);
    if (time<0x73) {
        e.i16(0xe) += 1;
        e.i32(kArmTimer) = time+1;
    } else if (e.i16(0xa)<w.screen(0x10)+w.screen(0)) {
        arm_hovers(e);
    } else {
        e.i32(kArmTimer) = time+1;
        if (time+1==0x74) {
            arm_drops_bomb(e, w);
        } else if (time+1>=0x94) {
            arm_hovers(e);
            if (e.i16(0xa)>w.screen(8)+0x20+w.screen(0)) {
                w.reset(e);
                return;
            }
        }
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x34)==0) p.u8(0x56) = e.i32(8)<=p.i32(8);
    });
    e.u8(kArmLost) = 0;
    e.i32(kArmBlink) = 0;
    w.process(e, kArmEggman);
    arm_face(e, w);
}
/** it bounces four times. */
template <class W> inline void bomb_falls(Ent e, W& w) {
    const Static st = w.st(kBigArm);
    e.i32(0xc) += e.i32(0x1c);
    if (!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0xe0000, true)) {
        e.i32(0x1c) += 0x1c00;
        return;
    }
    w.play(st.u16(kArmSfxImpact));
    const std::int32_t bounces = e.i32(kDebrisTimer);
    e.i32(kDebrisTimer) = bounces+1;
    if (bounces<4) {
        e.i32(0x1c) = -(e.i32(0x1c)>>1);
        return;
    }
    const Ent fade = w.create(kFXFade, 0xffffff, e.i32(8), e.i32(0xc));
    fade.i32(0x74) = 0x10;
    fade.i32(0x7c) = 0x30;
    set_state(fade, 0x60, kFadeOut);
    const Ent blast = w.create(kExplosion, 8, e.i32(8), e.i32(0xc));
    blast.i32(0x44) = 1;
    blast.u8(0x85) = 2;
    w.play(st.u16(kArmSfxBlast));
    e.u8(0x5d) = 0;
    e.i32(kDebrisTimer) = 0;
    set_state(e, 0x60, kBombBurns);
}
/** the fire runs along the ground to both sides, and the player away from it to the right. */
template <class W> inline void bomb_burns(Ent e, W& w) {
    const std::int32_t x = e.i32(8), y = e.i32(0xc), time = e.i32(kDebrisTimer);
    if ((w.zone().u8(0x14c) & 3)==0) {
        const int fires = std::min(time/64+1, 2);
        for (int made = 0, missed = 0; made<fires;) {
            const int to = w.rand_zone(std::max(-3*time, -0x100), std::min(3*time, w.screen(8)+0xc4)+1);
            e.i16(0xa) = static_cast<std::int16_t>(to+(x>>16));
            e.i16(0xe) = static_cast<std::int16_t>((y>>16)-0x80);
            bool ground = false;
            for (int i = 0; i<5&&!ground; ++i) {
                if (i>0) e.i16(0xe) += 0x20;
                ground = w.tile_grip(e, w.zone().u8(0x240), 0, 0, 0, 0, 0x20);
            }
            if (!ground) {
                if (++missed>=8) break;
                continue;
            }
            e.i16(0xe) += 0x10;
            s3k_flame_mobile::explosion_spawner(Ent{nullptr}, e.i32(8), e.i32(0xc), w.zone().u8(0x25f), 0x10, 0x10, 0x40, 0x10, 2, w);
            ++made;
        }
    }
    e.i32(kDebrisTimer) = time+1;
    if (time+1==0x10) {
        w.zone().i32(0x1a0) += 0x8000000;
        w.zone().i32(0x160) += 0x800;
        const Ent p = w.entity(0);
        p.i32(0x2a8) = 0;
        p.i32(0x2b4) = 1;
    }
    e.i32(8) = x;
    e.i32(0xc) = y;
}

// --- All of BigArm's states, and the Debris' ---
template <class W> inline void arm_update(Ent e, W& w) {
    switch (next_state(e, kArmState)) {
        case kArmInit: arm_init(e, w); break;
        case kArmFalls: arm_falls(e, w); break;
        case kArmPasses: arm_passes(e, w); break;
        case kArmPatrols: arm_patrols(e, w); break;
        case kArmDrops: arm_drops(e, w); break;
        case kArmGrabs: arm_grab(e, w); break;
        case kArmSlams: arm_slams(e, w); break;
        case kArmRecoils: arm_recoils(e, w); break;
        case kArmBeaten: arm_beaten(e, w); break;
        case kArmBreaks: arm_breaks(e, w); break;
        case kArmWatches: arm_watches(e, w); break;
        case kArmSky: arm_to_sky(e, w); break;
        case kArmCreeps: arm_creeps(e, w); break;
        case kArmVisits: arm_visits(e, w); break;
        case kArmCarries: arm_carries(e, w); break;
        default: break;
    }
}
template <class W> inline bool run_egg_debris(Ent d, std::uint64_t state, W& w) {
    switch (state) {
        case kRocketLaser: laser_flies(d, w); return true;
        case kEggFalls: egg_falls(d, w); return true;
        case kEggmanFlees: eggman_flees(d, w); return true;
        case kBombFalls: bomb_falls(d, w); return true;
        case kBombBurns: bomb_burns(d, w); return true;
        default: return false;
    }
}

}  // namespace s3k_lbz
