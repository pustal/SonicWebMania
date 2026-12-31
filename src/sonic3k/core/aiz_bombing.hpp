// Sonic 3 & Knuckles (Sonic Origins): S3K_AIZBombing, the Flying Battery's attack before Angel Island Act 2's end boss. The
// screen scrolls by itself, wrapping around a stretch of the jungle, while the airship (tile layer 1) drops 21 bombs; then
// Eggman's small ship flies by and the last trees pass.
//
// On raw entities (raw_entity.hpp); w is the engine side (raw_world.hpp shows its calls).
#pragma once

#include "raw_entity.hpp"

namespace s3k_aiz_bombing {

using namespace s3k_raw;

constexpr std::uint64_t kInit = 0x2af5f0, kDoBombing = 0x2af280, kFlyOff = 0x2af4d0, kMiniEggman = 0x2af910, kTree = 0x2afde0;
constexpr std::uint64_t kBombInit = 0x2af0b0, kBombDescend = 0x2aec50, kBombWait = 0x2af150, kBombDrop = 0x2aed40;
constexpr std::uint64_t kBombExplosion = 0x2aef90;
constexpr std::uint64_t kPlayerFlyTo = 0x1e89e0, kSidekickAI = 0x1e4110;

// The static.
constexpr int kSfxState = 2, kSprites = 4, kShip = 8, kBob = 0xc, kSfxDrop = 0x10, kSfxExplosion = 0x12, kSfxAirship = 0x14;
constexpr int kSfxSiren = 0x16, kShipVolume = 0x18, kShipFade = 0x1c, kShipChannel = 0x20, kSirenVolume = 0x24, kSirenFade = 0x28;
constexpr int kSirenChannel = 0x2c, kSkyMoved = 0x30, kShake = 0x34, kBobs = 0x38, kBombX = 0x78, kBombDelay = 0xd0, kTreeTime = 0xe6;
constexpr int kBlastOffset = 0x128, kBlastAnim = 0x168, kBlastDelay = 0x170;
constexpr int kStaticSize = 0x178;
constexpr int kBombs = 21, kTrees = 21, kBlasts = 8;

constexpr int kLayerY = 0x1c, kStretch = 0x2040, kStretchStep = 0x14, kShipStretch = 0x20e0;

inline void static_load(Static st) {
    std::memset(st.p, 0, kStaticSize);
    st.u16(kSprites) = 0xffff;
    for (int i = 0; i<4; ++i) st.u16(kSfxDrop+2*i) = 0xffff;
    constexpr std::uint8_t bobs[16] = {4, 4, 3, 3, 2, 1, 1, 0, 0, 0, 1, 1, 2, 3, 3, 4};
    for (int i = 0; i<16; ++i) st.i32(kBobs+4*i) = bobs[i]<<16;
    constexpr std::int16_t bombs[kBombs+1] = {160, 208, 160, 208, 160, 208, 288, 336, 288, 336, 288, 336, 416, 464, 416, 464, 416, 464, 528, 528, 528};
    for (int i = 0; i<kBombs; ++i) st.i32(kBombX+4*i) = bombs[i]*0x10000;
    st.i32(0xcc) = -1;
    constexpr std::uint8_t delays[kBombs] = {32, 32, 32, 32, 32, 56, 32, 32, 32, 32, 32, 56, 32, 32, 32, 32, 32, 56, 64, 64, 128};
    for (int i = 0; i<kBombs; ++i) st.u8(kBombDelay+i) = delays[i];
    constexpr std::uint16_t trees[kTrees] = {50, 142, 259, 377, 454, 563, 672, 778, 892, 967, 1025, 1081, 1134, 1226, 1292, 1367, 1403, 1478, 1528,
                                             1558, 0xffff};
    for (int i = 0; i<kTrees; ++i) st.u16(kTreeTime+2*i) = trees[i];
    for (int i = 0x110; i<0x126; ++i) st.u8(i) = i%2==0 ? 2 : 1;
    constexpr std::int8_t offsets[2*kBlasts] = {0, -60, 0, -12, -4, -52, 12, -4, -12, -4, 8, -36, -8, -28, 0, -12};
    for (int i = 0; i<2*kBlasts; ++i) st.i32(kBlastOffset+4*i) = offsets[i]*0x10000;
    constexpr std::uint8_t anims[kBlasts] = {1, 2, 1, 2, 2, 1, 1, 1}, waits[kBlasts] = {10, 9, 8, 7, 5, 4, 2, 0};
    for (int i = 0; i<kBlasts; ++i) {
        st.u8(kBlastAnim+i) = anims[i];
        st.u8(kBlastDelay+i) = waits[i];
    }
}

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kBombing);
    st.u16(kSprites) = w.sprites("FlyingBatteryBombing.bin");
    st.u16(kSfxDrop) = w.sfx("Stage/Drop.wav");
    st.u16(kSfxExplosion) = w.sfx("Stage/Explosion3.wav");
    st.u16(kSfxAirship) = w.sfx("Stage/Airship.wav");
    st.u16(kSfxSiren) = w.sfx("Stage/Siren.wav");
    st.f32(kShipVolume) = 1.0f;
    st.i32(kShipFade) = 0;
    st.i32(kSirenChannel) = -1;
    st.f32(kSirenVolume) = 1.0f;
    st.i32(kSirenFade) = 0;
    st.i32(kShake) = 0;
    if (w.zone().i32(4)==0) st.i32(kSkyMoved) = 0;
    if (st.i32(kSkyMoved)!=0) w.setup_tiles(8, 3);
}

