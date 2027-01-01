// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "aiz_ending.hpp"
#include "icz_setup.hpp"

namespace s3k_icz {

constexpr int kIntroType = 0x60, kIntroSize = 0x64, kIntroParam = 0x6c, kIntroParam2 = 0x70, kIntroState = 0x78, kIntroSprite = 0x88, kIntroStart = 0xa8,
              kIntroBox = 0xb0, kIntroWait = 0xb8, kIntroRay = 0xc0, kIntroLight = 0xe0, kIntroGlow = 0x100;
constexpr int kBoardSprites = 4, kBeamSprites = 6, kSfxSnow = 8, kSfxImpact = 0xa, kSfxRumble = 0xc, kSfxPuff = 0xe, kRumbleLoop = 0x10, kSnowLoop = 0x14,
              kSoundPhase = 0x18, kSnowLayers = 0x1c, kSnowX = 0x20, kSnowY = 0x24;
enum IntroType : int { kSnowboard, kFall, kTeleporter, kTeleporterProng, kAvalancheLimit, kAvalancheControl, kBGControl };
constexpr std::uint64_t kBoardWaits = 0x265630, kBoardLands = 0x265ad0, kBoardFlies = 0x265930, kBoardLost = 0x265890, kFallWaits = 0x2652f0,
                        kBeamWaits = 0x265d90, kBeamGlows = 0x265cc0, kBeamStands = 0x265d70, kSnowEnds = 0x264970, kCaves = 0x264c40;
constexpr std::uint64_t kPlayerFalls = 0x263430, kPlayerThrown = 0x263590, kBoardAir = 0x2635c0, kBoardGround = 0x263880, kSidewind = 0x263ce0,
                        kBeamed = 0x2640c0, kBeamedUp = 0x263fe0;
constexpr std::uint64_t kStepLand = 0x264650, kStepSnow = 0x264520, kStepAvalanche = 0x264150, kStepDig = 0x264340, kStepFloor = 0x2642b0;
constexpr std::uint64_t kPlayerStill = 0x15fa20, kGravityOn = 0x1e31e0, kPlayerDrop = 0x1e8fc0, kInputOfP1 = 0x1e42a0;
constexpr std::uint64_t kCameraX = 0x1c21d0, kCameraFull = 0x1c2280;
constexpr std::uint64_t kScanPlain = 0x2277c0, kScanNear = 0x227b70, kScanFar = 0x227c10;
constexpr int kBoardWay = 0x318, kBoardPause = 0x31c, kPlayerCamera = 0x130, kSlideSfxOf = 0x1276;

constexpr int kNearBelow = -0x20, kFarBelow = 0x400;
template <class F> inline void far_lines(std::int32_t screen_y, std::int32_t height, int below, F f) {
    const std::int32_t top = low32((std::int64_t{screen_y}+0x100)*72)/256;
    for (int i = 0; i<height; ++i) f(i, (((top+i) & 0x1ff)+below)*0x10000);
}
inline bool is_snow_step(std::uint64_t step) {
    return step==kStepLand||step==kStepSnow||step==kStepAvalanche||step==kStepDig||step==kStepFloor;
}

inline void intro_static_load(Static st) {
    for (int off = 0; off<0x28; off += 4) st.i32(off) = off>=4&&off<0x10 ? -1 : 0;
}
template <class W> inline void intro_stage_load(W& w) {
    const Static st = w.st(kICZ1Intro);
    st.u16(kBoardSprites) = w.sprites("Snowboard.bin");
    st.u16(kBeamSprites) = w.sprites("Teleporter.bin");
    st.u16(kSfxSnow) = w.sfx("3K_ICZ/SnowSlide.wav");
    st.u16(kSfxImpact) = w.sfx("Stage/Impact4.wav");
    st.u16(kSfxRumble) = w.sfx("Stage/Rumble.wav");
    st.u16(kSfxPuff) = w.sfx("Stage/Puff.wav");
    st.i32(kRumbleLoop) = 0x352b;
    st.i32(kSnowLoop) = 0xf40;
    for (int off : {kSnowLayers, kSnowX, kSnowY}) st.i32(off) = 0;
}

inline Box intro_box(Ent e) { return {e.i16(kIntroBox), e.i16(kIntroBox+2), e.i16(kIntroBox+4), e.i16(kIntroBox+6)}; }
inline void speeds(Ent e, int x, int y) {   // in whole pixels
    e.i32(0x18) = x*0x10000;
    e.i32(0x1c) = y*0x10000;
}
inline void intro_moves(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}

template <class W> inline void intro_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kIntroType) = static_cast<std::uint8_t>(data);
    const Static st = w.st(kICZ1Intro);
    const auto range = [&](std::int32_t v) {
        e.i32(0x20) = v;
        e.i32(0x24) = v;
    };
    const auto icon = [&](int frame) { w.anim(e, kIntroSprite, w.st(kItemBox).u16(0x18), 2, true, frame); };   // seen in the editor only
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    range(0x800000);
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(kIntroStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kIntroStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    switch (e.u8(kIntroType)) {
        case kSnowboard: {
            e.i32(kIntroWait) = 0x10;
            w.anim(e, kIntroSprite, st.u16(kBoardSprites), 0, true, 0);
            set_state(e, kIntroState, kBoardWaits);
            const int who = w.scene(kScenePlayers) & 0xff;
            if (who==2||who==4) w.reset(e);
            break;
        }
        case kFall:
            e.i32(kIntroWait) = 0x20;
            e.u8(0x5d) = 0;
            icon(8);
            set_state(e, kIntroState, kFallWaits);
            break;
        case kTeleporter:
            e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-4);
            w.anim(e, kIntroSprite, st.u16(kBeamSprites), 0, true, 0);
            w.anim(e, kIntroRay, st.u16(kBeamSprites), 1, true, 0);
            w.anim(e, kIntroLight, st.u16(kBeamSprites), 1, true, 2);
            set_state(e, kIntroState, kBeamWaits);
            break;
        case kTeleporterProng:
            e.u8(0x57) = w.zone().u8(0x25f);
            w.anim(e, kIntroSprite, st.u16(kBeamSprites), 0, true, 1);
            break;
        case kAvalancheLimit:
            e.u8(0x5d) = 0;
            icon(0xb);
            break;
        case kAvalancheControl:
        case kBGControl:
            range(0x8000000);
            e.u8(0x54) = 2;
            e.u8(0x5d) = e.u8(kIntroType)==kBGControl;
            icon(0xc);
            set_state(e, kIntroState, e.u8(kIntroType)==kBGControl ? kCaves : kSnowEnds);
            break;
        default: break;
    }
    for (int axis = 0; axis<2; ++axis) {
        const std::int16_t half = e.i16(kIntroSize+2+4*axis);
        e.i16(kIntroBox+2*axis) = static_cast<std::int16_t>(-half);
        e.i16(kIntroBox+4+2*axis) = half;
    }
}

