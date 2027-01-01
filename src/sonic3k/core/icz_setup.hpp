// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "generic_trigger.hpp"
#include "hcz_transition.hpp"
#include "lbz_space.hpp"
#include "mgz_setup.hpp"

namespace s3k_icz {

using namespace s3k_raw;

// S3K_ICZSetup's static.
constexpr int kOutside = 4, kGround = 8, kGroundFrame = 0x10, kLayerFar = 0x28, kLayerNear = 0x2a, kLayerSkew = 0x2c, kSlides = 0x30, kSlideEnds = 0x40,
              kTimer = 0x50, kRounds = 0x54, kStarted = 0x58, kPostFirst = 0x5c, kPostSecond = 0x5e, kNextAct = 0x60, kColours = 0x64, kFadeRow = 0x74,
              kFadeTimer = 0x76, kWaves = 0x78;
constexpr int kStepFast = 0x64, kStepGlow = 0x68, kStepLong = 0x6c, kStepShort = 0x70;   // the four colours' steps, each with a word beside it
// BGSwitch: its size and what it shows; the static's screen, the one shown on each and the last one there, the callbacks.
constexpr int kSwitchSize = 0x60, kSwitchShows = 0x68, kSwitchScreen = 4, kSwitchNow = 8, kSwitchLast = 0x18, kSwitchCallbacks = 0x28;
constexpr std::uint64_t kShowIntroNear = 0x2278a0, kShowIntroFar = 0x227940, kShowSkew = 0x2279e0, kShowOutside = 0x227ab0;
constexpr std::uint64_t kTriggerWrap = 0x22a570, kTriggerNoWrap = 0x22a710, kTriggerSlide = 0x22ac40, kTriggerNoSlide = 0x22a9b0, kTriggerMusic = 0x22acd0,
                        kTriggerNextAct = 0x22a530, kTriggerOut = 0x22ab40;
constexpr std::uint64_t kTriggers[7] = {kTriggerWrap, kTriggerNoWrap, kTriggerSlide, kTriggerNoSlide, kTriggerMusic, kTriggerNextAct, kTriggerOut};
constexpr std::uint64_t kRoundUp = 0x228b00, kRoundDown = 0x228a20, kSliding = 0x228950, kStore = 0x227cb0, kFaster = 0x228800, kSlower = 0x2286b0;
constexpr std::uint64_t kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0, kPlayerRise = 0x1e7c20, kGravityOff = 0x1e31a0;
constexpr int kSlideAnimation = 0x36, kGroupBack = 0, kGroupHidden = 0x10, kFlatColours = 0x80;
constexpr int kTriggerWide = 0x60, kTriggerParam = 0xa4, kTriggerDone = 0x70, kTriggerBox = 0x74, kColumnBox = 0xc8;
constexpr int kActFirst = 1, kActSecond = 2;   // the kinds of ActClear a stored act is put at
// What is kept for the next act, beside the four steps (kSceneKept..): the ScreenWrap's place and way, the timer.
constexpr SceneField kKeptBuffer = static_cast<SceneField>(kSceneKept+4), kKeptWay = static_cast<SceneField>(kSceneKept+5);
constexpr float kMusicFade = 0.0175f;

inline std::int32_t low32(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint64_t>(v)); }

inline void setup_static_load(Static st) {
    constexpr std::int8_t waves[64] = {-2, 1, 2, 2, -1, 2, 2, 1, 2, -1, -2, -2, -2, 1, -1, -1, -1, 0, -2, 0, 0, 0, -2, 0, -2, 2, 0, -2, 2, 2, -1, -2,
                                       -2, 1, 2, 2, -1, 2, 2, 1, 2, -1, -2, -2, -2, 1, -1, -1, -1, 0, -2, 0, 0, 0, -2, 0, -2, 2, 0, -2, 2, 2, -1, -2};
    st.u16(kOutside) = 0xffff;
    for (int i = 0; i<256; ++i) st.i32(kWaves+4*i) = waves[i%64];
}

