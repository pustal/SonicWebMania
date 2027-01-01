// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "icz_ice.hpp"

namespace s3k_icz {

constexpr int kTrampSprites = 4, kTrampStatic = 6;
constexpr int kTrampState = 0x60, kTrampCollide = 0x70, kTrampMost = 0x84, kTrampGain = 0x88, kTrampStart = 0xa0, kTrampAt = 0xa8, kTrampCarries = 0xb4,
              kTrampOn = 0xc4, kTrampShown = 0xd0, kTrampLinks = 0xf6, kTrampLinkOff = 0xf8, kTrampThrown = 0xfc, kTrampSpeeds = 0x10c;
constexpr std::uint64_t kTrampBegins = 0x22b730, kTrampSwings = 0x22b4b0, kTrampStood = 0x22ae60, kPlayerInAir = 0x1e63a0;
constexpr int kTrampKind = 0x13, kThrownTime = 8, kThrownAnimation = 0x11, kTrampStep = 0xc;
constexpr bool is_trampoline_state(std::uint64_t state) { return state==kTrampBegins||state==kTrampSwings||state==kTrampStood; }

template <class W> inline void trampoline_stage_load(W& w) { w.st(kTrampoline).u16(kTrampSprites) = w.sprites("Trampoline.bin"); }
template <class W> inline void trampoline_create(Ent e, std::int64_t data, W& w) {
    e.i32(0x80) = kTrampKind;
    e.u8(0x95) = 4;
    w.platform_create(e);
    set_state(e, kTrampCollide, kTrampStood);
    if (!w.in_game()) return;
    if (data!=0) e.i32(0x80) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    keep_place(e, kTrampStart);
    set_state(e, kTrampState, kTrampBegins);
    w.anim(e, kTrampShown, w.st(kTrampoline).u16(kTrampSprites), 0, true, 0);
}
template <class W> inline void trampoline_update(Ent e, W& w) {
    w.platform_update(e);
    if (e.u8(0x54)!=2||w.start_on_screen(e, kTrampAt)||w.start_on_screen(e, kTrampStart)) return;
    for (int k : {0, 4}) {
        const std::int32_t at = e.i32(kTrampStart+k);
        e.i32(kTrampAt+k) = at;
        e.i32(8+k) = at;
    }
    set_state(e, kTrampState, kTrampBegins);
    e.u64(0x18) = 0;
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
}
template <class W> inline void trampoline_draw(Ent e, W& w) {
    const int sprites = w.st(kTrampoline).u16(kTrampSprites);
    const int middle = w.frame_width(e, kTrampShown, sprites)/2;
    w.anim(e, kTrampShown, sprites, 1, true, 0);
    const int link = w.frame_width(e, kTrampShown, sprites)/2;
    e.i32(kTrampMost) = 0x90000;
    e.i32(kTrampGain) = 0x80000;
    e.u16(kTrampLinks) = 3;
    e.u16(kTrampLinkOff) = kTrampStep;
    std::uint32_t left = e.u32(kTrampAt)-(static_cast<std::uint32_t>(link+middle)<<16), right = e.u32(kTrampAt)+(static_cast<std::uint32_t>(link+middle)<<16);
    std::int32_t y = e.i32(kTrampAt+4);
    const std::int32_t step = low32(std::int64_t{y}-e.i32(kTrampStart+4))/2;
    for (int i = 0; i<3; ++i) {
        for (std::uint32_t x : {left, right}) w.draw_at(e, kTrampShown, static_cast<std::int32_t>(x), y);
        left -= kTrampStep*0x10000;
        right += kTrampStep*0x10000;
        y = low32(std::int64_t{y}-step);
    }
    w.anim(e, kTrampShown, sprites, 0, true, 0);
    w.draw_at(e, kTrampShown, e.i32(kTrampAt), e.i32(kTrampAt+4));
}
/** Those who rolled onto it fly off. */
template <class W> inline void trampoline_throw(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const unsigned bit = 1u<<(p.u8(0x196) & 31);
        if ((e.u8(kTrampOn) & bit)==0) return;
        p.i32(0x1c) += (std::int64_t{e.i32(0x1c)}-e.i32(kTrampGain)/20)*2;
        w.anim(p, 0x138, p.u16(0x190), kThrownAnimation, true, 0);
        set_state(p, 0xf0, kPlayerInAir);
        e.i32(kTrampThrown+4*p.u16(0x196)) = kThrownTime-1;
        e.u8(kTrampOn) &= static_cast<int>(~bit);
    });
    e.i32(0x1c) = 0;
}
template <class W> inline void trampoline_swing(Ent e, W& w) {
    const std::int32_t gain = e.i32(kTrampGain)/16, most = e.i32(kTrampMost), before = e.i32(kTrampAt+4), came = e.i32(0x1c);
    const bool stood = (e.u8(kTrampOn) & 1)!=0;
    const std::int32_t rest = low32(std::int64_t{e.i32(kTrampStart+4)}+(stood ? 0x80000 : 0));
    const auto within = [&](std::int32_t v) {
        if (v<-most) v = -most;
        return v>most ? most : v;
    };
    std::int32_t speed = within(came);
    if (before>rest) speed = low32(std::int64_t{speed}-gain);
    else if (before<rest) speed = low32(std::int64_t{speed}+gain);
    speed = within(speed);
    e.i32(0x1c) = speed;
    e.i32(kTrampAt) += e.i32(0x18);
    e.i32(kTrampAt+4) += speed;
    const std::int32_t edge = low32(std::int64_t{e.i32(kTrampStart+4)}-0x40000);
    if (stood&&came>>16<=-2&&e.i32(kTrampAt+4)<edge&&before>=edge) trampoline_throw(e, w);
    // As it swings through its middle it is slower, and at rest at last.
    const std::int32_t now = e.i32(kTrampAt+4);
    if (now<rest&&before>=rest) {
        e.i32(0x1c) += std::int64_t{gain}*2;
        if (e.i32(0x1c)<-0x8000) return;
    } else if (now>rest&&before<=rest) {
        e.i32(0x1c) -= std::int64_t{gain}*2;
        if (e.i32(0x1c)>0x8000) return;
    } else {
        return;
    }
    e.i32(0x1c) = 0;
    e.i32(kTrampAt+4) = rest;
}
/** A player just thrown ends the round for those behind him, as in the original. */
template <class W> inline void trampoline_stood(Ent e, W& w) {
    const int before = e.u8(kTrampOn);
    e.u8(kTrampOn) = 0;
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p), timer = kTrampThrown+4*slot, speed = kTrampSpeeds+8*slot+4;
        const int bit = static_cast<int>(1u<<(slot & 31));
        if (e.i32(timer)>0) {
            if (e.i32(timer)==kThrownTime&&p.i32(0x1c)==0) {
                p.i32(0xc) += e.i32(speed);
                p.i32(0x1c) = static_cast<std::int32_t>(e.i32(speed));
            }
            e.i32(timer) -= 1;
            return false;
        }
        e.i32(speed-4) = static_cast<std::int32_t>(p.i32(0x18));
        e.i32(speed) = static_cast<std::int32_t>(p.i32(0x1c));
        if (e.i32(timer)==0) {
            const std::int32_t carried = e.i32(kTrampCarries);
            if ((w.scene(kSceneUpsideDown) & 0xff)==0 ? carried<0 : carried>0) p.i32(0x1c) -= carried;
            if (w.check(kPlatform, p, e, w.hitbox(e, kTrampShown))==1) w.platform_stood(e, p, slot, before);
            else p.i32(0x1c) = static_cast<std::int32_t>(e.i32(speed));
        }
        const bool leads = p.u16(0x196)==0;
        if ((before & bit)==0) {
            if ((e.u8(kTrampOn) & bit)!=0&&leads) e.i32(0x1c) = static_cast<std::int32_t>(e.i32(speed));
            return true;
        }
        if (p.u16(0x144)!=0xf||p.i32(0x2b8)==0) return true;
        const std::int64_t fell = p.i32(0x1c);
        if (e.i32(0x1c)<=0) {
            const std::int64_t swing = e.i32(0x1c);
            p.i32(0x1c) = low32(e.i32(speed)+swing);
            e.u8(kTrampOn) &= ~bit;
            e.i32(timer) = kThrownTime;
            e.i32(speed) = static_cast<std::int32_t>(p.i32(0x1c));
        }
        if (leads&&e.i32(0x1c)>=0) e.i32(0x1c) = static_cast<std::int32_t>((fell<0 ? -fell : fell)*2/3);
        return true;
    });
}
template <class W> inline void trampoline_state(Ent e, std::uint64_t state, W& w) {
    if (state==kTrampSwings) trampoline_swing(e, w);
    else if (state==kTrampStood) trampoline_stood(e, w);
    else if (state==kTrampBegins) {
        set_state(e, kTrampState, kTrampSwings);
        e.u8(0x5d) = 1;
        e.u8(0x54) = 2;
    }
}

}  // namespace s3k_icz
