// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <initializer_list>

#include "raw_entity.hpp"

namespace s3k_hcz {

using namespace s3k_raw;

constexpr std::uint64_t kPlayerAir = 0x1e63a0, kPlayerHurt = 0x1eaa20, kPlayerHoldRespawn = 0x1ea790, kPlayerBreakBar = 0x145130,
                        kPlayerGlideLeft = 0x1e9290, kPlayerGlideRight = 0x1e9930;
constexpr std::uint64_t kCarriedDown = 0x197740, kCarriedLeft = 0x197820, kCarriedRight = 0x197900, kCarriedUp = 0x1979e0;
constexpr std::uint64_t kFloatLeft = 0x1981a0, kFloatRight = 0x1985c0, kFloatUp = 0x1989c0, kFloatDown = 0x197c90, kPushLeft = 0x198ee0,
                        kPushRight = 0x1991c0, kPushUp = 0x199320, kPushDown = 0x198d80, kWind = 0x199480;
constexpr std::uint64_t kTriggerFall = 0x14b8a0;
constexpr std::uint64_t kFloodWait = 0x1498d0, kFlood = 0x149790, kFanWait = 0x149c10, kFanFall = 0x149bd0;

// The Current's fields.
constexpr int kCurState = 0x60, kCurType = 0x70, kCurWidth = 0x74, kCurHeight = 0x78, kCurStrength = 0x7c, kCurSpeedX = 0x80, kCurSpeedY = 0x84,
              kCurBox = 0x88, kCurPlayers = 0x90, kCurEntered = 0x94, kCurTag = 0xb4, kCurLinks = 0xb8, kCurActive = 0xd0, kCurPlane = 0xd4,
              kCurWaterOnly = 0xd8, kCurSprite = 0xe0;
constexpr int kCurSprites = 0x28, kCurInside = 4;   // the static's: TicMark.bin, the players in a current by bits
// The door's.
constexpr int kDoorX = 0x70, kDoorY = 0x74, kDoorW = 0x78, kDoorH = 0x7c, kDoorBlockW = 0x80, kDoorBlockH = 0x84, kDoorTime = 0x88, kDoorLength = 0x8c,
              kDoorDuration = 0x90, kDoorSide = 0x94, kDoorDetect = 0x95, kDoorTag = 0x98, kDoorLinks = 0xa0, kDoorBox = 0xb8, kDoorSensor = 0xc0,
              kDoorSprite = 0xc8;
// The large fan's.
constexpr int kFanState = 0x60, kFanTag = 0x70, kFanOn = 0x74, kFanTime = 0x78, kFanSprite = 0x88;
// The tunnel's static.
constexpr int kTunnelSprites = 4, kTunnelSprite = 8, kTunnelButton = 0x30, kTunnelDoor = 0x38, kTunnelLength = 0x40, kTunnelState = 0x48;
constexpr int kButtonTag = 0x68, kButtonOn = 0x78;
// The player's.
constexpr int kPState = 0xf0, kPSprite = 0x138, kPAnimation = 0x144, kPFrames = 0x190, kPInWater = 0x1dc, kPLeft = 0x2b0, kPRight = 0x2b4, kPUp = 0x2a8,
              kPDown = 0x2ac;

inline std::int32_t least(std::int32_t a, std::int32_t b) { return a<b ? a : b; }
inline std::int32_t most(std::int32_t a, std::int32_t b) { return a>b ? a : b; }
inline Box box_of(Ent e, int off) {
    Box b;
    std::memcpy(&b, e.at(off), sizeof(b));
    return b;
}
inline void box_put(Ent e, int off, Box b) { std::memcpy(e.at(off), &b, sizeof(b)); }

/** The address joins the entity's list; w.grow makes room and puts it in when there is none left. */
template <class W> inline void link(Ent e, int off, std::uint64_t address, W& w) {
    const std::uint64_t end = e.u64(off+8);
    if (e.u64(off+0x10)==end) {
        w.grow(e, off, address);
        return;
    }
    std::memcpy(entity_at(end).p, &address, sizeof(address));
    e.u64(off+8) = end+8;
}
/** Whether any of the entity's Buttons and fans is on. */
inline bool linked(Ent e, int off) {
    bool on = false;
    for (std::uint64_t at = e.u64(off); at!=e.u64(off+8); at += 8) {
        std::uint64_t address;
        std::memcpy(&address, entity_at(at).p, sizeof(address));
        std::int32_t v;
        std::memcpy(&v, entity_at(address).p, sizeof(v));
        on |= v!=0;
    }
    return on;
}
/** The entity stays active while @p other is near the screen. */
inline void reach(Ent e, Ent other) {
    for (int axis : {0, 4}) {
        const std::int64_t d = static_cast<std::int32_t>(e.i32(8+axis))-static_cast<std::int32_t>(other.i32(8+axis));
        const auto range = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(d)>=0 ? d : -d)+0x800000);
        if (e.i32(0x20+axis)<range) e.i32(0x20+axis) = range;
    }
}
template <class W> inline void link_buttons(Ent e, int off, int tag, W& w) {
    w.each(kButton, true, [&](Ent b) {
        if (b.u8(kButtonTag)!=tag) return;
        link(e, off, b.address(kButtonOn), w);
        reach(e, b);
    });
}

