// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "generic_trigger.hpp"
#include "hcz_transition.hpp"

namespace s3k_lbz {

using namespace s3k_raw;

// S3K_LBZSetup's static.
constexpr int kDeathEggSprites = 4, kDeathEgg = 8, kLampTimer = 0x28, kLampStep = 0x29, kLayerSky = 0x2a, kLayerSky2 = 0x2c, kLayerMask = 0x2e,
              kScrollBy = 0x30, kScroll = 0x34, kScrollTo = 0x38, kLandSound = 0x3c, kLampsOff = 0x40, kStarted = 0x44, kFade = 0x48, kTilesDown = 0x50;
constexpr int kSeaTime = 0x78;
constexpr std::uint64_t kTriggers[14] = {0x230250, 0x2309c0, 0x2302d0, 0x2300e0, 0x230600, 0x230be0, 0x230960,
                                         0x2311b0, 0x231040, 0x22fa00, 0x2303c0, 0x230000, 0x230db0, 0x230d40};
constexpr std::uint64_t kTriggerWalls = kTriggers[7], kTriggerLand = kTriggers[10], kTriggerFall = kTriggers[13];
constexpr std::uint64_t kScanSpace = 0x22e460, kScanSky = 0x22e500, kScanSky2 = 0x22e550, kScanPlain = 0x22e510, kShowFirst = 0x22e670, kShowSecond = 0x22e560;
constexpr std::uint64_t kFaster = 0x22e9f0, kSlower = 0x22e8a0, kLanding = 0x22ebb0;
constexpr std::uint64_t kPlayerAir = 0x1e63a0, kGravityOff = 0x1e31a0, kGravityOn = 0x1e31e0;
constexpr int kTriggerId = 0x68, kTriggerParam = 0xa4, kTriggerOff = 0x4c;
constexpr int kModifierId = 0xe8, kModifierOn = 0xd0, kMarkerId = 0x1a0, kMarkerOff = 0xb0;
constexpr int kGroupFront = 8, kGroupHidden = 0x10;
constexpr std::int32_t kSpaceScroll = 0x1a20000, kSpaceX = 0x43400000, kSpaceY = 0x538d800;

inline bool is_space_scan(std::uint64_t callback) { return callback==kScanSpace||callback==kScanSky||callback==kScanSky2||callback==kScanPlain; }

inline void setup_static_load(Static st) {
    constexpr std::int32_t down[8] = {0x1ee, 0x1f2, 0xc7, 0x1b3, 0x1b7, 0x198, 0xe, 0x139};
    std::memset(st.p, 0, 0x78);
    st.u16(kDeathEggSprites) = 0xffff;
    st.u16(kLandSound) = 0xffff;
    for (int i = 0; i<8; ++i) st.i32(kTilesDown+4*i) = down[i];
}

/** Act 2's part of the stage load: the Death Egg's colours and sprite, the layers, what is laid out for the wide screen. */
template <class W> inline void space_load(W& w) {
    const Static st = w.st(kLBZSetup), switches = w.st(kBGSwitch);
    w.palette_copy(6, 0, 0, 0x90, 0x10);
    w.palette_copy(6, 0x5b, 0, 0xbb, 4);
    st.u16(kDeathEggSprites) = w.sprites_of("3K_LBZ/DeathEgg.bin");
    w.anim_static(kLBZSetup, kDeathEgg, st.u16(kDeathEggSprites), 0, false, 0);
    w.layer_scanline(0, kScanSpace);
    st.u16(kLayerSky) = static_cast<std::uint16_t>(w.layer_called("BG"));
    w.layer_scanline(st.u16(kLayerSky), kScanSky);
    st.u16(kLayerSky2) = static_cast<std::uint16_t>(w.layer_called("BG2"));
    w.layer_scanline(st.u16(kLayerSky2), kScanSky2);
    set_state(switches, 0x28, kShowFirst);
    set_state(switches, 0x38, kShowSecond);
    for (int off : {kScroll, kScrollTo, kScrollBy}) st.i32(off) = 0;
    if (w.screen(8)!=424) return;
    w.each(kFXTileModifier, true, [&](Ent m) {
        if (m.i32(kModifierId)==8) m.i32(kModifierOn) = 1;
    });
    const int wider = (w.screen(8)-320)/2;
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(kMarkerId)==1&&m.i32(kMarkerOff)==1) m.u16(0xa) += wider;
    });
    w.each(kGenericTrigger, true, [&](Ent t) {
        if (t.u8(kTriggerId)==4) t.u16(0xa) += wider;
        else if (t.u8(kTriggerId)==5) t.u16(0xa) += 0x68;
    });
}
template <class W> inline void setup_stage_load(W& w) {
    const Static st = w.st(kLBZSetup), animals = w.st(kAnimals), triggers = w.st(kGenericTrigger);
    animals.i32(8) = 1;
    animals.i32(0xc) = 5;
    st.u16(kLayerMask) = static_cast<std::uint16_t>(w.layer_called("Outside Mask"));
    st.u16(kLandSound) = w.sfx("Stage/Puff.wav");
    for (int i = 0; i<14; ++i) set_state(triggers, s3k_generic_trigger::kCallbacks+0x10*i, kTriggers[i]);
    if (w.zone().i32(4)==1) space_load(w);
    if (w.has(kWater)) w.water_palette(1);
    st.i32(kLampsOff) = 0;
    st.u8(2) = 2;
    st.i32(kStarted) = 0;
    w.super_colours(true);
    w.music_speed(kFaster, kSlower);
}

