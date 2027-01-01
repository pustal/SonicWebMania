// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_lbz {

using namespace s3k_raw;

constexpr std::uint8_t kTypeLies = 4;
constexpr std::uint64_t kCylinderLies = 0x19cc20, kAround = 0x19afa0, kAroundRolls = 0x19aeb0;
constexpr int kCylType = 0x70, kCylLength = 0x74, kCylRadius = 0x78, kCylOn = 0x80, kCylAngle = 0x90, kCylTop = 0xa0, kCylWhole = 0xa8;
constexpr int kAroundSide = 0x1bc, kAroundBelow = 0x80;   // the player's: on which side of it he is
constexpr std::uint64_t kAroundNoGravity = 0x1e31a0, kAroundGround = 0x1ea160, kAroundAir = 0x1e63a0;

inline bool is_around(std::uint64_t state) { return state==kAround||state==kAroundRolls; }

template <class W> inline void cylinder_create(Ent e, W& w) {
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u32(0x20) = e.u32(kCylLength) << 16;
    e.u32(0x24) = e.u32(kCylRadius) << 16;
    const int length = e.i32(kCylLength), radius = e.i32(kCylRadius);
    const auto box = [&](int off, int across, int up, int down) {
        e.i16(off) = static_cast<std::int16_t>(-across);
        e.i16(off+2) = static_cast<std::int16_t>(up);
        e.i16(off+4) = static_cast<std::int16_t>(across);
        e.i16(off+6) = static_cast<std::int16_t>(down);
    };
    box(kCylTop, length-0x10, -radius-1, radius+1);
    box(kCylWhole, length, -radius, radius);
    set_state(e, 0x60, kCylinderLies);
}
/** His frame on the way round: 12 of them, as a super player 24. */
template <class W> inline void cylinder_turns(Ent p, int angle, W& w) {
    const bool super = p.i32(0x36c)!=0;
    const int frames = super ? 24 : 12, past = super ? angle*24 : angle*12+angle/2;   // the original's half a frame more
    w.anim(p, 0x138, p.u16(0x190), p.i32(0x34)==0 ? 0x1d : 0x1c, true, (frames-past/0x400)%frames);
    p.u8(0x151) = 1;
    p.i32(0x30) = 0x100;
}
/** From the cylinder's middle to his, in 1024ths of 1024. */
template <class W> inline std::int32_t cylinder_reach(Ent e, Ent p, W& w) {
    return static_cast<std::int32_t>((e.u32(kCylRadius)+static_cast<std::uint32_t>(w.hitbox(p, 0x138).bottom))*0x40-0x20);
}
template <class W> inline void cylinder_catches(Ent e, Ent p, int id, W& w) {
    const std::int32_t reach = cylinder_reach(e, p, w);
    if (w.check(kTouch, p, e, w.box_at(e.address(kCylTop)))!=1||p.i32(0x50)!=0) return;
    const std::uint64_t state = p.u64(0xf0);
    if (state==0x1e7c10||state==0x1e66a0) {   // Mighty's drop, a spring's throw
        p.i32(0x50) = 1;
        return;
    }
    const bool above = p.i32(0xc)<e.i32(0xc);
    if (above ? p.i32(0x1c)<0 : p.i32(0x1c)>0) return;
    const std::uint32_t far = static_cast<std::uint32_t>(reach) << 10;
    p.u32(0xc) = above ? e.u32(0xc)-far : e.u32(0xc)+far;
    e.i32(kCylAngle+4*id) = above ? 0x200 : 0;
    p.i32(0x50) = 1;
    p.i32(0x1c) = 0;
    e.i32(kCylOn+4*id) = 1;
    cylinder_turns(p, (e.i32(kCylAngle+4*id)+8) & 0x3ff, w);
    p.u8(0x56) = p.u8(0x56)^1;
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    set_state(p, 0xf0, kAround);
}
/** He goes on with it; false once he is off. */
template <class W> inline bool cylinder_carries(Ent e, Ent p, int id, W& w) {
    const std::int32_t reach = cylinder_reach(e, p, w);
    const int angle = (e.i32(kCylAngle+4*id)+8) & 0x3ff;
    const std::uint64_t state = p.u64(0xf0);
    const bool touched = w.check(kTouch, p, e, w.box_at(e.address(kCylTop)))==1;
    if (touched&&(p.i32(0xc)<e.i32(0xc) ? p.i32(0x1c)>=0 : p.i32(0x1c)<=0)) {
        if (!is_around(state)) return false;
        const std::int32_t speed = p.i32(0x18);
        if (state==kAround) cylinder_turns(p, angle, w);
        if (speed!=0) p.u8(0x56) = state==kAround ? speed>0 : speed<0;
        p.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(angle<0x200 ? 0x260 : 0x261));
        e.i32(kCylAngle+4*id) = angle;
        p.u32(0xc) = e.u32(0xc)+static_cast<std::uint32_t>(w.cos1024(angle))*static_cast<std::uint32_t>(reach);
        p.i32(kAroundSide) = p.i32(0xc)>=e.i32(0xc) ? kAroundBelow : 0;
        p.i32(0x50) = 1;
        return true;
    }
    if (state==0x1e89e0||state==0x1eb890||state==0x1ea790) return false;   // flown in, back or waiting
    const std::int32_t ground = p.i32(0x50);
    if (ground==1) {
        if (p.u16(0x144)!=0xf) p.u8(0x56) = p.u8(0x56)^1;
        set_state(p, 0xf0, kAroundGround);
    } else if (ground==0&&p.i32(0x1c)>=0&&state!=0x1e69b0&&p.u16(0x144)!=0x12) {
        set_state(p, 0xf0, kAroundAir);
    }
    p.i32(0x50) = 0;
    return false;
}
template <class W> inline void cylinder_lies(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int id = p.u16(0x196);
        if (p.u64(0xf0)==0x15fa20) return;
        if (e.i32(kCylOn+4*id)==0) cylinder_catches(e, p, id, w);
        else if (!cylinder_carries(e, p, id, w)) e.i32(kCylOn+4*id) = 0;
    });
}
template <class W> inline void cylinder_update(Ent e, W& w) {
    if (next_state(e, 0x60)==kCylinderLies) cylinder_lies(e, w);
}

