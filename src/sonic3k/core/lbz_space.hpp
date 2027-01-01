// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>

#include "lbz_setup.hpp"

namespace s3k_lbz {

constexpr std::uint64_t kTriggerHangs = kTriggers[0], kTriggerPasses = kTriggers[2], kTriggerMobile = kTriggers[3], kTriggerArena = kTriggers[4],
                        kTriggerThrown = kTriggers[5], kTriggerFades = kTriggers[6], kTriggerMusic = kTriggers[11], kTriggerJumps = kTriggers[12];
constexpr std::uint64_t kHeldStill = 0x15fa20, kMobileArrives = 0x1c9d30, kInputNone = 0x1e4590;
constexpr int kTriggerDone = 0xa0, kTriggerWidth = 0x60, kTilesOff = 0x90, kTilesKind = 0x94, kSwitchView = 4;
constexpr float kTrackFades = 0.0175f;
constexpr int kWaterRow = 0x330, kNearRow = 0x600, kViewHigher = 0x46;
constexpr std::int32_t kViewScroll = 0x1e0000;
/** How far the water's lines swing, by their row and the time. */
constexpr std::int8_t kSwing[64] = {1, 1, 1, 0, 0, 0, -1, -1, -1, -1, -1, -1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, -1, -2, -2, -1, 0, 2, 2, 2, 2, 0,
                                    0, 0, -1, -1, -1, -1, -1, -1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, -1, -1, -1, -1, -1, -1, 0, 0, 0, 1, 1, 1};

// --- The scanlines ---
inline std::int32_t low_bits(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)); }
/** The layer @p i as from a little above the screen. */
template <class W> inline void higher_parallax(int i, W& w) {
    const std::int32_t y = w.screen(4);
    w.screen(4) = y+kViewHigher;
    w.layer(i, 0x1c) = kViewScroll;
    w.parallax(i);
    w.screen(4) = y;
}
/** between the horizon and the water's level the tiles of the sea are laid out in depth, above or below it; then the sea swings.
 * @p lines are the screen's lines, each the place in the layer (16.16) and the steps along it. */
template <class W> inline void sea_lines(Static lines, int layer, W& w) {
    higher_parallax(layer, w);
    const std::int32_t height = w.screen(0xc), water = w.st(kWater).i16(6)-w.screen(4), base = kWaterRow-lines.i16(6);
    const auto put = [&](int line, std::int32_t place, int depth, int shift, std::int32_t& before) {
        const int row = static_cast<std::int16_t>(place >> 16);
        std::int32_t x = low_bits((std::int64_t{depth*7/2}+0x100)*w.screen(0)*(1 << shift));
        if (row==before) x = low_bits((std::int64_t{x >> 16}+2)*0x10000+(x & 0xffff));
        before = row;
        lines.i32(0x10*line) = x & 0x1ffffff;
        lines.i32(0x10*line+4) = place;
    };
    if (base<height&&base>0&&base!=water) {
        const int far = base>water ? base-water : water-base;
        const std::int32_t step = std::max(0x400000/std::max(far, 1), far>0x40 ? 0xf000 : 0x10000);
        const std::int32_t limit = std::min(std::max(water, 0), height);
        std::int32_t before = 0;
        if (base<limit) {
            std::int32_t place = kNearRow*0x10000+0x1000;
            for (int i = base; i<limit; ++i, place += step) put(i, place, (place >> 16)-0x63f, 8, before);
        } else {
            std::int32_t place = 0x67f1000;
            for (int i = base-1; i>=limit; --i, place -= step) put(i, place, 0x640-(place >> 16), 7, before);
        }
    }
    const int time = w.st(kLBZSetup).u16(kSeaTime);
    for (int i = 0; i<height; ++i) {
        const int row = lines.i16(0x10*i+6);
        const bool deep = row>=kWaterRow&&row<=kWaterRow+0x9f;
        if (!deep&&row<kNearRow) continue;
        lines.i16(0x10*i+2) += kSwing[((time >> (deep ? 1 : 2))+row) & 0x3f];
    }
}
/** What a layer's own callback does with the @p lines. */
template <class W> inline void space_scan(std::uint64_t callback, Static lines, W& w) {
    const Static st = w.st(kLBZSetup);
    if (callback==kScanSpace) higher_parallax(0, w);
    else if (callback==kScanPlain) w.parallax(st.u16(kLayerSky2));
    else sea_lines(lines, st.u16(callback==kScanSky ? kLayerSky : kLayerSky2), w);
}

