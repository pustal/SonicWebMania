// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <utility>

#include "raw_entity.hpp"

namespace s3k_mgz {

using namespace s3k_raw;

constexpr int kWrapX = 0x60, kWrapHeight = 0x68, kWrapPhase = 0x6c, kWrapSide = 0x6e, kWrapBounds = 0x70, kWrapWay = 0x74, kWrapBuffer = 0x78,
              kWrapOff = 0x7c, kWrapType = 0x80, kWrapState = 0x88;
constexpr int kWrapFirst = 0x28, kWrapShifted = 0x38, kWrapUp = 0x40, kWrapDown = 0x50;
constexpr std::uint64_t kStateWrap = 0x1b1bf0, kKomasUp = 0x172740, kKomasDown = 0x172680;
constexpr std::uint64_t kNoShiftState = 0x15fa20, kHyudoroStays = 0x27ec80, kIceBlockAlways = 0x223380;
constexpr int kEntityCount = 0x940;

constexpr int kSetupRumble = 4, kSetupImpact = 6, kSetupLoop = 8, kSetupStarted = 0xc, kSetupBack = 0x1a, kSetupLow = 0x1c;
constexpr int kSetupPhase = 0x10, kSetupQuake = 0x12, kSetupSpeed = 0x14, kSetupMarkers = 0x18, kSetupLowGroup = 0x1e, kSetupMoveGroup = 0x1f;
constexpr int kSetupColour = 0x20, kSetupColourTimer = 0x22, kSetupLengths = 0x24;
constexpr int kPhaseCollapse = 0x45, kPhaseFlight = 0x60, kGroupHidden = 0x10;
constexpr int kLayerParallax = 0x14, kLayerSpeed = 0x18, kLayerPlace = 0x1c;   // a layer's own
// The numbers kept for a restart: the ground's end (its high word is where the ground is to stop), twice, the background's
// with it, and the parallax the background had.
constexpr SceneField kKeptEnd = static_cast<SceneField>(kSceneKept+1), kKeptEndCopy = static_cast<SceneField>(kSceneKept+2),
                     kKeptBack = static_cast<SceneField>(kSceneKept+3), kKeptParallax = static_cast<SceneField>(kSceneKept+4);
constexpr int kSetupTriggers = 8;   // GenericTrigger's callbacks
constexpr std::uint64_t kTriggerFall = 0x1740d0, kTriggerMusic = 0x1749f0;
constexpr std::uint64_t kSetupCallbacks[] = {kTriggerFall, 0x173990, 0x173c20, kTriggerMusic, 0x173520, 0x173700, 0x174340,
                                             0x1747a0, 0x173800, 0x173a10, 0x174130, 0x173fc0, 0x173d90};
constexpr std::uint64_t kMusicFaster = 0x172530, kMusicSlower = 0x1723e0;   // the Music's (music.hpp)
constexpr int kFallAnimation = 0x35;
constexpr float kMusicSpeed = 0.0175f;

// ---------------------------------------------------------------------------------------------------------------------
// ScreenWrap

inline void wrap_static_load(Static st) {
    std::memset(st.p, 0, 0x88);
    st.u16(4) = 0xffff;
}

template <class W> inline void wrap_stage_load(W& w) {
    const Static st = w.st(kScreenWrap);
    st.u16(4) = w.sprites_of("Editor/EditorIcons.bin");
    st.u64(kWrapFirst) = 0;
    st.u64(0x30) = 0;
    st.i32(kWrapShifted) = 0;
}

template <class W> inline void wrap_create(Ent e, W& w) {
    if (!w.in_game()) return;
    const int layer = w.layer_called("FG High");
    e.u8(0x54) = e.i32(kWrapOff)!=0 ? 0 : 2;
    e.u8(0x5d) = 0;
    e.u64(kWrapPhase) = 0;
    e.i32(kWrapHeight) = static_cast<std::int32_t>(static_cast<std::uint32_t>(w.layer_height(layer))<<20);
    e.i32(kWrapWay) = e.i32(kWrapHeight);
    e.i32(kWrapWay) -= e.i32(kWrapBuffer);
    set_state(e, kWrapState, kStateWrap);
    const Static st = w.st(kScreenWrap);
    if (st.u64(kWrapFirst)==0) st.u64(kWrapFirst) = e.address();
}

/** what lies in the buffer on one side goes to the other. */
template <class W> inline void wrap_shift(Ent e, bool up, bool all, W& w) {
    w.st(kScreenWrap).i32(kWrapShifted) = 2;
    const std::int64_t by = up ? -static_cast<std::int64_t>(e.i32(kWrapWay)) : static_cast<std::int64_t>(e.i32(kWrapWay));
    const std::int32_t margin = all&&w.entity(0).u64(0xf0)!=kNoShiftState ? w.screen(0x14)/2*0x10000 : 0;
    const std::int32_t bottom = static_cast<std::int32_t>(static_cast<std::uint32_t>(w.layer_height(w.zone().u16(0x244)))<<20)+margin;
    for (int slot = 1; slot<kEntityCount; ++slot) {
        const Ent o = w.entity(slot);
        const std::int32_t y = o.i32(0xc);
        bool moves = up ? y>=e.i32(kWrapWay)-margin&&y<=bottom : y<=e.i32(kWrapBuffer)+margin&&y>=-margin;
        if (w.is(o, kSuperSparkle)||w.is(o, kSuperFlicky)||w.is(o, kImageTrail)||w.is(o, kBoundsMarker)||w.is(o, kCamera)) moves = false;
        if (w.is(o, kHyudoro)&&o.u64(0x60)!=kHyudoroStays) moves = false;
        const bool ice = w.is(o, kIceBlock);
        if (ice&&o.u64(0x60)==kIceBlockAlways) moves = true;
        if (!moves) continue;
        bool centre = w.is(o, kPlatformClass);
        if (ice) {
            centre = o.i32(0xb8)==0||e.i16(kWrapPhase)==1;
            moves = o.i32(0xb8)==0;
        }
        if (centre||w.is(o, kPushSwitch)) {
            o.i32(0xac) += by;
            o.i32(0xa4) += by;
        }
        if (moves) o.i32(0xc) += by;
    }
}

template <class W> inline void komas(bool up, W& w) {
    const Static st = w.st(kScreenWrap);
    if (st.u64(kWrapFirst)==0) return;
    const Ent wrap = entity_at(st.u64(kWrapFirst));
    const std::int32_t way = wrap.i32(kWrapWay), buffer = wrap.i32(kWrapBuffer);
    w.each(kKoma, true, [&](Ent k) {
        if (up ? k.i32(0x9c)>=way-buffer/2 : k.i32(0x9c)<=buffer+buffer/2) k.i32(0x9c) += up ? -static_cast<std::int64_t>(way) : way;
    });
}
template <class W> inline void wrap_callback(int off, W& w) {
    const std::uint64_t callback = next_state(w.st(kScreenWrap), off);
    if (callback==kKomasUp||callback==kKomasDown) komas(callback==kKomasUp, w);
    else if (callback!=0) w.run_wrap(callback);
}

/** The player, his camera and the screen, and what flies after him. */
template <class W> inline void wrap_leader(Ent e, Ent p, Ent camera, int sign, W& w) {
    p.i32(0xc) += sign*static_cast<std::int64_t>(e.i32(kWrapWay));
    camera.i32(0xc) += sign*static_cast<std::int64_t>(e.i32(kWrapWay));
    w.screen(4) += sign*e.i16(kWrapWay+2);
}
template <class W> inline void wrap_followers(std::int64_t by, W& w) {
    for (const Cls c : {kSuperSparkle, kSuperFlicky})
        w.each(c, true, [&](Ent o) { o.i32(0xc) += by; });
    w.each(kImageTrail, true, [&](Ent o) {
        for (const int off : {0xc, 0x208, 0x20c, 0xa8, 0xa0, 0x98, 0x90, 0x88, 0x80, 0x78}) o.i32(off) += by;
    });
}

/** The Zone's bounds per player, twice the stage: he never meets them. */
template <class W> inline void wrap_bounds(Ent e, W& w) {
    int at = 0;
    w.each(kPlayer, true, [&](Ent) {
        const auto zone = w.zone();
        const std::int64_t height = e.i32(kWrapHeight), pixels = e.i16(kWrapHeight+2);
        for (const auto& f : {std::pair<int, std::int64_t>{0x1d0, 2*height}, {0x180, 2*pixels}, {0x1c0, 2*height}, {0x210, 0},
                              {0x170, -2*pixels}, {0x1b0, -2*height}, {0x200, 0}}) {
            zone.i32(f.first+at) = 0;
            zone.i32(f.first+at) += f.second;
        }
        at += 4;
    });
    e.i32(kWrapBounds) = 1;
}

template <class W> inline void wrap_state(Ent e, W& w) {
    if (e.i32(kWrapBounds)==0) wrap_bounds(e, w);
    const Ent p = w.entity(0);
    if (p.u64(0x130)==0) return;
    const Ent camera = entity_at(p.u64(0x130));
    e.i32(kWrapX) = static_cast<std::int32_t>(p.i32(8));
    const std::int32_t y = p.i32(0xc), way = e.i32(kWrapWay), buffer = e.i32(kWrapBuffer), half = buffer/2;
    const int side = e.i16(kWrapSide);
    auto phase = [&](int number, int to) {
        e.i16(kWrapPhase) = static_cast<std::int16_t>(number);
        e.i16(kWrapSide) = static_cast<std::int16_t>(to);
    };
    switch (e.i16(kWrapPhase)) {
        case 0:   // half a buffer ahead: he comes to where the other side is
            if (side!=0) break;
            if (y>=way-half) {
                wrap_shift(e, false, true, w);
                phase(1, 1);
            } else if (y<=buffer+half) {
                wrap_shift(e, true, true, w);
                phase(1, 2);
            }
            break;
        case 1:
            if (side==1) {
                if (y>=way+half) {
                    wrap_leader(e, p, camera, -1, w);
                    wrap_shift(e, true, true, w);
                    wrap_callback(kWrapUp, w);
                    wrap_followers(-static_cast<std::int64_t>(way), w);
                    e.i16(kWrapPhase) = 2;
                } else if (y<=way-half) {
                    wrap_shift(e, true, false, w);
                    phase(0, 0);
                }
            } else if (side==2) {
                if (y<=buffer-half) {
                    wrap_leader(e, p, camera, 1, w);
                    wrap_followers(way, w);
                    wrap_shift(e, false, true, w);
                    wrap_callback(kWrapDown, w);
                    e.i16(kWrapPhase) = 2;
                } else if (y>buffer+half) {
                    wrap_shift(e, false, false, w);
                    phase(0, 0);
                }
            }
            break;
        case 2:   // round: until he is well away from the seam, or back at it
            if (side==1) {
                if (y>=buffer+half) phase(0, 0);
                else if (y<=buffer-half) phase(1, 1);
            } else if (side==2) {
                if (y<=way-half) phase(0, 0);
                else if (y>=way+half) phase(1, 2);
            }
            break;
        default: break;
    }
}

template <class W> inline void wrap_late_update(Ent e, W& w) {
    if (e.u8(0x54)==0||e.u8(kWrapType)!=0) return;
    if (next_state(e, kWrapState)==kStateWrap) wrap_state(e, w);
}

template <class W> inline void wrap_static_update(W& w) {
    const Static st = w.st(kScreenWrap);
    if (st.i32(kWrapShifted)!=0) st.i32(kWrapShifted) -= 1;
}

// ---------------------------------------------------------------------------------------------------------------------
// S3K_MGZSetup

inline void setup_static_load(Static st) {
    std::memset(st.p, 0, 0x34);
    st.i32(4) = -1;
    constexpr std::uint8_t lengths[16] = {12, 12, 12, 12, 12, 12, 12, 12, 12, 0x66, 6, 6, 6, 6, 6, 6};
    std::memcpy(st.at(0x24), lengths, sizeof(lengths));
}

/** the background's sixteen colours of step @p n, and those of the next one to fade to. */
template <class W> inline void setup_palette(int n, W& w) {
    const int row = (n<<4)&0xff;
    for (int i = 0; i<16; ++i) {
        w.palette(3, 0xb0+i, w.palette_entry(3, (row+i)&0xff));
        w.palette(2, 0xb0+i, w.palette_entry(3, (row+i+16)&0xff));
    }
}

template <class W> inline void setup_stage_load(W& w) {
    const Static animals = w.st(kAnimals), st = w.st(kMGZSetup);
    animals.i32(8) = 5;
    animals.i32(0xc) = 0;
    w.zone().u8(0x240) |= w.zone().u8(0x254);
    st.u8(2) = 1;
    st.i32(kSetupStarted) = 0;
    st.u16(0x10) = 0;
    st.i32(0x14) = 0;
    st.u16(kSetupLow) = static_cast<std::uint16_t>(w.layer_called("Move Low"));
    st.u16(kSetupBack) = static_cast<std::uint16_t>(w.layer_called("BG Front"));
    st.u8(0x20) = 0;
    st.u16(0x22) = 0;
    setup_palette(0, w);
    st.u16(kSetupMarkers) = 0;
    if (w.zone().i32(4)>=1) {
        const int low = st.u16(kSetupLow), move = w.zone().u16(0x246);
        w.scene(kSceneKept) = static_cast<std::int32_t>(w.layer(st.u16(kSetupBack), kLayerParallax));
        st.u8(kSetupLowGroup) = static_cast<std::uint8_t>(w.layer_group(low));
        st.u8(kSetupMoveGroup) = static_cast<std::uint8_t>(w.layer_group(move));
        w.layer_group(low, kGroupHidden);
        w.layer_group(move, kGroupHidden);
    }
    int at = kSetupTriggers;
    for (const std::uint64_t callback : kSetupCallbacks) {
        set_state(w.st(kGenericTrigger), at, callback);
        at += 0x10;
    }
    if (w.has(kScreenWrap)) {
        set_state(w.st(kScreenWrap), kWrapUp, kKomasUp);
        set_state(w.st(kScreenWrap), kWrapDown, kKomasDown);
    }
    st.u16(kSetupRumble) = w.sfx("Stage/Rumble.wav");
    st.u16(kSetupImpact) = w.sfx("Stage/Impact4.wav");
    st.i32(kSetupLoop) = 0x352b;
    w.stop(st.u16(kSetupRumble));
    w.music_speed(kMusicFaster, kMusicSlower);
}

template <class W> inline void setup_first_frame(W& w) {
    const Static st = w.st(kMGZSetup);
    const int back = st.u16(kSetupBack);
    if (w.star_post()==0) {
        for (int i = 0; i<kSceneKeptEnd-kSceneKept; ++i) w.scene(static_cast<SceneField>(kSceneKept+i)) = 0;
        w.scene(kKeptParallax) = static_cast<std::int32_t>(w.layer(back, kLayerParallax));
    }
    w.each(kSpikes, true, [&](Ent s) { s.u8(0x57) += 1; });
    if (w.zone().i32(4)>=1) {
        if (w.scene(kSceneCard)!=0&&w.act_stored()) {
            std::int32_t x = 0, y = 0x5000000;
            w.each(kActClear, true, [&](Ent a) {
                if (a.u8(0x190)!=1) return;
                x = a.i32(8);
                y = a.i32(0xc);
            });
            w.restore_act(x, y, 1);
        }
        for (int i = 0; i<w.layer_lines(back); ++i) w.layer_x(back, i) += 0x180;
    }
    st.i32(kSetupStarted) = 1;
}

/** The quakes, and the clouds that pass ever faster as the players fly. */
template <class W> inline void setup_quakes(W& w) {
    const Static st = w.st(kMGZSetup);
    if (st.i16(kSetupQuake)>0) {
        st.i16(kSetupQuake) -= 1;
        if (st.i16(kSetupQuake)==0&&st.i16(kSetupPhase)<=1) {
            if (w.sfx_playing(st.u16(kSetupRumble))) w.play(st.u16(kSetupRumble));   // not looped any more
            st.u16(kSetupPhase) = 0;
        }
    }
    const int phase = st.u16(kSetupPhase);
    if (phase>=1&&phase<kPhaseFlight) {
        if (w.zone().i32(0x14c)%6==0) w.shake(0, 0, 2, 1, 1);
    } else if (phase==kPhaseFlight&&w.scene_state()!=3) {
        const int back = st.u16(kSetupBack);
        for (int i = 0; i<w.layer_lines(back); ++i) {
            w.layer_speed(back, i) = 0;
            w.layer_line(back, i) += static_cast<std::int64_t>(w.layer_parallax(back, i))*st.i32(kSetupSpeed) >> 16;
        }
        st.i32(kSetupSpeed) += 0x40000;
        if (st.i16(kSetupSpeed+2)>0x400) st.i32(kSetupSpeed) = 0x4000000;
    }
}

/** Act 2's ground: it rises, with the markers and the background, until it is where it is to be; the players' collision
 * goes with it. */
template <class W> inline void setup_ground(W& w) {
    const Static st = w.st(kMGZSetup);
    const auto zone = w.zone();
    const int move = zone.u16(0x246), back = st.u16(kSetupBack);
    if (w.layer_group(move)==kGroupHidden) return;
    if (st.i32(kSetupSpeed)!=0) {
        const std::int32_t by = static_cast<std::int32_t>(0u-st.u32(kSetupSpeed));
        w.layer(move, kLayerSpeed) = by;
        w.layer(back, kLayerPlace) += by;
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(0x1a0)==st.i16(kSetupMarkers)) m.i32(0xc) -= by;
        });
        if (w.layer(move, kLayerPlace)>>16>w.scene(kKeptEnd)>>16) {
            st.u16(kSetupPhase) = 0;
            st.i32(kSetupSpeed) = 0;
            w.stop(st.u16(kSetupRumble));
            w.play(st.u16(kSetupImpact));
            w.shake(0, 0, 8, 1, 1);
            w.layer(move, kLayerPlace) = w.scene(kKeptEnd);
            w.scene(kKeptEndCopy) = w.layer(move, kLayerPlace);
            w.layer(back, kLayerPlace) += by;
            w.scene(kKeptBack) = w.layer(back, kLayerPlace);
            w.layer(move, kLayerSpeed) = 0;
        }
        w.layer(st.u16(kSetupLow), kLayerPlace) = w.layer(move, kLayerPlace);
    }
    w.each(kPlayer, false, [&](Ent p) {
        p.u8(0x58) |= zone.u8(0x254);
        p.i32(0x26c) = w.layer_line(move, 0);
        p.i32(0x270) = w.layer(move, kLayerPlace);
    });
}

