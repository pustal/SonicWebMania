// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_carriers.hpp"
#include "generic_trigger.hpp"
#include "hcz_transition.hpp"

namespace s3k_cnz {

constexpr int kSetupRamp = 4, kSetupRampBlue = 0x44, kSetupLamp = 0x84, kSetupLampPart = 0x88, kSetupRainbow = 0x8c, kSetupRainbowBlue = 0x104,
              kSetupPairs = 0x180, kSetupPair = 0x280, kSetupPairPart = 0x284, kSetupStarted = 0x288, kSetupDark = 0x290, kSetupBackwards = 0x291;
constexpr std::uint64_t kTriggerIntro = 0x115050, kTriggerMiniboss = 0x115670, kTriggerBackwards = 0x115720;
constexpr std::uint64_t kSetupCallbacks[9] = {kTriggerIntro, kTriggerMiniboss, 0x114e80, 0x115640, 0x115590, 0x114fc0, 0x114dd0, 0x114ea0, kTriggerBackwards};
constexpr std::uint64_t kCNZFaster = 0x113d80, kCNZSlower = 0x113c50, kCNZActEnd = 0x113b70;
constexpr std::uint64_t kLanded = 0x113eb0, kTailsLanded = 0x114030, kTailsLeaves = 0x113fc0;
constexpr std::uint64_t kFly = 0x1e80b0, kInputPad = 0x1e42a0;
constexpr int kTriggerWide = 0x60, kTriggerParam = 0xa4, kTriggerTime = 0xa8;   // of the GenericTrigger

inline void setup_static_load(Static st) {
    constexpr std::uint32_t rainbow[2][30] = {
        {0x20e0, 0x2040c0, 0x4060a0, 0x408080, 0x60a060, 0x60c040, 0x80e020, 0x80e000, 0x80c000, 0xa0a000, 0xa08000, 0xc06000, 0xc04000, 0xe02000, 0xe00000,
         0xe00020, 0xe00040, 0xe00060, 0xe00080, 0xe000a0, 0xe000c0, 0xe000e0, 0xc000e0, 0xa000e0, 0x8000e0, 0x6000e0, 0x4000e0, 0x2000e0, 0xe0, 0xe0},
        {0x20e0, 0x2040e0, 0x4060e0, 0x4080e0, 0x60a0e0, 0x60c0e0, 0x80e0e0, 0x80e0e0, 0x80c0e0, 0xa0a0e0, 0xa080e0, 0xa060e0, 0xa040e0, 0xa020e0, 0xa000e0,
         0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0xa000e0, 0x8000e0, 0x6000e0, 0x4000e0, 0x2000e0, 0xe0, 0xe0}};
    constexpr std::uint32_t pairs[4][16] = {
        {0xe020, 0x20e040, 0x40e060, 0x60e080, 0x80e0a0, 0xa0e0c0, 0xc0e0e0, 0xe0e0e0, 0xc0e0e0, 0xa0e0c0, 0x80e0a0, 0x60e080, 0x40e060, 0x20e040, 0xe020, 0xe000},
        {0xe0c0e0, 0xc0a0e0, 0xa080e0, 0x8060e0, 0x6040e0, 0x4020e0, 0x2000e0, 0xe0, 0x2000e0, 0x4020e0, 0x6040e0, 0x8060e0, 0xa080e0, 0xc0a0e0, 0xe0c0e0, 0xe0e0e0},
        {0x4080, 0x206080, 0x408080, 0x60a080, 0x80e0a0, 0xa0e0c0, 0xc0e0e0, 0xc0e0e0, 0xc0e0e0, 0xa0e0c0, 0x80e0a0, 0x60a080, 0x408080, 0x206080, 0x4080, 0x202080},
        {0xa0c0e0, 0xa0a0e0, 0x8080e0, 0x6060e0, 0x4040e0, 0x2020e0, 0xe0, 0xe0, 0xe0, 0x2020e0, 0x4040e0, 0x6060e0, 0x8080e0, 0xa0a0e0, 0xa0c0e0, 0xa0c0e0}};
    constexpr std::uint32_t blue[16] = {0x80, 0x80, 0x80, 0x80, 0x2080, 0x204080, 0x406080, 0x608080, 0x608080, 0x406080, 0x204080, 0x2080, 0x80, 0x80, 0x80, 0x80};
    for (int i = 0; i<16; ++i) {
        st.u32(kSetupRamp+4*i) = static_cast<std::uint32_t>(i<8 ? i : 15-i)*0x202000;
        st.u32(kSetupRampBlue+4*i) = blue[i];
        for (int k = 0; k<4; ++k) st.u32(kSetupPairs+0x40*k+4*i) = pairs[k][i];
    }
    for (int i = 0; i<30; ++i) {
        st.u32(kSetupRainbow+4*i) = rainbow[0][i];
        st.u32(kSetupRainbowBlue+4*i) = rainbow[1][i];
    }
}

template <class W> inline void setup_stage_load(W& w) {
    const Static st = w.st(kCNZSetup), animals = w.st(kAnimals);
    const auto zone = w.zone();
    st.i32(kSetupStarted) = 0;
    animals.i32(8) = 2;
    animals.i32(0xc) = 0;
    zone.u8(0x240) |= zone.u8(0x254);
    w.water_palette(1);
    if (zone.i32(4)==0) {
        w.each(kPlayer, true, [&](Ent p) {   // the camera's and the way's lower ends
            const int at = 4*w.slot(p);
            zone.i32(0x180+at) = 0xc08;
            zone.i32(0x1c0+at) = 0xc080000;
            zone.i32(0x1d0+at) = 0xc080000;
        });
    } else {
        if (st.u8(kSetupDark)!=0) w.palette_copy(3, 0x40, 0, 0xa0, 0x20);
        st.u8(kSetupDark) = 0;
        if (w.scene(kScenePlayers)==4) {
            w.each(kWater, true, [&](Ent e) {
                if (e.u8(0x80)==0||e.u8(0x80)==3) w.reset(e);
            });
        }
        w.each(kPlayer, true, [&](Ent p) { zone.i32(0x1f0+4*p.u16(0x196)) = 1; });
    }
    int at = s3k_generic_trigger::kCallbacks;
    for (const std::uint64_t callback : kSetupCallbacks) {
        set_state(w.st(kGenericTrigger), at, callback);
        at += 0x10;
    }
    w.super_colours(true);
    w.music_speed(kCNZFaster, kCNZSlower);
}

/** The lamps: a ramp in three steps of four, a rainbow and two pairs, each for the air (bank 0) and under water (1). */
template <class W> inline void setup_lamps(W& w) {
    const Static st = w.st(kCNZSetup);
    const auto blend = [&](int bank, int index, int table, int n, int part) {
        w.palette_blend(bank, index, st.u32(table+4*(n & 0xf)), st.u32(table+4*((n+1) & 0xf)), part);
    };
    const auto goes_on = [&](int part, int n, std::int32_t by) {
        st.i32(part) += by;
        if (st.i16(part+2)<0x100) return;
        st.i16(part+2) = static_cast<std::int16_t>(st.i16(part+2)-0x100);
        st.u8(n) += 1;
    };
    for (int bank = 0; bank<2; ++bank)
        for (int i = 0; i<3; ++i) blend(bank, 0xb9+i, kSetupRamp+0x40*bank, st.u8(kSetupLamp)-4*i, st.i16(kSetupLampPart+2));
    goes_on(kSetupLampPart, kSetupLamp, 0x400000);
    const std::int32_t timer = w.zone().i32(0x14c);
    for (int bank = 0; bank<2; ++bank)
        for (int i = 0; i<3; ++i) w.palette(bank, 0xa9+i, st.u32((bank==0 ? kSetupRainbow : kSetupRainbowBlue)+4*((timer+(i==0 ? 0 : 30-10*i))%30)));
    for (int k = 0; k<4; ++k) blend(k >> 1, 0xa7+(k & 1), kSetupPairs+0x40*k, st.u8(kSetupPair), st.i16(kSetupPairPart+2));
    goes_on(kSetupPairPart, kSetupPair, 0x555555);
}
/** Who stands on a tile of a circle runs, at 4 to 15 pixels a frame. */
template <class W> inline void setup_circles(W& w) {
    const Static st = w.st(kCNZSetup);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x50)==0) return;
        const std::int64_t down = (w.hitbox(p, 0x138).bottom+1)*0x100;
        const int x = static_cast<std::int16_t>(wrap(p.i32(8)-down*w.sin256(p.i32(0x28))) >> 16) >> 4;
        const int y = static_cast<std::int16_t>(wrap(p.i32(0xc)+down*w.cos256(p.i32(0x28))) >> 16) >> 4;
        int tile = w.tile_at(w.zone().u16(0x242), x, y) & 0xffff;
        if (tile==0xffff) tile = w.tile_at(w.zone().u16(0x244), x, y) & 0xffff;
        if (w.tile_flags(tile, 0)!=1) return;
        if (p.u64(0xf0)!=kGround&&p.u64(0xf0)!=kRolling) set_state(p, 0xf0, kGround);
        const std::int32_t speed = p.i32(0x34), least = st.u8(kSetupBackwards)!=0 ? -0xf0000 : 0x40000, most = least<0 ? -0x40000 : 0xf0000;
        p.i32(0x34) = speed<least ? least : speed>most ? most : speed;
    });
    st.u8(kSetupBackwards) = 0;
}
template <class W> inline void setup_static_update(W& w) {
    const Static st = w.st(kCNZSetup);
    if (st.i32(kSetupStarted)==0) {
        if (w.zone().i32(4)==1&&w.scene(kSceneCard)!=0&&w.act_stored()) {
            std::int32_t x = 0x1fc0000, y = 0x4240000;
            s3k_transition::end_place(x, y, w);
            w.restore_act(x, y, 1);
        }
        st.i32(kSetupStarted) = 1;
    }
    setup_lamps(w);
    setup_circles(w);
}
/** the act is stored, and the next one loads. */
template <class W> inline void setup_act_end(W& w) {
    std::int32_t x = 0x31fc0000, y = 0x640000;
    s3k_transition::end_place(x, y, w);
    w.store_act(x, y);
    w.load_scene();
}

