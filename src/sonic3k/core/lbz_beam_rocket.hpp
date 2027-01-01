// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_bumpers.hpp"
#include "debris_fragments.hpp"
#include "egg_mobile.hpp"
#include "lbz_space.hpp"

namespace s3k_lbz {

namespace em = s3k_egg_mobile;
using s3k_cnz::wrap;

constexpr std::uint64_t kRocketInit = 0x24c250, kRocketFlies = 0x24c600, kRocketDrops = 0x24c1e0, kRocketLeaves = 0x24c7c0, kRocketLaser = 0x24c420;
// The entity. The sprites: its own, whose frame changes as it is drawn, Eggman, his vehicle, the flames, the ball, the cannons' light.
constexpr int kRocketState = 0x60, kRocketParts = 0x70, kRocketEggman = 0x90, kRocketMobile = 0xb0, kRocketFlame = 0xd0, kRocketBall = 0xf0,
              kRocketGlow = 0x110, kRocketGlow2 = 0x130, kRocketBallAt = 0x150, kRocketBallTurn = 0x158, kRocketDrop = 0x15c, kRocketBlink = 0x160,
              kRocketHealth = 0x164, kRocketCharge = 0x16c, kRocketLight = 0x170, kRocketCount = 0x174, kRocketBeaten = 0x178, kRocketLaughed = 0x179,
              kRocketLaugh = 0x17c;
constexpr int kRocketSprites = 4, kRocketHit = 6, kRocketFires = 8;
constexpr int kSection = 0x28, kTwoCannons = 5, kOneCannon = 1, kFires = 0x10;
constexpr int kLaserOf = 0x128;   // the rocket, in the Debris
constexpr int kArmKind = 0x110;

template <class W> inline void rocket_stage_load(W& w) {
    const Static st = w.st(kBeamRocket);
    st.u16(kRocketSprites) = w.sprites("BeamRocket.bin");
    st.u16(kRocketHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kRocketFires) = w.sfx("Stage/LaserFire.wav");
    w.badnik_class(kBeamRocket, 0, 0, 1);
}
template <class W> inline void rocket_create(Ent e, W& w) {
    e.u8(0x54) = 0;
    e.u8(0x5d) = 0;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    e.u8(0x5b) = 1;
    w.anim(e, kRocketParts, w.st(kBeamRocket).u16(kRocketSprites), 0, false, 0);
    if (w.in_game()) set_state(e, kRocketState, kRocketInit);
}
/** From the top: the ball, Eggman in his vehicle, what is left of the cannons, the flames at the end. */
template <class W> inline void rocket_draw(Ent e, W& w) {
    const auto colours = [&](int row) {
        for (int i = 0; i<16; ++i) w.palette(0, 0x90+i, w.palette_entry(3, row+i));
    };
    const auto part = [&](int frame, std::int32_t y) {
        e.i32(kRocketParts+8) = frame;
        w.draw_at(e, kRocketParts, e.i32(8), y);
    };
    const bool bright = (e.u8(kRocketBlink) & 1)!=0;
    const std::int8_t health = e.i8(kRocketHealth);
    std::int32_t y = e.i32(0xc);
    if (bright) colours(0x50);
    if (health>0) {
        const auto side = static_cast<std::uint8_t>(e.u8(0x56));
        e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kRocketBallTurn));
        w.draw_at(e, kRocketBall, e.i32(kRocketBallAt), e.i32(kRocketBallAt+4));
        e.u8(0x56) = side;
    }
    w.draw(e, kRocketEggman);
    w.draw(e, kRocketMobile);
    if (health>0) {
        for (int frame : {2, 3, 4}) part(frame, y);
    }
    const auto down = [&](int by) { y = static_cast<std::int32_t>(static_cast<std::uint32_t>(y)+(static_cast<std::uint32_t>(by) << 16)); };
    down(e.i16(kRocketDrop+2));
    for (int left : {kTwoCannons, kOneCannon}) {
        if (health<=left) continue;
        part(0, y);
        w.draw_at(e, kRocketGlow, e.i32(8), y);
        w.draw_at(e, kRocketGlow2, e.i32(8), y);
        if (e.i32(kRocketCharge)>kFires&&e.u8(kRocketLight+1)==0) part(0xb, y);
        down(kSection);
    }
    if (health>0) {
        part(1, y);
        for (int i = 0; i<2; ++i) {
            w.draw_at(e, kRocketFlame, e.i32(8), y);
            e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)^1);
        }
    }
    if (bright) colours(0x40);
}

