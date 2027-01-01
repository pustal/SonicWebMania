// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hcz_badniks.hpp"

namespace s3k_cnz_badniks {

using namespace s3k_raw;
using s3k_badniks::box;
using s3k_badniks::box_put;
using s3k_badniks::flipped;
using s3k_badniks::kSide;
using s3k_badniks::kState;
using s3k_badniks::step;
using s3k_badniks::upside;

/** How far the nearest player is sideways, in whole pixels; @p who gets him. Without any: 0, and slot 0. */
template <class W> inline int beside(Ent e, Ent& who, W& w) {
    std::uint16_t least = 0;
    who = w.entity(0);
    w.each(kPlayer, false, [&](Ent p) {
        const int by = e.i16(0xa)-p.i16(0xa);
        const auto far = static_cast<std::uint16_t>(by<0 ? -by : by);
        if (w.slot(p)!=0&&far>=least) return;
        least = far;
        who = p;
    });
    return least;
}
/** On the last frame of what it shows. */
template <class W> inline bool last(Ent e, int sprite, W& w) { return e.i32(sprite+8)==w.frame_count(e, sprite)-1; }
template <class W> inline void placed(Ent e, int group, int range_y, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(group));
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = range_y;
}

// ---------------------------------------------------------------------------------------------------------- the ShellStar

constexpr int kShellSprite = 0x70, kShellKind = 0x90, kShellBreaks = 0x91, kShellTouched = 0x92, kShellPause = 0x93;
constexpr int kShellBox = 4, kShellInner = 0xc, kShellFrames = 0x14;
constexpr std::uint64_t kShellBounced = 0x12d5a0, kShellIdle = 0x12d600, kShellShoots = 0x12d800, kShellShot = 0x12d8d0, kShellBall = 0x12d930;
constexpr int kPlayerState = 0xf0, kSpringSound = 6;
constexpr std::uint64_t kInTheAir = 0x1e63a0;