// ---------------------------------------------------------------------------------------------------------------- Current

template <class W> inline void current_create(Ent e, int data, W& w) {
    e.u8(0x5b) = 1;
    if (!w.in_game()) return;
    if (data==0) {
        e.u8(0x5d) = 0;
        const std::int32_t width = e.i32(kCurWidth), height = e.i32(kCurHeight);
        e.i32(0x20) = width >> 1;
        e.i32(0x24) = height >> 1;
        e.u8(0x54) = 4;
        const auto right = static_cast<std::int16_t>(width >> 17), bottom = static_cast<std::int16_t>(height >> 17);
        box_put(e, kCurBox, {static_cast<std::int16_t>(-right), static_cast<std::int16_t>(-bottom), right, bottom});
        if (e.i32(kCurTag)>0) {
            link_buttons(e, kCurLinks, e.i32(kCurTag), w);
            if (w.is_folder("3K_HCZ1")||w.is_folder("3K_HCZ2"))
                w.each(kHCZLargeFan, true, [&](Ent fan) {
                    if (fan.u8(kFanTag)!=e.i32(kCurTag)) return;
                    link(e, kCurLinks, fan.address(kFanOn), w);
                    reach(e, fan);
                });
        }
        constexpr std::uint64_t states[8] = {kFloatLeft, kFloatRight, kFloatUp, kFloatDown, kPushLeft, kPushRight, kPushUp, kPushDown};
        const std::int32_t type = e.i32(kCurType);
        if (type>=0&&type<8) set_state(e, kCurState, states[type]);
        return;
    }
    e.u8(0x54) = 2;
    e.u16(0x5c) = 0x103;
    e.i32(0x20) = 0x2000000;
    e.i32(0x24) = 0x1000000;
    if (data==1) {
        e.u8(0x5b) = 4;
        e.i32(0x10) = 0x400;
        e.i32(0x14) = 0x100;
        const int frame = w.rand_zone(0, 4);
        w.anim(e, kCurSprite, w.st(kCurrent).u16(kCurSprites), 1, true, frame);
    } else {
        w.anim(e, kCurSprite, w.st(kWater).u16(0x8c), 5, true, 0);
        e.i32(0x2c) = 0x200;
    }
    set_state(e, kCurState, kWind);
}
template <class W> inline void current_stage_load(W& w) {
    const Static st = w.st(kCurrent);
    st.u16(kCurSprites) = w.is_folder("FBZ") ? w.sprites_of("FBZ/Current.bin") : w.sprites_of("3K_Global/TicMark.bin");
    w.anim_static(kCurrent, 8, st.u16(kCurSprites), 0, true, 0);
    st.u16(0x2a) = w.sfx("Stage/Rush.wav");
}

