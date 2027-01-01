// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <algorithm>

#include "cnz_tubes.hpp"

namespace s3k_lbz {

using namespace s3k_raw;

constexpr std::uint64_t kPipeTube = 0x1ec560, kPipeAir = 0x1e63a0, kPipeDrop = 0x1e8fc0, kPipeGround = 0x1ea160, kPipeNoGravity = 0x1e31d0;

inline std::int32_t pixels_on(std::int32_t at, int by) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int16_t>(at >> 16)+by) << 16); }
inline std::int32_t less_a_quarter(std::int32_t v) { return v-(v >> 2); }
template <class W> inline void shown_big(Ent e, int active, W&) {
    e.u8(0x54) = static_cast<std::uint8_t>(active);
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
}

// -------------------------------------------------------------------------------------------------------- BreakablePipe
constexpr int kPipeSpout = 0x90, kPipeSprite = 0x70, kPipeParts = 12, kPipePieces = 16;
constexpr int kPipeFrames = 4, kPipeSfx = 6, kPipeShown = 8, kPipeFrom = 0x14, kPipeLeft = 0x2c, kPipeRight = 0xac;   // the static's
constexpr Box kPipeBox{-13, -32, 13, 32};

inline void pipe_static_load(Static st) {
    constexpr std::int8_t shown[12] = {0, 1, 2, 3, 5, 0, 0, 1, 2, 3, 5, 0}, across[6] = {-15, -12, -7, -1, 4, 7};
    constexpr std::int32_t rises[6] = {0x24000, 0x25000, 0x26000, 0x26000, 0x25000, 0x24000};
    std::memset(st.p, 0, 0x12c);
    st.i32(kPipeFrames) = -1;
    for (int i = 0; i<kPipeParts; ++i) {
        st.u8(kPipeShown+i) = static_cast<std::uint8_t>(shown[i]);
        st.u8(kPipeFrom+2*i) = static_cast<std::uint8_t>(across[i%6]);
        st.u8(kPipeFrom+2*i+1) = i<6 ? 0xf0 : 0;
    }
    constexpr std::int32_t left[6] = {-0x38000, -0x30000, -0x28000, -0x20000, -0x18000, -0x10000};
    const auto put = [&](int table, int i, std::int32_t x, std::int32_t y) {
        st.i32(table+8*i) = x;
        st.i32(table+8*i+4) = y;
    };
    for (int i = 0; i<6; ++i) {
        put(kPipeLeft, i, left[i], -rises[i]);
        put(kPipeLeft, i+6, left[i], 0x18000-rises[i]);
        put(kPipeRight, i, -left[5-i], -rises[i]);
        put(kPipeRight, i+6, -left[5-i], 0x18000-rises[i]);
    }
    for (int i = 0; i<4; ++i) {
        put(kPipeLeft, 12+i, i%2==0 ? -0x40000 : -0x10000, i<2 ? -0x2c000 : -0x8000);
        put(kPipeRight, 12+i, i%2==0 ? 0x10000 : 0x40000, i<2 ? -0x2c000 : -0x8000);
    }
}
template <class W> inline void pipe_create(Ent e, W& w) {
    shown_big(e, 2, w);
    e.u8(0x5d) = 1;
    e.u8(0x57) = 1;
    w.anim(e, kPipeSprite, w.st(kBreakablePipe).u16(kPipeFrames), 0, false, 0);
}
/** It bursts away from who stands at @p x, before the draw group @p group, and the water spouts. */
template <class W> inline void pipe_burst(Ent e, std::int32_t x, int group, W& w) {
    const Static st = w.st(kBreakablePipe);
    const int speeds = x>e.i32(8) ? kPipeLeft : kPipeRight;
    for (int i = 0; i<kPipePieces; ++i) {
        const bool part = i<kPipeParts;
        const Ent d = part ? w.create(kDebris, 2, pixels_on(e.i32(8), static_cast<std::int8_t>(st.u8(kPipeFrom+2*i))),
                                      pixels_on(e.i32(0xc), static_cast<std::int8_t>(st.u8(kPipeFrom+2*i+1))))
                           : w.create(kDebris, 2, e.i32(8), e.i32(0xc));
        d.i32(0x18) = static_cast<std::int32_t>(st.i32(speeds+8*i));
        d.i32(0x1c) = static_cast<std::int32_t>(st.i32(speeds+8*i+4));
        w.anim(d, 0x70, st.u16(kPipeFrames), part ? 1 : 2, true, part ? st.u8(kPipeShown+i) : i-kPipeParts);
        d.i32(0xf4) = 0x1c00;
        d.i32(0xfc) = part;
        if (d.u8(0x57)<=group) d.u8(0x57) = static_cast<std::uint8_t>(group+1);
    }
    w.play(st.u16(kPipeSfx));
    if (e.u16(kPipeSpout)!=0) {
        const Ent spout = w.entity(e.u16(kPipeSpout));
        if (w.is(spout, kWaterSpout)) spout.i32(0x68) = 1;
    }
    w.reset(e);
}
template <class W> inline void pipe_update(Ent e, W& w) {
    const bool struck = w.hammer(e, kPipeBox);
    if (struck) pipe_burst(e, w.hammer_entity().i32(8), w.hammer_owner().u8(0x57), w);
    w.each(kPlayer, false, [&](Ent p) {
        const int character = p.i32(0x1a8), animation = p.u16(0x144);
        const std::int32_t speed = p.i32(0x34);
        bool breaks = p.i32(0x50)==1&&animation==0xf&&(speed<0 ? -speed : speed)>=0x48000;
        if (p.u8(0xe8)==3&&w.entity(static_cast<std::uint16_t>(w.slot(p)+w.shield_slot())).u16(0x94)==2) breaks = true;
        if ((character==1&&p.i32(0x1f4)==2)||character==4) breaks = true;
        const bool swings = character==8&&(animation==0x46||animation==0x47);
        if (!(breaks||swings)||struck||p.i32(0x20c)!=0) {
            switch (w.check(kSolid, p, e, kPipeBox)) {
                case 1: p.i32(0x21c) |= 1; break;
                case 2: p.i32(0x218) |= 1; break;
                case 3: p.i32(0x218) |= 2; break;
                case 4: p.i32(0x21c) |= 2; break;
                default: break;
            }
            return;
        }
        if ((swings ? w.touch_part(p, 2, e, kPipeBox) : w.check(kTouch, p, e, kPipeBox))==0) return;
        pipe_burst(e, p.i32(8), p.u8(0x57), w);
        if (character!=4||(animation!=0x47&&animation!=0x4a)) return;
        p.i32(0x244) = less_a_quarter(p.i32(0x244));
        p.i32(0x18) = less_a_quarter(p.i32(0x18));
        const std::int32_t glide = p.i32(0x18);
        if (animation!=0x47||(glide<0 ? -glide : glide)>0x30000) return;
        w.anim(p, 0x138, p.u16(0x190), 0x48, false, 0);
        set_state(p, 0xf0, kPipeDrop);
    });
}
template <class W> inline void pipe_stage_load(W& w) {
    const Static st = w.st(kBreakablePipe);
    st.u16(kPipeFrames) = w.sprites("BreakablePipe.bin");
}