template <class W> inline void shell_stage_load(W& w) {
    const Static st = w.st(kShellStar);
    st.u16(kShellFrames) = w.sprites("ShellStar.bin");
    box_put(st, kShellBox, {-16, -8, 16, 8});
    box_put(st, kShellInner, {-8, -8, 8, 8});
    w.badnik_class(kShellStar, 1, 1, 1);
}
template <class W> inline void shell_show(Ent e, int animation, bool force, W& w) {
    w.anim(e, kShellSprite, w.st(kShellStar).u16(kShellFrames), animation, force, 0);
}
template <class W> inline void shell_create(Ent e, int data, W& w) {
    e.u8(0x5b) = 1;
    shell_show(e, 0, true, w);
    if (!w.in_game()) return;
    e.u8(kShellKind) = static_cast<std::uint8_t>(data);
    placed(e, 0x25e, 0x800000, w);
    if (e.u8(kShellKind)==0) set_state(e, kState, kShellIdle);
    if (e.u8(kShellKind)==1) {
        shell_show(e, 3, true, w);
        set_state(e, kState, kShellBall);
        e.i32(0x20) = 0x400000;
        e.i32(0x24) = 0x400000;
    }
    e.u8(kShellBreaks) = 1;
}
/** Shows it to the end, then waits again. */
template <class W> inline void shell_rest(Ent e, W& w) {
    if (!last(e, kShellSprite, w)) return;
    set_state(e, kState, kShellIdle);
    e.u8(kShellBreaks) = 1;
}
template <class W> inline void shell_idle(Ent e, W& w) {
    shell_show(e, 0, false, w);
    if (e.u8(kShellTouched)!=0) {
        set_state(e, kState, kShellBounced);
        e.u8(kShellBreaks) = 0;
        e.u8(kShellTouched) = 0;
        shell_show(e, 2, true, w);
        return;
    }
    Ent p;
    if (beside(e, p, w)<0x60&&(flipped(e) ? p.i32(8)>e.i32(8) : p.i32(8)<e.i32(8))) {
        set_state(e, kState, kShellShoots);
        shell_show(e, 1, true, w);
    }
    w.process(e, kShellSprite);
}
template <class W> inline void shell_shoots(Ent e, W& w) {
    w.process(e, kShellSprite);
    if (e.i32(kShellSprite+8)!=4) {
        shell_rest(e, w);
        return;
    }
    const Ent ball = w.create(kShellStar, 1, e.i32(8), e.i32(0xc));
    ball.i32(0x18) = flipped(e) ? 0x20000 : -0x20000;
    ball.i16(0xa) += flipped(e) ? 8 : -8;
    set_state(e, kState, kShellShot);
}
template <class W> inline void shell_players(Ent e, W& w) {
    const Static st = w.st(kShellStar);
    if (e.u8(kShellKind)==1) {
        w.each(kPlayer, false, [&](Ent p) {
            if (s3k_badniks::shot_touch(p, e, box(st, kShellInner), w)==1) w.projectile_hurt(p, e);
        });
        return;
    }
    if (e.u8(kShellKind)!=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.u8(kShellPause)!=0) e.u8(kShellPause) -= 1;
        else if (w.check(kTouch, p, e, box(st, kShellInner))!=0) {
            const std::int32_t away = e.u8(kSide)!=0 ? -0x80000 : 0x80000;
            e.u8(kShellTouched) = 1;
            p.u8(kSide) = e.u8(kSide);
            p.i32(0x18) = away;
            p.i32(0x34) = away;
            p.i32(0x1c) = -0x80000;
            p.i32(0x50) = 0;
            set_state(p, kPlayerState, kInTheAir);
            p.i16(0xe) -= 6;
            w.anim(p, 0x138, p.u16(0x190), 0x11, false, 0);
            p.i32(0x2c0) = 0;
            w.play(w.st(kSpring).u16(kSpringSound));
            return;
        }
        if (e.u8(kShellBreaks)!=0&&w.check(kBadnikTouch, p, e, box(st, kShellBox))==1) w.badnik_break(p, e, 1);
    });
}
template <class W> inline void shell_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kShellIdle: shell_idle(e, w); break;
        case kShellShoots: shell_shoots(e, w); break;
        case kShellBounced:
        case kShellShot:
            w.process(e, kShellSprite);
            shell_rest(e, w);
            break;
        case kShellBall:
            step(e);
            if (!w.on_screen_now(e)&&!w.place_on_screen_now(e)) w.reset(e);
            break;
        default: break;
    }
    shell_players(e, w);
}

// ------------------------------------------------------------------------------------------------------------ the Halogen

constexpr int kLampStart = 0x70, kLampWings = 0x78, kLampLight = 0x98, kLampBody = 0xb8;
constexpr int kLampBox = 4, kLampFrames = 0xc;
constexpr std::uint64_t kLampIdle = 0x125950, kLampSwoop = 0x125a50;