/** Whether the current is for the player's plane, and for one out of the water. */
inline bool current_takes(Ent e, Ent p) {
    const std::int32_t plane = e.i32(kCurPlane);
    if (plane>0&&p.u8(0x59)!=((plane-1)&1)) return false;
    return e.i32(kCurWaterOnly)==0||p.i32(kPInWater)!=0;
}
template <class W> inline void current_float(Ent e, int type, W& w) {
    const bool side = type<2;
    const int sign = type==0||type==2 ? -1 : 1;
    w.each(kPlayer, false, [&](Ent p) {
        const int n = w.slot(p) & 0x1f;
        if (!current_takes(e, p)) return;
        const std::uint8_t inside = e.u8(kCurPlayers);
        const auto bit = static_cast<std::uint8_t>(1u << n);
        if (!w.can_act(p)) {
            e.u8(kCurPlayers) = static_cast<std::uint8_t>(inside & ~bit);
            return;
        }
        const int touch = w.check(kTouch, p, e, box_of(e, kCurBox));
        if ((inside & bit)!=0) {
            if (touch==0||p.u64(kPState)==kPlayerHoldRespawn) {   // out again
                if (p.u64(kPState)!=kPlayerHoldRespawn) {
                    set_state(p, kPState, kPlayerAir);
                    if (type==1) w.anim(p, kPSprite, p.u16(kPFrames), 0x35, true, 0);
                }
                e.u8(kCurPlayers) = static_cast<std::uint8_t>(e.u8(kCurPlayers) & ~bit);
                if (type==0) {
                    w.is_folder("FBZ");   // for an achievement there
                    e.u64(kCurEntered+8*n) = 0;
                }
            }
        } else if (touch==1) {
            if (type==0) {
                e.i32(kCurEntered+8*n) = static_cast<std::int32_t>(p.i32(8));
                e.i32(kCurEntered+8*n+4) = static_cast<std::int32_t>(p.i32(0xc));
            }
            e.u8(kCurPlayers) = static_cast<std::uint8_t>(e.u8(kCurPlayers) | bit);
        }
        if ((e.u8(kCurPlayers) & bit)==0) return;
        const bool bubble = w.has(kWater)&&w.in_bubble(p);
        const std::uint64_t state = p.u64(kPState);
        if (state==kPlayerHurt||state==kPlayerHoldRespawn||(side&&state==kPlayerBreakBar)) return;
        const bool versus = w.scene(kSceneVersus)!=0;
        const std::int32_t push = sign*(e.u8(kCurStrength) << 15);
        std::int32_t vx = 0, vy = 0;
        if (p.u16(kPAnimation)!=0x32&&p.u16(kPAnimation)!=0x27) {
            p.i32(0x50) = 0;
            p.u64(0x78) = 0;
            set_state(p, 0x110, 0);
            set_state(p, 0x100, 0);
            if (side) {
                p.i32(0x18) = versus ? push : static_cast<std::int32_t>(e.i32(kCurSpeedX));
                p.i32(0x34) = static_cast<std::int32_t>(p.i32(0x18));
                if (!versus) vx = e.i32(kCurSpeedX);
            } else if (versus) {
                p.i32(0x1c) = push;
            } else {
                vy = e.i32(kCurSpeedY);
            }
            if (!bubble) {
                w.anim(p, kPSprite, p.u16(kPFrames), 0x1e, false, 0);
                p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
                set_state(p, 0x100, 0);
                set_state(p, 0x110, 0);
                constexpr std::uint64_t states[4] = {kCarriedLeft, kCarriedRight, kCarriedUp, kCarriedDown};
                set_state(p, kPState, states[type]);
            }
        }
        if (side) {
            if (!versus) {
                vy = e.i32(kCurSpeedY);
                p.i32(0x1c) = vy;
            }
            if (p.i32(kPUp)!=0) vy -= 0x10000;
            else if (p.i32(kPDown)!=0) vy += 0x10000;
            else if (versus) p.i32(0x1c) = 0;
            w.move(p, vx, vy, 0);
            return;
        }
        if (p.i32(kPLeft)!=0) p.i32(0x18) = -0x10000, p.i32(0x34) = -0x10000;
        else if (p.i32(kPRight)!=0) p.i32(0x18) = 0x10000, p.i32(0x34) = 0x10000;
        else if (versus) p.i32(0x18) = 0;
        else vx = e.i32(kCurSpeedX);
        w.move(p, vx, vy, 0);
        p.i32(0x18) = vx;
        p.i32(0x1c) = vy;
    });
}
template <class W> inline void current_push(Ent e, int type, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (!current_takes(e, p)||w.check(kTouch, p, e, box_of(e, kCurBox))!=1) return;
        if (p.u16(kPAnimation)==0x32||p.u16(kPAnimation)==0x27) return;
        if (type>=6&&p.i32(0x50)!=0) return;
        const std::int32_t by = (type==4||type==6 ? -1 : 1)*(e.u8(kCurStrength) << 15);
        w.move(p, type<6 ? by : 0, type<6 ? 0 : by, 0);
    });
}
/** One of the 16 px places from @p from to @p to; the first where there is none. */
template <class R> inline std::int32_t place(std::int32_t from, std::int32_t to, R rand) {
    int n = static_cast<std::int32_t>(static_cast<std::uint32_t>(to)-static_cast<std::uint32_t>(from)) >> 20;
    if (n==0) n = 1;
    return n>0 ? static_cast<std::int32_t>(static_cast<std::uint32_t>(from)+(static_cast<std::uint32_t>(rand(n)) << 20)) : from;
}
/** A bubble every eighth frame, of the currents to the bottom (in water) and the ones pushing left. */
template <class W> inline void current_bubbles_down(Ent e, W& w) {
    if (!w.has(kWater)||(w.zone().u8(0x14c) & 7)!=0) return;
    const std::int32_t half_w = e.i32(kCurWidth) >> 1, half_h = e.i32(kCurHeight) >> 1, sx = w.screen(0), sy = w.screen(4);
    const std::int32_t y = most((sy-0x40)*0x10000, e.i32(0xc)-half_h-0x200000), left = most((sx-0x40)*0x10000, e.i32(8)-half_w-0x200000);
    const std::int32_t right = least((sx+w.screen(8)+0x40)*0x10000, e.i32(8)+0x200000+half_w);
    const std::int32_t x = place(left, right, [&](int n) { return w.rand(0, n); });
    Ent b = w.create(kCurrent, 2, x, y);
    const int strength = e.u8(kCurStrength);
    b.u8(kCurStrength) = static_cast<std::uint8_t>(((strength >> 3)+strength) >> 1);
    b.i32(kCurType) = 3;
    b.i32(kCurHeight) = e.i32(0xc)-0x400000+half_h;
    b.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    if (b.i32(0xc)>e.i32(0xc)-half_h) b.i32(0x2c) = 0xf0;
}
template <class W> inline void current_bubbles_left(Ent e, W& w) {
    if ((w.zone().u8(0x14c) & 7)!=0) return;
    const std::int32_t half_w = e.i32(kCurWidth) >> 1, half_h = e.i32(kCurHeight) >> 1, sx = w.screen(0), sy = w.screen(4);
    const std::int32_t x = least((sx+0x40+w.screen(8))*0x10000, e.i32(8)+0x200000+half_w);
    const std::int32_t top = most((sy-0x40)*0x10000, e.i32(0xc)-half_h-0x200000);
    const std::int32_t bottom = least((sy+0x40+w.screen(0xc))*0x10000, e.i32(0xc)+0x200000+half_h);
    const std::int32_t y = place(top, bottom, [&](int n) { return w.rand_zone(0, n); });
    Ent b = w.create(kCurrent, 1, x, y);
    b.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    const int strength = e.u8(kCurStrength), more = w.rand(1-strength, 5);
    b.u8(kCurStrength) = static_cast<std::uint8_t>(strength*4+more);
    b.i32(kCurWidth) = e.i32(8)-half_w+0x400000;
    if (b.i32(8)<half_w+e.i32(8)) b.i32(0x2c) = 0xf0;
}
template <class W> inline void current_wind(Ent e, W& w) {
    w.process(e, kCurSprite);
    const std::int32_t type = e.i32(kCurType), by = e.u8(kCurStrength) << 17;
    if (type>=0&&type<4) {
        const int at = type<2 ? 8 : 0xc, end = type<2 ? kCurWidth : kCurHeight;
        const bool forward = (type & 1)!=0;
        e.i32(at) += forward ? by : -by;
        const std::int32_t alpha = e.i32(0x2c);
        if (forward ? e.i32(at)<=e.i32(end) : e.i32(at)>=e.i32(end)) {
            if (alpha<0xf0) e.i32(0x2c) = alpha+8;
        } else {
            e.i32(0x2c) = alpha-8;
        }
    }
    if (w.has(kWater)&&e.i32(0xc)<w.st(kWater).i32(4)) w.reset(e);
    if (!w.on_screen_now(e)) w.reset(e);
    if (e.i32(0x2c)==0) w.reset(e);
}
template <class W> inline void current_state(Ent e, std::uint64_t callback, W& w) {
    switch (callback) {
        case kFloatLeft: current_float(e, 0, w); break;
        case kFloatRight: current_float(e, 1, w); break;
        case kFloatUp: current_float(e, 2, w); break;
        case kFloatDown:
            current_float(e, 3, w);
            current_bubbles_down(e, w);
            break;
        case kPushLeft:
            current_push(e, 4, w);
            current_bubbles_left(e, w);
            break;
        case kPushRight: current_push(e, 5, w); break;
        case kPushUp: current_push(e, 6, w); break;
        case kPushDown: current_push(e, 7, w); break;
        case kWind: current_wind(e, w); break;
        default: break;
    }
}
template <class W> inline void current_update(Ent e, W& w) {
    if (e.u8(kCurActive)==0) {
        if (!linked(e, kCurLinks)) return;
        e.u8(kCurActive) = 1;
    }
    current_state(e, next_state(e, kCurState), w);
}
template <class W> inline void current_static_update(W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        bool found = false;
        w.each(kCurrent, false, [&](Ent e) -> bool {
            if (e.u8(kCurActive)==0||e.i32(kCurType)>3||!current_takes(e, p)) return true;
            found = w.check(kTouch, p, e, box_of(e, kCurBox))!=0;
            return !found;
        });
        const Static st = w.st(kCurrent);
        const auto bit = static_cast<std::uint8_t>(1u << (w.slot(p) & 0x1f));
        st.u8(kCurInside) = static_cast<std::uint8_t>(found ? st.u8(kCurInside) | bit : st.u8(kCurInside) & ~bit);
    });
}