// ----------------------------------------------------------------------------------------------------------- WaterSpout
constexpr int kSpoutType = 0x60, kSpoutHeight = 0x62, kSpoutTag = 0x64, kSpoutOn = 0x68, kSpoutLower = 0x6c, kSpoutState = 0x70, kSpoutSprite = 0x80,
              kSpoutHome = 0xa0, kSpoutBox = 0xa8, kSpoutTime = 0xb0, kSpoutRest = 0xb2;
constexpr std::uint64_t kSpoutLets = 0x254dc0, kSpoutDraws = 0x255100, kSpoutRaises = 0x255060, kSpoutDrop = 0x2549a0;

inline void spout_static_load(Static st) {
    st.i32(0) = 0;
    st.u16(4) = 0xffff;
}
template <class W> inline void spout_create(Ent e, std::uint8_t type, W& w) {
    if (!w.in_game()) return;
    if (type!=0) e.u8(kSpoutType) = type;
    shown_big(e, 4, w);
    e.u8(0x5d) = 0;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    for (int k : {0, 4}) e.i32(kSpoutHome+k) = static_cast<std::int32_t>(e.i32(8+k));
    constexpr std::uint64_t states[3] = {kSpoutLets, kSpoutDraws, kSpoutRaises};
    if (e.u8(kSpoutType)<3) set_state(e, kSpoutState, states[e.u8(kSpoutType)]);
    w.anim(e, kSpoutSprite, w.st(kWaterSpout).u16(4), 0, true, 0);
    const Box box = w.hitbox(e, kSpoutSprite);
    std::memcpy(e.at(kSpoutBox), &box, sizeof(box));
}
template <class W> inline void spout_draw(Ent e, W& w) {
    w.anim(e, kSpoutSprite, w.st(kWaterSpout).u16(4), 0, true, 0);
    w.draw(e, kSpoutSprite);
}
template <class W> inline void spout_drips(Ent e, W& w) {
    const Ent d = w.create(kDebris, 1, e.i32(8), e.i32(0xc));
    d.i32(0x18) = 0;
    d.i32(0x1c) = 0x10000;
    d.i32(0xc) -= 0x10000;
    d.i32(0x4c) = e.u8(kSpoutType)!=0;
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
    d.u8(0x5d) = 1;
    w.anim(d, 0x70, w.st(kWaterSpout).u16(4), 0, true, 0);
    set_state(d, 0x60, kSpoutDrop);
}
/** a drop, which the ground stops where the spout draws in or raises the water. */
template <class W> inline void spout_drop(Ent d, W& w) {
    d.u8(0x56) = d.u8(0x56)==0;
    for (int k : {0, 4}) d.i32(8+k) += d.i32(0x18+k);
    d.i32(0x1c) += 0x6000;
    d.i32(0x10c) += 1;
    if (d.i32(0x4c)!=0&&d.i32(0x10c)>0x10&&w.tile_collision(d, w.zone().u8(0x240), 0, 0, 0, -0x80000, false)) w.reset(d);
    if (!w.on_screen(d)) w.reset(d);
}
/** Counts on; true for every third frame. */
inline bool spout_third(Ent e) {
    const int time = e.i16(kSpoutTime);
    e.i16(kSpoutTime) = static_cast<std::int16_t>(time+1);
    return time%3==0;
}
template <class W> inline void spout_lets(Ent e, W& w) {
    if (e.i16(kSpoutHeight)<=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        const int rest = kSpoutRest+2*p.u16(0x196);
        if (e.i16(rest)>0) e.i16(rest) -= 1;
        if (p.u64(0xf0)!=kPipeTube) return;
        if (e.i16(rest)==0&&w.check(kTouch, p, e, Box{})!=0) {
            e.i32(kSpoutTag) = static_cast<std::int32_t>(e.i16(kSpoutHeight));
            e.i16(rest) = 8;
            w.play(w.st(kTransportTube).u16(0x18));
            s3k_cnz::tube_shield(p, 0, w);
            if (p.u16(0x196)==0) {
                w.camera_bound();
                if (p.i32(0x314)!=0) {
                    const Ent from = w.entity(p.i32(0x314));
                    p.u8(0x56) = static_cast<std::uint8_t>(from.u8(kSpoutTag));
                    w.reset(from);
                    p.i32(0x314) = 0;
                }
            }
        }
        if (w.check(kTouch, p, e, Box{-4, 0x30, 4, 0x40})==0) return;
        p.i32(0x18) = 0;
        p.i32(0x34) = 0;
        p.i32(0x48) = 1;
        set_state(p, 0x110, kPipeGround);
    });
    if (!spout_third(e)||e.i32(kSpoutTag)<=0) return;
    spout_drips(e, w);
    e.i32(kSpoutTag) -= 1;
}
template <class W> inline void spout_raises(Ent e, W& w) {
    if (e.u16(kSpoutTime)==0) {   // the Water whose slot it names rises
        const Ent water = w.entity(e.u16(kSpoutTag));
        water.i32(0xb4) = 4;
        water.u64(0xac) = 0;
        water.u16(0xae) = static_cast<std::uint16_t>(e.u16(kSpoutHeight));
        water.u16(0xb2) = static_cast<std::uint16_t>(e.u16(kSpoutHeight));
    }
    if (spout_third(e)) spout_drips(e, w);
}
template <class W> inline void spout_draws(Ent e, W& w) {
    if (e.i16(kSpoutTime)>=0xc)
        w.each(kPlayer, false, [&](Ent p) {
            if (p.i32(0x48)==0||p.u64(0xf0)==kPipeTube||w.touch_default(p, e, w.box_at(e.address(kSpoutBox)))==0) return;
            set_state(p, 0x110, 0);
            set_state(p, 0x100, 0);
            p.i32(8) = static_cast<std::int32_t>(e.i32(8));
            p.i32(0x18) = 0;
            p.i32(0x1c) = 0x100000;
            p.i32(0x48) = 0;
            p.u8(0x57) = static_cast<std::uint8_t>(w.layer_group(w.zone().u16(0x244))-1);
            w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
            set_state(p, 0xf0, kPipeTube);
            set_state(p, 0x120, kPipeNoGravity);
            if (e.i32(kSpoutLower)!=0) p.i32(0xc) = pixels_on(e.i32(0xc), e.i32(kSpoutLower));
            s3k_cnz::tube_shield(p, 1, w);
            if (p.u16(0x196)==0) {
                w.camera_close();
                p.i32(0x314) = w.slot(e);
            }
            w.play_as(w.st(kTransportTube).u16(0x16), 1);
        });
    if (spout_third(e)) spout_drips(e, w);
}
template <class W> inline void spout_update(Ent e, W& w) {
    if (e.i32(kSpoutOn)==0) return;
    const std::uint64_t state = next_state(e, kSpoutState);
    if (state==kSpoutLets) spout_lets(e, w);
    else if (state==kSpoutDraws) spout_draws(e, w);
    else if (state==kSpoutRaises) spout_raises(e, w);
}
template <class W> inline void spout_stage_load(W& w) { w.st(kWaterSpout).u16(4) = w.sprites("WaterSpout.bin"); }