// --- The hits ---
/** for a moment it flies faster. */
template <class W> inline void rocket_hit(Ent e, W& w) {
    e.i32(kRocketBlink) = 0x20;
    w.play(w.st(kBeamRocket).u16(kRocketHit));
    e.i32(0x1c) = e.i32(0x1c)>0 ? 0x40000 : -0x40000;
}
/** A part that flies off, a frame of an animation, with a speed from the Debris' table. */
template <class W> inline Ent rocket_piece(Ent e, std::int32_t x, std::int32_t y, int animation, int frame, int speed, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    w.anim(d, 0x70, w.st(kBeamRocket).u16(kRocketSprites), animation, true, frame);
    d.i32(0xf4) = 0x3800;
    d.i32(0xf8) = 1;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    s3k_fragments::speed(d, speed, w);
    return d;
}
template <class W> inline void rocket_explodes(Ent e, W& w) {
    s3k_flame_mobile::explosion_spawner(Ent{nullptr}, e.i16(0xa)*0x10000, (e.i16(0xe)+8)*0x10000, w.zone().u8(0x25f), 0x20, 0x18, 0x5a, 3, 2, w);
}
/** A hit by a player. @p x and @p y are the rocket's place; the entity's own may still be that of the ball (see rocket_players). */
template <class W> inline void rocket_struck(Ent e, std::int32_t x, std::int32_t y, W& w) {
    const auto piece = [&](int frame, int speed) { rocket_piece(e, e.i32(8), e.i32(0xc), 0, frame, speed, w); };
    e.u8(kRocketHealth) -= 1;
    if (w.scene(kSceneOneHit)!=0) e.u8(kRocketHealth) = 0;
    const int health = e.i8(kRocketHealth);
    if (health!=0&&health!=kOneCannon&&health!=kTwoCannons) {
        rocket_hit(e, w);
    } else if (health!=0) {   // a cannon goes
        rocket_hit(e, w);
        rocket_explodes(e, w);
        e.i32(kRocketDrop) = kSection*0x10000;
        constexpr int pieces[4][2] = {{5, 2}, {6, 3}, {7, 0}, {8, 1}};
        for (const auto& p : pieces) piece(p[0], p[1]);
        const Ent glow = rocket_piece(e, x, y, 1, e.i32(kRocketGlow+8), 6, w);
        glow.i32(0xfc) = 0;
        set_state(e, kRocketState, kRocketDrops);
    } else {
        e.u8(kRocketBeaten) = 1;
        e.i32(kRocketBlink) = 2;
        rocket_explodes(e, w);
        set_state(e, kRocketState, kRocketLeaves);
        w.give_score(w.entity(0), 1000);
        constexpr int pieces[6][2] = {{9, 4}, {10, 5}, {3, 2}, {4, 3}, {12, 0}, {13, 1}};
        for (const auto& p : pieces) piece(p[0], p[1]);
        rocket_piece(e, e.i32(kRocketBallAt), e.i32(kRocketBallAt+4), 3, e.i32(kRocketBall+8), 6, w);
    }
}
/** Each player against the vehicle, the cannons below, the flames and the ball. The entity moves from part to part for that, and
 *  only after the last player back: for a second one it starts at the ball's place, as in the original. */
template <class W> inline void rocket_players(Ent e, W& w) {
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    constexpr Box part{-32, -24, 32, 24};
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i32(kRocketBlink)!=0) return;
        const auto hurts = [&](const Box& b) {
            if (w.check(kTouch, p, e, b)!=0) w.hit(p, e);
        };
        if (w.check(kBadnikTouch, p, e, {-24, -24, 24, 24})!=0) {
            if (w.boss_hit(p, e)) rocket_struck(e, x, y, w);
        } else {
            const int health = e.i8(kRocketHealth);
            e.i16(0xe) += 8;
            if (health>kTwoCannons) {
                hurts(part);
                e.i32(0xc) += kSection;   // not in pixels: the next part is missed
            }
            if (health>kOneCannon) {
                hurts(part);
                e.i16(0xe) += kSection;
            }
            if (health>0) {
                hurts(part);
                e.i16(0xe) += kSection;
                if (w.check(kTouch, p, e, part)!=0) w.fire_hurt(p, e);
            }
        }
        for (int off : {0, 4}) e.i32(8+off) = static_cast<std::int32_t>(e.i32(kRocketBallAt+off));
        hurts({-6, -6, 6, 6});
    });
    e.i32(8) = x;
    e.i32(0xc) = y;
}