// --- The colours ---
/** one of the rows of sixteen in bank 3, and the next one behind it. */
template <class W> inline void fade_rows(int row, W& w) {
    for (int i = 0; i<16; ++i) {
        w.palette(3, 0xc0+i, w.palette_entry(3, (row*16+i) & 0xff));
        w.palette(2, 0xc0+i, w.palette_entry(3, (row*16+i+16) & 0xff));
    }
}
template <class W> inline void sky_colours(int first, W& w) {
    for (int i = 0; i<16; ++i) w.palette(0, 0xc0+i, w.palette_entry(3, first+i));
}
template <class W> inline void sky_fade(int part, W& w) { w.palette_fade(0, 3, 2, part, 0xc0, 0xd0); }

/** One of the running colours: @p count from @p to on, at each step from @p from of bank 2. */
template <class W> inline void run_colours(int step, int every, int last, int to, int from, W& w) {
    const Static st = w.st(kICZSetup);
    if (st.i32(kTimer)%every!=0) return;
    st.u8(step) += 1;
    if (st.u8(step)>last) st.u8(step) = 0;
    constexpr std::uint8_t glow[16] = {0, 2, 4, 6, 8, 10, 12, 14, 12, 10, 10, 8, 8, 6, 4, 2};
    const int at = from+(step==kStepGlow ? glow[st.u8(step)] : 2*st.u8(step));
    for (int i = 0; i<2; ++i) w.palette(0, to+i, w.palette_entry(2, at+i));
}
template <class W> inline void colours(W& w) {
    const Static st = w.st(kICZSetup);
    run_colours(kStepFast, 6, 15, 0xae, 0, w);
    run_colours(kStepGlow, 8, 15, 0xac, 0x70, w);
    run_colours(kStepShort, 8, 5, 0xbc, 0x50, w);
    run_colours(kStepLong, 10, 17, 0xbe, 0x20, w);
    if (st.i16(kFadeTimer)<=0) return;   // out of the caves: from one row to the next in eight steps
    if (st.i16(kFadeTimer)%8==0) {
        st.u8(kFadeRow) += 1;
        if (st.u8(kFadeRow)>7) {
            st.u8(kFadeRow) = 8;
            sky_colours(kFlatColours, w);
            fade_rows(7, w);
        } else {
            fade_rows(st.u8(kFadeRow), w);
        }
    }
    if (st.u8(kFadeRow)<=7) sky_fade(st.i16(kFadeTimer)%8*32, w);
    st.i16(kFadeTimer) += 1;
}

// --- The background's layers ---
template <class W> inline void show_layers(std::uint64_t which, W& w) {
    if (s3k_lbz::is_space_show(which)) {   // Launch Base 2's
        s3k_lbz::space_show(which, w);
        return;
    }
    if (which!=kShowIntroFar&&which!=kShowIntroNear&&which!=kShowSkew&&which!=kShowOutside) return;
    const Static st = w.st(kICZSetup);
    const int screen = w.st(kBGSwitch).i32(kSwitchScreen);
    if (which==kShowIntroFar||which==kShowIntroNear) {
        const int far = which==kShowIntroFar ? kGroupBack : kGroupHidden, near = which==kShowIntroFar ? kGroupHidden : kGroupBack;
        w.layer_group_on(st.u16(kLayerFar), screen, far);
        for (int i = 0; i<3; ++i) w.layer_group_on(st.u16(kLayerNear)-i, screen, near);
        return;
    }
    const int out = which==kShowOutside ? kGroupBack : kGroupHidden, in = which==kShowOutside ? kGroupHidden : kGroupBack;
    for (int i = 0; i<2; ++i) w.layer_group_on(st.u16(kLayerFar)+i, screen, out);
    for (int i = 0; i<2; ++i) w.layer_group_on(st.u16(kLayerNear)+i, screen, in);
}
/** The skewed layer in the depth: each line a little slower than the one below. */
template <class W> inline void skew(W& w) {
    const Static st = w.st(kICZSetup);
    const int layer = st.u16(kLayerSkew);
    const std::int32_t base = low32(static_cast<std::int64_t>(static_cast<std::int32_t>(27787264.0f/static_cast<float>(w.screen(8))))*0x40);
    const std::int32_t turn = low32(std::int64_t{2}*w.screen(0))%512, time = st.i32(kTimer)%512;
    std::int32_t slow = 0x4000, wide = 0x800000;
    for (int line = w.layer_lines(layer)-2; line>=0; --line, slow -= 0x100, wide -= 0x20000) {
        std::int32_t x = low32(std::int64_t{turn}*slow+std::int64_t{time}*slow+base);
        if (x>=wide) x -= wide;
        w.layer_line(layer, line) = x;
    }
}