// --- The snowboard ---
/** snow behind it. */
template <class W> inline void board_snow(Ent p, int below, W& w) {
    const Ent d = w.create(kDebris, 1, static_cast<std::int32_t>(p.i32(8)), low32(std::int64_t{p.i32(0xc)}+below));   // parts of a pixel
    w.anim(d, 0x70, w.st(kICZ1Intro).u16(kBoardSprites), 0xa, true, 0);
    d.i16(0xe) = static_cast<std::int16_t>(d.i16(0xe)+0x14);
    const int r = w.rand_zone(0, 0x200);
    d.i32(0x1c) = -r*0x100;
    d.i16(0xa) = static_cast<std::int16_t>(d.i16(0xa)-(r & 0xf));
    d.i16(0x1a) = -1;
    d.i32(0x18) += p.i32(0x18)/2;
    d.i32(0x1c) += p.i32(0x1c)/3;
    d.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)-1);
}
/** The three animations each character has on it: @p kind 1 in the air, 2 on the ground. */
template <class W> inline void board_anim(Ent p, int kind, bool force, int frame, W& w) {
    w.anim(p, 0x138, w.st(kICZ1Intro).u16(kBoardSprites), (3*p.u16(0x1a8)-kind) & 0xffff, force, frame);
}
/** from where his feet are to the PlatformNode, at 20 pixels a frame along the longer way. */
template <class W> inline void aim(Ent p, W& w) {
    const Ent node = w.entity(p.i32(kBoardWay) & 0xffff);
    const std::int32_t x = p.i32(8), y = low32(std::int64_t{p.i32(0xc)}+w.hitbox(p, 0x138).bottom*0x10000);
    const auto away = [](std::int32_t to, std::int32_t from) {
        const std::int32_t d = low32(std::int64_t{to}-from) >> 16;
        return d<0 ? -d : d;
    };
    const std::int32_t dx = away(node.i32(8), x), dy = away(node.i32(0xc), y);
    const auto part = [](std::int32_t less, std::int32_t more) { return more==0 ? 0 : (low32(std::int64_t{less}*0x10000)/more >> 2)*80; };
    std::int32_t vx = 0x140000, vy = 0x140000;
    if (dy<dx) vy = part(dy, dx);
    else vx = part(dx, dy);
    p.i32(0x18) = node.i32(8)<x ? -vx : vx;
    p.i32(0x1c) = node.i32(0xc)<y ? -vy : vy;
}
template <class W> inline bool aligned(int phase, W& w) { return w.zone().i32(0x14c)%5==phase; }