// --- The cannons ---
template <class W> inline void rocket_fires(Ent e, std::int32_t y, W& w) {
    const Ent laser = w.create(kDebris, 2, e.i32(8), y);
    w.anim(laser, 0x70, w.st(kBeamRocket).u16(kRocketSprites), 5, false, 0);
    set_state(laser, 0x60, kRocketLaser);
    laser.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    laser.u8(0x54) = 4;
    laser.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    laser.u64(kLaserOf) = e.address();
    laser.i32(0x44) = 1;
}
template <class W> inline void rocket_cannons(Ent e, W& w) {
    if (e.i8(kRocketHealth)<=kOneCannon) return;
    const Static st = w.st(kBeamRocket);
    if (e.i32(kRocketCharge)<=0) {
        w.process(e, kRocketGlow);
        w.process(e, kRocketGlow2);
        if (e.i32(kRocketGlow+8)!=8) return;
        e.i32(kRocketCharge) = 0x60;
        e.u16(kRocketLight) = 0x10;
        return;
    }
    e.i32(kRocketCharge) -= 1;
    const std::int32_t left = e.i32(kRocketCharge);
    if (left>kFires) {   // it blinks faster and faster
        const int every = e.u8(kRocketLight);
        e.u8(kRocketLight+1) += 1;
        if (e.u8(kRocketLight+1)<=every/2) return;
        e.u8(kRocketLight+1) = 0;
        e.u8(kRocketLight) = static_cast<std::uint8_t>(every-1);
    } else if (left==kFires) {
        w.play(st.u16(kRocketFires));
        rocket_fires(e, e.i32(0xc), w);
        if (e.i8(kRocketHealth)>kTwoCannons) rocket_fires(e, wrap(std::int64_t{e.i32(0xc)}+kSection*0x10000), w);
    } else if (left==0) {
        w.anim(e, kRocketGlow, st.u16(kRocketSprites), 1, true, 0);
        w.anim(e, kRocketGlow2, st.u16(kRocketSprites), 1, true, 9);
    }
}
template <class W> inline void rocket_shared(Ent e, W& w) {
    if (e.i32(kRocketBlink)>0) e.i32(kRocketBlink) -= 1;
    e.i32(0x28) = (e.i32(0x28)-1) & 0xff;
    e.i32(kRocketBallAt) = wrap(std::int64_t{e.i32(8)}+w.cos256(e.i32(0x28))*0x2000);
    e.i32(kRocketBallAt+4) = wrap(std::int64_t{e.i32(0xc)}-0x140000+w.sin256(e.i32(0x28))*0x2000);
    if (e.i32(kRocketBall+8)==e.u16(kRocketBall+0x16)-1) e.u8(kRocketBallTurn) = (e.u8(kRocketBallTurn)+1) & 3;
    rocket_players(e, w);
    for (int off : {kRocketEggman, kRocketFlame, kRocketBall}) w.process(e, off);
    em::expressions(e, kRocketEggman, e.address(kRocketBeaten), e.address(kRocketBlink), kRocketLaughed, w);
    rocket_cannons(e, w);
}