/** The background's colours at the act's end: one step after the other; with the one before the last the picture fades. */
template <class W> inline void setup_colours(W& w) {
    const Static st = w.st(kMGZSetup);
    const int timer = st.i16(kSetupColourTimer);
    if (timer<=0) return;
    if (timer%st.i8(kSetupLengths+st.u8(kSetupColour))==0) {
        st.u8(kSetupColour) += 1;
        int step = st.u8(kSetupColour);
        if (step==14) {
            w.fade_out(10, 0);
            if (w.scene(kSceneMode34f8)==0) w.music_fade(kMusicSpeed);
        }
        if (step>14) {
            st.u8(kSetupColour) = 15;
            step = 14;
        }
        setup_palette(step, w);
    }
    const int step = st.u8(kSetupColour);
    if (step<=15) {
        const int length = st.i8(kSetupLengths+step);
        w.palette_fade(0, 3, 2, step==15 ? 0x100 : timer%length*(0x100/length), 0xb0, 0xc0);
    }
    st.i16(kSetupColourTimer) += 1;
}

template <class W> inline void setup_static_update(W& w) {
    const Static st = w.st(kMGZSetup);
    if (st.i32(kSetupStarted)==0) setup_first_frame(w);
    setup_quakes(w);
    if (w.scene_state()==3) {   // frozen
        if (w.sfx_playing(st.u16(kSetupRumble))) w.stop(st.u16(kSetupRumble));
        return;
    }
    if (w.zone().i32(4)>=1) setup_ground(w);
    setup_colours(w);
}

/** Callback 0: whoever touches it falls (the act's start). */
template <class W> inline void trigger_fall(W& w) {
    const Ent p = w.entity(w.st(kGenericTrigger).u16(0x108));
    w.anim(p, 0x138, p.u16(0x190), kFallAnimation, false, 0);
}
/** Callback 3: the boss' music. */
template <class W> inline void trigger_music(W& w) {
    if (w.scene(kSceneMode34f8)==0) w.music_transition(w.zone().i32(4)==0 ? 3 : 4, kMusicSpeed);
}

}  // namespace s3k_mgz
