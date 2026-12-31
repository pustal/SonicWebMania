// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "tornado_intro.hpp"

namespace s3k_intro {

constexpr std::uint64_t kKnuxInit = 0x17cc40, kKnuxWait = 0x17d230, kKnuxEmerge = 0x17c8c0, kKnuxLand = 0x17cdf0,
                        kKnuxGetEmeralds = 0x17ca20, kKnuxChuckle = 0x17c810, kKnuxRunOffscreen = 0x17cee0, kKnuxBeside = 0x17ac30;
constexpr std::uint64_t kEmeraldFall = 0x2b2580, kHurt = 0x1eaa20, kFlyToPlayer = 0x1e89e0;
constexpr int kKnuxSprite = 0x80, kKnuxBox = 0xe0, kKnuxTimer = 0xe8, kKnuxType = 0x104, kKnuxSubtype = 0x105, kKnuxHomeX = 0xd8;
constexpr int kEmeraldSprite = 0x80, kEmeraldType = 0x60, kEmeraldSubtype = 0x62, kEmeraldState = 0x70;

template <class W> inline void knux_create(Ent e, W& w) {
    e.i32(kKnuxHomeX) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kKnuxHomeX+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u8(0x54) = 0;
    if (who(w)==4&&e.i8(kKnuxSubtype)!=1) return;
    e.u8(0x5b) = 1;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x400000;
    e.i32(0x24) = 0x400000;
    e.u8(0x57) = w.zone().u8(0x25f);
    e.u8(0x56) = 1;
    e.i32(kKnuxTimer) = 0;
    e.i32(0xec) = 8;
    e.i32(0xf0) = 0;
    if (e.u8(kKnuxSubtype)==0) {
        set_state(e, 0x60, kKnuxInit);
        set_state(e, 0x70, kKnuxBeside);
    }
    if (w.in_game()) w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(4), 0, true, 0);
}