/** The act's first frame: Act 2 as it was left when it began in the air, Act 1's triggers for the one or the other way. */
template <class W> inline void setup_first(W& w) {
    const bool knuckles = (w.scene(kScenePlayers) & 0xff)==4;
    if (w.zone().i32(4)==1) {
        if (w.scene(kSceneCard)==0||!w.act_stored()) return;
        std::int32_t x = 0x3800000, y = 0;
        s3k_transition::end_place(x, y, w);
        w.restore_act(x, y, 1);
        return;
    }
    w.each(kGenericTrigger, true, [&](Ent t) {
        const int id = t.u8(kTriggerId), param = t.i32(kTriggerParam);
        if (knuckles) {
            if ((id==7&&(param==2||param==3))||(id==8&&param==0)) w.reset(t);
        } else if (id==8) {
            if (param==1) w.reset(t);
            else if (param==0) t.i32(kTriggerOff) = 0;
        }
    });
    if (!knuckles) return;
    w.each(kFXTileModifier, true, [&](Ent m) {
        if (m.i32(kModifierId)==1) m.i32(kModifierOn) = 1;
    });
}
/** Three lamps in turn, every fourth frame, in both of the palette's banks for the air and the water. */
template <class W> inline void setup_lamps(W& w) {
    constexpr std::uint32_t lamps[2][9] = {{0xe080, 0xc000, 0x8000, 0xc000, 0x8000, 0xe080, 0x8000, 0xe080, 0xc000},
                                           {0xa0e0e0, 0x40a0e0, 0x2060c0, 0x40a0e0, 0x2060c0, 0xa0e0e0, 0x2060c0, 0xa0e0e0, 0x40a0e0}};
    const Static st = w.st(kLBZSetup);
    if (st.i32(kLampsOff)!=0) return;
    st.u8(kLampTimer) += 1;
    if (st.u8(kLampTimer)<4) return;
    st.u8(kLampTimer) = 0;
    for (int i = 0; i<3; ++i) {
        const std::uint32_t colour = lamps[w.zone().i32(4)!=0][st.u8(kLampStep)];
        w.palette(0, 0xa8+i, colour);
        w.palette(1, 0xa8+i, colour);
        st.u8(kLampStep) += 1;
    }
    st.u8(kLampStep) = static_cast<std::uint8_t>(st.u8(kLampStep)%9);
}
/** Act 2's ground sinks out of sight; once it is gone its layer is drawn no more. */
template <class W> inline void setup_scroll(W& w) {
    const Static st = w.st(kLBZSetup);
    const std::int32_t by = st.i32(kScrollBy);
    if (by==0) return;
    st.i32(kScroll) += by;
    if (by>0 ? st.i32(kScroll)>st.i32(kScrollTo) : st.i32(kScroll)<st.i32(kScrollTo)) st.i32(kScroll) = static_cast<std::int32_t>(st.i32(kScrollTo));
    w.layer(2, 0x1c) += st.i32(kScroll);
    const std::int32_t place = w.layer(2, 0x1c);
    w.layer(3, 0x1c) = place;
    const std::int64_t shown = std::int64_t{w.screen(4)}*w.layer(3, 0x14);
    if (static_cast<std::int32_t>(static_cast<std::uint32_t>(shown)*0x100+static_cast<std::uint32_t>(place))<0x1000000) {
        w.layer_group(2, kGroupHidden);
        w.layer_group(3, 0);
    }
}
/** The screen is black: Act 2 goes on at the Death Egg. */
template <class W> inline void setup_space(W& w) {
    const Static st = w.st(kLBZSetup);
    if (st.u64(kFade)==0||entity_at(st.u64(kFade)).i32(0x70)<0x200) return;
    st.u64(kFade) = 0;
    for (int layer : {4, 5}) {
        w.layer(layer, 0x1c) = kSpaceScroll;
        w.layer(layer, 0x10) = -(kSpaceScroll >> 16);
    }
    const auto put = [](Ent e) {
        e.i32(8) = kSpaceX;
        e.i32(0xc) = kSpaceY;
    };
    put(w.entity(0));
    w.each(kEggMobile, true, put);
    w.layer_scanline(st.u16(kLayerSky2), kScanPlain);
    w.layer(2, 0x1c) += 0x1e0000;
    w.each(kBoundsMarker, false, [](Ent m) { m.i32(kMarkerOff) = 1; });
    put(w.entity(60));
}
template <class W> inline void setup_static_update(W& w) {
    const Static st = w.st(kLBZSetup);
    if (st.i32(kStarted)==0) {
        setup_first(w);
        w.each(kWater, true, [&](Ent e) { w.run_water(e); });
        st.i32(kStarted) = 1;
    } else {
        setup_lamps(w);
        st.u16(kSeaTime) = static_cast<std::uint16_t>((st.u16(kSeaTime)+1) & 0xff);
        setup_scroll(w);
    }
    setup_space(w);
}