/** The players' states in a current: the ground at the two corners it moves to holds it. */
template <class W> inline void carried(Ent p, std::uint64_t callback, W& w) {
    const Box b = p.u64(0x198)!=0 ? w.box_at(p.u64(0x198)) : w.hitbox(p, kPSprite);
    const auto grip = [&](int mode, int x, int y) { w.tile_collision(p, p.u8(0x58), mode, p.u8(0x59), x*0x10000, y*0x10000, true); };
    switch (callback) {
        case kCarriedDown:
            grip(3, b.left, b.bottom);
            grip(1, b.right, b.bottom);
            break;
        case kCarriedLeft:
            grip(2, b.left, b.top);
            grip(0, b.left, b.bottom);
            break;
        case kCarriedRight:
            grip(2, b.right, b.top);
            grip(0, b.right, b.bottom);
            break;
        case kCarriedUp:
            grip(3, b.left, b.top);
            grip(1, b.right, b.top);
            break;
        default: break;
    }
}

// ----------------------------------------------------------------------------------------------------------- HCZOneWayDoor

/** Sides 0 and 2 slide up and down, 1 and 3 left and right. */
inline bool door_upright(Ent e) { return (e.u8(kDoorSide) & 1)==0; }

/** the sizes and the boxes, of blocks of this size; the sensor reaches further to the side the door
 * opens to. */