// --------------------------------------------------------------------------------------------------------- SpinLauncher
constexpr int kSpinState = 0x60, kSpinOn = 0x70, kSpinThrown = 0x71, kSpinSprite = 0x78, kSpinPower = 0x98;
constexpr std::uint64_t kSpinBegins = 0x232a50, kSpinWorks = 0x232a20;

inline void spin_static_load(Static st) {
    st.u64(0) = 0;
    st.i32(4) = -1;
}
template <class W> inline void spin_create(Ent e, W& w) {
    shown_big(e, 4, w);
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x261));
    e.u8(0x5b) = 1;
    w.anim(e, kSpinSprite, w.st(kSpinLauncher).u16(4), 0, false, 0);
    if (w.in_game()) set_state(e, kSpinState, kSpinBegins);
    else if (e.u8(kSpinPower)==0) e.u8(kSpinPower) = 0xa;
}
/** Its ramp: as high as the player is near its steep end, and behind that a wall. */
template <class W> inline void spin_ramp(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << (p.u16(0x196) & 7);
        const std::int32_t y = p.i32(0xc);
        if ((e.u8(kSpinOn) & bit)!=0) p.i16(0xe) += 1;
        const std::int64_t right = std::int64_t{p.i32(8)}-e.i32(8);
        const int across = std::min(static_cast<std::int32_t>(static_cast<std::uint32_t>(right<0 ? -right : right)) >> 16, 0x1f);
        const bool past = e.u8(0x56)==0 ? right>0 : e.u8(0x56)==1&&right<0;
        const int step = past ? 0x1f : 0x1f-std::max(across, 0);
        const int height = step/2+(step>=28);
        bool on = w.check(kPlatform, p, e, Box{-0x20, static_cast<std::int16_t>(-height), 0, 0})==1;
        if (!on) {
            p.i32(0xc) = y;
            const int apart = p.i16(0xa)-e.i16(0xa);
            on = (apart<0 ? -apart : apart)>0x1c&&w.check(kSolid, p, e, Box{-0x20, 0, 0x20, 0x20})==1;
        }
        if (on) p.u16(0xc) = 0;
        e.u8(kSpinOn) = static_cast<std::uint8_t>(on ? e.u8(kSpinOn) | bit : e.u8(kSpinOn) & ~bit);
    });
}
/** Whoever comes to its foot is thrown up along it, once until he has left. */
template <class W> inline void spin_throw(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << (p.u16(0x196) & 7);
        if (w.check(kTouch, p, e, Box{-12, 0, 18, 8})!=1) {
            e.u8(kSpinThrown) = static_cast<std::uint8_t>(e.u8(kSpinThrown) & ~bit);
            return;
        }
        if (((e.u8(kSpinThrown) | e.u8(kSpinOn)) & bit)!=0) return;
        if (p.i32(0x50)==0 ? p.i32(0x1c)>0 : p.i32(0x34)<0) return;
        e.u8(kSpinThrown) = static_cast<std::uint8_t>(e.u8(kSpinThrown) | bit);
        p.i32(0x1c) = -(e.u8(kSpinPower) << 16);
        p.i32(0x18) = 0;
        p.i32(8) = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(8))+(e.u8(0x56)!=0 ? 0xfff00000u : 0x100000u));
        p.u64(0x2c0) = 0;
        p.u8(0x5a) = 0;
        p.i32(0x34) = 0;
        set_state(p, 0xf0, kPipeAir);
        p.i32(0x50) = 0;
        w.play(w.st(kSpinLauncher).u16(6));
        w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
    });
}
template <class W> inline void spin_update(Ent e, W& w) {
    std::uint64_t state = next_state(e, kSpinState);
    if (state==kSpinBegins) {
        w.anim(e, kSpinSprite, w.st(kSpinLauncher).u16(4), 0, true, 0);
        e.u16(kSpinOn) = 0;
        set_state(e, kSpinState, kSpinWorks);
        state = next_state(e, kSpinState);
    }
    if (state!=kSpinWorks) return;
    spin_ramp(e, w);
    spin_throw(e, w);
}
template <class W> inline void spin_stage_load(W& w) {
    const Static st = w.st(kSpinLauncher);
    st.u16(4) = w.sprites("SpinLauncher.bin");
    st.u16(6) = w.sfx("Stage/GasPop.wav");
}

