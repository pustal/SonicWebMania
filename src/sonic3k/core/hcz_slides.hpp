// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hang_conveyor.hpp"

namespace s3k_slides {

using namespace s3k_raw;
using s3k_conveyor::wrap;

constexpr int kPlayerState = 0xf0, kSprite = 0x138, kFrames = 0x190, kGroundSpeed = 0x34, kGround = 0x50, kSide = 0x56;
constexpr std::uint64_t kSliding = 0x1b48b0, kInTube = 0x15fa20, kPlayerRoll = 0x1eba50, kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0;
constexpr std::uint64_t kPlayerHurt = 0x1eaa20, kPlayerDrown = 0x1e7ac0;

template <class W> inline void animate(Ent p, int animation, W& w) { w.anim(p, kSprite, p.u16(kFrames), animation, false, 0); }

// --- SlideTrigger ---
constexpr int kRangeX = 0x62, kRangeY = 0x66, kKind = 0x68, kPlane = 0x69, kLimit = 0x6a, kState = 0x70;   // the range's pixels
constexpr int kSlideSfx = 6, kOnSlide = 8, kSlideOf = 0xa;   // the static's: the players by bits, their triggers' slots
constexpr std::uint64_t kWater = 0x1b4be0, kSand = 0x1b4a60;

inline void trigger_static_load(Static st) {
    for (int off = 0; off<0x12; off += 2) st.u16(off) = 0;
    st.i32(4) = -1;
}
template <class W> inline void trigger_stage_load(W& w) {
    const Static st = w.st(kSlideTrigger);
    st.u16(4) = w.sprites_of("Editor/EditorIcons.bin");
    for (const char* folder : {"3K_SPZ1", "3K_SPZ2", "M3K_SPZ1", "BR9_3K_SPZ2"})
        if (w.is_folder(folder)) {
            st.u16(kSlideSfx) = w.sfx("Stage/LightSlide.wav");
            break;
        }
}
template <class W> inline void trigger_create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    const int kind = e.u8(kKind);
    if (kind<2) set_state(e, kState, kind==0 ? kWater : kSand);
}
template <class W> inline void trigger_update(Ent e, W& w) {
    if (next_state(e, kState)!=kWater) return;
    const auto half = [e](int off, int sign) { return static_cast<std::int16_t>(e.i16(off)/2*sign); };
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p), plane = e.u8(kPlane);
        if (plane>1&&p.u8(0x59)!=(plane & 1)) return;
        if (p.i32(kGround)==0) return;
        if (w.check(kTouch, p, e, {half(kRangeX, -1), half(kRangeY, -1), half(kRangeX, 1), half(kRangeY, 1)})==0) return;
        const Static st = w.st(kSlideTrigger);
        st.u16(kSlideOf+2*slot) = static_cast<std::uint16_t>(w.slot(e));
        st.u8(kOnSlide) |= 1 << slot;
    });
}

/** The players' speed towards the slide's: @p back the first frame's, which pulls one who goes against it round. */
inline void first_push(Ent p, int limit) {
    const Ref<std::int32_t> speed = p.i32(kGroundSpeed);
    const int pixels = p.i16(kGroundSpeed+2);
    if (limit>0) {
        if (pixels>=limit) return;
        speed += 0x4000;
        if (speed<=0) speed = limit<8 ? speed/2 : 0;
    } else {
        if (pixels<=limit) return;
        speed -= 0x4000;
        if (speed>=0) speed = limit>-8 ? speed/2 : 0;
    }
}
template <class W> inline void trigger_static_update(W& w) {
    const Static st = w.st(kSlideTrigger);
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p), bit = 1 << slot;
        if ((st.u8(kOnSlide) & bit)==0) {
            if (p.u64(kPlayerState)!=kSliding) return;
            if (p.i32(kGround)!=0) {
                set_state(p, kPlayerState, kPlayerGround);
                animate(p, 5, w);
            } else {
                set_state(p, kPlayerState, kPlayerAir);
            }
            p.i32(0x2a4) = 5;
            return;
        }
        const Ent e = w.entity(st.u16(kSlideOf+2*slot));
        const std::uint64_t state = p.u64(kPlayerState);
        if (state==kPlayerHurt||state==kPlayerDrown) {
            st.u8(kOnSlide) &= ~bit;
            return;
        }
        if (state!=kSliding) {
            w.leave_super(p);
            set_state(p, kPlayerState, kSliding);
            set_state(p, 0x110, 0);
            animate(p, e.u64(kState)==kSand ? 0x36 : 0x35, w);
            first_push(p, e.i8(kLimit));
            return;
        }
        const Ref<std::int32_t> speed = p.i32(kGroundSpeed);
        int limit = e.i8(kLimit);
        if (e.u8(kPlane)==1&&p.u8(0x59)!=1) limit = static_cast<std::int8_t>(-limit);
        const int pixels = p.i16(kGroundSpeed+2);
        if (limit>0) {
            if (pixels<limit) speed += 0x4000;
        } else if (pixels>limit) {
            speed -= 0x4000;
        }
        if (e.u8(kKind)==0) speed += wrap(static_cast<std::int64_t>(w.sin256(p.i32(0x28)))*0x2000) >> 8;
        p.u8(kSide) = speed<=0;
    });
    const int sfx = st.u16(kSlideSfx);
    const bool playing = w.sfx_playing(sfx);
    if (st.u8(kOnSlide)!=0) {
        if (!playing) w.play_loop(sfx, 0xf40);
    } else if (playing) {
        w.stop(sfx);
    }
    st.u8(kOnSlide) = 0;
}
/** a player on a slide. */
template <class W> inline void sliding(Ent p, W& w) {
    p.i32(0x2a4) = 1;
    w.ground_move(p);
    if (p.i32(0x2b8)!=0) w.jump(p);
}

