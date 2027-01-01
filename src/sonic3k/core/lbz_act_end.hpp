// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "aiz_ending.hpp"
#include "hcz_act2.hpp"
#include "lbz_hammer.hpp"
#include "lbz_rides.hpp"
#include "soundboard.hpp"
#include "tile_platform.hpp"

namespace s3k_lbz {

constexpr std::uint64_t kTriggerKnuckles = kTriggers[1], kTriggerClears = kTriggers[8], kTriggerBreaks = kTriggers[9];
constexpr std::uint64_t kColumnFalls = 0x22eb40, kFadeOut = 0x1884f0, kLedgesGone = 0x193020;
constexpr std::uint64_t kDeathEggScene = 0x182800, kDeathEggRumble = 0x17a4f0, kNothing = 0x098b20;
constexpr int kTriggerLimit = 0x70;

// --- Knuckles ---
constexpr std::uint64_t kKnuxStarts = 0x1821f0, kKnuxWaits = 0x182640, kKnuxThrows = 0x181d80, kKnuxDrops = 0x181eb0, kKnuxBlast = 0x181fc0,
                        kKnuxRuns = 0x182550, kKnuxJumps = 0x182220, kKnuxRumble = 0x1823c0, kKnuxTouch = 0x17c060;
constexpr int kKnuxState = 0x60, kKnuxSprite = 0x80, kBomb = 0xa8, kBombX = 0xc8, kBombY = 0xcc, kKnuxTimer = 0xe8, kBombOut = 0x28;
constexpr int kBombWay = 0x108;   // the editor's offset of the bomb, then its speed
// Knuckles' static: his sprites and those of his scenes, the scene's sounds, the building is breaking down, its front has come down.
constexpr int kKnuxSprites = 4, kKnuxScenes = 6, kSfxThrow = 0x10, kSfxBlast = 0x12, kSfxRumble = 0x14, kSfxRumbleEnd = 0x16, kSfxImpact = 0x18,
              kSfxImpact2 = 0x1a, kRumbleLoop = 0x24, kBreaking = 0x28, kBrokenDown = 0x2c;

inline bool is_end_knux(Ent e) { return e.u8(0x104)==5&&e.u8(0x105)==0; }

template <class W> inline void knux_create(Ent e, W& w) {
    e.i32(0xd8) = e.i32(8);
    e.i32(0xdc) = e.i32(0xc);
    if ((w.scene(kScenePlayers) & 0xff)==4) {   // he is the player
        e.u8(0x54) = 0;
        return;
    }
    const Static st = w.st(kKnuckles);
    e.u8(0x5b) = 1;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x400000;
    e.i32(0x24) = 0x400000;
    e.u8(0x56) = 1;
    e.i32(kKnuxTimer) = 0;
    e.u64(0xec) = 8;
    set_state(e, kKnuxState, kKnuxStarts);
    set_state(e, 0x70, kKnuxTouch);
    w.anim(e, kBomb, st.u16(kKnuxScenes), 0x1c, true, 0);
    e.i32(kBombX) = e.i32(8)+e.i32(kBombWay);
    e.i32(kBombY) = e.i32(0xc)+e.i32(kBombWay+4);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-2);
    if (w.in_game()) w.anim(e, kKnuxSprite, st.u16(kKnuxSprites), 0, true, 0);
}
template <class W> inline void knux_draw(Ent e, W& w) {
    if (e.i32(kBombOut)!=0) w.draw_at(e, kBomb, e.i32(kBombX), e.i32(kBombY));
    if (e.i32(0x10)==0) w.draw(e, kKnuxSprite);
}
template <class W> inline void end_rumbles(W& w) {
    if (w.zone().i32(0x14c)%6==0) w.shake(0, 0, 2, 1, 1);
}
inline void knux_moves(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
inline void bomb_moves(Ent e) {
    e.i32(kBombX) += e.i32(kBombWay);
    e.i32(kBombY) += e.i32(kBombWay+4);
    e.i32(kBombWay+4) += 0x1c00;
}
template <class W> inline void knux_throws(Ent e, W& w) {
    const Static st = w.st(kKnuckles);
    w.process(e, kKnuxSprite);
    if (e.i32(kBombOut)!=0) bomb_moves(e);
    const int shown = w.frame_char(e, kKnuxSprite, e.i32(kKnuxSprite+8));
    if (shown==0x31) {   // it leaves his hand
        e.i32(kBombOut) = 1;
        e.i32(kBombWay) = -0x1c000;
        e.i32(kBombWay+4) = -0x40000;
        w.play(st.u16(kSfxThrow));
    } else if (shown==0x32) {
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    }
    if (e.i32(kKnuxSprite+8)!=w.frame_count(e, kKnuxSprite)-1) return;
    w.anim(e, kKnuxSprite, st.u16(kKnuxScenes), 0, true, 0);
    set_state(e, kKnuxState, kKnuxDrops);
}
template <class W> inline void knux_drops(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    bomb_moves(e);
    if (e.i16(kBombY+2)<w.screen(0xc)+0x30+w.screen(4)) return;
    const Ent fade = w.create(kFXFade, 0xffffff, e.i32(8), e.i32(0xc));
    fade.i32(0x74) = 0x10;
    fade.i32(0x7c) = 0x30;
    set_state(fade, 0x60, kFadeOut);
    set_state(e, kKnuxState, kKnuxBlast);
    e.i32(kKnuxTimer) = 0;
    e.i32(0x30) = 0;
    w.play(w.st(kKnuckles).u16(kSfxBlast));
}
template <class W> inline void knux_blast(Ent e, W& w) {
    const Static st = w.st(kKnuckles);
    w.process(e, kKnuxSprite);
    const std::int32_t frame = e.i32(kKnuxTimer);
    e.i32(kKnuxTimer) += 1;
    if (frame==8) {   // it blows from the left edge of the screen up to him
        const auto high = [](std::int32_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) << 16); };
        const std::int32_t half = wrap(std::int64_t{e.i32(8)}-high(w.screen(0)))/2, middle = wrap(std::int64_t{e.i32(8)}-half);
        const Ent fire = w.create(kExplosion, 9, wrap(std::int64_t{middle}-0x200000), wrap(std::int64_t{high(w.screen(0x10)+w.screen(4))}+0x800000));
        fire.i32(0x44) = 1;
        fire.i32(0xa8) = 0x800003;
        fire.u8(0x85) = 2;
        fire.i32(0x28) = 4;
        fire.i32(0x90) = half;
        fire.u16(0x96) = 0x20;
        fire.i16(0x1e) = -4;
        fire.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        st.i32(kBreaking) = 1;
        w.play_loop(st.u16(kSfxRumble), st.i32(kRumbleLoop));
        return;
    }
    if (e.i32(kKnuxTimer)<=0x18) return;
    end_rumbles(w);
    if (e.i32(kKnuxTimer)<0x98) return;
    e.i32(kKnuxTimer) = 0;
    e.u8(0x56) = e.u8(0x56)==0;
    e.i32(0x18) = 0x30000;
    e.i32(0x1c) = 0;
    w.anim(e, kKnuxSprite, st.u16(kKnuxSprites), 5, true, 0);
    e.u16(kKnuxSprite+0x10) += -20;
    set_state(e, kKnuxState, kKnuxRuns);
}
template <class W> inline void knux_runs(Ent e, W& w) {
    knux_moves(e);
    w.process(e, kKnuxSprite);
    e.i32(kKnuxTimer) += 1;
    end_rumbles(w);
    if (e.i32(kKnuxTimer)<=0x16) return;
    e.i32(kKnuxTimer) = 0;
    e.i32(0x1c) = -0x60000;
    e.u8(0x54) = 2;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxSprites), 0xf, true, 0);
    set_state(e, kKnuxState, kKnuxJumps);
}
template <class W> inline void knux_jumps(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    knux_moves(e);
    e.i32(0x1c) += 0x3800;
    end_rumbles(w);
    if (w.on_screen(e)) return;
    e.u64(0x18) = 0;
    e.u8(0x5d) = 0;
    set_state(e, kKnuxState, kKnuxRumble);
    w.each(kTeacup, false, [](Ent cup) { cup.i32(kCupLock) = 0; });   // it lets the player go
    w.each(kBoundsMarker, false, [](Ent m) {
        if (m.i32(kMarkerId)==1&&(m.i32(0xa4)==2||m.u8(0x90)==2)) m.i32(kMarkerOff) = 0;
    });
}
template <class W> inline void knux_rumble(Ent e, W& w) {
    const Static st = w.st(kKnuckles);
    end_rumbles(w);
    if (st.i32(kBrokenDown)==0) return;
    w.shake(0, 0, 8, 1, 1);
    w.stop(st.u16(kSfxRumbleEnd));
    w.play(st.u16(kSfxImpact));
    w.play(st.u16(kSfxImpact2));
    w.each(kBoundsMarker, false, [&](Ent m) {
        if (m.i32(kMarkerId)!=1) return;
        if (m.i32(0xa8)==1) w.release_lock(m, 1);
        else m.i32(kMarkerOff) = 0;
    });
    w.reset(e);
}
template <class W> inline void knux_update(Ent e, W& w) {
    switch (next_state(e, kKnuxState)) {
        case kKnuxStarts:
            e.i32(kKnuxTimer) = 0;
            set_state(e, kKnuxState, kKnuxWaits);
            break;
        case kKnuxWaits:
            if (e.i32(kKnuxTimer)<=0) break;
            e.i32(kKnuxTimer) -= 1;
            if (e.i32(kKnuxTimer)!=0) break;
            e.i32(kBombOut) = 0;
            w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(kKnuxScenes), 4, true, 0);
            set_state(e, kKnuxState, kKnuxThrows);
            break;
        case kKnuxThrows: knux_throws(e, w); break;
        case kKnuxDrops: knux_drops(e, w); break;
        case kKnuxBlast: knux_blast(e, w); break;
        case kKnuxRuns: knux_runs(e, w); break;
        case kKnuxJumps: knux_jumps(e, w); break;
        case kKnuxRumble: knux_rumble(e, w); break;
        default: break;
    }
    next_state(e, 0x70);
}

