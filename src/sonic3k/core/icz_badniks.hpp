// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "debris_fragments.hpp"
#include "hcz_badniks.hpp"

namespace s3k_icz {

using namespace s3k_raw;

// ------------------------------------------------------------------------------------------------------------- the PenPen

constexpr int kPenGround = 0x50, kPenSpeed = 0x34, kPenMode = 0x48, kPenAngle = 0x28;   // the entity's own fields of the movement
constexpr int kPenWay = 0x60, kPenWaits = 0x61, kPenGroup = 0x62, kPenState = 0x68, kPenShown = 0x78, kPenStart = 0x98, kPenTimer = 0xa0,
              kPenOuter = 0xa2, kPenKept = 0xaa, kPenInner = 0xb2, kPenRate = 0xbc, kPenStep = 0xc0, kPenPush = 0xc4, kPenFall = 0xc8,
              kPenWas = 0xd0, kPenSlope = 0xd4, kPenVel = 0xd8, kPenSnow = 0xe0;
constexpr int kPenStatic = 0x54, kPenFrames = 4, kPenSfx = 6, kPenSliding = 8, kPenLives = 0xc, kPenTable = 0x14;
constexpr int kPenCount = kPenShown+0x16;   // the animation's frames
constexpr std::uint64_t kPenDelay = 0x21dff0, kPenDive = 0x21e020, kPenIdle = 0x21e130, kPenInit = 0x21e1d0, kPenSlide = 0x21e210,
                        kPenUnslide = 0x21e4c0, kPenWaddle = 0x21e550;

inline void pen_static_load(Static st) {
    constexpr int frames[16] = {0, 0, 6, 6, 7, 7, 7, 7, 4, 4, 3, 3, 2, 2, 1, 0};   // by the slope, in 32nds of the circle
    std::memset(st.p, 0, kPenStatic);
    st.i32(4) = -1;
    st.i32(0x10) = 4;
    for (int i = 0; i<16; ++i) st.i32(kPenTable+4*i) = frames[i];
}
template <class W> inline void pen_stage_load(W& w) {
    const Static st = w.st(kPenPen);
    st.u16(kPenFrames) = w.sprites((w.scene(kSceneOptions) & 0x40)!=0 ? "PenPenG.bin" : "PenPen.bin");
    st.u16(kPenSfx) = w.sfx("3K_ICZ/SnowSlide.wav");
    st.i32(kPenSliding) = 0;
    w.badnik_class(kPenPen, 1, 1, 1);
}
/** The sound of all that slide. */
template <class W> inline void pen_static_update(W& w) {
    const Static st = w.st(kPenPen);
    if (st.i32(kPenSliding)>0) {
        if (!w.sfx_playing(st.u16(kPenSfx))) w.play_loop(st.u16(kPenSfx), 0xf40);
        st.i32(kPenSliding) -= 1;
        return;
    }
    if (st.i32(kPenLives)!=0) w.stop(st.u16(kPenSfx));
    st.i32(kPenLives) = 0;
}

template <class W> inline void pen_show(Ent e, int animation, int frame, W& w) {
    w.anim(e, kPenShown, w.st(kPenPen).u16(kPenFrames), animation, true, frame);
}
template <class W> inline void pen_create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x400000;
    e.u8(0x57) = static_cast<std::uint8_t>(e.u8(kPenGroup));
    e.u8(0x5b) = 1;
    e.i32(kPenStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kPenStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(0x58) = static_cast<std::uint8_t>(w.zone().u8(0x240));
    e.i32(kPenMode) = s3k_badniks::upside(e) ? 2 : 1;
    set_state(e, kPenState, kPenInit);
    pen_show(e, 1, 0, w);
    e.i32(kPenRate) = e.u16(kPenShown+0x10);
    pen_show(e, 0, 0, w);
}
template <class W> inline void pen_rest(Ent e, W& w) {
    e.u8(kPenTimer) = 1;
    e.i32(kPenPush) = 0x200;
    e.i32(kPenFall+4) = 1;
    e.i32(kPenSpeed) = 0;
    e.i32(kPenFall) = 0x3800;
    pen_show(e, 0, 0, w);
    set_state(e, kPenState, kPenIdle);
}
/** off its feet. */
template <class W> inline void pen_jump(Ent e, W& w) {
    const bool ran = e.u64(kPenState)==kPenWaddle;
    e.i16(0xe) -= 1;
    e.i32(kPenPush) = 0x2000;
    e.i32(0x18) = s3k_badniks::flipped(e) ? 0x20000 : -0x20000;
    e.u8(kPenTimer) += 1;
    e.i32(0x1c) = 0;
    e.i32(kPenFall) = 0;
    e.i32(kPenFall+4) = 0;
    e.i32(kPenGround) = 0;
    pen_show(e, 2, ran ? 1 : 0, w);
    w.process(e, kPenShown);
    set_state(e, kPenState, kPenDive);
}
/** How far the slope is from level, the other way round. */
inline std::int32_t pen_slope(Ent e) { return s3k_badniks::less(e.i32(kPenMode)==2 ? 0x80 : 0x100, e.i32(kPenSlope)); }
/** it lands on a slope: with its speed, or turned where the slope is against it. */
inline void pen_land(Ent e) {
    if (e.i32(kPenSlope)==0) return;
    const std::int32_t slope = pen_slope(e), speed = e.i32(0x18);
    if (speed<0 ? slope>=0x20 : slope!=0&&slope<=0xe0) {
        e.u8(0x56) = e.u8(0x56)^1;
        e.i32(kPenSpeed) = s3k_badniks::less(0, e.i32(kPenSpeed));
    } else e.i32(kPenSpeed) = speed;
}
/** Counts down what is left; whether it was still running. */
inline bool pen_count(Ent e) {
    if (e.i8(kPenTimer)<=0) return false;
    e.u8(kPenTimer) -= 1;
    return true;
}
template <class W> inline void pen_idle(Ent e, W& w) {
    if (pen_count(e)&&e.i8(kPenTimer)>0) return;
    e.u8(kPenTimer) = 0x76;
    pen_show(e, 1, 0, w);
    e.i32(kPenStep) = static_cast<std::int32_t>(e.i32(kPenRate));
    e.u16(kPenShown+0x10) = 1;
    set_state(e, kPenState, kPenWaddle);
}
/** A round of its steps is over: the next is a frame faster. */
template <class W> inline void pen_waddle(Ent e, W& w) {
    e.i32(kPenSpeed) += s3k_badniks::flipped(e) ? static_cast<std::int64_t>(e.i32(kPenPush)) : -static_cast<std::int64_t>(e.i32(kPenPush));
    pen_count(e);
    if (e.i8(kPenTimer)>2) {
        e.u16(kPenShown+0x14) = static_cast<std::uint16_t>(e.i32(kPenStep));
        w.process(e, kPenShown);
        if (e.i32(kPenShown+8)!=e.u16(kPenCount)-1) return;
        e.i32(kPenShown+8) = e.u8(kPenShown+0x18);
        if (e.i32(kPenStep)>1) e.i32(kPenStep) -= 1;
        return;
    }
    const std::int32_t slope = pen_slope(e);
    const bool against = e.i32(kPenAngle)!=0&&(e.i32(kPenSpeed)>0 ? slope!=0&&slope<0xe0 : e.i32(kPenSlope)!=0&&slope>0x20);
    if (against) {
        e.u8(0x56) = e.u8(0x56)^1;
        e.u8(kPenTimer) = 0x40;
        e.i32(0x18) = e.i32(0x1c) = 0;
        e.i32(kPenSpeed) = 0;
        pen_show(e, 0, 0, w);
        set_state(e, kPenState, kPenDelay);
    } else pen_jump(e, w);
    e.u16(kPenShown+0x10) = static_cast<std::uint16_t>(e.i32(kPenRate));
}
template <class W> inline void pen_dive(Ent e, W& w) {
    if (e.u8(kPenTimer)==0) {
        e.i32(kPenFall) = 0x1c00;
        e.i32(kPenFall+4) = 1;
    }
    if (e.i32(kPenShown+8)>=e.u16(kPenCount)-1) {
        pen_count(e);
        if (e.i32(kPenGround)!=0) {
            e.u8(kPenTimer) = 0x26;
            e.i32(0x1c) = 0;
            pen_show(e, 3, 0, w);
            e.i32(kPenGround) = 1;
            e.i32(kPenWas) = 0;
            set_state(e, kPenState, kPenSlide);
            if (e.i32(kPenMode)==2) e.i32(kPenSpeed) = s3k_badniks::less(0, e.i32(kPenSpeed));
        }
    }
    w.process(e, kPenShown);
}
/** The snow it throws up, at every other width of the cloud. */
template <class W> inline void pen_snow(Ent e, W& w) {
    const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    d.i32(s3k_fragments::kGravity) = 0;
    w.anim(d, s3k_fragments::kSprite, w.st(kDebris).u16(s3k_fragments::kSpritesFile), 2, true, 0);
    d.u16(8) = 0;
    const int low = w.hitbox(e, kPenShown, 0).bottom;
    d.i16(0xe) += (low<0 ? -low : low)+1;
    const int width = w.frame_width(d, s3k_fragments::kSprite, w.st(kDebris).u16(s3k_fragments::kSpritesFile));
    const int over = d.i16(0xa)%width-width;
    d.i16(0xa) += (over<0 ? -over : over)-width/2;
    if (d.i16(0xa)==e.i16(kPenSnow+2)) w.reset(d);
    e.i32(kPenSnow) = static_cast<std::int32_t>(d.i32(8));
    e.i32(kPenSnow+4) = static_cast<std::int32_t>(d.i32(0xc));
}
template <class W> inline void pen_unslide(Ent e, W& w) {
    const bool right = s3k_badniks::flipped(e);
    e.i32(kPenSpeed) += right ? -static_cast<std::int64_t>(e.i32(kPenPush)) : static_cast<std::int64_t>(e.i32(kPenPush));
    if (right ? e.i32(kPenSpeed)<=0 : e.i32(kPenSpeed)>=0) {
        e.i32(kPenSpeed) = 0;
        e.u8(0x56) = e.u8(0x56)^1;
        pen_rest(e, w);
        e.u8(kPenTimer) = static_cast<std::uint8_t>(e.u8(kPenWaits));
        e.u16(8) = 0;
        e.u16(0xc) = 0;
    }
    w.process(e, kPenShown);
    w.st(kPenPen).i32(kPenSliding) = 2;
}
/** Without Icecap's setup there would be no snow. */
template <class W> inline void pen_slide(Ent e, W& w) {
    if (e.i32(kPenGround)==0) return;
    const Static st = w.st(kPenPen);
    if (e.i32(kPenWas)==0&&(e.i32(kPenMode)==2 ? e.i16(kPenVel+6)<0 : e.i16(kPenVel+6)>=1)) {
        pen_land(e);
        e.u8(kPenTimer) = 0x2a;
    }
    int frame = 0;
    if (e.i32(kPenSlope)!=0) {
        const int part = (e.i32(kPenSlope)>>3) & 15;
        frame = st.i32(kPenTable+4*(s3k_badniks::flipped(e) ? 15-part : part));
    }
    pen_show(e, 3, frame, w);
    if (pen_count(e)) pen_snow(e, w);
    if (e.u8(kPenTimer)==0) {
        pen_show(e, 4, 0, w);
        set_state(e, kPenState, kPenUnslide);
        pen_unslide(e, w);
    }
    st.i32(kPenSliding) = 2;
}
/** Its boxes by the frame it shows: the inner one is a pixel narrower on each side. */
template <class W> inline void pen_boxes(Ent e, W& w) {
    const Box b = w.hitbox(e, kPenShown, 0);
    s3k_badniks::box_put(e, kPenOuter, b);
    s3k_badniks::box_put(e, kPenKept, b);
    s3k_badniks::box_put(e, kPenInner, {static_cast<std::int16_t>(b.left+1), b.top, static_cast<std::int16_t>(b.right-1), b.bottom});
}
template <class W> inline void pen_update(Ent e, W& w) {
    pen_boxes(e, w);
    switch (next_state(e, kPenState)) {
        case kPenInit:
            e.u8(0x57) = static_cast<std::uint8_t>(e.u8(kPenGroup));
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            e.i32(0x18) = e.i32(0x1c) = 0;
            e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kPenWay));
            pen_rest(e, w);
            break;
        case kPenIdle: pen_idle(e, w); break;
        case kPenWaddle: pen_waddle(e, w); break;
        case kPenDelay:
            pen_count(e);
            if (e.u8(kPenTimer)==0) pen_jump(e, w);
            break;
        case kPenDive: pen_dive(e, w); break;
        case kPenSlide: pen_slide(e, w); break;
        case kPenUnslide: pen_unslide(e, w); break;
        default: break;
    }
    if (e.i32(kPenGround)==0) e.i32(0x1c) += e.i32(kPenMode)==1 ? static_cast<std::int64_t>(e.i32(kPenFall)) : -static_cast<std::int64_t>(e.i32(kPenFall));
    pen_boxes(e, w);
    const auto four = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(kPenGround)!=0 ? e.i32(kPenSpeed) : e.i32(0x18))*4);
    e.i32(kPenWas) = static_cast<std::int32_t>(e.i32(kPenGround));
    e.i32(kPenVel) = static_cast<std::int32_t>(e.i32(0x18));
    e.i32(kPenVel+4) = static_cast<std::int32_t>(e.i32(0x1c));
    e.i32(kPenAngle) = static_cast<std::int32_t>(e.i32(kPenSlope));
    w.movement(e, s3k_badniks::box(e, kPenOuter), s3k_badniks::box(e, kPenInner));
    e.i32(kPenSlope) = static_cast<std::int32_t>(e.i32(kPenAngle));
    // The slope behind it, by the tile under its feet there.
    const int far = (four>>16)<0 ? -(four>>16) : four>>16, below = e.i16(kPenKept+6)+1;
    const auto x = static_cast<std::int16_t>(e.i16(0xa)+(s3k_badniks::flipped(e) ? -far : far));
    const int y = e.i16(0xe)+(e.i32(kPenMode)==2 ? -below : below), plane = e.i32(kPenMode)==2 ? 2 : 0;
    const int tile = w.tile_at(w.zone().u16(0x244), x>>4, static_cast<std::int32_t>(static_cast<std::uint32_t>(y)<<16)>>20);
    e.i32(kPenAngle) = w.tile_angle(tile, 0, plane);
    if (e.i32(0x18)>0) e.u8(0x56) |= 1;
    if (e.i32(0x18)<0) e.u8(0x56) &= ~1;
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, s3k_badniks::box(e, kPenOuter))!=0&&w.badnik_break(p, e, 0)) w.reset(e);
    });
    if (e.u8(0x54)==2&&!w.on_screen(e)&&!w.start_on_screen(e, kPenStart)) {
        s3k_badniks::go_home(e, kPenStart);
        e.u8(0x5d) = 0;
        e.u8(0x54) = 4;
        set_state(e, kPenState, kPenInit);
    }
    w.st(kPenPen).i32(kPenLives) = 1;
}