// --- Its states ---
template <class W> inline void rocket_init(Ent e, W& w) {
    if (e.u8(0x54)==4) w.palette_copy(6, 0x30, 0, 0x90, 0x10);
    e.u8(0x54) = 2;
    if (w.screen(4)+w.screen(0xc)<w.zone().i32(0x180)) return;
    const int own = w.st(kBeamRocket).u16(kRocketSprites);
    w.anim(e, kRocketEggman, em::eggman(w), 8, true, 0);
    w.anim(e, kRocketMobile, w.st(kEggMobile).u16(4), 0, true, 1);
    w.anim(e, kRocketFlame, own, 2, true, 0);
    w.anim(e, kRocketBall, own, 3, true, 0);
    w.anim(e, kRocketGlow, own, 1, true, 0);
    w.anim(e, kRocketGlow2, own, 1, true, 9);
    e.u8(kRocketHealth) = 9;
    e.i32(0x18) = 0;
    e.i32(0x1c) = -0x10000;
    e.i32(kRocketDrop) = 0;
    set_state(e, kRocketState, kRocketFlies);
    e.i32(kRocketLaugh) = 0x20;
}
template <class W> inline void rocket_flies(Ent e, W& w) {
    constexpr int kWide = 0x1a8;
    rocket_shared(e, w);
    if (e.i32(kRocketBlink)==0) {
        e.i32(0xc) += e.i32(0x1c);
        if (e.i32(0x1c)<0) {
            if (e.i16(0xe)<w.screen(4)-0xc4) {   // down again, at either side
                e.i32(0x1c) = 0x10000;
                const int edge = w.st(kLBZSetup).i32(kScroll)!=0&&w.screen(8)==kWide ? 0x64 : 0x30;
                e.u8(0x56) = static_cast<std::uint8_t>(w.rand_zone(0, 2));
                e.i16(0xa) = static_cast<std::int16_t>(w.screen(0)+(e.u8(0x56)!=0 ? edge : w.screen(8)-edge));
            }
        } else if (e.i16(0xe)>w.screen(0xc)+0x40+w.screen(4)) {
            e.i32(0x1c) = -0x10000;
        }
    }
    if (e.i32(kRocketLaugh)<=0) return;
    e.i32(kRocketLaugh) -= 1;
    if (e.i32(kRocketLaugh)!=0) return;
    w.anim(e, kRocketEggman, em::eggman(w), 9, true, 0);
    e.u8(kRocketLaughed) = 1;
}
template <class W> inline void rocket_drops(Ent e, W& w) {
    rocket_shared(e, w);
    e.i32(0xc) += e.i32(0x18);
    e.i32(kRocketDrop) -= e.i32(0x18);
    e.i32(0x18) += 0x3800;
    if (e.i32(kRocketDrop)>0) return;
    e.i32(0xc) += e.i32(kRocketDrop);
    e.i32(0x18) = 0;
    set_state(e, kRocketState, kRocketFlies);
}
/** At the top: BigArm comes; without it, in the other mode, a Capsule. */
template <class W> inline void rocket_gone(Ent e, W& w) {
    bool next = false;
    w.each(kBigArm, true, [&](Ent arm) {
        next = true;
        if (arm.i32(kArmKind)==1) {
            w.music_track(4, "3K/FinalBoss.ogg", 0xb00e7);
            w.music_transition(4, kTrackFades);
        }
        arm.u8(0x54) = 2;
        arm.u8(0x5d) = 1;
        arm.i16(0xa) = static_cast<std::int16_t>(w.screen(0x10)+w.screen(0));
        arm.i16(0xe) = static_cast<std::int16_t>(w.screen(4)-0x80);
    });
    if (!next) {
        const Ent capsule = w.create_with(kCapsule, 1, static_cast<std::int16_t>(w.screen(8)/2+w.screen(0))*0x10000, static_cast<std::int16_t>(w.screen(4))*0x10000);
        capsule.u16(0xe) += -(w.frame_height(capsule, 0x150)/2);
        capsule.u16(0xe) += -w.frame_height(capsule, 0x1b0);
        capsule.i32(0x1d8) = 1;
    }
    w.reset(e);
}
template <class W> inline void rocket_leaves(Ent e, W& w) {
    e.i16(0xe) -= 1;
    w.process(e, kRocketEggman);
    if (e.i16(0xe)>w.screen(4)-0x20&&e.i32(kRocketCount)%3==0) {
        const Ent x = w.create(kExplosion, 2, e.i32(8), e.i32(0xc));
        x.i16(0xa) += static_cast<std::int16_t>(w.rand_zone(-0x18, 0x18));
        x.i16(0xe) += static_cast<std::int16_t>(w.rand_zone(-0x1e, 0x1e));
        x.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+1);
        const Static st = w.st(kExplosion);
        if (st.i32(0x14)>=3) {
            w.play(st.u16(0xe));
            st.i32(0x14) = 0;
        }
    }
    e.i32(kRocketCount) += 1;
    if (e.i16(0xe)<w.screen(4)-0xc4) rocket_gone(e, w);
}
template <class W> inline void rocket_update(Ent e, W& w) {
    switch (next_state(e, kRocketState)) {
        case kRocketInit: rocket_init(e, w); break;
        case kRocketFlies: rocket_flies(e, w); break;
        case kRocketDrops: rocket_drops(e, w); break;
        case kRocketLeaves: rocket_leaves(e, w); break;
        default: break;
    }
}
/** a laser grows out of the cannon, then flies and leaves sparks. */
template <class W> inline void laser_flies(Ent e, W& w) {
    if (e.i32(0x78)==e.u16(0x86)-1) {
        e.i16(0xa) += e.u8(0x56)!=0 ? 8 : -8;
        const Ent spark = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
        w.anim(spark, 0x70, w.st(kBeamRocket).u16(kRocketSprites), 6, true, 0);
        spark.i16(0xe) += static_cast<std::int16_t>(w.rand_zone(-2, 3));
    } else {
        w.process(e, 0x70);
        const Ent rocket = entity_at(e.u64(kLaserOf));
        if (rocket.i32(kRocketBlink)==0) e.i32(0xc) += rocket.i32(0x1c);
        e.u8(0x56) = static_cast<std::uint8_t>(rocket.u8(0x56));
        e.i16(0xa) = static_cast<std::int16_t>(rocket.i16(0xa)+(e.u8(0x56)!=0 ? 0x28 : -0x28));
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i32(kRocketBlink)!=0) return;   // its own field, as in the original
        const Box b{static_cast<std::int16_t>((-1-e.i32(0x78))*8), -5, 0, 5};
        if (w.check(kTouch, p, e, b)!=0) w.hit(p, e);
    });
}

}  // namespace s3k_lbz