template <class W> inline void create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    e.i32(0x20) = 0x1000000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x261);
    if (w.in_game()) {
        set_state(e, 0x60, kInit);
    } else {
        e.u8(0x5d) = 1;
        w.anim(e, 0x70, w.st(kBombing).u16(kSprites), 5, false, 0);
    }
}

/** A player kept @p step px a player left of the screen's middle, in 16 bits as the original's. */
template <class W> inline void hold_back(Ent p, int step, W& w) {
    const auto x = static_cast<std::int16_t>(w.screen(0x10)-step*p.u16(0x196)+12+w.screen(0));
    if (p.i16(0xa)>x) p.i32(8) = x*0x10000;
}

inline std::int32_t pixels(std::int32_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16); }

/** the scene scrolls by 4 px; where it ends, everything on the screen goes back by 384 px. */
template <class W> inline void scroll(Ent e, W& w) {
    const auto zone = w.zone();
    w.each(kPlayer, true, [&](Ent p) {
        hold_back(p, 12, w);
        if (p.u64(0xf0)==kPlayerFlyTo) w.arrive(p, w.entity(0));
    });
    zone.i32(0x150) += 4;
    zone.i32(0x160) += 4;
    const Ent camera = w.entity(60);
    camera.i32(0xf4) += 4;
    camera.i32(0xf8) += 4;
    camera.i16(0xa) += 4;
    w.screen(0) += 4;
    if (w.screen(0x10)+w.screen(0)>=e.i32(0x98)) {
        constexpr int back = 384;
        for (int slot = 0; slot<0x940; ++slot) {
            const Ent o = w.entity(slot);
            const bool bombing = w.is(o, kBombing);
            if (!w.on_screen(o, 0, 0)&&!bombing&&!(w.is(o, kRing)&&o.u8(0x54)==2)&&!w.is(o, kDust)) continue;
            o.i32(8) -= back<<16;
            if (bombing) o.i32(0xa8) -= back;
        }
        zone.i32(0x150) -= back;
        zone.i32(0x160) -= back;
        w.screen(0) -= back;
        camera.i32(0xf4) -= back;
        camera.i32(0xf8) -= back;
        w.camera_bounds(w.entity(0).u64(0x130));
        constexpr int speeds[4] = {0x90, 0xa8, 0xc0, 0xd2};
        for (int i = 0; i<4; ++i) w.layer(0, kStretch+kStretchStep*i) += speeds[i]<<16;
    }
    zone.i32(0x190) = pixels(zone.i32(0x150));
    zone.i32(0x1a0) = pixels(zone.i32(0x160));
}

/** The airship flies on: its layer against the screen. */
template <class W> inline void move_ship(W& w) {
    const Static st = w.st(kBombing);
    st.i32(kShip) += 0x8800;
    w.layer(1, kShipStretch) = static_cast<std::int32_t>(0xf8fc0000u-(st.u32(kShip)&0xffff0000u));
}