// --- The slides ---
/** the flags of the solid tile at a point, first in the layer that moves (@p ox, @p oy off), then in the higher and the
 * lower one. */
template <class W> inline int tile_flags_at(std::int32_t x, std::int32_t y, int plane, std::int32_t ox, std::int32_t oy, W& w) {
    const auto zone = w.zone();
    const int low = w.tile_at(zone.u16(0x242), x >> 20, y >> 20) & 0xffff, high = w.tile_at(zone.u16(0x244), x >> 20, y >> 20) & 0xffff;
    const int low_flags = w.tile_flags(low, plane) & 0xff, high_flags = w.tile_flags(high, plane) & 0xff;
    const int solid = plane!=0 ? 14 : 12;
    if (zone.u16(0x246)!=0) {
        const int move = w.tile_at(zone.u16(0x246), low32(std::int64_t{x}+ox) >> 20, low32(std::int64_t{y}+oy) >> 20) & 0xffff;
        const int flags = w.tile_flags(move, plane) & 0xff;
        if (flags!=0&&(move >> 12 & 3)!=0) return flags;   // always the bits of plane 0
    }
    if (high_flags!=0&&(high >> solid & 3)!=0) return high_flags;
    if (low_flags!=0&&(low >> solid & 3)!=0) return low_flags;
    return 0;
}
/** Who runs over a slide's tiles between its two triggers slides. */
template <class W> inline void slides(W& w) {
    const Static st = w.st(kICZSetup);
    w.each(kPlayer, false, [&](Ent p) {
        const int id = 4*p.u16(0x196);
        if (st.i32(kSlideEnds+id)!=0) st.i32(kSlideEnds+id) -= 1;
        else if (st.i32(kSlides+id)>0) st.i32(kSlides+id) -= 1;
        if (p.i32(0x50)!=1||st.i32(kSlides+id)==0||st.i32(kSlideEnds+id)!=0) return;
        const Box box = w.hitbox(p, 0x138);
        const auto side = [](int v) { return (v<0 ? -v : v)*0x10000; };
        const std::int32_t y = low32(std::int64_t{p.i32(0xc)}+(box.bottom+4)*0x10000);
        const int left = tile_flags_at(low32(std::int64_t{p.i32(8)}-side(box.left)), y, p.u8(0x59), p.i32(0x26c), p.i32(0x270), w);
        const int right = tile_flags_at(low32(std::int64_t{p.i32(8)}+side(box.right)), y, p.u8(0x59), p.i32(0x26c), p.i32(0x270), w);
        if (left==0&&right==0) return;
        const std::uint64_t state = p.u64(0xf0);
        if (state==kPlayerRise||state==kSliding) return;
        set_state(p, 0xf0, kSliding);
        w.anim(p, 0x138, p.u16(0x190), kSlideAnimation, true, 0);
        p.i32(0x30) = 0;
    });
}
/** the player's state on a slide. */
template <class W> inline void sliding_state(Ent p, W& w) {
    const std::uint32_t back = p.u32(0x34) >> 31;
    p.u8(0x56) = static_cast<std::uint8_t>(back);
    p.i32(0x2b0) = static_cast<std::int32_t>(back);
    p.i32(0x2b4) = static_cast<std::int32_t>(back ^ 1);
    w.ground_move(p);
    set_state(p, 0x120, kGravityOff);
    p.i32(0x30) = 0;
    if (p.i32(0x2b8)==1) {
        w.jump(p);
        p.i32(0x1ac) = 0;
    } else if (p.i32(0x50)==0) {
        set_state(p, 0xf0, kPlayerAir);
    }
    if (p.u64(0xf0)==kSliding) return;
    if (p.u64(0xf0)!=kPlayerGround) p.i32(0x34) = 0;
    p.i32(0x30) = 0;
    p.u64(0x2b0) = 0;
    p.i32(0x1d4) = 0;
}