inline void door_boxes(Ent e, std::int32_t width, std::int32_t height) {
    const int side = e.u8(kDoorSide), detect = e.u8(kDoorDetect);
    e.i32(kDoorBlockW) = width;
    e.i32(kDoorBlockH) = height;
    const auto length = static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(kDoorLength)));
    const auto reach = static_cast<std::int16_t>((side==1||side==3 ? width : height) >> 14);
    if (side==0||side==2) height = static_cast<std::int32_t>(length*static_cast<std::uint32_t>(height));
    else if (side==1||side==3) width = static_cast<std::int32_t>(length*static_cast<std::uint32_t>(width));
    e.i32(kDoorW) = width;
    e.i32(kDoorH) = height;
    const auto right = static_cast<std::int16_t>(width >> 17), bottom = static_cast<std::int16_t>(height >> 17);
    Box b{static_cast<std::int16_t>(-right), static_cast<std::int16_t>(-bottom), right, bottom};
    box_put(e, kDoorBox, b);
    if (side==1||side==3) {
        if (detect==0) b.bottom = static_cast<std::int16_t>(b.bottom+reach);
        if (detect==1) b.top = static_cast<std::int16_t>(b.top-reach);
    } else if (side==0||side==2) {
        if (detect==0) b.left = static_cast<std::int16_t>(b.left-reach);
        if (detect==1) b.right = static_cast<std::int16_t>(b.right+reach);
    } else {
        return;
    }
    box_put(e, kDoorSensor, b);
}
/** @p Door Hydrocity's or the OneWayDoor of Carnival Night and later zones, four blocks long and of its sprite's size. */
template <Cls Door = kHCZOneWayDoor, class W> inline void door_create(Ent e, W& w) {
    if (e.i32(kDoorDuration)==0) e.i32(kDoorDuration) = 6;
    e.u8(0x54) = 4;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    e.i32(kDoorX) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kDoorY) = static_cast<std::int32_t>(e.i32(0xc));
    if (e.i32(kDoorLength)==0) e.i32(kDoorLength) = Door==kHCZOneWayDoor ? 2 : 4;
    const int frames = w.st(Door).u16(4);
    if (Door==kHCZOneWayDoor) {
        door_boxes(e, 0x200000, 0x200000);
    } else {
        w.anim(e, kDoorSprite, frames, 0, true, 0);
        const std::int32_t width = w.frame_width(e, kDoorSprite, frames)*0x10000;
        door_boxes(e, width, w.frame_height(e, kDoorSprite, frames)*0x10000);
    }
    if (e.i32(kDoorTag)>0) link_buttons(e, kDoorLinks, e.i32(kDoorTag), w);
    e.i32(0x20) = 0x800000;   // not as far as its Buttons after all
    e.i32(0x24) = 0x800000;
    e.i32(0x20) += e.i32(kDoorW);
    e.i32(0x24) += e.i32(kDoorH);
    if (Door==kHCZOneWayDoor) w.anim(e, kDoorSprite, frames, 0, true, 0);
}
template <class W> inline void door_draw(Ent e, W& w) {
    std::int32_t x = e.i32(8), y = e.i32(0xc), dx = 0, dy = 0;
    const int side = e.u8(kDoorSide);
    if (side==0||side==2) {
        dy = e.i32(kDoorBlockH);
        y += (dy >> 1)-(e.i32(kDoorH) >> 1);
    } else if (side==1||side==3) {
        dx = e.i32(kDoorBlockW);
        x += (dx >> 1)-(e.i32(kDoorW) >> 1);
    }
    for (std::int32_t i = 0; i<e.i32(kDoorLength); ++i, x += dx, y += dy) w.draw_at(e, kDoorSprite, x, y);
}
/** @p time of the door's duration, moved to its side. */
inline void door_slide(Ent e, std::int32_t time) {
    const int side = e.u8(kDoorSide);
    if (side>3) return;
    const bool upright = door_upright(e);
    const std::int32_t by = e.i32(upright ? kDoorH : kDoorW)/e.i32(kDoorDuration)*time, from = e.i32(upright ? kDoorY : kDoorX);
    e.i32(upright ? 0xc : 8) = side<2 ? from-by : from+by;
}
template <Cls Door = kHCZOneWayDoor, class W> inline void door_update(Ent e, W& w) {
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    bool open = false;
    w.each(kPlayer, false, [&](Ent p) {
        e.i32(8) = x;
        e.i32(0xc) = y;
        w.check(kSolid, p, e, box_of(e, kDoorBox));
        if (e.u64(kDoorLinks)!=e.u64(kDoorLinks+8)) {
            open |= linked(e, kDoorLinks);
            return;
        }
        e.i32(8) = static_cast<std::int32_t>(e.i32(kDoorX));
        e.i32(0xc) = static_cast<std::int32_t>(e.i32(kDoorY));
        const Box sensor = box_of(e, kDoorSensor);
        open |= w.check(kTouch, p, e, sensor)!=0||(Door==kHCZOneWayDoor&&p.i16(0xa)<e.i16(0xa)+sensor.right);
    });
    e.i32(8) = x;
    e.i32(0xc) = y;
    const std::int32_t time = e.i32(kDoorTime), duration = e.i32(kDoorDuration);
    const int side = e.u8(kDoorSide);
    if (open) {
        if (time>=duration) {
            if (side==0) e.i32(0xc) = e.i32(kDoorY)-e.i32(kDoorH);
            if (side==1) e.i32(8) = e.i32(kDoorX)-e.i32(kDoorW);
            if (side==2) e.i32(0xc) = e.i32(kDoorY)+e.i32(kDoorH);
            if (side==3) e.i32(8) = e.i32(kDoorX)+e.i32(kDoorW);
            return;
        }
        door_slide(e, time);
        e.i32(kDoorTime) = time+1;
        if (time+1<duration) return;
    } else {
        if (time<=0) {
            if (side==0||side==2) e.i32(0xc) = static_cast<std::int32_t>(e.i32(kDoorY));
            if (side==1||side==3) e.i32(8) = static_cast<std::int32_t>(e.i32(kDoorX));
            return;
        }
        door_slide(e, time);
        e.i32(kDoorTime) = time-1;
        if (time-1>0) return;
    }
    if (e.u8(0x5e)!=0) w.play(w.st(Door).u16(6));
}
template <class W> inline void door_stage_load(W& w) {
    const Static st = w.st(kHCZOneWayDoor);
    if (w.is_folder("3K_HCZ1")||w.is_folder("3K_HCZ2")) st.u16(4) = w.sprites("ButtonDoor.bin");
    st.u16(6) = w.sfx("Stage/Clack2.wav");
}