template <class W> inline void init(Ent e, W& w) {
    const Ent player = w.entity(0);
    if (player.i32(0x1d0)!=0) player.i32(0x1d0) = 1;
    if (player.i32(8)<=e.i32(8)) {
        if (e.u8(0xb0)==1) w.layer(1, kLayerY) = 0;
        return;
    }
    if (e.u8(0xb0)!=0) {
        w.layer(1, kLayerY) = 0xa30000;
        return;
    }
    const auto zone = w.zone();
    player.i32(8) = e.i32(8);
    e.u8(0x54) = 2;
    e.u8(0x57) = 5;
    w.setup_tiles(8, 0);
    zone.i32(0x150) = w.screen(0)+4;
    zone.i32(0x190) = pixels(zone.i32(0x150));
    zone.i32(0x160) = zone.i32(0x150)+w.screen(8);
    zone.i32(0x1a0) = pixels(zone.i32(0x160));
    zone.i32(0x1e0) = 1;
    zone.i32(0x1f0) = 1;
    w.each(kPlayer, false, [&](Ent p) { hold_back(p, 16, w); });
    zone.i32(0x220) = 0x40000;
    e.i32(0x94) = e.i32(8);
    e.i32(0x98) = (e.i32(8)>>16)+0x280;
    w.st(kBombing).i32(kShip) = 0x3e20000;
    w.layer(1, kShipStretch) = static_cast<std::int32_t>(0xf51a0000u);
    w.layer(1, kLayerY) += 0x3c0000;
    w.layer_group(1, zone.u8(0x261));
    e.i32(0xa4) = 0x2c0000;
    e.u8(0x9c) = 0;
    e.i32(0xa0) = ((w.screen(0x10)-0xa0)*0x1e1>>8)+0x1ae;
    set_state(e, 0x60, kDoBombing);
}

template <class W> inline void do_bombing(Ent e, W& w) {
    const Static st = w.st(kBombing);
    if (e.i32(0xac)==0) {
        e.i32(0xac) = w.play_loop(st.u16(kSfxAirship), 0x2bd29);
        st.i32(kShipChannel) = e.i32(0xac);
        st.u8(kSfxState) = 1;
    }
    scroll(e, w);
    move_ship(w);
    st.i32(kBob) = st.i32(kBobs+4*((st.i32(kShip)>>18)&15));
    w.layer(1, kLayerY) = e.i32(0xa4)+st.i32(kBob);
    e.i32(0x90) += 1;
    if (e.i32(0x90)<=e.i32(0xa0)) return;
    const int count = e.u8(0x9c);
    if (count<kBombs) {
        e.i32(0xa0) += 1+st.u8(kBombDelay+count);
        const std::int32_t offset = st.i32(kBombX+4*count);
        const Ent bomb = w.create(kBombing, 0, pixels(w.screen(0)-0x400)+st.i32(kShip)-offset,
                                  pixels(w.screen(4)-0x44+w.screen(0x14))-st.i32(kBob));
        set_state(bomb, 0x60, kBombInit);
        w.anim(bomb, 0x70, st.u16(kSprites), 0, false, 0);
        bomb.u8(0x57) = 4;
        bomb.i32(0xb4) = offset;
        bomb.i32(0xb8) = 0x440000;
        bomb.u8(0x5d) = 1;
        bomb.u8(0x54) = 2;
        e.u8(0x9c) += 1;
    } else {
        e.i32(0x90) = 0;
        set_state(e, 0x60, kFlyOff);
        st.i32(kShipFade) = 1;
    }
}

template <class W> inline void fly_off(Ent e, W& w) {
    scroll(e, w);
    move_ship(w);
    w.layer(1, kLayerY) += 0xb000;
    e.i32(0xa4) += 0xb000;
    e.i32(0x90) += 1;
    if (e.i32(0x90)<0x78) return;
    w.layer_group(1, 0x10);
    e.i32(8) = pixels(e.i32(0x98))+0x2000000;
    e.i32(0xc) = pixels(w.screen(4)+w.screen(0x14));
    e.i32(0x98) += 0x480;
    e.i32(0x90) = -1;
    e.i32(0xac) = -0x76;
    set_state(e, 0x60, kMiniEggman);
    e.u8(0x57) = 1;
}

