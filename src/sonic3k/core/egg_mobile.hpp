// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "flame_mobile.hpp"

namespace s3k_egg_mobile {

using namespace s3k_raw;

constexpr std::uint64_t kMain = 0x1c9ff0, kWaitDestroy = 0x1cb490, kRise = 0x1ca830, kLeave = 0x1c9bb0;
constexpr std::uint64_t kPlayerHurt = 0x1eaa20;

constexpr int kBody = 0x78, kFlame = 0x98, kEggman = 0xb8;   // the animators
constexpr int kType = 0x104, kOwner = 0xd8, kBeaten = 0xe0, kMayLeave = 0xe8, kExplosions = 0xf0, kOffsetX = 0xf8, kOffsetY = 0xfc;
constexpr int kHitTimer = 0x120, kHitTimerAt = 0x138, kLaughed = 0x140, kNotBeaten = 0x141, kBlinks = 0x142, kNoEggman = 0x143;

inline void static_load(Static st) {
    for (int i = 0; i<0x30; i += 8) st.u64(i) = 0;
    st.u16(0x30) = 0;
    for (int i = 4; i<0xa; ++i) st.u8(i) = 0xff;
    for (int i = 0x12; i<0x1e; ++i) st.u8(i) = 0xff;
    // Offsets and angles of the crane type.
    constexpr std::uint8_t table[20] = {0x40, 0, 0xfc, 0xf8, 0xf4, 0xe8, 0xe0, 0xd8, 0xd4, 0xd0, 0xc0, 0xe0, 0xe8, 0xf0, 8, 0x10, 0x18, 0x20, 0x28, 0x30};
    for (int i = 0; i<20; ++i) st.u8(i+0x1e) = table[i];
}

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kEggMobile);
    st.u16(4) = w.sprites_of("3K_Eggman/EggMobile.bin");
    st.u16(6) = w.sprites_of("3K_Eggman/Eggman.bin");
    st.u16(8) = w.sprites_of("3K_Eggman/EggRobo.bin");
    st.u16(0x12) = w.sfx("Stage/BossHit.wav");
    st.u16(0x14) = w.sfx("Stage/EggMobile.wav");
    st.u16(0x16) = w.sfx("Stage/Impact5.wav");
    st.u16(0x18) = w.sfx("Stage/HullClose.wav");
    st.u16(0x1a) = w.sfx("Stage/DrillShort.wav");
    st.u16(0x1c) = w.sfx("Stage/Zap.wav");
    st.i16(0xa) = -27;   // the hitbox
    st.i16(0xc) = -20;
    st.i16(0xe) = 27;
    st.i16(0x10) = 20;
}

/** The sprites of Eggman, or of the EggRobo against Knuckles. */
template <class W> inline int eggman(W& w) { return w.st(kEggMobile).u16((w.scene(kScenePlayers) & 0xff)==4 ? 8 : 6); }

constexpr int kHoverUp = 0x118, kHoverMost = 0x110, kHoverBy = 0x114;
inline void hover_starts(Ent e) {
    e.u8(kHoverUp) = 0;
    e.i32(kHoverMost) = 0xc000;
    e.i32(kHoverBy) = 0x1000;
}

template <class W> inline bool create_common(Ent e, W& w, bool ridden = false) {
    const Static st = w.st(kEggMobile);
    e.i32(0x108) = e.i32(8);
    e.i32(0x10c) = e.i32(0xc);
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    w.anim(e, kBody, st.u16(4), 0, true, 0);
    w.anim(e, kFlame, st.u16(4), 8, true, 0);
    if (ridden) e.u8(kNoEggman) = 1;
    else w.anim(e, kEggman, eggman(w), 8, true, 0);
    e.u8(0x57) = w.zone().u8(ridden ? 0x261 : 0x25e);
    e.u8(0x5b) = static_cast<std::uint8_t>(e.u8(0x5b)|1);
    if (!w.in_game()) return false;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.i32(0x100) = 0x40;
    e.u64(kOwner) = e.address();
    e.u64(0x60) = 0;
    e.u64(0x68) = 0;
    hover_starts(e);
    e.u8(0x124) = 0;
    return true;
}
/** For type 0. */
template <class W> inline void create(Ent e, W& w) {
    if (create_common(e, w)) set_state(e, 0x60, kMain);
}

template <class W> inline void main(Ent e, W& w) {
    const Ent owner = entity_at(e.u64(kOwner));
    const int direction = owner.u8(0x56);
    const std::int32_t x = e.i32(kOffsetX), y = e.i32(kOffsetY);
    e.i32(8) = owner.i32(8)+(direction==1||direction==3 ? -x : x);
    e.i32(0xc) = owner.i32(0xc)+(direction==2||direction==3 ? -y : y);
    e.u8(0x56) = static_cast<std::uint8_t>(direction);
    if (e.u64(kBeaten)==0||*reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(e.u64(kBeaten)))!=1) return;
    set_state(e, 0x60, kWaitDestroy);
    const Ent spawner = s3k_flame_mobile::explosion_spawner(e, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x7ca, 3, 2, w);
    e.u64(kExplosions) = spawner.address();
}