// --- The GenericTrigger's callbacks ---
template <class W> inline Ent touched(W& w) { return entity_at(w.st(kGenericTrigger).u64(s3k_generic_trigger::kTouched)); }
template <class W> inline Ent toucher(W& w) { return w.entity(w.st(kGenericTrigger).u16(s3k_generic_trigger::kTouchPlayer)); }

/** How far the first background moves on for one round of the ScreenWrap, before the parallax' 8 bits. */
template <class W> inline std::int32_t round_way(Ent wrap, W& w) {
    const int layer = w.layer_called("BG Intro"), ground = w.layer_called("FG High");
    const std::int64_t height = w.layer_height(ground)*16-wrap.i16(0x7a);
    return low32(std::int64_t{low32(height*0x10000)}*static_cast<std::int32_t>(w.layer(layer, 0x14)));
}
template <class W> inline void round_done(bool up, W& w) {
    w.st(kICZSetup).i32(kRounds) += up ? 1 : -1;
    const Ent wrap = entity_at(w.st(kScreenWrap).u64(0x28));
    const std::int32_t way = round_way(wrap, w)/256;
    w.layer(w.layer_called("BG Intro"), 0x1c) += up ? std::int64_t{way} : -std::int64_t{way};
}
/** the way goes round and round; the parameter is how often it does in all. */
template <class W> inline void trigger_wrap(W& w) {
    const Ent e = touched(w);
    w.each(kScreenWrap, true, [&](Ent wrap) {
        if (wrap.u8(0x54)==2) return;
        if (e.i32(kTriggerParam)!=0) {
            const std::int32_t left = low32(std::int64_t{e.i32(kTriggerParam)}-w.st(kICZSetup).i32(kRounds));
            if (left>0) w.layer(w.layer_called("BG Intro"), 0x1c) = low32(std::int64_t{round_way(wrap, w)/256}*left);
        }
        wrap.u8(0x54) = 2;
    });
}
/** no more; the players' bounds are the stage's again. */
template <class W> inline void trigger_no_wrap(W& w) {
    const Ent e = touched(w);
    w.each(kScreenWrap, true, [&](Ent wrap) {
        if (wrap.u8(0x54)==0) return;
        s3k_mgz::wrap_shift(wrap, true, false, w);
        wrap.u8(0x54) = 0;
        const auto zone = w.zone();
        int at = 0;
        w.each(kPlayer, true, [&](Ent p) {
            zone.i32(0x1d0+at) = static_cast<std::int32_t>(wrap.i32(0x68));
            zone.i32(0x180+at) = wrap.i16(0x6a);
            zone.i32(0x1c0+at) = static_cast<std::int32_t>(wrap.i32(0x68));
            zone.i32(0x210+at) = 1;
            zone.i32(0x170+at) = 0;
            zone.i32(0x1b0+at) = 0;
            zone.i32(0x200+at) = 1;
            if (p.u64(0x130)!=0) entity_at(p.u64(0x130)).i32(0xfc) = 0;
            at += 4;
        });
        if (e.i32(kTriggerParam)!=0) {
            const int layer = w.layer_called("BG Intro"), ground = w.layer_called("FG High");
            const std::int32_t parallax = w.layer(layer, 0x14), left = low32(std::int64_t{e.i32(kTriggerParam)}-w.st(kICZSetup).i32(kRounds));
            if (left>0) {
                const std::int32_t height = w.layer_height(ground)*16-wrap.i16(0x7a);
                w.layer(layer, 0x1c) = low32(std::int64_t{low32(std::int64_t{low32(std::int64_t{height}*left)}*parallax)}*-256);
            }
        }
        wrap.i32(0x70) = 0;
    });
}
/** on a slide, to the left with a parameter. */
template <class W> inline void trigger_slide(W& w) {
    const Ent p = toucher(w);
    w.st(kICZSetup).i32(kSlides+4*p.u16(0x196)) = 2;
    if (p.u64(0xf0)!=kSliding) return;
    const std::int32_t speed = p.i32(0x34);
    if (touched(w).i32(kTriggerParam)!=0 ? speed>0 : speed<0) p.i32(0x34) = low32(-std::int64_t{speed});
}
/** off it, but not onto an IceColumn. */
template <class W> inline void trigger_no_slide(W& w) {
    const Ent e = touched(w), p = toucher(w);
    if (p.u16(0x144)==kSlideAnimation&&p.i32(0x50)!=0) {
        if (p.u64(0xf0)==kSliding) set_state(p, 0xf0, kPlayerGround);
        else w.ground_animation(p);
    }
    bool column = false;
    w.each(kIceColumn, false, [&](Ent c) {
        if (column) return;
        const auto box = [](Ent of, int off) { return Box{of.i16(off), of.i16(off+2), of.i16(off+4), of.i16(off+6)}; };
        column = w.touch_boxes(c, box(c, kColumnBox), e, box(e, kTriggerBox))!=0;
    });
    if (column) return;
    w.st(kICZSetup).i32(kSlideEnds+4*p.u16(0x196)) = 2;
    if (p.u64(0xf0)==kSliding) {
        p.u64(0x2b0) = 0;
        if (p.i32(0x50)!=0) set_state(p, 0xf0, kPlayerGround);
    } else if (p.i32(0x50)==0) {
        p.i32(0x34) = 0;
    }
}
/** the music of the act's boss, or of the one within it: there the way is shut first. */
template <class W> inline void trigger_music(W& w) {
    const Ent e = touched(w);
    const auto zone = w.zone();
    const bool last = e.i32(kTriggerParam)==4;
    const std::int32_t left = low32(std::int64_t{e.i32(8)}-e.i32(kTriggerWide));
    if (!last&&zone.i32(4)==1&&w.scene(kSceneOutside)==0) {
        for (int i = 0, n = w.player_count(); i<n; ++i) {
            zone.i32(0x190+4*i) = left;
            zone.i32(0x150+4*i) = left >> 16;
            zone.i32(0x1e0+4*i) = 1;
        }
        return;
    }
    if (zone.i32(0x190)<left) return;
    w.music_transition(last ? 4 : 3, kMusicFade);
    w.reset(e);
}
template <class W> inline void trigger_next_act(W& w) {
    if (touched(w).i32(kTriggerParam)==0) w.st(kICZSetup).i32(kNextAct) = 1;
}
/** the way out: the stage grows to the right, or, made so, fades. */
template <class W> inline void trigger_out(W& w) {
    const Ent e = touched(w);
    if (e.i32(kTriggerDone)==1) {
        w.fade_out(10, 0);
        w.music_fade(kMusicFade);
    } else {
        const auto zone = w.zone();
        for (int i = 0, n = w.player_count(); i<n; ++i) {
            zone.i32(0x1a0+4*i) = low32(std::int64_t{3*w.layer_width(zone.u16(0x244))}*0x100000);
            zone.i32(0x1f0+4*i) = 0;
        }
    }
    e.i32(kTriggerDone) = 0x63;
}
template <class W> inline void trigger(std::uint64_t callback, W& w) {
    switch (callback) {
        case kTriggerWrap: trigger_wrap(w); break;
        case kTriggerNoWrap: trigger_no_wrap(w); break;
        case kTriggerSlide: trigger_slide(w); break;
        case kTriggerNoSlide: trigger_no_slide(w); break;
        case kTriggerMusic: trigger_music(w); break;
        case kTriggerNextAct: trigger_next_act(w); break;
        case kTriggerOut: trigger_out(w); break;
        default: break;
    }
}