// --- The player's states ---
template <class W> inline void around_jump(Ent p, W& w) {
    w.jump(p);
    if (p.i32(kAroundSide)==kAroundBelow) p.u32(0x1c) = 0u-p.u32(0x1c);
    p.i32(0x1ac) = 0;
}
template <class W> inline void around_walks(Ent p, W& w) {
    w.ground_move(p);
    p.i32(0x1d4) = 0;
    set_state(p, 0x120, kAroundNoGravity);
    if (p.i32(0x2b8)==1) {
        around_jump(p, w);
        p.u8(0x56) = p.u8(0x56)^1;
        return;
    }
    const std::int32_t speed = p.i32(0x34);
    if ((speed<0 ? -speed : speed)<0x8800||p.i32(0x2b0)!=0||p.i32(0x2b4)!=0||p.i32(0x2ac)!=1) return;
    p.u32(0xc) = p.i32(kAroundSide)==kAroundBelow ? p.u32(0xc)-p.u32(0x214) : p.u32(0xc)+p.u32(0x214);
    w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
    p.u8(0x56) = p.u8(0x56)^1;
    set_state(p, 0xf0, kAroundRolls);
    w.play(w.player_sfx(0x124e));
}
template <class W> inline void around_rolls(Ent p, W& w) {
    const auto angle = static_cast<std::int32_t>(p.i32(0x28));
    p.i32(0x28) = 0;
    w.roll_move(p);
    if (p.u64(0xf0)==kAroundGround) {
        p.u8(0x56) = p.u8(0x56)^1;
        set_state(p, 0xf0, kAround);
    }
    const std::uint32_t speed = p.i32(0x34)<0 ? 0u-p.u32(0x34) : p.u32(0x34);
    const int fast = p.i32(0x1a8)==2 ? 0x78 : static_cast<std::uint16_t>(static_cast<std::int32_t>(speed*0xf0)/0x60000+0x30);
    p.u16(0x148) = static_cast<std::uint16_t>(fast<0xf0 ? fast : 0xf0);
    set_state(p, 0x120, kAroundNoGravity);
    p.i32(0x28) = angle;
    if (p.i32(0x2b8)==1) around_jump(p, w);
}
template <class W> inline void around_state(Ent p, std::uint64_t state, W& w) {
    if (state==kAround) around_walks(p, w);
    else around_rolls(p, w);
}

}  // namespace s3k_lbz