/** The sequence that follows as the first player lies in the snow. */
template <class W> inline void start_snow(W& w, Ent host) {
    constexpr std::uint64_t steps[5] = {kStepLand, kStepSnow, kStepAvalanche, kStepDig, kStepFloor};
    s3k_aiz_ending::sequence_start(host, steps, w);
}
inline void no_input_but(Ent p) {   // his own, left as he looks up
    s3k_transition::park(p);
    p.i32(0x2a8) = 1;
}
template <class W> inline void thrown(Ent p, W& w) {
    speeds(p, -2, -4);
    p.i32(0x34) = 0;
    w.anim(p, 0x138, p.u16(0x190), 0x35, true, 0);
}

template <class W> inline void board_air_state(Ent p, W& w) {
    const Static st = w.st(kICZ1Intro);
    board_anim(p, 1, false, 0, w);
    if (p.i32(0x18)>=0x100000) p.i32(0x18) = 0x100000;
    if (w.tile_collision(p, p.u8(0x58), 3, 1, (w.hitbox(p, 0x138).right+2)*0x10000, 0, false)) {   // against a wall: that was it
        p.i32(0x50) = 0;
        thrown(p, w);
        set_state(p, 0x100, kPlayerAir);
        set_state(p, 0x110, kPlayerGround);
        set_state(p, 0xf0, kPlayerThrown);
        no_input_but(p);
        w.camera_bound();
        if (p.u16(0x196)==0) start_snow(w, p);
        const Ent board = w.create(kICZ1Intro, 0, static_cast<std::int32_t>(p.i32(8)), static_cast<std::int32_t>(p.i32(0xc)));
        speeds(board, -2, -4);
        set_state(board, kIntroState, kBoardLost);
        board.u8(0x54) = 2;
        board.i32(kIntroSprite+8) = 1;
        board.i32(0x30) = 0;
        w.shake(p.u16(0x196), 8, 0, 1, 1);
        w.play(st.u16(kSfxImpact));
    }
    if (w.sfx_playing(st.u16(kSfxSnow))) w.stop(st.u16(kSfxSnow));
}
inline void board_slots(Ent p, std::uint64_t air, std::uint64_t ground) {
    set_state(p, 0x100, air);
    set_state(p, 0x110, ground);
}
template <class W> inline void board_ground_state(Ent p, W& w) {
    const Static st = w.st(kICZ1Intro);
    const std::int32_t slope = p.i32(0x28);
    const bool steep = slope>=0x1e;
    board_anim(p, 2, true, slope>=0x30 ? 0 : slope>=0x1e ? 1 : slope>=0xc ? 2 : slope!=0 ? 3 : 4, w);
    p.i32(0x34) = 0x160000;
    p.i32(0x50) = 1;
    board_slots(p, kBoardAir, kBoardGround);
    if (p.u64(kPlayerCamera)!=0) w.camera_ahead();
    if (p.i32(0x2b8)!=0) {
        w.jump(p);
        if (p.u64(0xf0)==kPlayerAir) {
            p.i32(0x50) = 0;
            intro_moves(p);
            if (p.i32(0x18)>0x100000) p.i32(0x18) = 0x100000;
            board_anim(p, 1, false, 0, w);
            board_slots(p, kBoardAir, kBoardGround);
            w.stop(st.u16(kSfxSnow));
            p.i32(0x1e0) = 1;
        }
    } else if (p.i32(kBoardPause)>0) {
        p.i32(kBoardPause) -= 1;
    } else {
        w.each(kPlatformNode, true, [&](Ent node) {
            if (w.check(kTouch, p, node, {-16, -16, 16, 16})==0) return;
            p.i32(kBoardWay) = w.slot(node);
            p.i32(0x48) = 0;
            p.i32(8) = static_cast<std::int32_t>(node.i32(8));
            p.i32(0xc) = static_cast<std::int32_t>(node.i32(0xc));
            for (int off : {0x18, 0x1c, 0x34, 0x50, 0x1e0, 0x28}) p.i32(off) = 0;
            set_state(p, 0xf0, kSidewind);
            board_slots(p, 0, 0);
            aim(p, w);
            w.stop(st.u16(kSfxSnow));
            st.i32(kSoundPhase) = w.zone().i32(0x14c)%5;
            w.play(w.player_sfx(kSlideSfxOf));
        });
    }
    if (p.i32(0x50)!=0&&p.i32(0x1e0)==0) w.play_loop(st.u16(kSfxSnow), st.i32(kSnowLoop));
    board_snow(p, -2, w);
    board_snow(p, 0xc, w);
    if (!steep||p.u64(kPlayerCamera)==0) return;
    for (int i = 0; i<p.i16(0x1e)+1; ++i) w.camera_update(entity_at(p.u64(kPlayerCamera)));   // it falls behind on a steep way
}
template <class W> inline void sidewind_state(Ent p, W& w) {
    const Static st = w.st(kICZ1Intro);
    p.i32(0x48) = 0;
    board_slots(p, 0, 0);
    if (p.i32(kBoardWay)==0) {
        set_state(p, 0xf0, kBoardAir);
        return;
    }
    Ent node = w.entity(p.i32(kBoardWay) & 0xffff);
    const int bottom = w.hitbox(p, 0x138).bottom;
    const std::int32_t y = low32(std::int64_t{p.i32(0xc)}+(bottom<0 ? -bottom : bottom)*0x10000);
    const auto past = [](std::int32_t speed, std::int32_t at, std::int32_t to) { return speed>0 ? at>=to : at<=to; };
    p.i32(0x34) = 0;
    const bool there = past(p.i32(0x18), p.i32(8), node.i32(8))&&past(p.i32(0x1c), y, node.i32(0xc));
    p.i32(0x50) = 0;
    p.i32(0x1e0) = 0;
    if (there) {
        p.i32(kBoardWay) += 1;
        node = w.entity(p.i32(kBoardWay) & 0xffff);
        if (!w.is(node, kPlatformNode)) {   // the last one: on over the snow
            p.i32(0x48) = 1;
            p.i32(kBoardPause) = 0x3c;
            p.i16(0x36) = 0x16;
            p.i32(0x50) = 1;
            speeds(p, 0, 0);
            p.i16(0xe) = static_cast<std::int16_t>(p.i16(0xe)+0x10);
            if (p.u64(kPlayerCamera)!=0) entity_at(p.u64(kPlayerCamera)).i32(8) = static_cast<std::int32_t>(p.i32(8));
            p.i32(0x28) = 0;
            set_state(p, 0xf0, kBoardGround);
            board_slots(p, kBoardAir, kBoardGround);
            w.play_loop(st.u16(kSfxSnow), st.i32(kSnowLoop));
        } else {
            aim(p, w);
        }
    }
    w.anim(p, 0x138, st.u16(kBoardSprites), 3, true, node.i32(0x60));
    if (aligned(st.i32(kSoundPhase), w)) w.play(w.player_sfx(kSlideSfxOf));
    board_snow(p, -2, w);
    board_snow(p, 0xc, w);
}
/** at first the player jumps from off the screen, then onto the snowboard. */
template <class W> inline void board_waits(Ent e, W& w) {
    if (e.i32(kIntroWait)>0) {
        e.i32(kIntroWait) -= 1;
        w.each(kPlayer, false, [&](Ent p) {
            if (p.u16(0x196)!=0) {
                p.u8(0x54) = 0;
                return;
            }
            if (p.u64(0xf0)==kPlayerStill||w.check(kTouch, p, e, intro_box(e))==0) return;
            speeds(p, 0, 0);
            set_state(p, 0xf0, kPlayerStill);
            set_state(p, 0x120, kGravityOff);
            w.zone().i32(0x1e0+4*p.u16(0x196)) = 0;
            p.i16(0xa) = static_cast<std::int16_t>(p.i16(0xa)-0x28);
            p.i32(0xc) += std::int64_t{p.i32(0x240)}*-200;
            e.u8(0x5d) = 0;
        });
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, intro_box(e))==0) return;
        p.u8(0x56) = 0;
        p.i32(0x18) = 0x80000;
        p.i32(0x1c) = 0x28000;
        p.i32(0x34) = 0x80000;
        set_state(p, 0x120, kGravityOn);
        w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
        e.u8(0x5d) = 1;
        s3k_transition::park(p);
        set_state(e, kIntroState, kBoardLands);
    });
}
template <class W> inline void board_lands(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.hitbox(e, kIntroSprite))==0) return;
        w.each(kICZ1Intro, true, [&](Ent o) {
            if (o.u8(kIntroType)==kFall) w.reset(o);
        });
        speeds(p, 4, -8);
        p.i32(0xc) += p.i32(0x1c);
        p.i32(0xc) -= p.i32(0x240);
        speeds(e, 4, -6);
        w.anim(e, kIntroSprite, w.st(kICZ1Intro).u16(kBoardSprites), 0, true, 1);
        set_state(e, kIntroState, kBoardFlies);
    });
}
/** It turns, by its animation or, where that has no turning, by itself. */
template <class W> inline void board_turns(Ent e, int way, W& w) {
    if (e.u8(kIntroSprite+0x19)==0) w.process(e, kIntroSprite);
    else e.i32(0x30) += std::int64_t{way}*(0x200/(2*e.u16(kIntroSprite+0x16)));
    intro_moves(e);
    e.i32(0x1c) += 0x2800;
}
template <class W> inline void board_flies(Ent e, W& w) {
    const Ent p = w.entity(0);
    board_turns(e, 1, w);
    if (e.i32(0x1c)<=0) return;
    if (e.i32(0x18)>0x10000) {
        e.i32(0x18) -= std::int64_t{2}*p.i32(0x224);
        if (e.i32(0x18)<=0x10000) e.i32(0x18) = 0x10000;
    }
    p.i32(0x18) = static_cast<std::int32_t>(e.i32(0x18));
    if (e.i32(kIntroSprite+8)!=1||w.check(kTouch, p, e, w.hitbox(e, kIntroSprite))==0) return;
    p.u8(0x56) = 0;
    board_anim(p, 1, true, 0, w);
    set_state(p, 0xf0, kBoardAir);
    board_slots(p, 0, kBoardGround);
    w.restore_input(p);
    w.reset(e);
}
template <class W> inline void board_lost(Ent e, W& w) {
    board_turns(e, -1, w);
    if (!w.on_screen(e)) w.reset(e);
}