// --- The BGSwitch ---
inline bool is_space_show(std::uint64_t which) { return which==kShowFirst||which==kShowSecond; }
/** The first or the second background on the screen that asks, the Death Egg's picture in it, and the tiles that move there. */
template <class W> inline void space_show(std::uint64_t which, W& w) {
    const bool second = which==kShowSecond;
    w.st(kLBZSetup).i32(kDeathEgg+8) = second;
    w.tiles_static(kLBZSetup, kDeathEgg, 0);
    const int screen = w.st(kBGSwitch).i32(kSwitchView);
    w.layer_group_on(1, screen, second ? kGroupHidden : 0);
    w.layer_group_on(2, screen, second ? 0 : kGroupHidden);
    w.each(kFXAniTiles, true, [&](Ent t) {
        t.i32(kTilesOff) = (t.i32(kTilesKind)==2)!=second;
        if (!second) w.update_ani_tiles(t);
    });
}

// --- The triggers ---
inline void no_input(Ent p) {
    for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
    if (p.u64(0x290)!=kInputNone) std::memcpy(p.at(0x378), p.at(0x290), 0x10);
    set_state(p, 0x290, kInputNone);
}
inline void wide_again(Ent marker) { marker.i32(kMarkerOff) = 0; }
/** The second sky lies still, and the layer before it a little further on. */
template <class W> inline void sky_rests(W& w) {
    w.layer_scanline(w.st(kLBZSetup).u16(kLayerSky2), kScanPlain);
    w.layer(2, 0x1c) += kViewScroll;
}
template <class W> inline void rocket_shows(Ent rocket, W&) {
    rocket.u8(0x54) = 4;
    rocket.u8(0x5d) = 1;
}
template <class W> inline void trigger_hangs(W& w) {
    const Ent p = w.entity(0);
    if (p.u64(0xf0)!=kHeldStill) {
        touched(w).i32(kTriggerDone) = 0;
        return;
    }
    no_input(p);
    p.i32(0x2b4) = 1;
}
template <class W> inline void trigger_passes(Ent self, W& w) {
    if ((w.scene(kScenePlayers) & 0xff)==4) {   // Knuckles does not come by
        w.reset(self);
        return;
    }
    const Ent p = w.entity(0), e = touched(w);
    if (p.u64(0xf0)==kHeldStill&&p.i32(8)>=e.i32(8)) no_input(p);
    else e.i32(kTriggerDone) = 0;
}
template <class W> inline void trigger_mobile(W& w) {
    if (w.entity(0).u64(0xf0)!=kHeldStill) return;
    w.each(kEggMobile, true, [](Ent m) {
        set_state(m, 0x60, kMobileArrives);
        m.u16(0x70) = 0;
    });
    sky_rests(w);
    w.each(kBoundsMarker, true, wide_again);
}
template <class W> inline void trigger_arena(Ent self, W& w) {
    const Ent e = touched(w), first = w.entity(0);
    const auto zone = w.zone();
    const int centre = w.screen(0x10);
    w.each(kPlayer, true, [&](Ent p) {
        const int at = 4*p.u16(0x196);
        for (int side : {0x10, 0}) {
            const std::int32_t bound = e.i16(0xa)+(side!=0 ? centre : -centre);
            zone.i32(0x150+side+at) = bound;
            zone.i32(0x190+side+at) = low_bits(std::int64_t{bound}*0x10000);
        }
    });
    if (first.i32(8)<e.i32(8)) {
        e.i32(kTriggerDone) = 0;
        return;
    }
    if (first.i32(0x1d0)>1) first.i32(0x1d0) = 1;
    w.each(kBoundsMarker, true, [](Ent m) {
        if (m.i32(kMarkerId)==1&&m.i32(kMarkerOff)==1) wide_again(m);
    });
    w.music_transition(4, kTrackFades);
    w.each(kBeamRocket, true, [&](Ent r) {
        r.i16(0xa) = static_cast<std::int16_t>(e.i16(0xa)-0x30+centre);
        r.i16(0xe) = static_cast<std::int16_t>(zone.i32(0x180)+0x80);
        rocket_shows(r, w);
    });
    w.each(kBigArm, true, [&](Ent a) {
        a.i16(0xa) = static_cast<std::int16_t>(centre+w.screen(0));
        a.i16(0xe) = static_cast<std::int16_t>(w.screen(4)-0x80);
        a.i32(0x110) = 0;
    });
    w.reset(self);
    e.i32(kTriggerDone) = 0;
}
/** He flies up to the next arena, and the bounds grow with it. */
template <class W> inline void trigger_thrown(W& w) {
    const Ent p = toucher(w), e = touched(w);
    if (p.i32(8)<e.i32(8)||p.i32(0x50)==0) return;
    p.i32(0x240) = 0x1c00;
    p.i32(0x2b4) = 0;
    p.i32(0x50) = 0;
    p.i32(0x18) -= p.i32(0x18) >> 2;
    p.i16(0x1e) = -2;
    falls(p, 0x35, w);
    const auto zone = w.zone();
    zone.i32(0x1d0) += 0x10000000;
    zone.i32(0x1c0) += 0x1200000;
    zone.i32(0x180) += 0x120;
    w.each(kBGSwitch, true, [&](Ent s) { w.reset(s); });
}
template <class W> inline void trigger_fades(W& w) {
    if (toucher(w).i32(0xc)>=touched(w).i32(0xc)) w.fade_out(0xa, 0);
    else touched(w).i32(kTriggerDone) = 0;
}
template <class W> inline void trigger_music(W& w) {
    const Ent e = touched(w);
    if (w.zone().i32(0x150)>=e.i16(0xa)-e.i16(kTriggerWidth+2)-2) {
        w.music_transition(4, kTrackFades);
        w.reset(e);
    }
    w.each(kBoundsMarker, true, [](Ent m) {
        if (m.i32(kMarkerId)==2) wide_again(m);
    });
}
/** All of them and their view are moved up by 0x1a2, where the sky goes on as it is here. */
template <class W> inline void trigger_jumps(W& w) {
    constexpr int up = kSpaceScroll >> 16;
    for (int layer : {4, 5}) {
        w.layer(layer, 0x1c) = kSpaceScroll;
        w.layer(layer, 0x10) = -up;
    }
    auto view = static_cast<std::int16_t>(w.screen(4)-up);
    const Ent e = touched(w);
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(8)!=e.i32(8)) return;
        wide_again(m);
        if (m.u8(0x90)==1) view = static_cast<std::int16_t>(m.i16(0xe)-w.screen(0xc));
    });
    w.each(kPlayer, true, [&](Ent p) {
        p.i16(0xe) -= up;
        if (p.u64(0x130)!=0) entity_at(p.u64(0x130)).i16(0xe) = view;
    });
    w.screen(4) = view;
    sky_rests(w);
    const Static st = w.st(kLBZSetup);
    st.i32(kScroll) = -0x3800;
    st.i32(kScrollTo) = -0x3800;
    st.i32(kScrollBy) = -0xc0;
    w.music_transition(4, kTrackFades);
    w.each(kBeamRocket, true, [&](Ent r) { rocket_shows(r, w); });
}
/** @p self the trigger whose callback it is. */
template <class W> inline bool space_trigger(std::uint64_t callback, Ent self, W& w) {
    if (callback==kTriggerHangs) trigger_hangs(w);
    else if (callback==kTriggerPasses) trigger_passes(self, w);
    else if (callback==kTriggerMobile) trigger_mobile(w);
    else if (callback==kTriggerArena) trigger_arena(self, w);
    else if (callback==kTriggerThrown) trigger_thrown(w);
    else if (callback==kTriggerFades) trigger_fades(w);
    else if (callback==kTriggerMusic) trigger_music(w);
    else if (callback==kTriggerJumps) trigger_jumps(w);
    else return false;
    return true;
}

}  // namespace s3k_lbz
