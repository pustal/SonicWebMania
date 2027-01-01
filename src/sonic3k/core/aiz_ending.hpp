// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_aiz_ending {

using namespace s3k_raw;

constexpr std::uint64_t kInit = 0x2d6cc0, kWaitForPlayer = 0x2d6cf0, kWalk = 0x2d6e20, kAnim = 0x2d6c90, kJump = 0x181bd0;
constexpr std::uint64_t kStepArrive = 0x2d6af0, kStepLaugh = 0x2d6820, kStepLeap = 0x2d69b0, kStepDrop = 0x2d6880, kStepFall = 0x2d6a30;
constexpr std::uint64_t kBridgeInit = 0x1787c0, kBridgeWait = 0x1787f0, kBridgeWalk = 0x1788e0, kLeaves = 0x178730;   // type 2
constexpr std::uint64_t kLaughs = 0x23c7e0;   // types 3 and 4
constexpr std::uint64_t kStepCome = 0x1786a0, kStepStop = 0x178490, kStepBridgeLeap = 0x178620, kStepBreak = 0x1784f0;
constexpr std::uint64_t kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0, kPlayerNoInput = 0x1e4590;
constexpr std::uint64_t kBossRun = 0x272c20, kBossKnucklesRun = 0x2732d0;   // FlameMobile's: the players run off

// Knuckles.
constexpr int kSprite = 0x80, kButton = 0xa8, kButtonX = 0xc8, kButtonY = 0xcc, kSequence = 0xd0, kType = 0x104, kSubtype = 0x105;
// CutsceneSeq.
constexpr int kStep = 0x68, kStepTimer = 0x6c, kFlag = 0x78, kHost = 0x80, kSteps = 0x90, kPoints = 0x290, kFade = 0x2d0, kSkip = 0x2d8;
constexpr int kSequenceSlot = 15;

template <class W> inline void act_end(W& w) {
    w.music_play(0, true);
    w.each(kPlayer, false, [&](Ent p) {
        set_state(p, 0xf0, kPlayerGround);
        set_state(p, 0x110, kPlayerGround);
        set_state(p, 0x100, kPlayerAir);
        // no input from the pads any more, the old one kept.
        for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
        if (p.u64(0x290)!=kPlayerNoInput) {
            p.u64(0x378) = p.u64(0x290);
            p.u64(0x380) = p.u64(0x298);
        }
        set_state(p, 0x290, kPlayerNoInput);
        p.i32(0x2b4) = 1;   // to the right
        const bool knuckles = w.scene(kScenePlayers)==4;
        if (!knuckles)
            w.each(kKnuckles, true, [&](Ent e) {   // the one of this way stays
                e.u8(0x54) = 2;
                if (!w.on_screen(e)) w.reset(e);
            });
        w.each(kFlameMobile, false, [&](Ent e) { set_state(e, 0x60, knuckles ? kBossKnucklesRun : kBossRun); });
    });
    const auto zone = w.zone();
    zone.i32(0x160) += 0xc0;
    zone.u32(0x1a0) = zone.u32(0x160) << 16;
}

template <class W> inline void sequence_create(Ent e, W& w) {
    e.u8(0x54) = 2;
    e.u8(0x5d) = 0;
    e.u64(kFade) = 0;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x262)+1);
}
/** starts a sequence for @p host, its address; 0 if there is one. */
template <class W, int N> inline std::uint64_t sequence_start(Ent host, const std::uint64_t (&steps)[N], W& w) {
    const Ent e = w.entity(kSequenceSlot);
    if (e.u16(0x3e)!=0) return 0;
    w.reset_slot(kSequenceSlot, kCutsceneSeq);
    e.i32(8) = 0;
    e.i32(0xc) = 0;
    e.u64(kHost) = host.address();
    e.u64(0x88) = host.address();
    for (int i = 0; i<N; ++i) e.u64(kSteps+8*i) = steps[i];
    return e.address();
}