// ------------------------------------------------------------------------------------------------------------ ScanLaser
constexpr int kScanState = 0x60, kScanSprite = 0x70, kScanTimer = 0x90, kScanEvery = 0x94, kScanLength = 0x98;
constexpr std::uint64_t kScanWaits = 0x231a60, kScanBeam = 0x231960, kScanLight = 0x231920;

template <class W> inline void scan_create(Ent e, std::uint8_t part, W& w) {
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    if (!w.in_game()||part>2) return;
    if (part==0) {
        e.u8(0x54) = 4;
        set_state(e, kScanState, kScanWaits);
        return;
    }
    e.u8(0x5c) = 3;
    e.i32(0x2c) = 0x100;
    e.u8(0x54) = 2;
    set_state(e, kScanState, part==1 ? kScanBeam : kScanLight);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(part==1 ? 0x260 : 0x25e)+1);
    w.anim(e, kScanSprite, w.st(kScanLaser).u16(4), 0, true, part);
}
template <class W> inline void scan_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kScanState);
    if (state==kScanWaits) {
        e.i32(kScanTimer) -= 1;
        if (e.i32(kScanTimer)>0) return;
        e.i32(kScanTimer) = static_cast<std::int32_t>(e.i32(kScanEvery));
        w.play(w.st(kScanLaser).u16(6));
        for (int part : {1, 2}) w.create(kScanLaser, part, e.i32(8), e.i32(0xc)).i32(kScanLength) = static_cast<std::int32_t>(e.i32(kScanLength));
        return;
    }
    if (state!=kScanBeam&&state!=kScanLight) return;
    e.i16(0xe) += 4;
    if (state==kScanBeam)
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, Box{-3, -3, 3, 3})!=0) w.check_hit(p, e);
        });
    e.i32(kScanLength) -= 4;
    if (e.i32(kScanLength)<=0) w.reset(e);
}
template <class W> inline void scan_stage_load(W& w) {
    const Static st = w.st(kScanLaser);
    st.u16(4) = w.sprites("ScanLaser.bin");
    st.u16(6) = w.sfx("Stage/LaserSweep.wav");
}

}  // namespace s3k_lbz