/** In the scene of a mission (M3K_DEZ1) it has a sprite of its own, which nothing here loads. */
template <class W> inline void lamp_stage_load(W& w) {
    const Static st = w.st(kHalogen);
    st.u16(kLampFrames) = w.sprites("Halogen.bin");
    box_put(st, kLampBox, {-20, -8, 20, 8});
    w.badnik_class(kHalogen, 1, 1, 1);
}
template <class W> inline void lamp_create(Ent e, W& w) {
    const int frames = w.st(kHalogen).u16(kLampFrames);
    e.u8(0x5b) = 1;
    w.anim(e, kLampWings, frames, 0, true, 0);
    w.anim(e, kLampLight, frames, 2, true, 0);
    w.anim(e, kLampBody, frames, 1, true, 0);
    if (!w.in_game()) return;
    placed(e, 0x25f, 0x800000, w);
    set_state(e, kState, kLampIdle);
    e.i32(kLampStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kLampStart+4) = static_cast<std::int32_t>(e.i32(0xc));
}
template <class W> inline void lamp_draw(Ent e, W& w) {
    w.draw(e, kLampWings);
    w.draw(e, kLampBody);
    w.draw(e, kLampLight);
}
/** Faster towards @p to, by 1/32 px a frame up to 2 px. */
inline void lamp_steer(Ent e, int speed, std::int16_t from, std::int16_t to) {
    if (from==to) return;
    const std::int32_t next = e.i32(speed)+(to<from ? -0x800 : 0x800);
    if (next>=-0x20000&&next<=0x20000) e.i32(speed) = next;
}
template <class W> inline void lamp_swoop(Ent e, W& w) {
    w.process(e, kLampWings);
    const Ent p = w.entity(0);
    lamp_steer(e, 0x18, e.i16(0xa), p.i16(0xa));
    lamp_steer(e, 0x1c, e.i16(0xe), p.i16(0xe));
    if (e.i16(0xa)==p.i16(0xa)&&e.i16(0xe)==p.i16(0xe)) {
        e.i32(0x18) = 0;
        e.i32(0x1c) = 0;
    }
    step(e);
}
template <class W> inline void lamp_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kLampIdle: {
            Ent p;
            e.u8(0x54) = 2;
            if (beside(e, p, w)>=0x40) break;
            set_state(e, kState, kLampSwoop);
            e.i32(kLampLight+8) = 1;
            e.i32(0x18) = 0x20000;
            break;
        }
        case kLampSwoop: lamp_swoop(e, w); break;
        default: break;
    }
    w.process(e, kLampBody);
    s3k_badniks::breakable(e, kHalogen, w);
    if (e.u8(0x54)!=2||w.on_screen(e)||w.start_on_screen(e, kLampStart)) return;
    s3k_badniks::go_home(e, kLampStart);
    lamp_create(e, w);
}

// ------------------------------------------------------------------------------------------------------------ the Sparkle

constexpr int kSparkNext = 0x70, kSparkTimer = 0x80, kSparkKind = 0x82, kSparkSprite = 0x88, kSparkSpeed = 0xa8, kSparkRounds = 0xaa;
constexpr int kSparkBox = 4, kSparkSfx = 0x1c, kSparkFrames = 0x1e;
constexpr std::uint64_t kSparkCharge = 0x12e0a0, kSparkIdle = 0x12e150, kSparkBolt = 0x12e270, kSparkFalls = 0x12e2d0, kSparkFlies = 0x12e340,
                        kSparkWait = 0x12e420;
constexpr std::uint64_t kSparkIdles = 0x12da70, kSparkStrikes = 0x12daa0, kSparkSwaps = 0x12db30;   // what comes after the wait

inline void spark_static_load(Static st) {
    std::memset(st.p, 0, 0x1c);
    st.u16(kSparkSfx) = 0xffff;
    st.u16(kSparkFrames) = 0xffff;
}
template <class W> inline void spark_stage_load(W& w) {
    const Static st = w.st(kSparkle);
    st.u16(kSparkFrames) = w.sprites("Sparkle.bin");
    st.u16(kSparkSfx) = w.sfx("3K_CNZ/Sparks.wav");
    box_put(st, kSparkBox, {-8, -8, 8, 8});
    w.badnik_class(kSparkle, 1, 1, 1);
}
template <class W> inline void spark_create(Ent e, int data, W& w) {
    const int frames = w.st(kSparkle).u16(kSparkFrames);
    e.u8(0x5b) = 1;
    w.anim(e, kSparkSprite, frames, 0, true, 0);
    if (!w.in_game()) return;
    placed(e, 0x25f, 0x400000, w);
    e.u8(kSparkKind) = static_cast<std::uint8_t>(data);
    const int kind = e.u8(kSparkKind);
    if (kind==1||kind==2) w.anim(e, kSparkSprite, frames, kind, false, 0);
    if (kind==0) set_state(e, kState, kSparkIdle);
    if (kind==1) set_state(e, kState, kSparkBolt);
    if (kind==2) {
        set_state(e, kState, kSparkFlies);
        e.u8(0x54) = 2;
    }
}