// --- The fall ---
template <class W> inline void fall_waits(Ent e, W& w) {
    if (e.i32(kIntroWait)>0) {
        e.i32(kIntroWait) -= 1;
        w.each(kPlayer, false, [&](Ent p) {
            if (p.u64(0xf0)==kPlayerStill||w.check(kTouch, p, e, intro_box(e))==0) return;
            speeds(p, 0, 0);
            set_state(p, 0xf0, kPlayerStill);
            set_state(p, 0x120, kGravityOff);
            if (p.u64(kPlayerCamera)==0) return;
            const Ent camera = entity_at(p.u64(kPlayerCamera));
            const int id = p.u16(0x196);
            camera.i16(0xa) = static_cast<std::int16_t>(camera.i16(0xa)+w.screen_size(id, 0)/6);
            camera.i16(0xe) = static_cast<std::int16_t>(camera.i16(0xe)+w.screen_size(id, 1)/2+0x20);
            set_state(camera, 0x60, 0);
        });
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, intro_box(e))==0) return;
        const int id = p.u16(0x196);
        p.i16(0xa) = static_cast<std::int16_t>(p.i16(0xa)-16*id);
        p.i16(0xe) = static_cast<std::int16_t>(p.i16(0xe)-48*id);
        p.i32(0x18) = 0x80000;
        p.i32(0x1c) = 0x48000;
        p.i32(8) -= p.i32(0x18);
        p.i32(0xc) -= p.i32(0x1c);
        p.i32(0x34) = static_cast<std::int32_t>(p.i32(0x18));
        p.u8(0x56) = 0;
        no_input_but(p);
        set_state(p, 0x120, kGravityOn);
        w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
        set_state(p, 0xf0, kPlayerFalls);
        set_state(e, kIntroState, 0);
        if (id==0) start_snow(w, e);
    });
}
template <class W> inline void falls_state(Ent p, W& w) {
    const int id = p.u16(0x196);
    if (p.i32(0x18)==0) {   // against the mountain
        thrown(p, w);
        set_state(p, 0xf0, kPlayerThrown);
        w.shake(id, 8, 0, 1, 1);
        w.play(w.st(kICZ1Intro).u16(kSfxImpact));
        return;
    }
    if (p.u64(kPlayerCamera)==0) return;
    const Ent camera = entity_at(p.u64(kPlayerCamera));   // it goes along once he is past its middle
    if (camera.u64(0x60)==kCameraFull) return;
    if (camera.u64(0x60)==kCameraX) {
        if (p.i16(0xe)>w.screen_middle(id)+w.screen_place(id, 1)) set_state(camera, 0x60, kCameraFull);
    } else if (p.i16(0xa)>w.screen_centre(id)+w.screen_place(id, 0)) {
        set_state(camera, 0x60, kCameraX);
    }
}
inline void thrown_state(Ent p) {
    if (p.i32(0x1c)<0x8000) p.i32(0x18) += p.i32(0x224);
}