// ---------------------------------------------------------------------------------------------------------- HCZIntroTunnel

template <class W> inline void tunnel_create(Ent e, W& w) {
    if (!w.in_game()) return;
    const Static st = w.st(kHCZIntroTunnel);
    e.u16(0x5c) = 0x100;
    e.u8(0x54) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.i32(8) = 0x4180000;
    e.i32(0xc) = 0x5b00000;
    w.each(kButton, true, [&](Ent b) {
        if (b.u8(kButtonTag)==1) st.u64(kTunnelButton) = b.address();
    });
    w.each(kHCZOneWayDoor, true, [&](Ent d) {
        if (d.i32(kDoorTag)==1) st.u64(kTunnelDoor) = d.address();
    });
    if (st.u64(kTunnelButton)!=0&&st.u64(kTunnelDoor)!=0) set_state(st, kTunnelState, kFloodWait);
    else w.reset(e);
}
/** The tile in a flooded place: 0x72 further in the tile set. */
template <class W> inline void flood_tile(int column, int row, bool any, W& w) {
    const int layer = w.zone().u16(0x242), tile = w.tile_at(layer, column, row);
    if (any||static_cast<std::uint16_t>((tile & 0xff)-0x56)<=0xb) w.set_tile(layer, column, row, tile+0x72);
}
template <class W> inline void tunnel_update(Ent e, W& w) {
    const Static st = w.st(kHCZIntroTunnel);
    switch (next_state(st, kTunnelState)) {
        case kFloodWait: {   // the tiles of the slope behind the door
            if (entity_at(st.u64(kTunnelButton)).i32(kButtonOn)!=1) return;
            for (int line = 0; line<4; ++line)
                for (int i = 0; i<1+line/2; ++i) flood_tile(0x40+i, 0x58+line, true, w);
            set_state(st, kTunnelState, kFlood);
            break;
        }
        case kFlood: {
            e.i32(8) += 0x80000;
            const int x = e.i16(0xa);
            if (x>0x980) {
                w.reset(e);
                return;
            }
            if (x%16==0)
                for (int i = 0; i<6; ++i) flood_tile(static_cast<std::int16_t>(x/16-i/2), 0x5b-i, false, w);
            if (st.i16(kTunnelLength+2)<3) st.i32(kTunnelLength) += 0x8000;
            break;
        }
        default: break;
    }
}
/** the flood's front, longer in its first frames. */
template <class W> inline void tunnel_draw(Ent e, W& w) {
    const Static st = w.st(kHCZIntroTunnel);
    if (st.u64(kTunnelState)!=kFlood) return;
    std::int32_t x = e.i32(8), y = e.i32(0xc);
    for (int i = st.i16(kTunnelLength+2); i>0; --i) {
        w.draw_static(kHCZIntroTunnel, kTunnelSprite, x, y);
        x = static_cast<std::int32_t>(static_cast<std::uint32_t>(x)-0x100000u);
        y = static_cast<std::int32_t>(static_cast<std::uint32_t>(y)-0x200000u);
    }
}
template <class W> inline void tunnel_stage_load(W& w) {
    const Static st = w.st(kHCZIntroTunnel);
    st.u16(kTunnelSprites) = w.sprites("WaterRush.bin");
    w.anim_static(kHCZIntroTunnel, kTunnelSprite, st.u16(kTunnelSprites), 0, true, 0);
    st.i32(kTunnelLength) = 0x8000;
}