/** It waits; after @p frames and one more comes @p next. */
inline void spark_wait(Ent e, int frames, std::uint64_t next) {
    set_state(e, kState, kSparkWait);
    e.i16(kSparkTimer) = static_cast<std::int16_t>(frames);
    set_state(e, kSparkNext, next);
}
template <class W> inline void spark_strikes(Ent e, W& w) {
    spark_wait(e, 4, kSparkSwaps);
    w.create(kSparkle, 1, e.i32(8), e.i32(0xc)).i16(0xe) += upside(e) ? 0x34 : -0x34;
}
template <class W> inline void spark_swaps(Ent e, W& w) {
    e.i16(0xe) += upside(e) ? 0x68 : -0x68;
    e.u8(kSide) = e.u8(kSide)^2;
    spark_wait(e, 0x20, kSparkIdles);
    w.play(w.st(kSparkle).u16(kSparkSfx));
    for (int i = 0; i<2; ++i) {
        const Ent spark = w.create(kSparkle, 2, e.i32(8), e.i32(0xc));
        spark.i32(0x18) = i==0 ? -0x60000 : 0x60000;
        spark.i32(0x1c) = upside(e) ? 0x60000 : -0x60000;
    }
}
template <class W> inline void spark_next(Ent e, W& w) {
    switch (next_state(e, kSparkNext)) {
        case kSparkIdles: set_state(e, kState, kSparkIdle); break;
        case kSparkStrikes: spark_strikes(e, w); break;
        case kSparkSwaps: spark_swaps(e, w); break;
        default: break;
    }
}
template <class W> inline void spark_idle(Ent e, W& w) {
    Ent p;
    if (beside(e, p, w)>=0x80) return;
    set_state(e, kState, kSparkCharge);
    e.u8(kSparkRounds) = 0x10;
    e.i16(kSparkSpeed) = 10;
    set_state(e, kSparkNext, kSparkStrikes);
}
/** A round is over whenever the last frame comes: it goes on at the loop's frame, each round a little faster, then 16 as fast. */
template <class W> inline void spark_charge(Ent e, W& w) {
    const std::int32_t before = e.i32(kSparkSprite+8);
    w.process(e, kSparkSprite);
    if (e.i32(kSparkSprite+8)==before) return;
    if (last(e, kSparkSprite, w)) {
        e.i32(kSparkSprite+8) = e.u8(kSparkSprite+0x18);
        if (e.u16(kSparkSpeed)>1) e.u16(kSparkSpeed) -= 1;
        else if (e.i8(kSparkRounds)>0) e.u8(kSparkRounds) -= 1;
        else spark_next(e, w);
    }
    e.i16(kSparkSprite+0x14) = static_cast<std::int16_t>(e.i16(kSparkSpeed));
}
inline std::int32_t slower(std::int32_t speed) { return s3k_badniks::less(speed, speed<0 ? -0x4000 : 0x4000); }
/** A spark: seen every other frame, slower and slower until it only falls or rises. */
template <class W> inline void spark_flies(Ent e, bool slows, W& w) {
    if (slows) w.process(e, kSparkSprite);
    e.u8(0x5d) = e.u8(0x5d)==0;
    if (slows) {
        if (e.i32(0x18)>=-0x10000&&e.i32(0x18)<=0x10000) set_state(e, kState, kSparkFalls);
        else {
            e.i32(0x18) = slower(e.i32(0x18));
            e.i32(0x1c) = slower(e.i32(0x1c));
        }
    }
    step(e);
    if (!w.on_screen_now(e)) w.reset(e);
}
template <class W> inline void spark_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kSparkIdle: spark_idle(e, w); break;
        case kSparkCharge: spark_charge(e, w); break;
        case kSparkWait:
            e.i16(kSparkTimer) -= 1;
            if (e.i16(kSparkTimer)<0) spark_next(e, w);
            break;
        case kSparkBolt:
            w.process(e, kSparkSprite);
            if (last(e, kSparkSprite, w)) w.reset(e);
            break;
        case kSparkFlies: spark_flies(e, true, w); break;
        case kSparkFalls: spark_flies(e, false, w); break;
        default: break;
    }
    if (e.u8(kSparkKind)==0) s3k_badniks::breakable(e, kSparkle, w);
    if (e.u8(kSparkKind)==2)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, box(w.st(kSparkle), kSparkBox))==1) w.hit(p, e);
        });
}

}  // namespace s3k_cnz_badniks