// --- The teleporter ---
template <class W> inline void beam_solid(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, w.hitbox(e, kIntroSprite)); });
}
template <class W> inline void beam_waits(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (w.check(kTouch, p, e, intro_box(e))==0) {
        set_state(e, kIntroState, kBeamStands);
        return;
    }
    set_state(p, 0xf0, kBeamed);
    e.i32(0x10) = 0x200;
    e.i32(0x14) = 0x200;
    e.i32(kIntroGlow) = 0x44;
    set_state(e, kIntroState, kBeamGlows);
}
template <class W> inline void beam_glows(Ent e, W& w) {
    std::int32_t n = e.i32(kIntroGlow);
    if (n>1) e.i32(0x10) = n/4*0x200;
    if ((w.zone().u8(0x14c) & 1)!=0) {
        n -= 3;
        e.i32(kIntroGlow) = n;
        if (n<=1) {
            e.i32(kIntroLight+8) = 1;
            e.i32(kIntroRay+8) = 3;
            e.i32(0x10) = 0x200;
        }
        if (n<=-3) {
            e.u8(0x57) = w.zone().u8(0x25e);
            set_state(e, kIntroState, kBeamStands);
        }
    }
    beam_solid(e, w);
}
template <class W> inline void beamed_state(Ent p, W& w) {
    p.i32(0x48) = 0;
    p.u8(0x56) = 0;
    p.i32(0x18) = 0;
    p.i32(0x1c) = -0x20000;
    p.i32(0x50) = 0;
    w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
    p.u16(0x148) = 0xf0;
    set_state(p, 0x120, kGravityOff);
    set_state(p, 0xf0, kBeamedUp);
}
template <class W> inline void beamed_up_state(Ent p, W& w) {
    if (p.u16(0x148)>0x3c) {
        p.u16(0x148) = static_cast<std::uint16_t>(p.u16(0x148)-4);
        if (p.u16(0x148)<0x3c) p.u16(0x148) = 0x3c;
    }
    if (p.i32(0x1c)>=0) return;
    p.i32(0x1c) += 0x800;
    if (p.i32(0x1c)<0) return;
    p.i32(0x1c) = 0;
    if (p.i32(0x1a8)==4) {   // Knuckles, out of a glide
        w.anim(p, 0x138, p.u16(0x190), 0x48, true, 0);
        set_state(p, 0xf0, kPlayerDrop);
    } else {
        w.anim(p, 0x138, p.u16(0x190), 7, true, 0);
        p.u16(0x148) = 0x50;
        set_state(p, 0x120, kGravityOn);
    }
    p.i32(0x48) = 1;
}