// ------------------------------------------------------------------------------------------------------------- HCZLargeFan

template <class W> inline void fan_create(Ent e, W& w) {
    w.anim(e, kFanSprite, w.st(kHCZLargeFan).u16(4), 0, true, 0);
    if (!w.in_game()) return;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    set_state(e, kFanState, kFanWait);
}
template <class W> inline void fan_update(Ent e, W& w) {
    const Static st = w.st(kHCZLargeFan);
    switch (next_state(e, kFanState)) {
        case kFanWait: {
            Box near_by;
            std::memcpy(&near_by, st.at(0xc), sizeof(near_by));
            w.each(kPlayer, false, [&](Ent p) -> bool {
                if (w.touch_default(p, e, near_by)==0) return true;
                e.u8(kFanTime) = 8;
                w.play(st.u16(6));
                set_state(e, kFanState, kFanFall);
                return false;
            });
            break;
        }
        case kFanFall: {
            const int time = e.i8(kFanTime);
            if (time>0) {
                e.i16(0xe) += 8;
                e.i8(kFanTime) = static_cast<std::int8_t>(time-1);
                if (time==1) e.i32(kFanOn) = 1;
            }
            w.process(e, kFanSprite);
            break;
        }
        default: break;
    }
}
/** one sound for all the fans that are down and near. */
template <class W> inline void fan_static_update(W& w) {
    if (!w.is_folder("3K_HCZ1")&&!w.is_folder("3K_HCZ2")) return;
    const Static st = w.st(kHCZLargeFan);
    bool near_by = false;
    w.each(kHCZLargeFan, false, [&](Ent e) {
        if (e.u64(kFanState)==kFanFall&&w.on_screen(e, 0x1400000, 0x800000)) near_by = true;
    });
    if (near_by&&st.u8(0xa)==0) w.play_loop(st.u16(8), 0xb868);
    if (!near_by&&st.u8(0xa)!=0) w.stop(st.u16(8));
    st.u8(0xa) = near_by;
}
template <class W> inline void fan_stage_load(W& w) {
    const Static st = w.st(kHCZLargeFan);
    st.u16(4) = w.sprites("LargeFan.bin");
    st.u16(8) = w.sfx("3K_HCZ/LargeFan.wav");
    st.u16(6) = w.sfx("Stage/Clack.wav");
    const Box near_by{-20, -20, 20, 256};
    std::memcpy(st.at(0xc), &near_by, sizeof(near_by));
}