/** only behind the flight and for Sonic. */
template <class W> inline void knux_init(Ent e, W& w) {
    bool flight = false;
    w.each(kTornado, true, [&](Ent t) { flight = flight||t.i32(kType)==0; });
    if (!flight||who(w)!=1) {
        w.reset(e);
        return;
    }
    const int frames = w.st(kKnuckles).u16(4);
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(kKnuxTimer) = 0;
    e.u8(0x56) = 0;
    w.anim(e, kKnuxSprite, frames, 0, true, 0);
    const Box b = w.hitbox(e, kKnuxSprite);
    std::memcpy(e.at(kKnuxBox), &b, sizeof(b));
    w.anim(e, kKnuxSprite, frames, 0xf, true, 0);
    const int speed = e.u16(kKnuxSprite+0x10);
    e.u16(kKnuxSprite+0x10) = static_cast<std::uint16_t>(speed-speed/4);
    set_state(e, 0x60, kKnuxWait);
}
/** a speed of the Debris' table, x mirrored when it faces left. */
template <class W> inline void scatter(Ent e, int index, W& w) {
    const Static st = w.st(kDebris);
    e.i32(0x18) = static_cast<std::int32_t>(st.i32(0x238+8*index));
    e.i32(0x1c) = static_cast<std::int32_t>(st.i32(0x23c+8*index));
    if (e.u8(0x56)&1) e.i32(0x18) = wrap(-static_cast<std::int64_t>(e.i32(0x18)));
}
template <class W> inline void knux_wait(Ent e, W& w) {
    w.each(kTornado, false, [&](Ent t) {
        if (t.i32(kType)!=0) return;
        const Ent p = w.entity(0);
        const std::int32_t left = wrap(static_cast<std::int64_t>(e.i32(8))-0x200000);
        if (p.i32(8)<left||p.i32(8)>=e.i32(8)) return;
        p.i32(8) = left;
        add_pixels(p, 8, 2);
        add_pixels(p, 0xc, -1);
        for (int i = 0; i<7; ++i) {
            const Ent emerald = w.create(kEmerald, 0, p.i32(8), p.i32(0xc));
            w.anim(emerald, kEmeraldSprite, w.st(kEmerald).u16(4), i, true, 0);
            scatter(emerald, i+0x10, w);
            emerald.i32(0x1c) = wrap(static_cast<std::int64_t>(emerald.i32(0x1c))*16);
        }
        p.i32(0x18) = -0x20000;
        p.i32(0x1c) = -0x40000;
        p.i32(0x50) = 0;
        p.i32(0x34) = 0;
        set_state(p, 0x100, 0);
        set_state(p, 0x110, 0);
        set_state(p, 0xf0, kHurt);
        p.i32(0x1cc) = 120;
        w.anim(p, kBodySprite, p.u16(kSprites), 0x16, true, 0);
        set_state(p, 0x120, kGravityNull);
        p.i32(kSuper) = 3;
        p.i32(0xd0) = 0;
        w.stop_clock();
        e.i32(0x18) = 0x8000;
        e.i32(0x1c) = -0x60000;
        set_state(e, 0x60, kKnuxEmerge);
        w.each(kBreakableWall, false, [&](Ent wall) {
            if (wall.u8(0x80)!=1) return;
            w.play(w.st(kKnuckles).u16(0x1e));
            w.break_wall(wall, 2);
        });
    });
}
inline void fall(Ent e) {
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
}
template <class W> inline void knux_emerge(Ent e, W& w) {
    fall(e);
    e.i32(0x1c) += 0x3800;
    w.process(e, kKnuxSprite);
    if (e.i32(0x1c)<=0||!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, e.i16(kKnuxBox+6)*0x10000, true)) return;
    e.i32(0x18) = 0;
    e.i32(0x1c) = 0;
    e.i32(kKnuxTimer) = 0;
    e.i32(0x28) = 0;
    e.i32(0x50) = 1;
    e.u8(0x56) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-1);
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(6), 0xb, true, 2);
    for (int i = 0; i<9; ++i) w.process(e, kKnuxSprite);
    set_state(e, 0x60, kKnuxLand);
    w.play(w.player_sfx(0x1274));
}
inline bool last_frame(Ent e) { return e.i32(kKnuxSprite+8)==e.u16(kKnuxSprite+0x16)-1; }
template <class W> inline void knux_land(Ent e, W& w) {
    fall(e);
    w.process(e, kKnuxSprite);
    if (e.u16(kKnuxSprite+0xc)==0xb&&last_frame(e)) w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(6), 3, true, 0);
    e.i32(kKnuxTimer) += 1;
    if (e.i32(kKnuxTimer)<0x80) return;
    e.i32(0x18) = -0x60000;
    e.i32(0x1c) = 0;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(4), 0xb, true, 0);
    set_state(e, 0x60, kKnuxGetEmeralds);
}
/** A step of his run, on the ground. */
template <class W> inline void knux_run(Ent e, W& w) {
    fall(e);
    add_pixels(e, 0xc, 2);
    w.process(e, kKnuxSprite);
    const int side = e.i32(0x18)>0 ? kKnuxBox+4 : kKnuxBox;
    w.tile_collision(e, w.zone().u8(0x240), 0, 0, e.i16(side)*0x10000, e.i16(kKnuxBox+6)*0x10000, true);
}
/** all but the grey one ('1') on the way left, turning at '2'; that one on the way back. */
template <class W> inline void knux_get_emeralds(Ent e, W& w) {
    knux_run(e, w);
    w.each(kEmerald, false, [&](Ent emerald) {
        if (emerald.u8(kEmeraldType)!=0||emerald.u16(kEmeraldSubtype)!=0) return;
        if (w.frame_id(emerald, kEmeraldSprite)==0x31) {
            if (e.i32(0x18)<=0||e.i32(8)<emerald.i32(8)) return;
        } else {
            if (e.i32(0x18)>=0||e.i32(8)>emerald.i32(8)) return;
            if (w.frame_id(emerald, kEmeraldSprite)==0x32) {
                e.i32(0x18) = wrap(-static_cast<std::int64_t>(e.i32(0x18)));
                e.u8(0x56) = e.u8(0x56)==0;
            }
        }
        w.reset(emerald);
    });
    if (e.i32(0x18)<=0||e.i32(8)<e.i32(kKnuxHomeX)) return;
    e.i32(8) = static_cast<std::int32_t>(e.i32(kKnuxHomeX));
    e.i32(0x18) = 0;
    e.i32(0x1c) = 0;
    e.i32(0x28) = 0;
    e.u8(0x56) = 1;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(6), 0, true, 0);
    set_state(e, 0x60, kKnuxChuckle);
}
template <class W> inline void knux_chuckle(Ent e, W& w) {
    w.process(e, kKnuxSprite);
    if (!last_frame(e)) return;
    e.i32(0x28) += 1;
    if (e.i32(0x28)!=3*e.u16(kKnuxSprite+0x14)) return;
    e.u8(0x56) = e.u8(0x56)==0;
    e.i32(0x18) = 0x60000;
    e.i32(0x1c) = 0;
    w.anim(e, kKnuxSprite, w.st(kKnuckles).u16(4), 0xb, true, 0);
    set_state(e, 0x60, kKnuxRunOffscreen);
}
template <class W> inline void knux_run_offscreen(Ent e, W& w) {
    knux_run(e, w);
    if (e.i16(0xa)<w.screen(8)+0x20+w.screen(0)) return;
    w.music_ref(0x258) = -1;
    w.music_restore(0.0175f);
    w.each(kPlayer, false, [&](Ent p) {
        w.restore_input(p);
        if (p.u64(kCamera)!=0) entity_at(p.u64(kCamera)).i32(0xac) = 0;
    });
    start_act(w);
    const auto zone = w.zone();
    zone.i32(0x160) = static_cast<std::int32_t>(w.scene(kSceneRightBound));
    zone.i32(0x1e0) = 1;
    zone.i32(0x1e4) = 1;
    w.ani_tiles(8, 1, 0);
    w.act_clear_flag() = 0;
    w.reset(e);
}
/** who flies in after Sonic comes from 24 px behind him. */
template <class W> inline void knux_beside(Ent e, W& w) {
    if (e.u64(0x60)==kKnuxWait) return;
    w.each(kPlayer, true, [&](Ent p) {
        const bool flying = p.u64(0xf0)==kFlyToPlayer;
        if (flying&&e.i32(0x38)==0) p.u8(0x56) = 0;
        p.i32(0x1b0) = 0;
        if (!flying) return;
        const std::int32_t x = wrap(static_cast<std::int64_t>(w.entity(0).i32(8))-0x180000);
        entity_at(p.u64(0x328)).i32(8) = x;
        w.fly_target_x() = x;
    });
}
template <class W> inline void knux_update(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
        case kKnuxInit: knux_init(e, w); break;
        case kKnuxWait: knux_wait(e, w); break;
        case kKnuxEmerge: knux_emerge(e, w); break;
        case kKnuxLand: knux_land(e, w); break;
        case kKnuxGetEmeralds: knux_get_emeralds(e, w); break;
        case kKnuxChuckle: knux_chuckle(e, w); break;
        case kKnuxRunOffscreen: knux_run_offscreen(e, w); break;
        default: break;
    }
    if (next_state(e, 0x70)==kKnuxBeside) knux_beside(e, w);
}

