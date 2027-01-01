// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "aiz_ending.hpp"
#include "cnz_setup.hpp"

namespace s3k_cnz {

namespace ae = s3k_aiz_ending;

constexpr std::uint64_t kTriggerBoss = 0x114e80, kTriggerWater = 0x115640, kTriggerCapsule = 0x115590, kTriggerMarkersOn = 0x114dd0,
                        kTriggerMarkersOff = 0x114ea0, kCNZOutro = 0x113c20;
constexpr std::uint64_t kKnuxLights = 0x23c810, kKnuxLaughs = ae::kLaughs, kKnuxHops = 0x23ca40, kKnuxLeaps = 0x23cbb0, kKnuxShaft = 0x23dd00,
                        kKnuxWalks = 0x23de30;
constexpr std::uint64_t kStepHop = 0x23c760, kStepDark = 0x23c680, kStepSeen = 0x23c6c0, kStepGone = 0x23c600;
constexpr std::uint64_t kStepNear = 0x23da90, kStepHalt = 0x23da00, kStepPress = 0x23db00, kStepOpen = 0x23db80, kStepLaughs = 0x23dc90,
                        kStepWalk = 0x23d980, kStepInto = 0x23da50, kStepFalls = 0x23dcb0;
constexpr std::uint64_t kLightWait = 0x20aa90, kLightOut = 0x20a900, kLightDark = 0x20a9b0, kLightOn = 0x20a840;
constexpr int kSwitch = 0xa0;                                       // Knuckles': the Decoration he jumps on
constexpr int kHops = 0, kKept = 8;                                 // of what is kept beside the static: the jumps, the bounds
constexpr int kLightState = 0x80, kLightStep = 0x90, kLightTime = 0x91, kLightTimes = 8, kLightSfx = 0x24;
constexpr int kBulbSprite = 0x60;

// The triggers.

template <class W> inline std::int32_t trigger_number(W& w) {
    return entity_at(w.st(kGenericTrigger).u64(s3k_generic_trigger::kTouched)).i32(kTriggerParam);
}
template <class W> inline void trigger_boss(W& w) { w.music_transition(4, 0.0175f); }
template <class W> inline void trigger_water(W& w) {
    w.st(kWater).i32(0xc) = 0x9580000;
    w.st(kWater).i32(0x10) = 0x10000;
}
template <class W> inline void trigger_capsule(W& w) {
    if ((w.scene(kScenePlayers) & 0xff)!=4) return;
    w.create(kCapsule, 0, 0x497c0000, 0xa200000).i32(0x1d0) = 1;
    const auto zone = w.zone();
    if (w.second_act()) {
        zone.i32(0x18) = 1;
        set_state(zone, 8, kCNZOutro);
    }
    zone.i32(0x150) = 0x4750;
}
template <class W> inline void trigger_markers_on(W& w) {
    const std::int32_t number = trigger_number(w);
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(0xb0)!=0&&(m.i32(0x1a0)==number||number==0)) m.i32(0xb0) = 0;
    });
}
/** Off, and the lower ends they had taken are given back. */
template <class W> inline void trigger_markers_off(W& w) {
    const std::int32_t number = trigger_number(w);
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(0xb0)!=0||(m.i32(0x1a0)!=number&&number!=0)) return;
        m.i32(0xb0) = 1;
        if (m.i32(0x198)==0) return;
        for (int i = 0; i<w.player_count(); ++i) {
            m.i32(0x178+4*i) = 0;
            w.zone().i32(0x180+4*i) = static_cast<std::int32_t>(m.i32(0xd4+4*i));
        }
    });
}

// The light.