// --- TwistingSlide ---
constexpr int kType = 0x60, kLength = 0x64, kInside = 0x68, kPlace = 0x6c, kUpper = 0x7c, kLower = 0x80;
constexpr int kEntry = 0x84, kExit = 0x8c, kWhole = 0x94;
enum Type : int { kTop, kStraight, kTwist, kEnd };

inline void put_box(Ent e, int off, int left, int top, int right, int bottom) {
    e.i16(off) = static_cast<std::int16_t>(left);
    e.i16(off+2) = static_cast<std::int16_t>(top);
    e.i16(off+4) = static_cast<std::int16_t>(right);
    e.i16(off+6) = static_cast<std::int16_t>(bottom);
}
template <class W> inline void tube_boxes(Ent e, W& w) {
    switch (static_cast<int>(e.u8(kType))) {
        case kTop: {
            const int x = w.cos256(0x30)*-0x28 >> 8;
            put_box(e, kEntry, x-4, -0x2e, x+4, -0x26);
            put_box(e, kWhole, -0x38, -0x78, 0x38, 0x78);
            break;
        }
        case kStraight:
        case kTwist: put_box(e, kWhole, -0x84, -0xc4, 0x84, 0xc4); break;
        case kEnd: {
            const int length = e.i32(kLength), half = length >> 1, third = length/3;
            put_box(e, kExit, third-4, half-4, third+4, half+4);
            put_box(e, kWhole, -third, -half, third, half);
            break;
        }
        default: break;
    }
}
template <class W> inline void tube_create(Ent e, W& w) {
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    const int type = e.u8(kType);
    if (type>kEnd) return;
    std::int32_t up = 0xc00000, down = 0xc00000;
    e.i32(0x20) = type==kStraight ? 0xc00000 : 0x800000;
    e.i32(0x24) = 0xc00000;
    if (type==kTop) {
        e.i32(0x24) = 0x780000;
        up = 0x4a0000;
        down = 0x780000;
    } else if (type==kEnd) {
        up = down = wrap(static_cast<std::int64_t>(e.i32(kLength))*0x8000);
    }
    e.i32(kUpper) = wrap(static_cast<std::int64_t>(e.i32(0xc))-up);
    e.i32(kLower) = wrap(static_cast<std::int64_t>(e.i32(0xc))+down);
    tube_boxes(e, w);
}
template <class W> inline void tube_stage_load(W& w) {
    const Static st = w.st(kTwistingSlide);
    st.i32(4) = -1;
    st.i32(8) = 0x10001;
}