inline void let_go(Ent p) {
    for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
}
inline void put_at(Ent p, Ent at) {
    p.i32(8) = static_cast<std::int32_t>(at.i32(8));
    p.i32(0xc) = static_cast<std::int32_t>(at.i32(0xc));
}
/** Tails flies in from the left. */
inline void flies_in(Ent tails, std::uint64_t lands) {
    tails.i32(0x50) = 0;
    tails.i32(0x18) = 0x12000;
    tails.i32(0x1c) = 0;
    tails.i32(0x34) = 0;
    set_state(tails, 0xf0, kFly);
    tails.i32(0x244) = 0x800;
    tails.i32(0x2c0) = 0;
    set_state(tails, 0x120, kNullGravity);
    set_state(tails, 0x100, 0);
    set_state(tails, 0x110, lands);
}
/** With the parameter 1 the players are kept left of the trigger for 0x57 frames, as Knuckles begins. Without
 * one Tails carries who touched it into the zone, unless a StarPost was reached or time has passed. */
template <class W> inline void trigger_intro(W& w) {
    const Static triggers = w.st(kGenericTrigger);
    const Ent e = entity_at(triggers.u64(s3k_generic_trigger::kTouched));
    const auto zone = w.zone();
    if (e.i32(kTriggerParam)==0&&(w.star_post()!=0||zone.i32(0x14c)>0x20)) {
        w.reset(e);
        return;
    }
    const Ent p = w.entity(triggers.u16(s3k_generic_trigger::kTouchPlayer));
    const std::uint64_t camera = p.u64(0x130);
    if (e.i32(kTriggerParam)==1) {
        if (e.i32(kTriggerTime)<0x57) {
            bool past = false;
            w.each(kPlayer, true, [&](Ent q) {
                if (past||e.i32(kTriggerTime)!=0) return;
                const std::int32_t x = e.i32(8);
                if (q.i32(8)>=x) {
                    past = true;
                    return;
                }
                q.i32(8) = wrap(static_cast<std::int64_t>(x)-e.i32(kTriggerWide));
                if (q.i32(0x20c)!=0) q.u16(0xa) = static_cast<std::uint16_t>(q.u16(0xa)-0x28);
                s3k_transition::park(q);
                q.i32(0x2b4) = 1;
                q.i32(0x34) = 0;
            });
            if (past) {
                w.reset(e);
                return;
            }
            e.i32(kTriggerTime) += 1;
            zone.i32(0x1e0) = 0;
            return;
        }
        w.each(kPlayer, true, [&](Ent q) {
            let_go(q);
            set_state(q, 0x290, q.i32(0x20c)!=0 ? s3k_transition::kInputAI : kInputPad);
        });
        w.history_from(w.entity(0));
        zone.i32(0x1e0) = 1;
        w.reset(e);
        return;
    }
    const std::int32_t who = p.i32(0x1a8);
    if (who==2) {
        s3k_transition::park(p);
        put_at(p, e);
        flies_in(p, kTailsLanded);
    } else if (who==1||who==4) {
        s3k_transition::park(p);
        put_at(p, e);
        p.i32(0x50) = 0;
        const Ent tails = w.entity(1);
        if ((w.scene(kScenePlayers) & ~0xff)==0) {   // he has none: one comes only for this
            tails.u16(0x3e) = static_cast<std::uint16_t>(p.u16(0x3e));
            tails.i32(0x1a8) = 2;
            w.new_player(tails);
        }
        s3k_transition::park(tails);
        put_at(tails, p);
        tails.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)-1);
        flies_in(tails, kGround);
        w.anim(p, 0x138, p.u16(kFrames), 0x23, false, 0);
        set_state(p, 0xf0, kCarried);
        set_state(p, 0x100, 0);
        set_state(p, 0x110, kLanded);
        w.carry(tails, p);
    } else {
        return;
    }
    if (camera!=0) put_at(entity_at(camera), p);
}
/** the boss' rooms, 1792 px above. */
template <class W> inline void trigger_miniboss(W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        for (Ent e : {p, w.entity(w.slot(p)+0x3c)}) e.u16(0xe) = static_cast<std::uint16_t>(e.u16(0xe)-0x700);
    });
}
template <class W> inline void trigger_backwards(W& w) { w.st(kCNZSetup).u8(kSetupBackwards) = 1; }

