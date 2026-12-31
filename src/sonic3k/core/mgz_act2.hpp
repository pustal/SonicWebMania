// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hcz_transition.hpp"
#include "mgz_setup.hpp"

namespace s3k_mgz {

constexpr std::uint64_t kTriggerCollapse = 0x173520, kTriggerBounds = 0x173700, kTriggerGround = 0x174340, kTriggerBack = 0x1747a0,
                        kTriggerRise = 0x173800, kTriggerNoBounds = 0x173a10, kTriggerRun = 0x174130, kTriggerOut = 0x173fc0;
constexpr std::uint64_t kEndInAir = 0x1721d0, kEndOnGround = 0x172230, kPlayerGoes = 0x1ea160;
constexpr int kTrigSize = 0x60, kTrigKind = 0x68, kTrigLimit = 0x70, kTrigParameter = 0xa4, kTrigPlayer = 0x108, kTrigTouched = 0x110;
constexpr int kTrigDone = 0x63;
constexpr int kMarkOff = 0xb0, kMarkUsed = 0x198, kMarkParameter = 0x1a0;
constexpr int kModOn = 0xd0, kModTime = 0xd4, kModCount = 0xd8;

template <class W> inline Ent touched(W& w) { return entity_at(w.st(kGenericTrigger).u64(kTrigTouched)); }
template <class W, class F> inline void each_bound(W& w, F f) {
    for (int i = 0, n = w.player_count(); i<n; ++i) f(4*i);
}

/** the FXTileModifier nearest to @p e, of the active ones. */
template <class W> inline Ent nearest_modifier(Ent e, W& w) {
    Ent found;
    std::int32_t best = 0x7fffffff;
    w.each(kFXTileModifier, false, [&](Ent m) {
        auto apart = [&](int off) {
            const std::int32_t d = static_cast<std::int32_t>(m.u32(off)-e.u32(off));
            return d>=0 ? d : static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(d));
        };
        const std::int32_t d = static_cast<std::int32_t>(static_cast<std::uint32_t>(apart(8))+static_cast<std::uint32_t>(apart(0xc)));
        if (d>=best) return;
        best = d;
        found = m;
    });
    return found;
}

/** 4: the nearest stretch of the map breaks away, with a quake as long; the bounds before it are gone. */
template <class W> inline void trigger_collapse(W& w) {
    const Ent t = touched(w);
    if (const Ent m = nearest_modifier(t, w)) {
        m.i32(kModOn) = 1;
        w.st(kMGZSetup).i16(kSetupQuake) = static_cast<std::int16_t>(m.i16(kModTime)*m.i16(kModCount));
    }
    if (t.i32(kTrigParameter)!=0) return;
    bool first = true;
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(kMarkUsed)==0) return;
        if (first) {   // what this one found comes back
            const auto zone = w.zone();
            each_bound(w, [&](int i) {
                constexpr int pairs[][2] = {{0x170, 0xc4}, {0x180, 0xd4}, {0x150, 0xe4}, {0x160, 0xf4}, {0x200, 0x104},
                                            {0x210, 0x114}, {0x1e0, 0x124}, {0x1f0, 0x134}, {0x1d0, 0xb4}};
                for (const auto& p : pairs) zone.i32(p[0]+i) = m.i32(p[1]+i);
            });
        }
        first = false;
        w.reset(m);
    });
}

/** 5: the markers of the trigger's parameter (0: all) come on. */
template <class W> inline void trigger_bounds(W& w) {
    const std::int32_t parameter = touched(w).i32(kTrigParameter);
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(kMarkOff)!=0&&(parameter==0||m.i32(kMarkParameter)==parameter)) m.i32(kMarkOff) = 0;
    });
    if (parameter==7) each_bound(w, [&](int i) { w.zone().i32(0x200+i) = 1; });
}

/** 9: they go off, unless ground rises with some. */
template <class W> inline void trigger_no_bounds(W& w) {
    const std::int32_t parameter = touched(w).i32(kTrigParameter);
    const Static st = w.st(kMGZSetup);
    const auto zone = w.zone();
    bool stays = false;
    w.each(kBoundsMarker, true, [&](Ent m) {
        stays = parameter!=0&&st.u16(kSetupPhase)!=0&&st.u16(kSetupMarkers)!=0;
        if (stays) return false;
        if (m.i32(kMarkOff)==0&&(parameter==0||m.i32(kMarkParameter)==parameter)) {
            m.i32(kMarkOff) = 1;
            if (m.i32(kMarkUsed)!=0) {
                each_bound(w, [&](int i) {
                    m.i32(0x178+i) = 0;
                    zone.i32(0x180+i) = m.i32(0xd4+i);
                    zone.i32(0x170+i) = m.i32(0xc4+i);
                });
            }
        }
        return true;
    });
    if (stays||parameter!=7) return;
    each_bound(w, [&](int i) {
        for (const int off : {0x200, 0x1e0, 0x150}) zone.i32(off+i) = 0;
    });
}