template <class W> inline void emerald_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kEmeraldType) = static_cast<std::uint8_t>(data);
    e.u8(0xbd) = static_cast<std::uint8_t>(w.emerald_state(e.u8(0x64)));
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5b) = 1;
    e.i32(0xa0) = static_cast<std::int32_t>(e.i32(8));
    e.i32(0xa4) = static_cast<std::int32_t>(e.i32(0xc));
    if (e.u8(kEmeraldType)!=0||e.u16(kEmeraldSubtype)!=0) return;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-1);
    set_state(e, kEmeraldState, kEmeraldFall);
    e.u8(0xbc) = 1;
    w.anim(e, kEmeraldSprite, w.st(kEmerald).u16(4), e.u16(0x6c), true, e.i16(0x6e));
    const Box b = w.hitbox(e, kEmeraldSprite);
    std::memcpy(e.at(0xa8), &b, sizeof(b));
}
template <class W> inline void emerald_update(Ent e, W& w) {
    if (next_state(e, kEmeraldState)!=kEmeraldFall) return;
    fall(e);
    if (e.i32(0x50)==0) e.i32(0x1c) += 0x3800;
    if (e.i32(0x1c)<=0||!w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0, 0, true)) return;
    e.i32(0x18) = 0;
    e.i32(0x1c) = 0;
    e.i32(0x50) = 1;
}
template <class W> inline void emerald_draw(Ent e, W& w) {
    if (e.u8(kEmeraldType)==0&&e.u16(kEmeraldSubtype)==0) w.draw(e, kEmeraldSprite);
}
template <class W> inline void emerald_stage_load(W& w) {
    const Static st = w.st(kEmerald);
    st.u16(4) = w.sprites("Emerald.bin");
    st.u16(6) = w.sfx("Global/SpecialWarp.wav");
    st.u16(8) = w.sfx("Stage/SuperEmerald.wav");
    st.u16(0xa) = w.sfx("Stage/Impact4.wav");
    st.u64(0x60) = 0;
    st.i32(0x70) = 0;
    st.u8(0x74) = 0;
    st.i32(0x78) = 0;
    st.u8(0x7c) = 0;
}

}  // namespace s3k_intro