// --- The GenericTrigger's callbacks ---
template <class W> inline Ent touched(W& w) { return entity_at(w.st(kGenericTrigger).u64(s3k_generic_trigger::kTouched)); }
template <class W> inline Ent toucher(W& w) { return w.entity(w.st(kGenericTrigger).u16(s3k_generic_trigger::kTouchPlayer)); }

/** the outer walls are in front of who goes in (parameters 0 and 2), or gone for who is inside (1 and 3). */
template <class W> inline void trigger_walls(W& w) {
    const std::uint32_t param = touched(w).u32(kTriggerParam);
    if (param>3) return;
    w.layer_group_on(w.st(kLBZSetup).u16(kLayerMask), w.st(kGenericTrigger).i32(s3k_generic_trigger::kTouchPlayer), param%2==0 ? kGroupFront : kGroupHidden);
}
template <class W> inline void falls(Ent p, int animation, W& w) { w.anim(p, 0x138, p.u16(0x190), animation, false, 0); }
/** who begins the act waits below for a moment and is thrown up; where the trigger is he lands. */
template <class W> inline void trigger_land(W& w) {
    const Ent p = toucher(w);
    if (p.u64(0xf0)!=kLanding) {
        if (w.zone().i32(0x14c)>4) return;
        p.i32(0x30c) = 0x18;
        p.u16(0xe) += 0xc0;
        if (p.u64(0x130)!=0) entity_at(p.u64(0x130)).u16(0xe) += 0xc0;
        p.i32(0x48) = 0;
        set_state(p, 0x120, kGravityOff);
        falls(p, 0x11, w);
        set_state(p, 0xf0, kLanding);
        return;
    }
    const Ent e = touched(w);
    if (p.i32(0xc)>e.i32(0xc)) return;
    set_state(p, 0xf0, kPlayerAir);
    w.run_state(p);
    p.i32(0x48) = 0;
    set_state(p, 0x120, kGravityOn);
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    p.i32(0x50) = 0;
    p.i16(0x1e) = -8;
    falls(p, 0x11, w);
    if (p.u16(0x196)==0) w.play(w.st(kLBZSetup).u16(kLandSound));
    const Ent d = w.create(kDebris, 1, p.i32(8), e.i32(0xc));
    w.anim(d, 0x70, w.st(kDebris).u16(4), 0, true, 0);
}
/** the wait, and up. */
inline void landing_state(Ent p) {
    p.i32(0x30c) -= 1;
    if (p.i32(0x30c)!=0) return;
    p.u64(0x18) = 0;
    p.i16(0x1e) = -8;
}
template <class W> inline void trigger_fall(W& w) {
    const Ent p = toucher(w);
    if (p.u64(0xf0)==kPlayerAir) falls(p, 0x35, w);
}
inline bool is_trigger(std::uint64_t callback) { return callback==kTriggerWalls||callback==kTriggerLand||callback==kTriggerFall; }
template <class W> inline void trigger(std::uint64_t callback, W& w) {
    if (callback==kTriggerWalls) trigger_walls(w);
    else if (callback==kTriggerLand) trigger_land(w);
    else if (callback==kTriggerFall) trigger_fall(w);
}

}  // namespace s3k_lbz