// --- The avalanche and the background ---
/** right of it the snow is no ground any more, and gone. */
template <class W> inline void snow_ends(Ent e, W& w) {
    const Static st = w.st(kICZ1Intro);
    const int layer = w.zone().u16(0x246);
    w.each(kPlayer, false, [&](Ent p) {
        const int layers = w.zone().u8(0x254);
        const bool past = p.i32(8)>e.i32(8);
        if (past) p.u8(0x58) |= layers;
        else p.u8(0x58) = static_cast<std::uint8_t>((p.u8(0x58) & ~layers) | st.u8(kSnowLayers));
        p.i32(0x26c) = past ? 0 : static_cast<std::int32_t>(st.i32(kSnowX));
        p.i32(0x270) = past ? 0 : static_cast<std::int32_t>(st.i32(kSnowY));
        if (p.u16(0x196)!=0) return;
        w.layer_line(layer, 0) = past ? 0 : static_cast<std::int32_t>(st.i32(kSnowX));
        w.layer(layer, 0x1c) = past ? 0 : static_cast<std::int32_t>(st.i32(kSnowY));
    });
}
/** The layer's lines as far as @p way pixels of the stage move them. */
template <class W> inline void lines_after(int layer, std::int32_t way, W& w) {
    for (int line = 0; line<w.layer_lines(layer); ++line)
        w.layer_x(layer, line) = static_cast<std::int16_t>(low32(std::int64_t{way}*w.layer_parallax(layer, line))/256);
}
template <class W> inline void ground_tiles(int inside, W& w) {
    const Static st = w.st(kICZSetup);
    if (st.i32(kGroundFrame)==inside) return;
    st.i32(kGroundFrame) = inside;
    w.tiles_static(kICZSetup, kGround, 0);
    w.copy_tiles(1, 0, 0x11, 0, inside!=0 ? 2 : 0, 0x3e, 2, 2);
}
/** left of it the mountain, right of it, above, the way through the snow, and below the caves. */
template <class W> inline void caves(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (w.check(kTouch, p, e, intro_box(e))==0) return;
    const Static st = w.st(kICZSetup);
    if (p.i32(8)<=e.i32(8)) {
        w.layer_group(4, 0x10);
        w.layer_group(0, 0x10);
        w.layer(0, 0x1c) = 0;
        w.layer(0, 0x14) = 2;
        w.layer_scanline(0, kScanPlain);
        w.layer_group(1, 0);
        w.layer(1, 0x1c) = 0;
        w.layer_parallax(1, 0) = 0x40;
        w.layer_group(2, 0);
        w.layer_group(3, 0);
        if (st.i32(kGroundFrame)==1) ground_tiles(0, w);
        return;
    }
    w.layer_group(2, 0x10);
    w.layer_group(3, 0x10);
    const std::int32_t way = e.i32(kIntroParam);
    if (p.i32(0xc)>e.i32(0xc)) {
        w.layer_group(4, 0x10);
        w.layer_group(0, 1);
        w.layer(0, 0x1c) = 0x2480000;
        w.layer(0, 0x14) = 0x48;
        w.layer_scanline(0, kScanFar);
        lines_after(0, way, w);
        w.layer_group(1, 0);
        w.layer(1, 0x1c) = 0;
        w.layer_parallax(1, 0) = 0x30;
        w.layer_scanline(1, kScanNear);
        lines_after(1, way, w);
    } else {
        w.layer_group(4, 0);
        w.layer_group(0, 0);
        w.layer(0, 0x1c) = 0x2000000;
        w.layer(0, 0x14) = 0;
        w.layer_scanline(0, kScanPlain);
        lines_after(0, way, w);
        for (int i = 0; i<0x400; ++i) w.layer(0, 0x28+4*i) = static_cast<std::int32_t>(st.i32(kWaves+4*(i & 0xff)));
        w.layer_group(1, 0x10);
        w.layer(1, 0x1c) = 0;
        w.layer_parallax(1, 0) = 0x40;
        st.u8(kFadeRow) = 0;
        st.i16(kFadeTimer) = 0;
        fade_rows(0, w);
        sky_colours(0, w);
        sky_fade(0, w);
    }
    if (st.i32(kGroundFrame)==0) ground_tiles(1, w);
}

