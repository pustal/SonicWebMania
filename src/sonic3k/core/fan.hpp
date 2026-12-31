// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hang_conveyor.hpp"

namespace s3k_fan {

using namespace s3k_raw;
using s3k_conveyor::contains;
using s3k_conveyor::point;
using s3k_conveyor::wrap;

constexpr std::uint64_t kUp = 0x1a0b90, kDown = 0x1a0760, kLeft = 0x1a08c0, kRight = 0x1a0a40, kOff = 0x1a0a10;
constexpr std::uint64_t kByTimer = 0x19f160, kByButton = 0x19efa0, kOffByButton = 0x19f460;
constexpr std::uint64_t kPlayerAir = 0x1e63a0, kPlayerStatic = 0x15fa20, kPlayerNotLifted = 0x298cf0, kBubbleBig = 0x1b93c0;
constexpr int kState = 0x60, kSwitch = 0x70, kSwitchToo = 0x80 /* nothing sets it here */, kType = 0x90, kActivation = 0x91, kDeactivation = 0x92, kSize = 0x94;
constexpr int kInterval = 0x96, kOffset = 0x98, kDuration = 0x9a, kTime = 0x9c, kTag = 0xa0, kLinks = 0xa8, kSprite = 0xc0, kSpin = 0xd0;
// The static's: the players lifted, the speed, the boxes (upwards, down, to the side, the player's), the sprites, the sound.
constexpr int kLifted = 4, kLift = 0xc, kUpBox = 0x10, kDownBox = 0x18, kSideBox = 0x20, kPlayerBox = 0x28, kSprites = 0x30, kSfx = 0x32,
              kSounds = 0x34, kHasSound = 0x5a;
constexpr int kBubblePush = 0xe4;   // a Water's, x and y

template <class W> inline int breath(W& w) { return w.sin256(w.zone().i32(0x14c)*2) >> 5; }
inline Box box_at(Static st, int off) {
    Box b;
    std::memcpy(&b, st.at(off), sizeof(b));
    return b;
}

inline void turn_on(Ent e) {
    const bool side = e.u8(0x56)!=0;
    set_state(e, kState, e.u8(kType)==0 ? (side ? kDown : kUp) : (side ? kRight : kLeft));
    e.u16(kTime) = static_cast<std::uint16_t>(e.u16(kDuration));
}
template <class W> inline void create(Ent e, W& w) {
    e.u8(0x5b) = 1;
    if (!w.in_game()) return;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u16(0x26) = static_cast<std::uint16_t>((e.u16(kSize)+0x10)*8);
    if (e.u8(kType)==0) e.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56)*2);
    if (e.u16(kSize)==0) e.u16(kSize) = 5;
    e.u16(kSize) = static_cast<std::uint16_t>(e.u16(kSize)*16+8);
    w.anim(e, kSprite, w.st(kFan).u16(kSprites), e.u8(kType), true, 0);
    e.u16(kSpin) = 0;
    set_state(e, kState, kOff);
    switch (e.u8(kActivation)) {
        case 0:
            turn_on(e);
            e.u16(kSpin) = 0x80;
            break;
        case 1: set_state(e, kSwitch, kByTimer); break;
        case 3:
            if (e.i32(kTag)>0) s3k_hcz::link_buttons(e, kLinks, e.i32(kTag), w);
            set_state(e, kSwitch, kByButton);
            break;
        default: break;
    }
    if (e.u8(kDeactivation)==1) {
        if (e.i32(kTag)>0) s3k_hcz::link_buttons(e, kLinks, e.i32(kTag), w);
        set_state(e, kSwitch, kOffByButton);   // instead of what turns it on
    }
}

template <class W> inline void run_switch(Ent e, std::uint64_t callback, W& w) {
    const bool off = e.u64(kState)==kOff;
    switch (callback) {
        case kByTimer:
            if (e.u16(kTime)==0) {
                if ((e.u16(kOffset)+w.zone().i32(0x14c))%static_cast<int>(e.u16(kInterval))!=0||!off) return;
                e.u8(0x54) = 2;
                turn_on(e);
                return;
            }
            e.u16(kTime) -= 1;
            if (e.u16(kTime)==0) set_state(e, kState, kOff);
            break;
        case kByButton:
            if (!off||!s3k_hcz::linked(e, kLinks)) return;
            e.u8(0x54) = 2;
            turn_on(e);
            break;
        case kOffByButton:
            if (off||!s3k_hcz::linked(e, kLinks)) return;
            e.u8(0x54) = 4;
            set_state(e, kState, kOff);
            break;
        default: break;
    }
}