// ------------------------------------------------------------------------------------------------------------ S3K_HCZSetup

template <class W> inline void setup_palettes(W& w) {
    const std::int32_t timer = w.zone().i32(0x14c);
    if (w.zone().i32(4)==0&&timer%8==0)
        for (int bank : {0, 1}) w.rotate_palette(bank, 0xa3, 0xa6, false);
    if ((w.scene(kSceneMode34f8)==0||((w.scene(kSceneBossRush) >> 8) & 0xff)>=4)&&(timer & 1)==0)
        for (int bank : {0, 1}) w.rotate_palette(bank, 0xc3, 0xc6, false);
}
/** after the layer's own scrolling: between the horizon (a quarter as fast as the screen) and the water's
 * surface the background is one plane seen from above or from below. @p line_x and line_y the scanlines' places. */
template <class F> inline void setup_scanlines(std::int32_t sx, std::int32_t sy, std::int32_t height, std::int32_t water, F line) {
    const std::int32_t horizon = 0x200-(sy >> 2), level = water-sy;
    if (horizon>=height||horizon<=0||horizon==level) return;
    const std::int32_t far = horizon>level ? horizon-level : level-horizon, step = most(0x600000/far, 0x10000);
    const std::int32_t end = least(most(level, 0), height);
    const auto at = [&](std::int32_t rows, int i, std::uint32_t y) {
        line(i, static_cast<std::int32_t>((static_cast<std::uint32_t>(rows)*static_cast<std::uint32_t>(sx) << 9) & 0x1ffffff), static_cast<std::int32_t>(y));
    };
    if (horizon<end) {
        std::uint32_t y = 0x4000000;
        for (std::int32_t i = horizon; i<end; ++i, y += static_cast<std::uint32_t>(step)) at(static_cast<std::int16_t>(y >> 16)-0x3df, i, y);
    } else {
        std::uint32_t y = 0x4bf0000;
        for (std::int32_t i = horizon-1; i>=end; --i, y -= static_cast<std::uint32_t>(step)) at(0x4e0-static_cast<std::int16_t>(y >> 16), i, y);
    }
}
/** GenericTrigger 1's: the player (@p slot the trigger's) falls. */
template <class W> inline void trigger_fall(W& w) {
    Ent p = w.entity(w.st(kGenericTrigger).u16(0x108));
    int animation = 0x35, frame = 0;
    if ((w.scene(kScenePlayers) & 0xff)==4) {
        if (p.u64(kPState)==kPlayerGlideLeft||p.u64(kPState)==kPlayerGlideRight) return;
        animation = 0x48;
        frame = 1;
    }
    w.anim(p, kPSprite, p.u16(kPFrames), animation, false, frame);
}

}  // namespace s3k_hcz