template <class W> inline void expressions(Ent e, int sprite, std::uint64_t beaten_at, std::uint64_t timer_at, int laughed, W& w) {
    constexpr int kIdle = 8, kSetLaugh = 9, kLaugh = 10, kHit = 11, kDefeated = 12;
    auto show = [&](int animation, bool force) { w.anim(e, sprite, eggman(w), animation, force, 0); };
    auto at_end = [&] { return e.i32(sprite+8)==e.u16(sprite+0x16)-1; };
    if (*reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(beaten_at))!=0||e.u16(0x3e)==0) {
        show(kDefeated, false);
        return;
    }
    const Ent player = w.entity(0);
    const bool hurt = player.u64(0xf0)==kPlayerHurt;
    std::int32_t timer;
    std::memcpy(&timer, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(timer_at)), 4);
    const int animation = e.u16(sprite+0xc);
    if (timer>0||animation==kSetLaugh) {
        if (timer<=0&&!at_end()) return;
        show(timer>0 ? kHit : kIdle, false);
        e.u8(laughed) = 0;
    } else if (e.u8(laughed)==0) {
        show(kIdle, false);
        if (!hurt||player.i32(0x1ac)>2) return;
        show(kLaugh, true);
        e.u8(laughed) = 1;
    } else {
        if (animation==kLaugh&&at_end()) show(kIdle, false);
        if (!hurt&&e.u16(sprite+0xc)!=kLaugh) e.u8(laughed) = 0;
    }
}
template <class W> inline void expressions(Ent e, W& w) { expressions(e, kEggman, e.u64(kBeaten), e.u64(kHitTimerAt), kLaughed, w); }

template <class W> inline void away(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
        case kWaitDestroy: {
            const std::uint64_t leave = e.u64(kMayLeave);
            if (leave!=0&&*reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(leave))==1) set_state(e, 0x60, kRise);
            break;
        }
        case kRise:
            if (e.i16(0xe)>w.screen(4)+e.i32(0x100)) {
                e.i16(0xe) -= 1;
                break;
            }
            set_state(e, 0x60, kLeave);
            e.u8(0x56) = 1;
            e.i32(0x18) = 0x30000;
            e.i32(0x1c) = 0;
            e.u16(0x70) = 0x100;
            e.u8(0x72) = 1;
            break;
        case kLeave:
            e.i32(8) += e.i32(0x18);
            e.i32(0xc) += e.i32(0x1c);
            e.u16(0x70) -= 1;
            if (e.i16(0x70)>=0||e.i16(0xa)<w.screen(8)+0x40+w.screen(0)) break;
            w.reset(entity_at(e.u64(kExplosions)));
            w.reset(e);
            break;
        default: break;
    }
}
template <class W> inline void update_sprites(Ent e, W& w) {
    w.process(e, kFlame);
    w.process(e, kEggman);
    if (e.u64(kHitTimerAt)==0) e.u64(kHitTimerAt) = e.address(kHitTimer);
    if (e.u64(kBeaten)==0) e.u64(kBeaten) = e.address(kNotBeaten);
    if (e.u8(kNoEggman)==0) expressions(e, w);
}
template <class W> inline void update(Ent e, W& w) {
    if (e.u64(kOwner)==0) {
        w.reset(e);
        return;
    }
    if (e.u64(0x60)!=kMain) away(e, w);
    if (e.i32(kHitTimer)>0) e.i32(kHitTimer) -= 1;
    update_sprites(e, w);
}
template <class W> inline void late_update(Ent e, W& w) {
    if (e.u64(0x60)==kMain&&next_state(e, 0x60)==kMain) main(e, w);
}

template <class W> inline void draw(Ent e, W& w) {
    auto odd = [](std::uint64_t at) { return (*reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(at))&1)!=0; };
    const bool bright = (e.u8(0x124)!=0||e.u8(kBlinks)!=0)&&((e.u8(kHitTimer)&1)!=0||(e.u64(kHitTimerAt)!=0&&odd(e.u64(kHitTimerAt))));
    auto colours = [&](int row) {
        for (int i = 0; i<16; ++i) w.palette(0, i, w.palette_entry(7, row+i));
    };
    if (e.u8(0x72)!=0) w.draw(e, kFlame);
    w.draw(e, kEggman);
    if (bright) colours(0xb0);
    w.draw(e, kBody);
    if (bright) colours(0xa0);
}

}  // namespace s3k_egg_mobile