/** A tree right of the screen, @p ahead px further. */
template <class W> inline void tree(Ent e, int ahead, W& w) {
    const Ent o = w.create(kBombing, 0, pixels(w.screen(0)+w.screen(8)+ahead), pixels(w.screen(4)+w.screen(0x14)-13));
    set_state(o, 0x60, kTree);
    w.anim(o, 0x70, w.st(kBombing).u16(kSprites), 4, false, 0);
    o.u8(0x57) = 5;
    o.u8(0x5d) = 1;
    o.u8(0x54) = 2;
    o.i32(0xa8) = w.screen(0);
    e.u8(0x9c) += 1;
}

template <class W> inline void mini_eggman(Ent e, W& w) {
    const Static st = w.st(kBombing);
    e.i32(0xac) += 1;
    if (e.i32(0xac)==0x5a) st.i32(kSirenChannel) = w.play_loop(st.u16(kSfxSiren), 1);
    if (e.i32(0x18)==0) {
        if (e.i16(0xa)+w.screen(0x10)+0x20<=w.screen(0)+w.screen(0x10)) {
            e.i32(0x18) = 0x90000;
            e.u8(0x5d) = 1;
            w.anim(e, 0x70, st.u16(kSprites), 5, false, 0);
        }
    } else {
        if (e.u8(0x56)==0) {
            e.i32(0x18) -= 0xe08;
            if (e.i32(0x18)<=0x30000) {
                e.u8(0x56) = 1;
                st.i32(kSirenFade) = 60;
            }
        } else {
            e.i32(0x18) += 0xe08;
            e.i32(0x1c) += 0xe08;
        }
        if (e.i16(0xa)>=w.screen(8)+0x20+w.screen(0)) {
            const auto zone = w.zone();
            zone.i32(0x160) = w.layer_width(5)<<4;
            zone.i32(0x1a0) = pixels(zone.i32(0x160));
            w.camera_bounds(w.entity(0).u64(0x130));
            zone.i32(0x220) = 0;
            w.each(kPlayer, false, [&](Ent p) {
                if (p.i32(0x20c)==0) return;
                const Ent leader = w.entity(0);
                p.i32(0x18) = leader.i32(0x18);
                p.i32(0x1c) = leader.i32(0x1c);
                p.i32(0x34) = leader.i32(0x34);
                p.i32(0x1ac) = -15;
                set_state(p, 0x290, kSidekickAI);
            });
            while (e.u8(0x9c)<kTrees) tree(e, st.u16(kTreeTime+2*e.u8(0x9c))-e.i32(0x90)+8, w);
            w.reset(e);
            return;
        }
    }
    scroll(e, w);
    e.i32(8) += e.i32(0x18);
    if (e.i32(0x90)==-1) {
        if (w.screen(0)+w.screen(8)>=e.i32(0x98)-0x2f4) {
            e.i32(0x90) = 0;
            e.u8(0x9c) = 0;
            e.i32(0xa0) = 0;
        }
    } else if (e.u8(0x9c)<kTrees) {
        if (e.i32(0x90)>=e.i32(0xa0)) {
            e.i32(0xa0) = st.u16(kTreeTime+2*e.u8(0x9c))+1;
            tree(e, 8, w);
        }
        e.i32(0x90) += 4;
    }
}

template <class W> inline void tree_state(Ent e, W& w) {
    e.i32(8) += static_cast<std::int32_t>(static_cast<std::uint32_t>(w.screen(0)-e.i32(0xa8))<<14);
    e.i32(0xa8) = w.screen(0);
}

template <class W> inline void place(Ent e, bool first, W& w) {
    const Static st = w.st(kBombing);
    const Ent camera = entity_at(w.entity(0).u64(0x130));
    const std::int32_t offset = camera.i32(0x98);
    e.i32(8) = pixels(w.screen(0)-0x400)-e.i32(0xb4)+st.i32(kShip);
    e.i32(0xc) = pixels(w.screen(0x14)+w.screen(4)+(first ? 0 : offset))-st.i32(kBob)-e.i32(0xb8);
    e.i16(0xe) += static_cast<std::int16_t>(offset);
}