/** The player's place on the path, by the tube's type. */
template <class W> inline void tube_put(Ent e, Ent p, int type, std::int32_t place, W& w) {
    const int way = e.u8(kSide)!=0 ? -1 : 1;
    std::int64_t x = 0, y = 0;
    const auto swing = [&](std::int32_t angle) { return static_cast<std::int64_t>(w.cos256(angle))*-0x2800; };
    switch (type) {
        case kTop: {
            const bool wide = wrap(static_cast<std::int64_t>(place)*0xdd)>=0x3fc0;
            x = swing((wrap(static_cast<std::int64_t>(place)*(wide ? 0xaa : 0xdd)) >> 8)+0xc0);
            y = -0x4a0000;
            break;
        }
        case kStraight:
            x = static_cast<std::int64_t>(place)*0xaa00-0x800000;
            y = -0xc00000;
            break;
        case kTwist:
            x = swing((wrap(static_cast<std::int64_t>(place)*0xaa) >> 8)+0x40);
            y = -0xc00000;
            break;
        default:
            x = static_cast<std::int64_t>(place)*0xaa00-static_cast<std::int64_t>(e.i32(kLength)/3)*0x10000;
            y = -static_cast<std::int64_t>(e.i32(kLength))*0x8000;
            break;
    }
    p.i32(8) = wrap(e.i32(8)+way*x);
    p.i32(0xc) = wrap(e.i32(0xc)+y+static_cast<std::int64_t>(place)*0x10000);
}
/** Out at one of its ends, rolling. */
template <class W> inline void tube_leave(Ent e, Ent p, int bit, int mode, int angle, W& w) {
    e.i32(kInside) &= ~bit;
    set_state(p, kPlayerState, kPlayerRoll);
    p.u8(0x5a) = static_cast<std::uint8_t>(mode);
    p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    if (mode==2) p.i32(kGround) = 1;
    p.i32(0x28) = angle;
}
/** One frame along the path. */
template <class W> inline void tube_move(Ent e, Ent p, int slot, std::int32_t from_x, std::int32_t from_y, W& w) {
    const Ref<std::int32_t> speed = p.i32(kGroundSpeed);
    const bool reverse = e.u8(kSide)!=0;
    const std::int32_t down = reverse ? wrap(-static_cast<std::int64_t>(speed)) : static_cast<std::int32_t>(speed);
    e.i32(kPlace+4*slot) += w.sin256(0x28)*(down >> 16) >> 8;
    const int push = w.cos256(0x28)*5*(speed>0 ? 16 : 4);
    speed += reverse ? -push : push;
    if (reverse ? speed<-0x180000 : speed>0x180000) speed = reverse ? -0x180000 : 0x180000;

    const Ref<std::uint16_t> pace = p.u16(0x148);
    if (p.i32(0x1a8)==2) {
        pace = 0x78;
    } else {
        const std::int32_t fast = wrap(speed<0 ? -static_cast<std::int64_t>(speed) : static_cast<std::int64_t>(speed));
        pace = static_cast<std::uint16_t>(wrap(fast*0xf0LL)/0x60000+0x30);
    }
    if (pace>0xf0) pace = 0xf0;

    const std::int32_t dx = wrap(static_cast<std::int64_t>(p.i32(8))-from_x), dy = wrap(static_cast<std::int64_t>(p.i32(0xc))-from_y);
    if (dx==0||dy==0) return;
    const int angle = speed>0 ? w.atan2(dx, dy) : w.atan2(wrap(-static_cast<std::int64_t>(dx)), wrap(-static_cast<std::int64_t>(dy)));
    p.i32(0x28) = angle;
    p.i32(0x30) = 2*angle;
}
template <class W> inline void tube_update(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int slot = w.slot(p), bit = 1 << slot, type = e.u8(kType);
        const std::int32_t from_x = p.i32(8), from_y = p.i32(0xc);
        const Ref<std::int32_t> inside = e.i32(kInside), place = e.i32(kPlace+4*slot), speed = p.i32(kGroundSpeed);
        const bool reverse = e.u8(kSide)!=0;
        if (p.u64(kPlayerState)!=kInTube) inside &= ~bit;
        if (w.check(kTouch, p, e, w.box_at(e.address(kWhole)))!=1||p.i32(0xc)<e.i32(kUpper)||p.i32(0xc)>e.i32(kLower)) {
            inside &= ~bit;
            return;
        }
        if (type>kEnd) {
            if ((inside & bit)!=0) tube_move(e, p, slot, from_x, from_y, w);
            return;
        }
        const std::int32_t top = type==kTop ? 0x4a0000 : type==kEnd ? wrap(static_cast<std::int64_t>(e.i32(kLength))*0x8000) : 0xc00000;
        const auto find_place = [&] {
            place = wrap(static_cast<std::int64_t>(p.i32(0xc))-e.i32(0xc)+top) >> 16;
            inside |= bit;
        };
        const auto down = [&] { return reverse ? speed<0 : speed>0; };
        const auto up = [&] { return reverse ? speed>0 : speed<0; };
        if (p.u64(kPlayerState)==kInTube) {
            if ((inside & bit)==0) find_place();   // from the piece before
            tube_put(e, p, type, place, w);
            if (type==kTop&&up()&&w.check(kTouch, p, e, w.box_at(e.address(kEntry)))==1) {
                tube_leave(e, p, bit, 2, reverse ? 0x90 : 0x70, w);
                return;
            }
            if (type==kEnd&&down()&&w.check(kTouch, p, e, w.box_at(e.address(kExit)))==1) {
                tube_leave(e, p, bit, 3, reverse ? 0xd8 : 0x28, w);
                return;
            }
        } else if (type==kTop||type==kEnd) {
            if (p.i32(kGround)!=1||!(type==kTop ? down() : up())) return;
            if (w.check(kTouch, p, e, w.box_at(e.address(type==kTop ? kEntry : kExit)))!=1) return;
            p.i32(0x48) = 0;
            set_state(p, kPlayerState, kInTube);
            set_state(p, 0x100, 0);
            set_state(p, 0x110, 0);
            p.i32(0x18) = 0;
            p.i32(0x1c) = 0;
            animate(p, 0xf, w);
            find_place();
        }
        if ((inside & bit)!=0) tube_move(e, p, slot, from_x, from_y, w);
    });
}

}  // namespace s3k_slides
