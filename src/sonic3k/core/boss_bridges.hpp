// Sonic 3 & Knuckles (Sonic Origins): the bridges at Angel Island Act 2's end. The BossBridge pieces carry the player
// before the end boss and burn away one after the other when its flame falls on the first; the DrawBridge is let down by the
// Button beside it and breaks when Knuckles sinks it.
//
// Both on raw entities (raw_entity.hpp); w is the engine side (raw_world.hpp shows its calls).
#pragma once

#include "raw_entity.hpp"

namespace s3k_boss_bridges {

using namespace s3k_raw;

constexpr std::uint64_t kBossInit = 0x26ecb0, kBossMain = 0x26ebe0, kBossBurning = 0x26ea80;
constexpr std::uint64_t kDrawInit = 0x2df5e0, kDrawMain = 0x2df4b0, kDrawDropLeft = 0x2deee0, kDrawDropRight = 0x2deff0;
constexpr std::uint64_t kDrawFlatLeft = 0x2df260, kDrawFlatRight = 0x2df390, kDrawFalling = 0x2df100;

// The statics: +4 the sprites (both the zone's BossBridge.bin), the sounds.
constexpr int kBossSfxBreak = 6;                               // Stage/LedgeBreak3.wav
constexpr int kDrawSfxExplode = 6, kDrawSfxOpen = 8, kDrawSfxStop = 0xa;
constexpr int kDrawDelays = 0xc;                               // twelve bytes: each piece's frames until it explodes
constexpr std::uint8_t kDelays[12] = {14, 12, 16, 8, 2, 4, 10, 6, 14, 12, 16, 8};

inline void draw_static_load(Static st) {
    st.i32(0) = 0;
    for (int i = 4; i<0xc; ++i) st.u8(i) = 0xff;
    for (int i = 0; i<12; ++i) st.u8(kDrawDelays+i) = kDelays[i];
}

/** All players against a box of the bridge. */
template <class W> inline void carry(Ent e, Box box, W& w) {
    w.each(kPlayer, true, [&](Ent p) { w.check(kSolid, p, e, box); });
}

template <class W> inline void boss_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25f);
    if (w.in_game()) set_state(e, 0x60, kBossInit);
}

template <class W> inline void boss_main(Ent e, W& w) { carry(e, Box{-16, -8, 16, 8}, w); }

template <class W> inline void boss_burning(Ent e, W& w) {
    const Static st = w.st(kBossBridge);
    e.i32(0xb0) += 1;
    if (e.i32(0xb0)<0) {
        boss_main(e, w);
    } else {
        w.process(e, 0x90);
        e.i32(0xc) += e.i32(0x1c);
        e.i32(0x1c) += 0x3800;
        const std::int32_t timer = e.i32(0xb0);
        if (timer==0) {
            w.anim(e, 0x90, st.u16(4), 2, false, 0);
            w.play(st.u16(kBossSfxBreak));
        } else if (timer>=8) {
            const Ent next = w.entity(w.slot(e)+1);
            if (w.is(next, kBossBridge)) {
                next.u8(0x54) = 2;
                w.anim(next, 0x90, st.u16(4), 2, false, 0);
                set_state(next, 0x60, kBossBurning);
            }
        }
    }
    if (!w.on_screen(e)) w.reset(e);
}

template <class W> inline void boss_update(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
    case kBossInit:
        w.anim(e, 0x70, w.st(kBossBridge).u16(4), 0, true, e.u8(0xb4));
        set_state(e, 0x60, kBossMain);
        break;
    case kBossMain: boss_main(e, w); break;
    case kBossBurning: boss_burning(e, w); break;
    }
}

template <class W> inline void draw_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x2000000;
    e.i32(0x24) = 0x1000000;
    e.u8(0x57) = w.zone().u8(0x25f);
    e.i32(0x28) = 0x100;   // upright
    if (w.in_game()) set_state(e, 0x60, kDrawInit);
    else w.anim(e, 0x70, w.st(kDrawBridge).u16(4), 1, false, 0);
}