/** 6: ground and background for who comes back: 1 the ground is up, 2 it is still down, else there is none yet. */
template <class W> inline void trigger_ground(W& w) {
    const Static st = w.st(kMGZSetup);
    const Ent t = touched(w);
    const auto zone = w.zone();
    const int back = st.u16(kSetupBack), move = zone.u16(0x246), low = st.u16(kSetupLow);
    const std::int32_t parameter = t.i32(kTrigParameter);
    if (parameter==1) {
        if (st.u16(kSetupPhase)==kPhaseCollapse) return;
        w.layer(back, kLayerParallax) = 0x100;
        w.layer(move, kLayerPlace) = w.scene(kKeptEnd);
        w.layer_group(move, st.u8(kSetupMoveGroup));
        w.layer(low, kLayerPlace) = w.scene(kKeptEnd);
        w.layer_group(low, st.u8(kSetupLowGroup));
        w.layer(back, kLayerPlace) = w.scene(kKeptBack);
        w.each(kPlayer, false, [&](Ent p) {
            p.u8(0x58) |= zone.u8(0x254);
            p.i32(0x26c) = w.layer_line(move, 0);
            p.i32(0x270) = w.layer(move, kLayerPlace);
        });
        return;
    }
    if (parameter==2) {
        w.layer(back, kLayerParallax) = 0x100;
        w.layer(back, kLayerPlace) = static_cast<std::int32_t>(t.u32(0xc)+t.u32(kTrigSize+4));
        w.layer(move, kLayerPlace) = 0;
        w.layer(low, kLayerPlace) = 0;
    } else {
        w.layer(back, kLayerParallax) = w.scene(kKeptParallax);
        w.layer(move, kLayerPlace) = 0;
        w.layer(back, kLayerPlace) = 0;
    }
    w.layer_group(low, kGroupHidden);
    w.layer_group(move, kGroupHidden);
    w.each(kPlayer, false, [&](Ent p) {
        if (parameter==2) p.u8(0x58) &= ~zone.u8(0x254);
        p.u64(0x26c) = 0;
    });
}

template <class W> inline void rumble(W& w) { w.play_loop(w.st(kMGZSetup).u16(kSetupRumble), w.st(kMGZSetup).i32(kSetupLoop)); }

/** 7: the background is put where it belongs to the ground that will rise. */
template <class W> inline void trigger_back(W& w) {
    const Static st = w.st(kMGZSetup);
    const Ent t = touched(w);
    const int back = st.u16(kSetupBack), low = st.u16(kSetupLow), move = w.zone().u16(0x246);
    const Ref<std::int16_t> pixels{w.layer(back, kLayerPlace).p+2};
    if (w.scene(kSceneMode34f8)!=0) {
        pixels = t.i16(kTrigParameter);
        return;
    }
    w.layer_group(low, st.u8(kSetupLowGroup));
    w.layer_group(move, st.u8(kSetupMoveGroup));
    if (st.u16(kSetupPhase)==0) rumble(w);
    if (w.layer(back, kLayerParallax)==w.scene(kKeptParallax)) {
        const std::int32_t parameter = t.i32(kTrigParameter);
        w.each(kGenericTrigger, true, [&](Ent o) {   // the one that has the ground set off
            if (o.u8(kTrigKind)!=8||o==t||o.i32(kTrigLimit)!=parameter) return true;
            pixels += 0x40-(static_cast<std::int64_t>(parameter)<<6);
            pixels += o.i16(kTrigSize+6);
            return false;
        });
        w.layer(back, kLayerParallax) = 0x100;
    }
    t.i32(kTrigLimit) = kTrigDone;
    if (st.u16(kSetupPhase)!=9) st.u16(kSetupPhase) = 9;
}

/** 8: the ground sets off, slowly; or, on its way, goes faster. */
template <class W> inline void trigger_rise(W& w) {
    const Static st = w.st(kMGZSetup);
    const Ent t = touched(w);
    if (t.i32(kTrigLimit)!=1||st.u16(kSetupPhase)!=9) return;
    const std::int32_t parameter = t.i32(kTrigParameter);
    if (parameter==7) {
        each_bound(w, [&](int i) {
            w.zone().i32(0x1e0+i) = 1;
            w.zone().i32(0x150+i) = static_cast<std::int32_t>(w.screen(0));
        });
    }
    if (!w.sfx_playing(st.u16(kSetupRumble))) rumble(w);
    if (st.i32(kSetupSpeed)==0) {
        st.i32(kSetupSpeed) = -0x4aaa;
        w.scene(kKeptEnd) = static_cast<std::int32_t>(static_cast<std::uint32_t>(t.u16(kTrigSize+6))<<16);
    } else {
        st.i32(kSetupSpeed) = -0x14000;
    }
    st.i16(kSetupMarkers) = static_cast<std::int16_t>(parameter);
    w.reset(t);
}