/** the players stop 192 px before Knuckles, one behind the other; Knuckles' music, and Knuckles comes. */
template <class W> inline bool step_arrive(Ent seq, Ent knux, W& w) {
    const int place = knux.i16(0xda)-knux.i8(kSubtype)*16;
    w.each(kPlayer, true, [&](Ent p) {
        const int id = p.u16(0x196);
        if (id==0&&p.i16(0xa)<place) seq.i32(kStepTimer) -= 1;
        if (p.i16(0xa)<place-24*id) return;
        p.i32(0x2b4) = 0;
        p.i32(0x2a8) = 1;   // looks up
        p.i16(0xa) = static_cast<std::int16_t>(place-24*id);
        p.i32(0x18) = 0;
        p.i32(0x34) = 0;
    });
    const int timer = seq.i32(kStepTimer);
    if (w.music().i32(0x24c)!=5||timer>=180) {
        seq.i32(kStepTimer) = 0;
        return false;
    }
    if (timer<24) return false;
    w.anim(knux, kSprite, w.st(kKnuckles).u16(4), 5, true, 0);
    knux.u16(kSprite+0x10) = 0x28;
    set_state(knux, 0x60, kWalk);
    return true;
}
/** Knuckles stops and laughs. */
template <class W> inline bool step_laugh(Ent seq, Ent knux, W& w) {
    if (seq.i32(kStepTimer)<44) return false;
    w.anim(knux, kSprite, w.st(kKnuckles).u16(6), 0, true, 0);
    set_state(knux, 0x60, kAnim);
    return true;
}
/** type 2: after three seconds Knuckles comes, and the camera rises no more. */
template <class W> inline bool step_come(Ent seq, Ent knux, W& w) {
    if (seq.i32(kStepTimer)<180) return false;
    w.zone().i32(0x170) = 0x5c0;
    w.anim(knux, kSprite, w.st(kKnuckles).u16(4), 5, true, 0);
    knux.u16(kSprite+0x10) = 0x28;
    set_state(knux, 0x60, kBridgeWalk);
    return true;
}
/** type 2: Knuckles stops. */
template <class W> inline bool step_stop(Ent seq, Ent knux, W& w) {
    if (seq.i32(kStepTimer)<32) return false;
    w.anim(knux, kSprite, w.st(kKnuckles).u16(4), 0, true, 0);
    set_state(knux, 0x60, 0);
    return true;
}
/** type 2: with the button down the bridge breaks, and who stands anywhere falls. */
template <class W> inline bool step_break(Ent seq, Ent knux, W& w) {
    if (seq.u8(kFlag)!=1) return false;
    const Ent bridge = w.entity(w.slot(knux)+1);
    if (w.is(bridge, kBridge)) bridge.u8(0xb0) = 1;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x50)!=1) return;
        w.anim(p, 0x138, p.u16(0x190), 0x35, true, 0);
        p.i32(0x50) = 0;
        set_state(p, 0xf0, kPlayerAir);
    });
    w.play(w.st(kKnuckles).u16(0xc));
    return true;
}
template <class W> inline bool step_leap(Ent seq, Ent knux, int wait, W& w) {
    if (seq.i32(kStepTimer)<=wait) return false;
    w.anim(knux, kSprite, w.st(kKnuckles).u16(4), 0xf, true, 0);
    knux.u16(kSprite+0x10) = static_cast<std::uint16_t>(knux.u16(kSprite+0x10)/2);
    set_state(knux, 0x60, kJump);
    knux.i32(0x18) = -0x10000;
    knux.i32(0x1c) = -0x40000;
    return true;
}
/** with the button down the bridge falls, and the way below is open. */
template <class W> inline bool step_drop(Ent seq, W& w) {
    if (seq.u8(kFlag)!=1) return false;
    w.each(kDrawBridge, false, [](Ent e) { e.i32(0x90) = 1; });
    const auto zone = w.zone();
    zone.i32(0x180) += 0x800;
    zone.u32(0x1c0) = zone.u32(0x180) << 16;
    w.each(kBoundsMarker, true, [](Ent e) { e.i32(0xb0) = 1; });
    return true;
}
/** the players fall. It does not end: the next level comes. */
template <class W> inline bool step_fall(W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kPlayerAir&&p.u16(0x144)!=0xf) w.anim(p, 0x138, p.u16(0x190), 0x35, false, 0);
    });
    return false;
}