/** the bridge breaks into twelve pieces, each falling after its delay. */
template <class W> inline void explode(Ent e, W& w) {
    const Static st = w.st(kDrawBridge);
    for (int i = 0; i<12; ++i) {
        const Ent piece = w.create(kDrawBridge, 0, e.i32(8)-0xc00000+i*0x100000, e.i32(0xc));
        w.anim(piece, 0x70, st.u16(4), 1, false, 0);
        set_state(piece, 0x60, kDrawFalling);
        piece.i32(0x90) = st.u8(kDrawDelays+i);
        piece.u8(0x54) = 2;
    }
    w.play(st.u16(kDrawSfxExplode));
    e.u8(0x5d) = 0;
    set_state(e, 0x60, 0);
}

template <class W> inline void draw_main(Ent e, W& w) {
    const Ent button = w.entity(w.slot(e)-1);
    if (w.is(button, kButton)&&button.i32(0x74)!=0) {
        set_state(e, 0x60, e.u8(0x56)==1 ? kDrawDropRight : kDrawDropLeft);
        e.u8(0x54) = 2;
        w.play(w.st(kDrawBridge).u16(kDrawSfxOpen));
    }
    carry(e, Box{-8, -200, 8, -8}, w);
}

constexpr Box kFlatLeft{-200, -8, 8, -8}, kFlatRight{-8, -8, 200, -8};

template <class W> inline void drop(Ent e, bool right, W& w) {
    const std::int32_t angle = e.i32(0x28);
    if (right ? angle>0x80 : angle<0x180) {
        e.i32(0x28) = right ? angle-4 : angle+4;
    } else {
        const Static st = w.st(kDrawBridge);
        set_state(e, 0x60, right ? kDrawFlatRight : kDrawFlatLeft);
        w.stop(st.u16(kDrawSfxOpen));
        w.play(st.u16(kDrawSfxStop));
    }
    carry(e, right ? kFlatRight : kFlatLeft, w);
}

template <class W> inline void flat(Ent e, bool right, W& w) {
    bool ends = false;
    if (e.i32(0x90)==1) explode(e, w);
    else ends = w.scene(kSceneMode34f8)!=0;
    w.each(kPlayer, true, [&](Ent p) {
        w.check(kSolid, p, e, right ? kFlatRight : kFlatLeft);
        if (ends&&e.i32(0x38)==0&&p.i32(0x50)!=0) {
            w.run_zone_state(e);
            e.i32(0x38) = 1;
        }
    });
}

template <class W> inline void falling(Ent e, W& w) {
    e.i32(0xc) += e.i32(0x1c);
    if (e.i32(0x90)>0) {
        carry(e, Box{-8, -8, 8, 8}, w);
        e.i32(0x90) -= 1;
        if (e.i32(0x90)==0) w.create(kExplosion, 1, e.i32(8), e.i32(0xc)).u8(0x57) = w.zone().u8(0x25f);
    } else {
        e.i32(0x1c) += 0x3800;
    }
    if (!w.on_screen(e)) w.reset(e);
}

template <class W> inline void draw_update(Ent e, W& w) {
    switch (next_state(e, 0x60)) {
    case kDrawInit:
        w.anim(e, 0x70, w.st(kDrawBridge).u16(4), 1, false, 0);
        set_state(e, 0x60, kDrawMain);
        break;
    case kDrawMain: draw_main(e, w); break;
    case kDrawDropLeft: drop(e, false, w); break;
    case kDrawDropRight: drop(e, true, w); break;
    case kDrawFlatLeft: flat(e, false, w); break;
    case kDrawFlatRight: flat(e, true, w); break;
    case kDrawFalling: falling(e, w); break;
    }
}

template <class W> inline void draw_draw(Ent e, W& w) {
    if (e.u64(0x60)==kDrawFalling) {
        w.draw(e, 0x70);
        return;
    }
    for (int i = 1; i<=12; ++i)
        w.draw_at(e, 0x70, static_cast<std::int32_t>(e.i32(8)+w.sin512(e.i32(0x28))*0x800*i),
                  static_cast<std::int32_t>(e.i32(0xc)+w.cos512(e.i32(0x28))*0x800*i));
}

}  // namespace s3k_boss_bridges