template <class W> inline void bomb_drop(Ent e, W& w) {
    const Static st = w.st(kBombing);
    e.i32(0x1c) += 0x3800;
    e.i32(0xb8) -= e.i32(0x1c);
    place(e, false, w);
    if (!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0x80000, false)) return;
    for (int i = kBlasts-1; i>=0; --i) {
        const Ent blast = w.create(kBombing, 0, st.i32(kBlastOffset+8*i)+e.i32(8), st.i32(kBlastOffset+8*i+4)+e.i32(0xc));
        w.anim(blast, 0x70, st.u16(kSprites), st.u8(kBlastAnim+i), false, 0);
        set_state(blast, 0x60, kBombExplosion);
        blast.u8(0x57) = 4;
        blast.i32(0xb4) = st.i32(kBombX+4*e.u8(0x9c));
        blast.i32(0xb8) = 0x440000;
        blast.i32(0x90) = st.u8(kBlastDelay+i);
        blast.u8(0x54) = 2;
    }
    w.play(st.u16(kSfxExplosion));
    st.i32(kShake) = 1;
    w.reset(e);
}

template <class W> inline void bomb_explosion(Ent e, W& w) {
    if (e.i32(0x90)>0) {
        e.i32(0x90) -= 1;
        return;
    }
    e.u8(0x5d) = 1;
    w.process(e, 0x70);
    if (e.i32(0x78)==e.u16(0x86)-1) {
        w.reset(e);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, Box{-8, -8, 8, 8})!=0) w.fire_hurt(p, e);
    });
}

template <class W> inline void update(Ent e, W& w) {
    const Static st = w.st(kBombing);
    switch (next_state(e, 0x60)) {
    case kInit: init(e, w); break;
    case kDoBombing: do_bombing(e, w); break;
    case kFlyOff: fly_off(e, w); break;
    case kMiniEggman: mini_eggman(e, w); break;
    case kTree: tree_state(e, w); break;
    case kBombInit:
        place(e, true, w);
        set_state(e, 0x60, kBombDescend);
        break;
    case kBombDescend:   // out of the ship
        e.i32(0xb8) -= 0x20000;
        e.i32(0x90) += 1;
        if (e.i32(0x90)>=16) {
            e.i32(0x90) = 0;
            set_state(e, 0x60, kBombWait);
        }
        place(e, false, w);
        break;
    case kBombWait:
        e.i32(0x90) += 1;
        if (e.i32(0x90)>=8) {
            w.play(st.u16(kSfxDrop));
            set_state(e, 0x60, kBombDrop);
        }
        place(e, false, w);
        if (e.i32(0x38)!=0) {   // the frame after a shake
            e.i16(0xe) -= static_cast<std::int16_t>(entity_at(w.entity(0).u64(0x130)).i32(0x98));
            e.i32(0x38) = 0;
        }
        if (st.i32(kShake)!=0) e.i32(0x38) = 1;
        break;
    case kBombDrop: bomb_drop(e, w); break;
    case kBombExplosion: bomb_explosion(e, w); break;
    }
}

/** One of the two sounds getting quieter; silent, it stops. */
template <class W> inline void fade(int volume, int running, int channel, int sfx, float step, W& w) {
    const Static st = w.st(kBombing);
    w.set_channel(st.i32(channel), st.f32(volume), 0.0f, 1.0f);
    st.f32(volume) = st.f32(volume)-step;
    if (st.f32(volume)>0.0f) return;
    st.i32(volume) = 0;
    st.i32(channel) = 0;
    st.i32(running) = 0;
    w.stop(st.u16(sfx));
    st.u8(kSfxState) = 2;
}

template <class W> inline void static_update(W& w) {
    const Static st = w.st(kBombing);
    if (w.scene_state()==3) {
        w.stop(st.u16(kSfxAirship));
        w.stop(st.u16(kSfxSiren));
        return;
    }
    if (st.i32(kShipFade)!=0) fade(kShipVolume, kShipFade, kShipChannel, kSfxAirship, 0.0029166667f, w);
    if (st.i32(kSirenFade)>1) st.i32(kSirenFade) -= 1;
    if (st.i32(kSirenFade)==1) fade(kSirenVolume, kSirenFade, kSirenChannel, kSfxSiren, 0.00875f, w);
    if (st.i32(kShake)!=0) {
        w.shake(0, 0, 5, 2, 2);
        st.i32(kShake) = 0;
    }
}

}  // namespace s3k_aiz_bombing