template <class W, class F> inline void sequence_late_update(Ent e, W& w, F other) {
    const std::uint64_t step = e.u64(kSteps+8*e.u8(kStep));
    e.u64(0x60) = step;
    if (step!=0) {
        const Ent host = entity_at(e.u64(kHost));
        bool done = false;
        switch (step) {
            case kStepArrive: done = step_arrive(e, host, w); break;
            case kStepLaugh: done = step_laugh(e, host, w); break;
            case kStepLeap: done = step_leap(e, host, 96, w); break;
            case kStepCome: done = step_come(e, host, w); break;
            case kStepStop: done = step_stop(e, host, w); break;
            case kStepBridgeLeap: done = step_leap(e, host, 64, w); break;
            case kStepBreak: done = step_break(e, host, w); break;
            case kStepDrop: done = step_drop(e, w); break;
            case kStepFall: done = step_fall(w); break;
            default: done = other(step, e, host); break;
        }
        e.i32(kStepTimer) += 1;
        if (done) {
            e.u8(kStep) += 1;
            for (int off : {kStepTimer, 0x74, kFlag, 0x7c}) e.i32(off) = 0;
            for (int i = 0; i<8; ++i) e.u64(kPoints+8*i) = 0;
        }
        if (e.u64(kSteps+8*e.u8(kStep))==0) w.reset(e);
    }
    bool visible = e.i32(kFade)>0||e.i32(kFade+4)>0;
    for (int i = 0; i<8; ++i) visible = visible||(e.i32(kPoints+8*i)!=0&&e.i32(kPoints+8*i+4)!=0);
    e.u8(0x5d) = visible;
}
template <class W> inline void sequence_late_update(Ent e, W& w) {
    sequence_late_update(e, w, [](std::uint64_t, Ent, Ent) { return false; });
}

inline void static_load(Static st) {
    st.i32(0) = 0;
    for (int i = 4; i<0x24; i += 8) st.u64(i) = ~std::uint64_t{0};
    st.u64(0x24) = 0;
    st.u64(0x2c) = 0;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kKnuckles);
    st.u16(4) = w.sprites_of("3K_Players/Knux.bin");
    st.u16(6) = w.sprites_of("3K_Players/KnuxCutscene.bin");
    constexpr const char* sounds[14] = {"Stage/Button.wav", "Stage/Impact5.wav", "Stage/BridgeExplode.wav", "Stage/TakeOff.wav", "Stage/Drop.wav",
        "Stage/Explosion3.wav", "Stage/Rumble.wav", "Stage/Drill.wav", "Stage/DrillEnd.wav", "Stage/Impact4.wav", "Stage/Impact3.wav",
        "Stage/LedgeBreak3.wav", "Stage/Clack3.wav", "3K_SPZ/DoorReturn.wav"};
    for (int i = 0; i<14; ++i) st.u16(8+2*i) = w.sfx(sounds[i]);
    st.i32(0x24) = 0x352b;   // the button of another zone
    st.i32(0x28) = 0;
    st.i32(0x2c) = 0;
    w.badnik_class(kKnuckles, 0, 0, 1);
}

template <class W> inline void create(Ent e, W& w) {
    e.i32(0xd8) = e.i32(8);
    e.i32(0xdc) = e.i32(0xc);
    const bool bridge = e.u8(kType)==2;
    e.u8(0x54) = 0;
    if (w.scene(kScenePlayers)==4&&e.i8(kSubtype)!=1) return;
    e.u8(0x5b) = 1;
    e.u8(0x5d) = 1;
    e.i32(0x24) = 0x400000;
    e.u8(0x56) = 1;
    e.i32(0xe8) = 0;
    e.i32(0xec) = 8;
    e.i32(0xf0) = 0;
    set_state(e, 0x60, bridge ? kBridgeInit : kInit);
    if (bridge) e.u8(0x54) = 5;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(0x20) = bridge ? 0x800000 : 0x2000000;
    w.anim(e, kButton, w.st(kKnuckles).u16(6), 0x1b, false, 0);
    e.i32(kButtonX) = e.i32(8)+e.i32(0x108);
    e.i32(kButtonY) = e.i32(0xc)+e.i32(0x10c);
    if (w.in_game()) w.anim(e, kSprite, w.st(kKnuckles).u16(4), 0, true, 0);
}