inline void light_static_load(Static st) {
    constexpr std::int32_t times[7] = {8, 4, 3, 2, 4, 8, 8};
    st.i32(0) = 0;
    st.i32(4) = 0xffff;
    st.i32(kLightSfx) = 0xffff;
    for (int i = 0; i<7; ++i) st.i32(kLightTimes+4*i) = times[i];
}
template <class W> inline void light_stage_load(W& w) { w.st(kLightManage).u16(kLightSfx) = w.sfx("3K_HCZ/WaterGush.wav"); }
template <class W> inline void light_create(Ent e, W& w) {
    e.u8(0x5d) = 0;
    e.u8(0x54) = 2;
    if (w.in_game()) set_state(e, kLightState, kLightWait);
}
/** The flicker's six steps, each bright or dark; true once they are through. */
template <class W> inline bool light_flickers(Ent e, bool on, W& w) {
    const int n = e.u8(kLightStep);
    if (n>=6) return true;
    e.u8(kLightTime) = static_cast<std::uint8_t>(w.st(kLightManage).u8(kLightTimes+4*n));
    w.palette_copy(3, (n & 1)!=on ? 0x20 : 0, 0, 0xa0, 0x20);
    e.u8(kLightStep) += 1;
    return false;
}
template <class W> inline void light_update(Ent e, W& w) {
    const Static st = w.st(kLightManage), setup = w.st(kCNZSetup);
    switch (next_state(e, kLightState)) {
        case kLightWait:
            if (setup.u8(kSetupDark)==0) return;
            e.u16(kLightStep) = 0;
            set_state(e, kLightState, kLightOut);
            w.play(st.u16(kLightSfx));
            break;
        case kLightOut:
            e.i8(kLightTime) -= 1;
            if (e.i8(kLightTime)>=0||!light_flickers(e, false, w)) return;
            w.palette_copy(3, 0x20, 0, 0xa0, 0x20);
            set_state(e, kLightState, kLightDark);
            break;
        case kLightDark:
            w.each(kButton, false, [&](Ent b) {
                if (b.u8(0x68)!=1||b.i32(0x7c)==0) return;
                w.st(kWater).i32(0xc) = 0xa580000;
                w.play(st.u16(kLightSfx));
                e.u16(kLightStep) = 0;
                set_state(e, kLightState, kLightOn);
            });
            break;
        case kLightOn:
            e.i8(kLightTime) -= 1;
            if (e.i8(kLightTime)>=0||!light_flickers(e, true, w)) return;
            w.palette_copy(3, 0x40, 0, 0xa0, 0x20);
            setup.u8(kSetupDark) = 0;
            w.reset(e);
            break;
        default: break;
    }
}

template <class W> inline void bulb_stage_load(W& w) { w.st(kLightbulb).u16(4) = w.sprites_of("3K_CNZ/Lightbulb.bin"); }
template <class W> inline void bulb_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x54) = 4;
    e.u8(0x57) = w.zone().u8(0x25e);
    w.anim(e, kBulbSprite, w.st(kLightbulb).u16(4), 0, false, 0);
}
template <class W> inline void bulb_update(Ent e, W& w) {
    if (e.i32(kBulbSprite+8)==0&&e.i32(0xc)>=w.st(kWater).i32(4)) e.i32(kBulbSprite+8) = 1;
}

// Knuckles.

/** no input from the pads any more, the old one kept. */
inline void no_input(Ent p) {
    let_go(p);
    if (p.u64(0x290)!=ae::kPlayerNoInput) {
        p.u64(0x378) = p.u64(0x290);
        p.u64(0x380) = p.u64(0x298);
    }
    set_state(p, 0x290, ae::kPlayerNoInput);
}
template <class W> inline void knux_anim(Ent e, int animation, W& w) { w.anim(e, ae::kSprite, w.st(kKnuckles).u16(4), animation, true, 0); }