/** The players' states of the arrival. */
template <class W> inline void landed_state(Ent p, W& w) {
    const Ent tails = w.entity(1);
    w.restore_input(p);
    set_state(p, 0xf0, kGround);
    if (p.i32(0x1a8)!=1) return;
    if ((w.scene(kScenePlayers) & ~0xff)==0) {
        tails.i32(0x18) = 0x8000;
        tails.i32(0x1c) = -0x10000;
        set_state(tails, 0xf0, kTailsLeaves);
        w.anim(tails, 0x138, tails.u16(kFrames), 0x4b, false, 0);
    } else {
        tails.u8(0x56) = 1;
        tails.i32(0x1c) = 0;
        tails.i32(0x18) = -0xa000;
        set_state(tails, 0x100, 0);
        set_state(tails, 0x110, kTailsLanded);
    }
}
template <class W> inline void tails_leaves_state(Ent p, W& w) {
    p.i32(0x48) = 0;
    if (!w.on_screen(p, 0x400000, 0x400000)) w.reset(p);
}
template <class W> inline void tails_landed_state(Ent p, W& w) {
    w.history_from(w.entity(0));
    p.u64(0x18) = 0;
    p.i32(0x34) = 0;
    p.u8(0x56) = 0;
    w.restore_input(p);
    let_go(p);
    set_state(p, 0xf0, kGround);
    w.run_state(p);
    let_go(p);
}

}  // namespace s3k_cnz