// --- From act to act ---
template <class W> inline void place_at(int kind, std::int32_t& x, std::int32_t& y, W& w) {
    w.each(kActClear, true, [&](Ent e) {
        if (e.u8(0x190)!=kind) return;
        x = e.i32(8);
        y = e.i32(0xc);
    });
}
constexpr int kSteps[4] = {kStepFast, kStepGlow, kStepLong, kStepShort};
constexpr SceneField kept_step(int i) { return static_cast<SceneField>(kSceneKept+i); }

template <class W> inline void store(W& w) {
    std::int32_t x = 0x69000000, y = 0;
    place_at(kActSecond, x, y, w);
    const Static st = w.st(kICZSetup);
    const auto wrap = [&] { return entity_at(w.st(kScreenWrap).u64(0x28)); };
    w.each(kPlayer, true, [&](Ent p) {   // out of the ScreenWrap's seam
        const std::int32_t way = wrap().i32(0x74);
        if (p.i32(0xc)>=way) p.i32(0xc) -= way;
        if (p.i32(0xc)<=0) p.i32(0xc) += way;
    });
    w.store_act(x, y);
    w.scene(kSceneTimer) = st.i32(kTimer);
    st.i32(kTimer) += 1;
    for (int i = 0; i<4; ++i) w.scene(kept_step(i)) = st.u8(kSteps[i]) | st.u16(kSteps[i]+2) << 16;
    w.scene(kKeptBuffer) = wrap().i32(0x78);
    w.scene(kKeptWay) = wrap().i32(0x74);
    for (int i = 0; i<3; ++i) w.scene(static_cast<SceneField>(kSceneClock+i)) = w.clock().u8(0x46-i);
    w.scene(kSceneMusicKept) = 1;
    w.load_scene();
}
template <class W> inline void steps_back(W& w) {
    const Static st = w.st(kICZSetup);
    st.i32(kTimer) = w.scene(kSceneTimer);
    for (int i = 0; i<4; ++i) {
        st.u8(kSteps[i]) = static_cast<std::uint8_t>(w.scene(kept_step(i)));
        st.u16(kSteps[i]+2) = static_cast<std::uint16_t>(w.scene(kept_step(i)));   // the step again: the word beside it is kept, but not read
    }
}
template <class W> inline void put_back(W& w) {
    std::int32_t x = 0, y = 0x1000000;
    place_at(kActSecond, x, y, w);
    w.restore_act(x, y, 1);
    steps_back(w);
    const Static st = w.st(kICZSetup);
    const int slot = st.u16((w.scene(kScenePlayers) & 0xff)==4 ? kPostSecond : kPostFirst);
    for (int i = 0; i<3; ++i) w.clock().u8(0x46-i) = static_cast<std::uint8_t>(w.scene(static_cast<SceneField>(kSceneClock+i)));
    w.pass_post(slot, w.entity(0));   // as if he had come by it, at that time
    fade_rows(0, w);
    sky_colours(0, w);
    sky_fade(0x100, w);
    w.each(kPlayer, true, [&](Ent p) {
        if (p.u8(0x54)==0) {
            if (p.i32(0x20c)!=0) w.reset(p);
        } else if (p.u16(0x196)>0) {
            p.i32(0x20c) = 1;
        }
    });
    w.each(kPlayer, true, [&](Ent p) {
        const std::int32_t way = w.scene(kKeptWay);
        bool moved = false;
        if (p.i32(0xc)>=way) {
            p.i32(0xc) -= way;
            moved = true;
        }
        if (p.i32(0xc)<=0) {
            p.i32(0xc) += way;
            moved = true;
        }
        if (!moved||p.u64(0x130)==0) return;
        const Ent camera = entity_at(p.u64(0x130));
        camera.i32(8) = static_cast<std::int32_t>(p.i32(8));
        camera.i32(0xc) = static_cast<std::int32_t>(p.i32(0xc));
    });
}