// ---------------------------------------------------------------------------------------------------------------- the Uni

constexpr int kUniKind = 0x60, kUniIce = 0x61, kUniBody = 0x62, kUniOrb = 0x64, kUniCount = 0x66, kUniRadius = 0x68, kUniSpin = 0x70,
              kUniAngle = 0x78, kUniNear = 0x80, kUniThrow = 0x84, kUniSpeed = 0x88, kUniOrder = 0x90, kUniDrops = 0x94, kUniKept = 0x98,
              kUniState = 0xb0, kUniShown = 0xc0, kUniStart = 0xe0, kUniBox = 0xe8, kUniOwner = 0xf0, kUniTimer = 0xf2, kUniThrows = 0xf4;
constexpr int kUniPlace = 0x30;   // an orb's number
constexpr int kUniStatic = 6, kUniFrames = 4;
constexpr std::uint64_t kUniGoes = 0x21fa20, kUniFlies = 0x21fa50, kUniOrbIce = 0x21faf0, kUniOrbInit = 0x21fc80, kUniOrbSpike = 0x21fcd0,
                        kUniFollows = 0x21fda0, kUniInit = 0x21fe40, kUniStays = 0x220060;

inline void uni_static_load(Static st) {
    st.i32(0) = 0;
    st.u16(kUniFrames) = 0xffff;
}
template <class W> inline void uni_stage_load(W& w) {
    w.st(kUni).u16(kUniFrames) = w.sprites("Uni.bin");
    w.badnik_class(kUni, 1, 1, 1);
}
template <class W> inline void uni_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kUniKind) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x400000;
    e.u8(0x5b) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.i32(kUniStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kUniStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.i32(kUniOwner) = 0;
    for (int k : {0, 4}) e.i32(kUniSpeed+k) = e.i32(kUniSpeed+k)/16;
    for (int k = 0; k<24; k += 4) e.i32(kUniKept+k) = static_cast<std::int32_t>(e.i32(kUniRadius+k));
    set_state(e, kUniState, e.u8(kUniKind)==3 ? kUniOrbInit : kUniInit);
}
/** gone off the screen; the ball with its start's place too, to come again there. */
template <class W> inline void uni_leaves(Ent e, W& w) {
    if (e.u8(kUniKind)==3) {
        if (e.u16(kUniOwner)==0&&!w.on_screen(e)) w.reset(e);
        return;
    }
    if (w.on_screen(e)||w.start_on_screen(e, kUniStart)) return;
    s3k_badniks::go_home(e, kUniStart);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    e.i32(kUniAngle) = e.i32(kUniAngle+4) = 0;
    set_state(e, kUniState, kUniInit);
}
/** an orb on its way around the ball, or thrown. Of a ball destroyed it may be left as Debris. */
template <class W> inline void uni_orb_move(Ent e, W& w) {
    const Ent ball = w.entity(e.u16(kUniOwner));
    if (e.i32(kUniThrows)!=0) {
        s3k_badniks::step(e);
        return;
    }
    if (ball.u8(0x54)==4) {
        w.reset(e);
        return;
    }
    if (ball.u64(kUniState)==kUniGoes) {
        if (ball.i32(kUniDrops)!=0) {
            const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
            d.i32(s3k_fragments::kBlink) = 1;
            d.i32(s3k_fragments::kAnimating) = 0;
            d.i32(0x18) = w.cos1024(e.i16(kUniAngle+2))*96;
            d.i32(0x1c) = w.sin1024(e.i16(kUniAngle+6))*96;
            d.u8(0x57) = static_cast<std::uint8_t>(ball.u8(0x57));
            d.i32(s3k_fragments::kGravity) = 0x3800;
            w.anim(d, s3k_fragments::kSprite, w.st(kUni).u16(kUniFrames), e.u16(kUniShown+0xc), true, e.i32(kUniShown+8));
        }
        w.reset(e);
        return;
    }
    const int part = static_cast<std::int16_t>(0x400/ball.u8(kUniCount))*e.i16(kUniPlace);
    for (int k : {2, 6}) e.i16(kUniAngle+k) = static_cast<std::int16_t>((part+ball.i16(kUniAngle+k)) & 0x3ff);
    const int cos = w.cos1024(e.i16(kUniAngle+2)), sin = w.sin1024(e.i16(kUniAngle+6));
    const auto at = [](int middle, int radius, int by) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(middle)+static_cast<std::uint32_t>(radius*by)*64); };
    e.i32(8) = at(ball.i32(8), ball.i16(kUniRadius+2), cos);
    e.i32(0xc) = at(ball.i32(0xc), ball.i16(kUniRadius+6), sin);
    const int over = ball.u8(kUniOrder)<3 ? e.u8(kUniOrder)-1 : e.i16(kUniAngle+2)<0x200 ? 1 : -1;
    e.u8(0x57) = static_cast<std::uint8_t>(ball.u8(0x57)+over);
    if (ball.i32(kUniThrows)==0||e.i16(kUniAngle+2)!=0x100) return;
    e.i32(kUniThrows) = 1;
    e.i32(0x18) = static_cast<std::int32_t>(static_cast<std::int64_t>(ball.i32(0x18))*ball.i32(kUniThrow)>>16);
    e.u16(kUniOwner) = 0;
}
template <class W> inline void uni_init(Ent e, W& w) {
    const Ent p = w.entity(0);
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    for (int k = 0; k<24; k += 4) e.i32(kUniRadius+k) = static_cast<std::int32_t>(e.i32(kUniKept+k));
    e.i32(kUniThrows) = 0;
    const int kind = e.i8(kUniKind);
    if (kind==0) set_state(e, kUniState, kUniStays);
    if (kind==1) {
        const bool right = e.i32(8)<p.i32(8);
        e.u8(0x56) = right;
        e.i32(0x18) = right ? static_cast<std::int32_t>(e.i32(kUniSpeed)) : s3k_badniks::less(0, e.i32(kUniSpeed));
        set_state(e, kUniState, kUniFlies);
    }
    if (kind==2) set_state(e, kUniState, kUniFollows);
    const int frames = w.st(kUni).u16(kUniFrames);
    for (int i = 0; i<e.u8(kUniCount); ++i) {
        const Ent orb = w.create(kUni, 3, e.i32(8), e.i32(0xc));
        orb.u16(kUniOwner) = static_cast<std::uint16_t>(w.slot(e));
        orb.u8(kUniIce) = static_cast<std::uint8_t>(e.u8(kUniIce));
        orb.i32(kUniPlace) = i;
        w.anim(orb, kUniShown, frames, e.u16(kUniOrb), true, 0);
        s3k_badniks::box_put(orb, kUniBox, w.hitbox(orb, kUniShown, 0));
        uni_orb_move(orb, w);
    }
    w.anim(e, kUniShown, frames, e.u16(kUniBody), true, 0);
    s3k_badniks::box_put(e, kUniBox, w.hitbox(e, kUniShown, 0));
}
inline void uni_spin(Ent e, bool right, bool back) {
    for (int k : {0, 4}) e.i32(kUniAngle+k) += right!=back ? -static_cast<std::int64_t>(e.i32(kUniSpin+k)) : static_cast<std::int64_t>(e.i32(kUniSpin+k));
}
template <class W> inline void uni_flies(Ent e, W& w) {
    const bool right = e.u8(0x56)!=0;
    uni_spin(e, right, false);
    s3k_badniks::step(e);
    if (e.i32(kUniThrows)!=0) return;
    const auto edge = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(8))+static_cast<std::uint32_t>(right ? static_cast<std::int32_t>(e.i32(kUniNear))
                                                                                                                       : s3k_badniks::less(0, e.i32(kUniNear))));
    if (right ? w.entity(0).i32(8)<edge : w.entity(0).i32(8)>edge) e.i32(kUniThrows) = 1;
}
/** It goes towards the first player while he runs. */
template <class W> inline void uni_follows(Ent e, W& w) {
    const Ent p = w.entity(0);
    const bool right = e.i32(8)<p.i32(8);
    e.u8(0x56) = right;
    if (p.i32(0x50)!=0&&p.i32(0x34)!=0) {
        uni_spin(e, right, true);
        for (int k : {0, 4}) e.i32(0x18+k) = right ? static_cast<std::int32_t>(e.i32(kUniSpeed+k)) : s3k_badniks::less(0, e.i32(kUniSpeed+k));
    } else {
        e.i32(0x18) = 0;
        e.i32(0x1c) = 0;
    }
    s3k_badniks::step(e);
}
template <class W> inline void uni_update(Ent e, W& w) {
    if (e.u8(kUniKind)==3) return;
    switch (next_state(e, kUniState)) {
        case kUniInit: uni_init(e, w); break;
        case kUniFlies: uni_flies(e, w); break;
        case kUniFollows: uni_follows(e, w); break;
        case kUniGoes:   // its orbs have seen it
            e.i16(kUniTimer) -= 1;
            if (e.i16(kUniTimer)<=0) w.reset(e);
            break;
        default: break;
    }
    if (e.u64(kUniState)!=kUniGoes)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kBadnikTouch, p, e, s3k_badniks::box(e, kUniBox))==0||!w.badnik_break(p, e, 0)) return true;
            e.u8(0x5d) = 0;
            e.u16(kUniTimer) = 2;
            set_state(e, kUniState, kUniGoes);
            return false;
        });
    uni_leaves(e, w);
}
/** An orb of ice melts on whoever it touches, and on a shield that throws it back. */
template <class W> inline void uni_orb_ice(Ent e, W& w) {
    if (e.u16(kUniTimer)!=0) {
        w.process(e, kUniShown);
        if (e.i32(kUniShown+8)==e.u16(kUniShown+0x16)-1) w.reset(e);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (s3k_badniks::shot_touch(p, e, s3k_badniks::box(e, kUniBox), w)==0) return;
        const Ent shield = w.entity(w.shield_slot()+p.u16(0x196));
        if (w.is(shield, kShield)&&shield.u64(0x68)==s3k_badniks::kInstaShield&&e.i32(kUniThrows)==0) return;
        if (!w.thrown_back(p, e)) return;
        e.i32(0x18) = e.i32(0x1c) = 0;
        e.u16(kUniTimer) = 1;
    });
    uni_orb_move(e, w);
}
template <class W> inline void uni_late_update(Ent e, W& w) {
    if (e.u8(kUniKind)!=3) return;
    switch (next_state(e, kUniState)) {
        case kUniOrbInit:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            if (e.u8(kUniIce)==0) set_state(e, kUniState, kUniOrbSpike);
            if (e.u8(kUniIce)==1) set_state(e, kUniState, kUniOrbIce);
            break;
        case kUniOrbSpike:
            w.each(kPlayer, false, [&](Ent p) {
                if (w.check(kTouch, p, e, s3k_badniks::box(e, kUniBox))!=0) w.hit(p, e);
            });
            uni_orb_move(e, w);
            break;
        case kUniOrbIce: uni_orb_ice(e, w); break;
        default: break;
    }
    uni_leaves(e, w);
}

}  // namespace s3k_icz