// --- The sequence after the fall: the snow comes down on him, and he digs himself out ---
template <class W> inline Ent snow_limit(W& w) {
    Ent found;
    w.each(kICZ1Intro, true, [&](Ent o) {
        if (!found&&o.u8(kIntroType)==kAvalancheLimit) found = o;
    });
    return found;
}
/** @p seq is the sequence itself: with its own place and speed it falls as the snow does. */
template <class W> inline bool snow_step(std::uint64_t step, Ent seq, W& w) {
    const Static st = w.st(kICZ1Intro);
    switch (step) {
        case kStepLand: {
            bool lies = false;
            w.each(kPlayer, false, [&](Ent p) { lies |= p.u16(0x196)==0&&p.i32(0x50)!=0; });
            return lies;
        }
        case kStepSnow: {
            speeds(seq, 0, 0);
            w.layer_group(w.zone().u16(0x246), w.zone().u8(0x25e)+2);
            w.play_loop(st.u16(kSfxRumble), st.i32(kRumbleLoop));
            const Ent limit = snow_limit(w);
            if (!limit) return true;
            seq.i32(8) = static_cast<std::int32_t>(limit.i32(8));
            seq.i32(0xc) = static_cast<std::int32_t>(limit.i32(0xc));
            st.i32(kSnowX) = 0;
            const std::int32_t far = low32(std::int64_t{limit.i32(0xc)}-limit.i32(kIntroSize+4));
            st.i32(kSnowY) = far<0 ? far : -far;
            st.i16(kSnowY+2) = static_cast<std::int16_t>(st.i16(kSnowY+2)+0x20);
            return true;
        }
        case kStepAvalanche: {
            if (w.zone().i32(0x14c)%6==0) w.shake(0, 0, 2, 1, 1);
            st.i32(kSnowY) -= seq.i32(0x1c);
            seq.i32(0x1c) += 0x1c00;
            const Ent limit = snow_limit(w);
            if (!limit) return false;
            const std::int32_t low = low32(std::int64_t{limit.i32(kIntroSize+4)}+limit.i32(0xc)-0x200000), now = st.i32(kSnowY);
            if ((now<0 ? -now : now)<low) return false;
            speeds(seq, 0, 0);
            st.i32(kSnowY) = low<0 ? low : -low;
            w.play_last(st.u16(kSfxRumble));
            return true;
        }
        case kStepDig: {
            const Ent p = w.entity(0);
            p.i32(0x2a8) = 0;
            w.run_input(p, kInputOfP1);
            if (p.i32(0x2b8)==0) {
                for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
                return false;
            }
            w.each(kPlayer, false, [&](Ent q) {
                w.restore_input(q);
                q.u8(0x56) = 0;
                w.update_player(q);
            });
            const Ent d = w.create(kDebris, 1, static_cast<std::int32_t>(p.i32(8)), static_cast<std::int32_t>(p.i32(0xc)));
            w.anim(d, 0x70, w.st(kDebris).u16(4), 8, true, 0);
            d.i16(0xe) = static_cast<std::int16_t>(d.i16(0xe)-0x18);
            d.u8(0x57) = p.u8(0x57);
            w.play(st.u16(kSfxPuff));
            w.each(kPlayer, true, [&](Ent q) {
                if (q.u8(0x54)!=0) return;
                if (q.i32(0x20c)!=0) w.sidekick_back(q);
                q.u8(0x54) = 2;
            });
            return true;
        }
        default:   // the snow stays the players' ground
            w.each(kPlayer, false, [&](Ent) { st.i32(kSnowLayers) = w.zone().i32(0x254); });
            return false;
    }
}