// --- The setup ---
template <class W> inline void first_frame(W& w) {
    const Static st = w.st(kICZSetup);
    if (w.scene(kSceneCard)==2) put_back(w);
    const int post = w.star_post();
    const bool outside = (post==st.i16(kPostFirst)||post==st.i16(kPostSecond))&&w.zone().i32(4)==1;
    w.scene(kSceneOutside) = outside;
    if (outside) {   // Act 2's first part lies in front of the caves, still with the first act's music
        if (w.scene(kSceneCard)!=0) return;
        w.music_track(0, "3K/IceCap1.ogg", 0x279bc);
        w.music_play(0, true);
        st.u8(kFadeRow) = 0;
        st.i16(kFadeTimer) = 0;
        fade_rows(0, w);
        sky_colours(0, w);
        sky_fade(0, w);
        return;
    }
    if (w.zone().i32(4)==0) return;
    fade_rows(7, w);
    sky_colours(kFlatColours, w);
    if (w.scene(kSceneOutside)!=0&&w.star_post()!=0) return;
    w.each(kBigIcedus, true, [&](Ent e) { w.reset(e); });
    w.each(kBoundsMarker, true, [&](Ent e) {
        if (e.i32(0x1a0)==3) w.reset(e);
    });
}
template <class W> inline void setup_static_update(W& w) {
    const Static st = w.st(kICZSetup);
    if (st.i32(kStarted)==0) {
        first_frame(w);
        st.i32(kStarted) = 1;
    }
    const auto zone = w.zone();
    if (zone.i32(4)==1) {
        for (int i = 0, n = w.player_count(); i<n; ++i)
            if (zone.i32(0x150+4*i)<0x76c) zone.i32(0x150+4*i) = 0x76c;
    }
    slides(w);
    if (w.scene_state()==3) return;
    colours(w);
    skew(w);
    w.layer(st.u16(kLayerFar), 0x20) = st.i32(kTimer) >> 3 & 0xff;
    st.i32(kTimer) += 1;
    if (st.i32(kNextAct)==0) return;
    w.scene(kSceneCard) = 2;
    set_state(zone, 8, kStore);
    store(w);
    set_state(zone, 8, 0);
    w.next_scene();
    st.i32(kNextAct) = 0;
}
template <class W> inline void setup_stage_load(W& w) {
    const Static st = w.st(kICZSetup), animals = w.st(kAnimals), switches = w.st(kBGSwitch);
    const auto zone = w.zone();
    animals.i32(8) = 3;
    animals.i32(0xc) = 6;
    zone.u8(0x240) |= zone.u8(0x254);
    w.water_palette(1);
    w.each(kPlayer, true, [&](Ent p) {
        st.i32(kSlides+4*p.u16(0x196)) = 0;
        st.i32(kSlideEnds+4*p.u16(0x196)) = 0;
    });
    int posts = 0;
    w.each(kStarPost, true, [&](Ent e) {
        if (posts<2) st.u16(kPostFirst+2*posts) = static_cast<std::uint16_t>(w.slot(e));
        ++posts;
    });
    st.i32(kNextAct) = 0;
    if (w.scene(kSceneCard)==0) st.i32(kTimer) = 0;
    st.u8(2) = 1;
    st.i32(kRounds) = 0;
    st.i32(kStarted) = 0;
    for (int i = 0; i<7; ++i) set_state(w.st(kGenericTrigger), s3k_generic_trigger::kCallbacks+0x10*i, kTriggers[i]);
    set_state(w.st(kScreenWrap), 0x40, kRoundUp);
    set_state(w.st(kScreenWrap), 0x50, kRoundDown);
    if (zone.i32(4)==0) {
        w.scene(kSceneOutside) = 0;
        st.u16(kLayerFar) = static_cast<std::uint16_t>(w.layer_called("BG Intro"));
        st.u16(kLayerNear) = static_cast<std::uint16_t>(w.layer_called("BG Front"));
        st.u16(kLayerSkew) = static_cast<std::uint16_t>(w.layer_called("BG Skew"));
        const int front = st.u16(kLayerNear);
        const std::int64_t right = std::int64_t{((w.layer_width(front) >> 1)+900)*16}*0x10000;
        for (int i = 0; i<3; ++i) {
            if (i==1) {   // it has no lines
                w.layer(front-1, 0x1c) += right;
                continue;
            }
            for (int line = 0, n = w.layer_lines(front-i); line<n; ++line) w.layer_line(front-i, line) += right;
        }
        st.u16(kOutside) = w.sprites_of("3K_ICZ/Outside.bin");
        w.anim_static(kICZSetup, kGround, st.u16(kOutside), 0, true, 0);
        w.tiles_static(kICZSetup, kGround, 0);
        constexpr std::uint32_t sky[16] = {0, 0xe0e0e0, 0xc0e0e0, 0xa0e0e0, 0xa0c0e0, 0x80c0e0, 0x60a0e0, 0x6080e0,
                                           0x4060e0, 0x40e0, 0xe0, 0xc0, 0, 0xc0e0a0, 0xa0e0c0, 0x80e0};
        for (int i = 0; i<16; ++i) w.palette(0, 0xc0+i, sky[i]);
        st.u8(kFadeRow) = 0;
        st.i16(kFadeTimer) = 0;
        set_state(switches, kSwitchCallbacks, kShowIntroFar);
        set_state(switches, kSwitchCallbacks+0x10, kShowIntroNear);
    } else {
        st.u16(kLayerFar) = static_cast<std::uint16_t>(w.layer_called("BG Out"));
        st.u16(kLayerNear) = static_cast<std::uint16_t>(w.layer_called("BG In Back"));
        st.u16(kLayerSkew) = static_cast<std::uint16_t>(w.layer_called("BG Skew"));
        for (int i = 0; i<0x400; ++i) w.layer(st.u16(kLayerFar), 0x28+4*i) = static_cast<std::int32_t>(st.i32(kWaves+4*(i & 0xff)));
        set_state(switches, kSwitchCallbacks, kShowOutside);
        set_state(switches, kSwitchCallbacks+0x10, kShowSkew);
        if (w.scene(kSceneCard)!=0&&w.act_stored()) {
            std::int32_t x = 0x5f00000, y = 0;
            place_at(kActFirst, x, y, w);
            w.restore_act(x, y, 1);
            steps_back(w);
        }
    }
    w.super_colours(false);
    w.music_speed(kFaster, kSlower);
}