/** the way back closes behind the player; 192 px before Knuckles, on the ground, the scene starts. */
template <class W> inline void wait_for_player(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (p.i16(0xa)<e.i16(0xda)-e.i8(kSubtype)*16||p.u64(0xf0)!=kPlayerGround) {
        w.zone().i32(0x170) = w.screen(4);
        w.zone().i32(0x150) = w.screen(0);
        return;
    }
    constexpr std::uint64_t steps[5] = {kStepArrive, kStepLaugh, kStepLeap, kStepDrop, kStepFall};
    e.u64(kSequence) = sequence_start(e, steps, w);
    if (w.entity(kSequenceSlot).u16(0x3e)!=0) w.entity(kSequenceSlot).u8(kSkip) = 0;
    if (w.scene(kSceneMode34f8)==0) w.music_transition(5, 0.0175f);
    set_state(e, 0x60, 0);
}

/** the same for type 2, at the bridge. */
template <class W> inline void wait_at_bridge(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (p.i16(0xa)<0x3990||p.u64(0xf0)!=kPlayerGround) {
        w.zone().i32(0x170) = w.screen(4);
        w.zone().i32(0x150) = w.screen(0);
        return;
    }
    constexpr std::uint64_t steps[4] = {kStepCome, kStepStop, kStepBridgeLeap, kStepBreak};
    e.u64(kSequence) = sequence_start(e, steps, w);
    if (w.entity(kSequenceSlot).u16(0x3e)!=0) w.entity(kSequenceSlot).u8(kSkip) = 0;
    w.music_transition(5, 0.0175f);
    set_state(e, 0x60, 0);
}
/** Knuckles laughs; out of sight the stage's music comes back. */
template <class W> inline void laugh_and_leave(Ent e, W& w) {
    w.process(e, kSprite);
    if (w.on_screen_now(e)) return;
    w.music_ref(0x258) = -1;
    w.music_restore(0.0175f);
    w.reset(e);
}

/** for types 1, 2 and 4 (whose switch is an entity of its own): up, down on the button, and a smaller leap back. */
template <class W> inline void jump(Ent e, W& w) {
    const Static st = w.st(kKnuckles);
    w.process(e, kSprite);
    e.i32(0x1c) += 0x3800;
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    if (e.i32(0x1c)<0) return;
    const int height = w.frame_height_of(st.u16(4), 0, 0);
    if (!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, height*0x8000, true)) return;
    e.i32(0x18) = static_cast<std::int32_t>(0-e.u32(0x18));
    e.i32(0x1c) = static_cast<std::int32_t>(0-e.u32(0x1c));
    entity_at(e.u64(kSequence)).u8(kFlag) = 1;
    if (e.i32(0x18)<0) {
        set_state(e, 0x60, e.u8(kType)==2 ? kLeaves : e.u8(kType)==4 ? kLaughs : 0);
        w.anim(e, kSprite, st.u16(6), 0, true, 0);
        e.i32(0x18) = 0;
        e.i32(0x1c) = 0;
        return;
    }
    if (e.u8(kType)==2) e.i16(kButtonY+2) += 8;
    else if (e.u8(kType)==4) entity_at(e.u64(0xa0)).i16(0xe) += 8;
    else e.i32(kButton+8) = 1;
    w.play(st.u16(8));
}

template <class W> inline void update(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
        case kInit: set_state(e, 0x60, kWaitForPlayer); break;
        case kWaitForPlayer: wait_for_player(e, w); break;
        case kWalk:
            e.i16(0xa) += -2;
            w.process(e, kSprite);
            break;
        case kAnim: w.process(e, kSprite); break;
        case kBridgeInit: set_state(e, 0x60, kBridgeWait); break;
        case kBridgeWait: wait_at_bridge(e, w); break;
        case kBridgeWalk:
            e.i16(0xa) += -4;
            w.process(e, kSprite);
            break;
        case kLeaves: laugh_and_leave(e, w); break;
        case kJump: jump(e, w); break;
        default: break;
    }
    next_state(e, 0x70);
}

template <class W> inline void draw(Ent e, W& w) {
    if (e.i32(0x10)==0) w.draw(e, kSprite);
    if (e.u8(kType)<=2) w.draw_at(e, kButton, e.i32(kButtonX), e.i32(kButtonY));
}

}  // namespace s3k_aiz_ending