template <class W> inline void knux_create(Ent e, W& w) {
    const bool lights = e.u8(ae::kType)==3;
    e.i32(0xd8) = e.i32(8);
    e.i32(0xdc) = e.i32(0xc);
    e.u8(0x54) = 0;
    if ((w.scene(kScenePlayers) & 0xff)==4) {
        if (lights) w.reset(w.entity(w.slot(e)+1));
        if (e.u8(ae::kSubtype)!=1) return;
    }
    e.u8(0x5b) = 1;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x400000;
    e.i32(0x24) = 0x400000;
    e.u8(0x57) = w.zone().u8(lights ? 0x25f : 0x25e);
    e.u8(0x56) = 1;
    e.i32(0xe8) = 0;
    e.i32(0xec) = 8;
    e.i32(0xf0) = 0;
    set_state(e, 0x60, lights ? kKnuxLights : kKnuxShaft);
    e.i32(ae::kButtonX) = e.i32(8)+e.i32(0x108);
    e.i32(ae::kButtonY) = e.i32(0xc)+e.i32(0x10c);
    if (w.in_game()) knux_anim(e, 0, w);
}
template <class W> inline void knux_switch(Ent e, W& w) {
    const Ent b = w.create(kDecoration, 0, e.i32(ae::kButtonX), e.i32(ae::kButtonY));
    w.anim(b, 0x60, w.st(kKnuckles).u16(6), 0x1b, false, 0);
    e.u64(kSwitch) = b.address();
}
template <class W, int N> inline void knux_starts(Ent e, const std::uint64_t (&steps)[N], float speed, W& w) {
    e.u64(ae::kSequence) = ae::sequence_start(e, steps, w);
    if (w.entity(ae::kSequenceSlot).u16(0x3e)!=0) w.entity(ae::kSequenceSlot).u8(ae::kSkip) = 0;
    w.music_transition(5, speed);
}
/** the players are kept in his room, and the water rises. */
template <class W> inline void knux_lights(Ent e, W& w) {
    w.anim(e, ae::kSprite, w.st(kKnuckles).u16(6), 0, false, 0);
    set_state(e, 0x60, kKnuxLaughs);
    knux_switch(e, w);
    const auto zone = w.zone();
    const Static kept = w.knux_kept();
    constexpr int bounds[4] = {0x170, 0x180, 0x150, 0x160};
    for (int i = 0; i<4; ++i) kept.i32(kKept+4*i) = static_cast<std::int32_t>(zone.i32(bounds[i]));
    const int higher = (w.screen(0xc)-0xe0)/2;
    zone.i32(0x170) = 0x280-(higher<0 ? 0 : higher);
    zone.i32(0x180) = zone.i32(0x170)+w.screen(0xc);
    zone.i32(0x160) = 0x1e40;
    zone.i32(0x150) = 0x1e40-w.screen(8);
    w.st(kWater).i32(0xc) = 0x3500000;
    w.st(kWater).i32(0x10) = 0x80000;
    constexpr std::uint64_t steps[4] = {kStepHop, kStepDark, kStepSeen, kStepGone};
    knux_starts(e, steps, 0.0175f, w);
}
template <class W> inline void knux_falls(Ent e, W& w) {
    w.process(e, ae::kSprite);
    e.i32(0x1c) += 0x3800;
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
/** to the switch, onto it, and back. */
template <class W> inline void knux_hops(Ent e, W& w) {
    knux_falls(e, w);
    if (e.i32(0x1c)<0) return;
    const int height = w.frame_height_of(w.st(kKnuckles).u16(4), 0, 0);
    if (!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, height*0x8000, true)) return;
    const Static kept = w.knux_kept();
    const int hops = kept.u8(kHops);
    if (hops>=2) {
        w.anim(e, ae::kSprite, w.st(kKnuckles).u16(6), 0, false, 0);
        set_state(e, 0x60, kKnuxLaughs);
        return;
    }
    e.i32(0x18) = hops==0 ? -0x10000 : 0x10000;
    e.i32(0x1c) = -0x40000;
    kept.u8(kHops) += 1;
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)^1);
    if (hops!=1) return;
    entity_at(e.u64(ae::kSequence)).u8(ae::kFlag) = 1;
    entity_at(e.u64(kSwitch)).i16(0xe) += 8;
}
template <class W> inline bool knux_seen(Ent e, W& w) { return w.on_screen_now(e)||w.place_on_screen_now(e); }
template <class W> inline void knux_music(W& w) {
    w.music_ref(0x258) = -1;
    w.music_restore(0.0175f);
}
/** away; out of sight the players are free again. */
template <class W> inline void knux_leaps(Ent e, W& w) {
    knux_falls(e, w);
    if (knux_seen(e, w)) return;
    w.reset(e);
    w.reset(w.entity(w.slot(e)+1));
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u16(0x144)==0x15) w.anim(p, 0x138, p.u16(0x190), 0, false, 0);
        p.i32(0x1d8) = 0;
    });
    const auto zone = w.zone();
    const Static kept = w.knux_kept();
    constexpr int bounds[4] = {0x170, 0x180, 0x150, 0x160};
    for (int i = 0; i<4; ++i) zone.i32(bounds[i]) = static_cast<std::int32_t>(kept.i32(kKept+4*i));
    knux_music(w);
}
template <class W> inline void knux_shaft(Ent e, W& w) {
    set_state(e, 0x60, 0);
    knux_switch(e, w);
    constexpr std::uint64_t steps[8] = {kStepNear, kStepHalt, kStepPress, kStepOpen, kStepLaughs, kStepWalk, kStepInto, kStepFalls};
    knux_starts(e, steps, 0.035f, w);
}
template <class W> inline void knux_walks(Ent e, W& w) {
    e.i16(0xa) += 4;
    w.process(e, ae::kSprite);
    if (knux_seen(e, w)) return;
    knux_music(w);
    entity_at(e.u64(ae::kSequence)).u8(ae::kFlag) = 1;
    w.reset(e);
}
template <class W> inline void knux_update(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
        case kKnuxLights: knux_lights(e, w); break;
        case kKnuxLaughs: w.process(e, ae::kSprite); break;
        case kKnuxHops: knux_hops(e, w); break;
        case kKnuxLeaps: knux_leaps(e, w); break;
        case kKnuxShaft: knux_shaft(e, w); break;
        case kKnuxWalks: knux_walks(e, w); break;
        case ae::kJump: ae::jump(e, w); break;
        default: break;
    }
    next_state(e, 0x70);
}