// --- BGSwitch ---
inline void switch_static_load(Static st) {
    std::memset(st.p, 0, 0xb0);
    st.u16(0xa8) = 0xffff;
}
template <class W> inline void switch_stage_load(W& w) {
    for (int i = 0; i<4; ++i) w.st(kBGSwitch).i32(kSwitchLast+4*i) = -1;
}
template <class W> inline void switch_create(Ent e, W& w) {
    if (w.in_editor()) return;
    e.u8(0x54) = 2;
    e.i32(0x20) = static_cast<std::int32_t>(e.i32(kSwitchSize));
    e.i32(0x24) = static_cast<std::int32_t>(e.i32(kSwitchSize+4));
}
template <class W> inline void switch_update(Ent e, W& w) {
    if (w.zone().i32(0x14c)==1) return;
    const Static st = w.st(kBGSwitch);
    for (st.i32(kSwitchScreen) = 0; st.i32(kSwitchScreen)<4; st.i32(kSwitchScreen) += 1) {
        const int screen = st.i32(kSwitchScreen);
        if (w.entity(0x3c+screen).u16(0x3e)==0) return;
        const auto far = [&](int axis) {
            const std::int32_t d = (axis!=0 ? w.screen_middle(screen) : w.screen_centre(screen))-e.i16(0xa+4*axis)+w.screen_place(screen, axis);
            return (d<0 ? -d : d)>=e.i16(kSwitchSize+2+4*axis);
        };
        const int shows = e.u8(kSwitchShows);
        if (far(0)||far(1)||shows>=8) continue;
        st.i32(kSwitchNow+4*screen) = shows;
        if (st.i32(kSwitchLast+4*screen)==shows) continue;
        st.i32(kSwitchLast+4*screen) = shows;
        show_layers(next_state(st, kSwitchCallbacks+0x10*shows), w);
    }
}

}  // namespace s3k_icz