// --- The triggers ---
/** Parameter 1: as the player sits in the Teacup, Knuckles' time runs. Parameter 0, for Knuckles at the end of Act 2: the Death Egg. */
template <class W> inline void trigger_knuckles(W& w) {
    const bool knuckles = (w.scene(kScenePlayers) & 0xff)==4;
    if (w.scene(kSceneMode3510)==2) {   // a mission goes on in Act 2's second part
        const Ent fade = w.create(kFXFade, 0, 0, 0);
        set_state(fade, 0x60, kFadeOut);
        fade.i32(0x70) = 0;
        fade.i32(0x74) = 0x20;
        fade.i32(0x7c) = 0x20;
        fade.u8(0x57) = 0xf;
        fade.u8(0x54) = 1;
        fade.i32(0x84) = 0;
        fade.i32(0x78) = 0xa;
        fade.i32(0x90) = 0;
        w.st(kLBZSetup).u64(kFade) = fade.address();
        return;
    }
    const Ent e = touched(w);
    if (e.i32(kTriggerParam)!=0) {
        if (w.has(kTeacup)) {
            if (w.entity(0).u64(0xf0)!=kInCup) {
                e.i32(kTriggerLimit) = 1;
                return;
            }
            w.each(kKnuckles, false, [](Ent k) {
                k.i32(kKnuxTimer) = 0x40;
                return false;
            });
        }
    } else if (knuckles) {
        s3k_soundboard::add(w.st(kSoundboard), kDeathEggRumble, kNothing, w);
        w.each(kKnuckles, true, [](Ent k) {
            k.u8(0x5d) = 0;
            k.u8(0x54) = 2;
            set_state(k, kKnuxState, kDeathEggScene);
            return false;
        });
    }
    if (!knuckles) w.music_transition(5, kTrackSpeed);
}
template <class W> inline void trigger_clears(W& w) {
    const Ent e = touched(w);
    for (Cls c : {kTeacup, kDecoration})
        w.each(c, true, [&](Ent it) {
            if (w.touch_boxes(e, s3k_badniks::box(e, 0x74), it, Box{})) w.reset(it);
        });
}
/** The building's front, over the FXTileModifier @p m, in columns of tiles from the layer of the front. */
template <class W> inline void front_falls(Ent m, W& w) {
    const auto down = static_cast<std::uint32_t>(static_cast<std::uint16_t>(m.u16(0xce) << 3)) << 16;
    const auto y = static_cast<std::int32_t>(m.u32(0xc)+down);
    for (int i = 0; i<m.i16(0xca); ++i) {
        const std::uint32_t right = static_cast<std::uint32_t>(8+16*i) << 16;
        const Ent t = w.create(kTilePlatform, 0, static_cast<std::int32_t>(m.u32(8)+right), y);
        t.i32(0xf4) = 0x100000;
        t.i32(0xf8) = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint16_t>(m.u16(0xce) << 4)) << 16);
        t.u32(0x98) = right;
        t.u32(0x9c) = down;
        t.u8(0x95) = 1;
        t.i32(0x80) = 0x13;
        t.u8(0x54) = 2;
        s3k_tile_platform::create(t, w);
        t.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-2);
        set_state(t, 0x60, kColumnFalls);
        t.i32(0x88) = w.st(kLBZSetup).i32(kTilesDown+4*(i%10));   // beyond the eighth: what stands behind the table
        t.i32(0x84) = 9-i%10;
    }
}
template <class W> inline void trigger_breaks(W& w) {
    const Static st = w.st(kKnuckles);
    const bool scene = st.i32(kBreaking)!=0;   // else the building is down already, as after a StarPost
    if (scene) {
        w.stop(st.u16(kSfxRumble));
        w.play_loop(st.u16(kSfxRumbleEnd), 0xaa7b);
        st.i32(kBreaking) = 0;
    }
    w.each(kGenericTrigger, true, [](Ent t) {
        if (t.u8(kTriggerId)==8&&t.i32(kTriggerParam)==0&&t.i32(kTriggerOff)==0) t.i32(kTriggerOff) = 1;
    });
    w.each(kInvisibleBlock, true, [&](Ent b) {
        if (b.i32(s3k_act2::kNoPush)==0) return;
        b.u8(s3k_act2::kBlockHeight) = static_cast<std::uint8_t>(b.u8(s3k_act2::kBlockHeight) << 2);
        s3k_act2::block_create(b, w);
        b.i32(s3k_act2::kNoPush) = 1;
    });
    w.each(kCollapsingPlatform, false, [&](Ent ledge) {
        if (ledge.i32(0x78)!=0) return;
        if (!scene) set_state(ledge, 0x60, kLedgesGone);
        w.run_ledge(ledge);
        if (!scene) w.reset(ledge);
    });
    if (!scene) w.each(kKnuckles, true, [](Ent k) { k.u8(0x54) = 0; });
    w.each(kPlayer, false, [&](Ent p) { w.layer_group_on(w.st(kLBZSetup).u16(kLayerMask), p.u16(0x196), kGroupHidden); });
    if (!scene) {
        w.each(kBoundsMarker, false, [](Ent m) {
            if (m.i32(kMarkerId)==1&&m.i32(0xa8)!=1) m.i32(kMarkerOff) = 0;
        });
    }
    w.st(kTilePlatform).u16(s3k_tile_platform::kLayer) = static_cast<std::uint16_t>(w.layer_called("Copy High"));
    w.each(kFXTileModifier, true, [&](Ent m) -> bool {
        const std::int32_t id = m.i32(kModifierId);
        if (id!=0&&id!=2) return true;
        if (id==0&&scene) front_falls(m, w);
        m.i32(kModifierOn) = 1;
        return id==0;
    });
}
/** each column falls a little slower than the one to its right. */
template <class W> inline void column_falls(Ent t, W& w) {
    t.i32(0xa8) += t.i32(0x18);
    t.i32(0xac) += t.i32(0x1c);
    t.i32(0x1c) += 0x12a;
    t.i32(0xac) -= std::int64_t{static_cast<std::int32_t>(t.i32(0x84))+1}*t.i32(0x88);
    if (t.i32(0x1c)<0x28000) return;
    const auto down = w.st(kKnuckles).i32(kBrokenDown);
    if (down==0) down = 1;
    w.reset(t);
}
template <class W> inline void end_trigger(std::uint64_t callback, W& w) {
    if (callback==kTriggerKnuckles) trigger_knuckles(w);
    else if (callback==kTriggerClears) trigger_clears(w);
    else if (callback==kTriggerBreaks) trigger_breaks(w);
}

template <class W> inline void act_end(W& w) {
    w.each(kBoundsMarker, false, [&](Ent m) { w.reset(m); });
    std::int32_t x = 0x3d800000, y = 0;
    s3k_transition::end_place(x, y, w);
    w.store_act(x, y);
    w.load_scene();
}

}  // namespace s3k_lbz