// The steps of both scenes' CutsceneSeq.

template <class W> inline bool step_flag(Ent seq, W& w) {
    if (seq.u8(ae::kFlag)!=1) return false;
    w.shake(0, 0, 5, 1, 2);
    return true;
}
template <class W> inline bool step_jump(Ent seq, Ent knux, std::uint64_t state, std::int32_t vx, W& w) {
    if (seq.i32(ae::kStepTimer)<64) return false;
    set_state(knux, 0x60, state);
    knux.i32(0x18) = vx;
    knux.i32(0x1c) = -0x60000;
    knux_anim(knux, 0xf, w);
    return true;
}
template <class W> inline bool step_open(Ent seq, W& w) {
    if (!step_flag(seq, w)) return false;
    const int layer = w.zone().u16(0x244);
    w.copy_tiles(layer, 0x472, 0x85, layer, 0x472, 0x31, 4, 0x1a);
    for (int i = 0; i<2; ++i) {
        const Ent ring = w.create(kBoostRing, 0, 0x47400000, i==0 ? 0x8280000 : 0xa280000);
        ring.u8(0x56) |= 2;
        ring.u8(kRingSize) = i==0 ? 0x4c : 0x20;
    }
    return true;
}
/** One of the steps: whether it is one of these; @p done, whether it is through. */
template <class W> inline bool run_step(std::uint64_t step, Ent seq, bool& done, W& w) {
    const Ent knux = entity_at(seq.u64(ae::kHost)), p = w.entity(0);
    const int timer = seq.i32(ae::kStepTimer);
    switch (step) {
        case kStepHop:
            done = step_jump(seq, knux, kKnuxHops, 0x14000, w);
            if (done) w.knux_kept().u8(kHops) = 0;
            break;
        case kStepDark:
            done = step_flag(seq, w);
            if (done) w.st(kCNZSetup).u8(kSetupDark) = 1;
            break;
        case kStepSeen: w.each(kLightManage, false, [&](Ent e) { done = done||e.u64(kLightState)==kLightDark; }); break;
        case kStepGone:
            done = step_jump(seq, knux, kKnuxLeaps, 0x40000, w);
            if (done) knux.u8(0x56) |= 1;
            break;
        case kStepNear:
            done = p.i16(0xa)>=knux.i16(0xa)-0x78&&p.i32(0x50)==1;
            if (!done) break;
            no_input(p);
            p.i32(0x2b4) = 1;
            break;
        case kStepHalt:
            done = p.i16(0xa)>=knux.i16(0xa)-0x40;
            if (!done) break;
            p.i32(0x2b4) = 0;
            p.u64(0x18) = 0;
            p.i32(0x34) = 0;
            break;
        case kStepPress: done = ae::step_leap(seq, knux, 31, w); break;
        case kStepOpen: done = step_open(seq, w); break;
        case kStepLaughs: done = knux.u64(0x60)==kKnuxLaughs; break;
        case kStepWalk:
            done = timer>=0x80;
            if (!done) break;
            set_state(knux, 0x60, kKnuxWalks);
            knux_anim(knux, 5, w);
            knux.u8(0x56) &= 0xfe;
            knux.u16(ae::kSprite+0x10) = 0x28;
            break;
        case kStepInto:
            done = seq.u8(ae::kFlag)==1;
            if (done) p.i32(0x2b0) = 1;
            break;
        case kStepFalls:
            done = p.u64(0xf0)==ae::kPlayerAir;
            if (!done) break;
            w.restore_input(p);
            p.u8(0x56) &= 0xfe;
            break;
        default: return false;
    }
    return true;
}

}  // namespace s3k_cnz