/** tumbling, up to 2 px a frame at the rim and faster inside, a push along his way once a lift. */
template <class W> inline void lift(Ent e, W& w) {
    const Static st = w.st(kFan);
    st.i16(kUpBox+2) = static_cast<std::int16_t>(breath(w)-e.u16(kSize));
    st.i16(kUpBox+6) = 0x30;
    int index = 0;
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1 << (index++ & 31), animation = p.u16(0x144);
        if (p.u64(0xf0)==kPlayerStatic||animation==0x17||animation==0x18) return;
        Box b = box_at(st, kUpBox);
        if (animation==0x16) b.top = -0x18;
        if (w.touch_default(p, e, b)!=1||p.u64(0xf0)==kPlayerNotLifted) return;
        const bool wet = w.has(kWater)&&p.i32(0xc)>w.st(kWater).i32(4);
        w.anim(p, 0x138, p.u16(0x190), wet ? 0x1e : 0x1c, false, 1);
        if (!wet) p.u16(0x148) = 0x64;
        set_state(p, 0xf0, kPlayerAir);
        p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
        p.i32(0x50) = 0;
        const std::int32_t inside = wrap(static_cast<std::int64_t>(st.i16(kUpBox+2)*0x10000)-p.i32(0xc)+e.i32(0xc)) >> 4;
        const std::int32_t least = std::max<std::int32_t>(st.i32(kLift), inside);
        std::int32_t vy = p.i32(0x1c);
        if (vy>least) {
            vy = std::max(wrap(static_cast<std::int64_t>(vy)+(least >> 2)+(least >> 1)), least);
            p.i32(0x1c) = vy;
        }
        if (st.i32(kLifted) & bit) return;
        if (vy<0&&vy>-0x40000) p.i32(0x18) += p.i32(0x18) >> 5;
        st.i32(kLifted) |= bit;
    });
}
/** The three that push: @p to_side along x, else down by speed. */
template <class W> inline void push(Ent e, std::uint64_t state, W& w) {
    const Static st = w.st(kFan);
    const int box = state==kDown ? kDownBox : kSideBox;
    if (state==kDown) st.i16(kDownBox+6) = static_cast<std::int16_t>(e.u16(kSize)-breath(w));
    else st.i16(kSideBox) = static_cast<std::int16_t>(breath(w)-e.u16(kSize));
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kPlayerStatic||(p.u16(0x144)>=0x16&&p.u16(0x144)<=0x18)) return;
        const int wall = p.u8(0x5a);
        if ((state==kLeft&&wall==1)||(state==kRight&&(wall==1||wall==3))) return;
        if (w.touch_boxes(e, box_at(st, box), p, box_at(st, kPlayerBox))!=1) return;
        if (state==kDown) {
            const std::int32_t speed = wrap(static_cast<std::int64_t>(e.i32(0xc))-p.i32(0xc)+0xa00000) >> 4;
            if (p.i32(0x1c)<speed) p.i32(0x1c) += speed >> 5;
        } else {
            p.i32(8) += wrap(static_cast<std::int64_t>(e.i32(8))-p.i32(8)+(state==kLeft ? -0xa00000 : 0xa00000)) >> 4;
        }
    });
}
template <class W> inline void bubble(Ent e, W& w) {
    if (!w.has(kWater)||e.i32(0xc)<=w.st(kWater).i32(4)||(w.zone().i32(0x14c) & 3)!=0) return;
    Ent b = w.create(kWater, 7, e.i32(8), wrap(static_cast<std::int64_t>(e.i32(0xc))-0x100000));
    b.i32(0x44) = 0;
    b.i32(8) += w.rand_zone(-6, 7)*0x10000;
    const bool versus = w.scene(kSceneVersus)!=0;
    b.i32(0x1c) = versus ? -0x40000 : -0x80000;
    if (!versus) b.u16(0x118) = 0;
    b.u64(0x88) = 0;
    b.i32(0x90) = static_cast<std::int32_t>(b.i32(8));
}
template <class W> inline void run_state(Ent e, std::uint64_t callback, W& w) {
    switch (callback) {
        case kUp:
            lift(e, w);
            bubble(e, w);
            break;
        case kDown:
        case kLeft:
        case kRight: push(e, callback, w); break;
        case kOff:
            if (e.u16(kSpin)!=0) e.u16(kSpin) -= 2;
            return;
        default: return;
    }
    if (e.u16(kSpin)<0x80) e.u16(kSpin) += 4;
}
template <class W> inline void update(Ent e, W& w) {
    run_switch(e, next_state(e, kSwitch), w);
    run_switch(e, next_state(e, kSwitchToo), w);
    w.process(e, kSprite);
    run_state(e, next_state(e, kState), w);
}