template <class W> inline void intro_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kBoardWaits: board_waits(e, w); break;
        case kBoardLands: board_lands(e, w); break;
        case kBoardFlies: board_flies(e, w); break;
        case kBoardLost: board_lost(e, w); break;
        case kFallWaits: fall_waits(e, w); break;
        case kBeamWaits: beam_waits(e, w); break;
        case kBeamGlows: beam_glows(e, w); break;
        case kBeamStands: beam_solid(e, w); break;
        case kSnowEnds: snow_ends(e, w); break;
        case kCaves: caves(e, w); break;
        default: break;
    }
}
template <class W> inline void intro_update(Ent e, W& w) { intro_state(e, next_state(e, kIntroState), w); }
template <class W> inline void intro_player_state(Ent p, std::uint64_t state, W& w) {
    switch (state) {
        case kPlayerFalls: falls_state(p, w); break;
        case kPlayerThrown: thrown_state(p); break;
        case kBoardAir: board_air_state(p, w); break;
        case kBoardGround: board_ground_state(p, w); break;
        case kSidewind: sidewind_state(p, w); break;
        case kBeamed: beamed_state(p, w); break;
        case kBeamedUp: beamed_up_state(p, w); break;
        default: break;
    }
}
template <class W> inline void intro_draw(Ent e, W& w) {
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    if (e.u8(kIntroType)==kTeleporter&&e.u64(kIntroState)==kBeamGlows&&(w.zone().u8(0x14c) & 1)!=0) {   // the ray and its light, drawn on top of each other
        const std::uint8_t ink = e.u8(0x5b);
        const std::int32_t scale = e.i32(0x10), side = e.i32(kIntroGlow)/4*0x10000;
        e.u8(0x5b) = 5;
        e.u8(0x56) = 0;
        w.draw_at(e, kIntroLight, x, y);
        e.i32(0x10) = 0x200;
        w.draw_at(e, kIntroRay, low32(std::int64_t{x}-side), y);
        e.u8(0x56) = 1;
        w.draw_at(e, kIntroRay, low32(std::int64_t{x}+side), y);
        e.i32(0x10) = scale;
        e.u8(0x5b) = ink;
    }
    if (e.u8(kIntroType)==kSnowboard) e.u8(0x5b) = 2;
    w.draw_at(e, kIntroSprite, x, y);
    if (e.u8(kIntroType)==kSnowboard) e.u8(0x5b) = 0;
}

}  // namespace s3k_icz