/** 10: Knuckles, once the boss is gone: the bounds end before the way out, he runs, and jumps where he pushes. */
template <class W> inline void trigger_run(W& w) {
    const Ent t = touched(w);
    const auto zone = w.zone();
    const std::int32_t parameter = t.i32(kTrigParameter), limit = t.i32(kTrigLimit);
    if (limit==1) {
        if (parameter==0) {
            const Ent p = w.entity(w.st(kGenericTrigger).u16(kTrigPlayer));
            s3k_transition::park(p);
            p.u64(0x18) = 0;
            p.u8(0x56) = 0;
            p.i32(0x2b4) = 1;
            each_bound(w, [&](int i) { zone.i32(0x1f0+i) = 0; });
        }
    } else if (limit>0x5a) {
        if (parameter==0) {
            w.each(kPlayer, true, [&](Ent p) {
                p.i32(0x2c4) = 0;
                if (p.i32(0x20c)!=0) return;
                const bool pushes = p.u16(0x144)==0x15;
                if (p.i32(0x1e0)==0&&p.i32(0x50)==1) {
                    p.u64(0x2b8) = 0;
                    return;
                }
                if (pushes) p.i32(0x2bc) = 1;
                p.i32(0x2b8) = pushes;
            });
        }
    } else {
        if (parameter!=1) return;
        each_bound(w, [&](int i) {
            zone.i32(0x1a0+i) = static_cast<std::int32_t>(t.u32(kTrigSize)+t.u32(8));
            zone.i32(0x1f0+i) = 1;
        });
        return;
    }
    t.i32(kTrigLimit) = kTrigDone;
}

/** 11: out of the act. */
template <class W> inline void trigger_out(W& w) {
    const Ent t = touched(w);
    const auto zone = w.zone();
    if (t.i32(kTrigLimit)==1) {
        w.fade_out(10, 0);
        if (w.scene(kSceneMode34f8)==0) w.music_fade(kMusicSpeed);
    } else {
        each_bound(w, [&](int i) {
            zone.i32(0x1a0+i) = static_cast<std::int32_t>(static_cast<std::uint32_t>(w.layer_width(zone.u16(0x244)))*3<<20);
            zone.i32(0x1f0+i) = 0;
        });
    }
    t.i32(kTrigLimit) = kTrigDone;
}

template <class W> inline bool run_trigger(std::uint64_t callback, W& w) {
    switch (callback) {
        case kTriggerCollapse: trigger_collapse(w); return true;
        case kTriggerBounds: trigger_bounds(w); return true;
        case kTriggerGround: trigger_ground(w); return true;
        case kTriggerBack: trigger_back(w); return true;
        case kTriggerRise: trigger_rise(w); return true;
        case kTriggerNoBounds: trigger_no_bounds(w); return true;
        case kTriggerRun: trigger_run(w); return true;
        case kTriggerOut: trigger_out(w); return true;
        default: return false;
    }
}

/** the background's colours begin; where they end, the act does (mgz_setup.hpp). */
template <class W> inline void end_in_air(W& w) {
    if (w.scene(kSceneMode34f8)==0) w.music_play(0, true);
    const Static st = w.st(kMGZSetup);
    st.u8(kSetupColour) = 0;
    st.u16(kSetupColourTimer) = 1;
    setup_palette(0, w);
}

/** the way out to the right is open. */
template <class W> inline void end_on_ground(W& w) {
    if (w.scene(kSceneMode34f8)==0) w.music_play(0, true);
    w.each(kGenericTrigger, true, [&](Ent t) {
        if (t.u8(kTrigKind)==10||t.u8(kTrigKind)==11) t.i32(kTrigLimit) = 1;
    });
    int i = 0;
    w.each(kPlayer, false, [&](Ent p) {
        set_state(p, 0xf0, kPlayerGoes);
        w.zone().i32(0x1a0+i) = static_cast<std::int32_t>(static_cast<std::uint32_t>(w.layer_width(w.zone().u16(0x244)))<<20);
        i += 4;
    });
    w.each(kBoundsMarker, false, [&](Ent m) { w.open_lock(m, 1); });
}

}  // namespace s3k_mgz