/** What the wind of all fans does to a big bubble: to 2 px a frame, by 1/32 px. */
template <class W> inline void blow_bubble(Ent bubble, W& w) {
    const Static st = w.st(kFan);
    const auto at = point(bubble);
    std::int32_t x = 0, y = 0;
    w.each(kFan, false, [&](Ent e) {
        const auto far = static_cast<std::int16_t>(breath(w)-e.u16(kSize));
        const std::uint64_t state = e.u64(kState);
        st.i16(kUpBox+2) = far;
        if (state==kUp&&contains(e, box_at(st, kUpBox), at)) y -= 0x20000;
        st.i16(kDownBox+2) = far;
        if (state==kDown&&contains(e, box_at(st, kDownBox), at)) y += 0x20000;
        st.i16(kSideBox) = far;
        if (state==kLeft&&contains(e, box_at(st, kSideBox), at)) x -= 0x20000;
        if (state==kRight&&contains(e, box_at(st, kSideBox), at)) x += 0x20000;
    });
    int off = kBubblePush;
    for (std::int32_t to : {x, y}) {
        to = std::clamp(to, -0x20000, 0x20000);
        const std::int32_t now = bubble.i32(off);
        bubble.i32(off) = now<to ? std::min(now+0x800, to) : std::max(now-0x800, to);
        off += 4;
    }
}
template <class W> inline void static_update(W& w) {
    const Static st = w.st(kFan);
    st.i32(kLifted) = 0;
    w.each(kWater, false, [&](Ent b) {
        if (b.u64(0x60)==kBubbleBig&&b.u8(0xe0)!=0) blow_bubble(b, w);
    });
    w.each(kHangConveyor, false, [&](Ent c) {
        if (c.u8(s3k_conveyor::kRiders)==0) return;
        w.each(kPlayer, false, [&](Ent p) {
            const int slot = w.slot(p);
            if ((c.u8(s3k_conveyor::kRiders) & (1 << slot))==0) return;
            bool blown = false;
            w.each(kFan, false, [&](Ent e) -> bool {
                st.i16(kUpBox+2) = static_cast<std::int16_t>(breath(w)-e.u16(kSize));
                blown = e.u64(kState)==kUp&&w.check(kTouch, p, e, box_at(st, kUpBox))!=0;
                return !blown;
            });
            const int at = s3k_conveyor::kBlown+4*slot;
            if (blown&&c.i32(at)<0xc) c.i32(at) += 1;
            if (!blown&&c.i32(at)>0) c.i32(at) -= 1;
        });
    });
    if (st.u8(kHasSound)==0) return;
    int near_by = 0;
    w.each(kFan, false, [&](Ent e) {
        const int tile = w.tile_at(w.ground_layer(), e.i32(8) >> 20, e.i32(0xc) >> 20);
        if (e.u64(kState)!=0&&e.u64(kState)!=kOff&&tile==0xffff&&w.on_screen(e, 0x400000, 0x400000)) ++near_by;
    });
    if (near_by!=0&&st.u8(kSounds)==0) {
        w.play_loop(st.u16(kSfx), 0x921c);
        st.u8(kSounds) = 1;
    } else if (near_by==0&&st.u8(kSounds)!=0) {
        w.stop(st.u16(kSfx));
        st.u8(kSounds) = 0;
    }
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kFan);
    st.u16(kSprites) = w.sprites("Fan.bin");
    for (int off : {0x5c, 0x60}) st.i32(off) = 0;
    for (int off : {0x58, 0x59}) st.u8(off) = 0;
    st.u8(kHasSound) = 1;
    st.i16(kUpBox) = -0x18;
    st.i16(kUpBox+4) = 0x18;
    st.u8(8) = 0x14;
    st.i32(kLift) = -0x20000;
    const Box down{-0x10, -0xa0, 0x10, 0x20}, side{-0x70, -0x18, 0x20, 0x18}, player{-1, -1, 1, 1};
    std::memcpy(st.at(kDownBox), &down, sizeof(down));
    std::memcpy(st.at(kSideBox), &side, sizeof(side));
    std::memcpy(st.at(kPlayerBox), &player, sizeof(player));
    st.u16(kSfx) = w.sfx("3K_HCZ/SmallFan.wav");
    st.u8(2) = 1;
}
inline void static_load(Static st) {
    std::memset(st.p, 0, 0x68);
    st.i32(kSprites) = -1;
}

}  // namespace s3k_fan
