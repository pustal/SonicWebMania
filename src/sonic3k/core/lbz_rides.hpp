// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "lbz_doors.hpp"

namespace s3k_lbz {

template <class B> inline void keep_at(B e, int to, int from) {
    for (int k : {0, 4}) e.i32(to+k) = static_cast<std::int32_t>(e.i32(from+k));
}
inline void twice_as_big(Ent e, int times = 2) {
    for (int off : {0x20, 0x24}) e.u32(off) = e.u32(off)*static_cast<unsigned>(times);
}
inline std::int32_t wrapped(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)); }

// ----------------------------------------------------------------------------------------------------------- SlapLauncher
constexpr int kSlapType = 0x60, kSlapSide = 0x61, kSlapState = 0x68, kSlapSprite = 0x78, kSlapFrom = 0x98, kSlapBox = 0xa0, kSlapRest = 0xa8;
constexpr int kSlapFrames = 4, kSlapSpeed = 0x100000;
constexpr std::uint64_t kSlapBase = 0x231f80, kSlapArm = 0x2320c0;

template <class W> inline void slap_create(Ent e, std::uint64_t data, W& w) {
    e.u8(0x5b) = 1;
    if (!w.in_game()) return;
    if (data!=0) e.u8(kSlapType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    keep_at(e, kSlapFrom, 8);
    const int type = e.i8(kSlapType);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(type==0 ? 0x25f : 0x25e));
    set_state(e, kSlapState, type==0 ? kSlapBase : kSlapArm);
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kSlapSide));
    w.anim(e, kSlapSprite, w.st(kSlapLauncher).u16(kSlapFrames), type, true, 0);
    const Box box = w.hitbox(e, kSlapSprite);
    std::memcpy(e.at(kSlapBox), &box, sizeof(box));
}
/** Who touches it gets an arm, and the next one eight frames after he left. */
template <class W> inline void slap_base(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const auto rest = e.i32(kSlapRest+4*p.u16(0x196));
        if (rest>0) rest -= 1;
        if (rest!=0||!w.check(kTouch, p, e, w.box_at(e.address(kSlapBox)))) return;
        const Ent arm = w.create(kSlapLauncher, 1, e.i32(8), wrapped(std::int64_t{e.i32(0xc)}+0x100000));
        arm.u8(kSlapSide) = static_cast<std::uint8_t>(e.u8(kSlapSide));
        arm.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
        rest = 8;
    });
}
template <class W> inline void slap_arm(Ent e, W& w) {
    if (e.i32(kSlapRest)!=0) {   // back again
        e.i32(0x28) += 0x10;
        if (e.i32(0x28)<0) return;
        e.i32(0x28) = 0;
        w.reset(e);
        return;
    }
    e.i32(0x28) -= 0x40;
    if (e.i32(0x28)<=-0x130) {
        e.i32(0x28) = -0x130;
        e.i32(kSlapRest) = 1;
    } else if (e.i32(0x28)>-0xc0) {
        return;
    }
    if (e.i32(0x30)!=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (!w.check(kTouch, p, e, w.box_at(e.address(kSlapBox)))) return;
        if (p.i32(0x50)==0) set_state(p, 0xf0, kPlayerFalling);
        else if (p.u64(0xf0)!=kPlayerRolling) set_state(p, 0xf0, kPlayerGround);
        const auto speed = p.i32(p.i32(0x50)!=0 ? 0x34 : 0x18);
        if (e.u8(kSlapSide)==0 ? speed<kSlapSpeed : speed>-kSlapSpeed) speed = e.u8(kSlapSide)==0 ? kSlapSpeed : -kSlapSpeed;
        p.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
        w.play(w.st(kSpring).u16(6));
        e.i32(0x30) = 1;
    });
}
template <class W> inline void slap_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kSlapState);
    if (state==kSlapBase) slap_base(e, w);
    else if (state==kSlapArm) slap_arm(e, w);
}
/** The arm is five springs in a row. */
template <class W> inline void slap_draw(Ent e, W& w) {
    if (e.i8(kSlapType)==0) {
        w.draw(e, kSlapSprite);
        return;
    }
    std::int32_t x = e.i32(8), y = e.i32(0xc);
    for (int i = 0; i<5; ++i) {
        x = wrapped(std::int64_t{x}+std::int64_t{w.cos1024(e.i32(0x28))}*(e.u8(kSlapSide)!=0 ? 0x400 : -0x400));
        y = wrapped(std::int64_t{y}+std::int64_t{w.sin1024(e.i32(0x28))}*0x400);
        w.draw_at(e, kSlapSprite, x, y);
    }
}
template <class W> inline void slap_stage_load(W& w) { w.st(kSlapLauncher).u16(kSlapFrames) = w.sprites("SlapLauncher.bin"); }

// ----------------------------------------------------------------------------------------------------------------- Teacup
constexpr int kCupType = 0x60, kCupSide = 0x61, kCupAngle = 0x64, kCupMoves = 0x68, kCupFling = 0x6c, kCupSuck = 0x70, kCupLock = 0x74,
              kCupState = 0x78, kCupSprite = 0x88, kCupFrom = 0xa8, kCupIn = 0xb0, kCupOther = 0xb4, kCupTurn = 0xb8, kCupMore = 0xba, kCupFaster = 0xbc,
              kCupHandle = 0xc0, kCupCount = 0xc8, kCupMirrored = 0xcc, kCupGroups = 0xd0, kCupRest = 0xd4;
constexpr int kCupFrames = 4, kCupMoveSound = 6, kCupHitSound = 8, kCupThrowSound = 0xa;
constexpr std::uint64_t kCupItself = 0x233540, kArmBegins = 0x2342a0, kArmWaits = 0x2341b0, kArmUp = 0x233ff0, kArmDown = 0x233e30, kArmThrows = 0x233bf0,
                        kArmEmpty = 0x233e20, kInCup = 0x2331f0, kPlayerHurt = 0x1eaa20;
constexpr int kPCup = 0x310;   // of the player: the cup's slot
constexpr int kHalf = 0x200;   // of a turn

/** the arm's angle by how far it went, the cup at its end and the handle at a third of it. */
template <class W> inline void cup_place(Ent e, W& w) {
    const Ent cup = w.entity(e.u16(kCupOther));
    std::int32_t way = wrapped(std::int64_t{e.i32(0xc)}-e.i32(kCupFrom+4));
    if (way<0) way = wrapped(std::int64_t{e.i32(kCupFrom+4)}-e.i32(0xc));
    e.i32(0x28) = (way/0x3000+e.i16(kCupMore))%0x400;
    cup.i32(8) = static_cast<std::int32_t>(e.i32(8));
    cup.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
    cup.i32(8) += std::int64_t{w.cos1024(wrapped(std::int64_t{e.i32(kCupAngle)}+e.i32(0x28)))}*0xfc0;
    e.i32(kCupHandle+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.i32(kCupHandle) = wrapped(std::int64_t{wrapped(std::int64_t{cup.i32(8)}-e.i32(8))/3}+e.i32(8));
    const bool side = e.u32(0x28)-0x41u<=0x37eu;
    e.u16(kCupHandle+2) += side==(e.i32(kCupAngle)<kHalf) ? 1 : -1;
}
inline bool cup_flies(std::uint64_t state) { return state==0||state==kArmEmpty; }
template <class W> inline void cup_draw_handle(Ent e, W& w) {
    if (cup_flies(e.u64(kCupState))) return;
    const std::uint8_t side = e.u8(0x56);
    e.u8(0x5b) = 1;
    const auto angle = static_cast<std::uint32_t>(wrapped(std::int64_t{e.i32(kCupAngle)}+e.i32(0x28))%0x400);
    e.u8(0x56) = angle-0x101u>0x1feu;
    w.draw_new_facing(e, w.st(kTeacup).u16(kCupFrames), 2, 0, e.i32(kCupHandle), e.i32(kCupHandle+4));
    e.u8(0x56) = side;
    e.u8(0x5b) = 0;
}
template <class W> inline void cup_draw(Ent e, W& w) {
    const bool behind = e.i32(kCupMirrored)==0 ? e.u32(0x28)>0x200u : e.u32(0x28)<=0x200u;
    const bool arm = e.i8(kCupType)==0;
    if (arm&&behind) cup_draw_handle(e, w);
    w.draw(e, kCupSprite);
    if (arm&&!behind) cup_draw_handle(e, w);
}
template <class W> inline void cup_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kCupType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    keep_at(e, kCupFrom, 8);
    w.anim(e, kCupSprite, w.st(kTeacup).u16(kCupFrames), e.i8(kCupType), true, 0);
    if (e.i8(kCupType)!=0) {
        twice_as_big(e);
        set_state(e, kCupState, kCupItself);
        return;
    }
    e.i32(kCupOther) = static_cast<std::uint16_t>(w.slot(e))+1;
    const Ent cup = w.entity(e.i32(kCupOther));
    if (cup.u16(0x3e)!=0) {   // no room for the cup
        w.reset(e);
        return;
    }
    w.reset_with(cup, kTeacup, 1);
    for (int k : {0, 4}) cup.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
    cup.i32(kCupOther) = e.i32(kCupOther)-1;
    cup.u8(0x54) = static_cast<std::uint8_t>(e.u8(0x54));
    set_state(e, kCupState, kArmBegins);
}
/** The cup and who is in it go in front of the column and behind it. */
template <class W> inline void cup_late_update(Ent e, W& w) {
    if (e.u8(0x54)==0||e.i8(kCupType)!=1) return;
    const Ent arm = w.entity(e.u16(kCupOther));
    const int angle = e.i16(kCupMore)+arm.i32(0x28);
    const bool front = arm.i32(kCupMirrored)==0 ? angle>=kHalf : angle<kHalf&&angle!=0;
    e.u8(0x57) = static_cast<std::uint8_t>(front ? w.zone().u8(0x25e) : w.zone().u8(0x25f)-2);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kInCup&&(e.u8(kCupIn) & 1u<<(p.u8(0x196) & 31))!=0) p.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
    });
}
/** the player in a cup may jump out. */
template <class W> inline void in_cup_state(Ent p, W& w) {
    p.u8(0x56) = 1;
    if (p.i32(kPCup)==0) {
        set_state(p, 0xf0, kPlayerFalling);
        return;
    }
    const Ent cup = w.entity(p.u16(kPCup)), arm = w.entity(p.u16(kPCup)-1);
    if (arm.i32(kCupLock)!=0||p.i32(0x2b8)==0) return;
    w.jump(p);
    p.i32(0x50) = 0;
    p.i32(0x18) = 0;
    if (p.i32(0x2b4)!=0) p.u16(0x1a) = 1;
    else if (p.i32(0x2b0)!=0) p.u16(0x1a) = 0xffff;
    p.i32(0x1c) = wrapped(std::int64_t{wrapped(std::int64_t{p.i32(0x1c)}*3)/4}-0x8000);
    const int id = p.u16(0x196);
    if (arm.u64(kCupState)!=kArmWaits) p.u8(0x57) = static_cast<std::uint8_t>(cup.u8(kCupGroups+id));
    p.u8(0xb0) &= static_cast<int>(~(1u<<(id & 31)));   // of the player, as in the original: the cup sees it by his state
    p.i32(kPCup) = 0;
    p.u8(0x56) = p.i32(8)<arm.i32(8);
}
template <class W> inline void cup_part(Ent e, int animation, bool turned, std::int32_t x, std::int32_t y, int rise, int across, std::int32_t vx, W& w) {
    const Ent d = w.create(kDebris, 2, x, y);
    d.i32(0xf4) = 0x3800;
    d.i32(0xf8) = 1;
    if (across!=0) d.u16(0x1a) = static_cast<std::uint16_t>(across);
    else d.i32(0x18) = vx;
    if (rise!=0) d.u16(0x1e) = static_cast<std::uint16_t>(rise);
    if (turned) d.u8(0x56) = static_cast<std::uint32_t>(wrapped(std::int64_t{e.i32(0x28)}+e.i32(kCupAngle))%0x400)-0x101u<=0x1feu;
    w.anim(d, 0x70, w.st(kTeacup).u16(kCupFrames), animation, true, 0);
    twice_as_big(d, 4);
}
/** The thrown cup at a wall: it breaks, and the players fall out. */
template <class W> inline void cup_breaks(Ent e, Ent arm, W& w) {
    w.play(w.st(kTeacup).u16(kCupHitSound));
    e.i32(8) -= e.i32(0x18);
    set_state(arm, kCupState, kArmEmpty);
    const bool left = e.i32(0x18)<=0;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)!=kInCup) return;
        const int id = p.u16(0x196);
        p.u8(0x57) = static_cast<std::uint8_t>(e.u8(kCupGroups+id));
        e.u8(kCupIn) &= static_cast<int>(~(1u<<(id & 31)));
        p.i32(kPCup) = 0;
        set_state(p, 0xf0, kPlayerHurt);
        w.anim(p, 0x138, p.u16(0x190), 0x16, false, 0);
        w.play(w.player_sfx(0x125c));
        p.i32(0x4c) = 1;
        p.i32(0x34) = 0;
        p.u64(0x18) = 0;
        p.i16(0x1e) = -3;
        p.i16(0x1a) = left ? 2 : -2;
        p.u8(0x56) = left;
    });
    cup_part(e, 1, false, e.i32(8), e.i32(0xc), 0, left ? 2 : -2, 0, w);
    keep_at(e, 8, kCupFrom);
    e.u8(0x54) = 0;
    e.u64(0x18) = 0;
}
template <class W> inline void cup_get_in(Ent e, Ent p, W& w) {
    const int id = p.u16(0x196);
    p.u64(0x18) = 0;
    p.i32(0x34) = 0;
    p.i32(0x50) = 0;
    for (int k : {0, 4}) p.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
    p.u16(0xe) -= 0x10;
    set_state(p, 0x120, kNoGravity);
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    w.anim(p, 0x138, p.u16(0x190), 0x43, true, 0);
    set_state(p, 0xf0, kInCup);
    p.i32(kPCup) = static_cast<std::uint16_t>(w.slot(e));
    e.u8(kCupIn) |= static_cast<int>(1u<<(id & 31));
    e.u8(kCupGroups+id) = static_cast<std::uint8_t>(p.u8(0x57));
}
/** He turns with the cup. */
template <class W> inline void cup_carry(Ent e, Ent arm, Ent p, W& w) {
    for (int k : {0, 4}) p.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
    p.u16(0xe) -= 0x10;
    const std::uint64_t state = arm.u64(kCupState);
    const bool back = (state==kArmUp||state==kArmDown)&&arm.u8(0x56)==0;
    w.anim(p, 0x138, p.u16(0x190), back ? 0x41 : 0x43, true, 0);
    const int count = p.u16(0x14e);
    int frame = wrapped(std::int64_t{arm.i32(0x28)}+0x20)/(0x400/count)%count;
    if (e.i32(kCupMirrored)==0) {   // of the cup, where only the arm's is ever set
        if (arm.i32(kCupAngle)<kHalf) frame = (count/2+frame)%count;
        if (arm.u8(kCupSide)==1) {
            frame = count-frame;
            if (frame>=count) frame -= count;
        }
    }
    p.i32(0x140) = frame;
    p.u8(0x56) = 1;
    e.u8(kCupRest+p.u16(0x196)) = 0x18;
}
template <class W> inline void cup_itself(Ent e, W& w) {
    const Ent arm = w.entity(e.u16(kCupOther));
    for (int k : {0, 4}) e.i32(8+k) += e.i32(0x18+k);
    if (e.i32(0x18)!=0) {
        const int half = w.frame_width(e, kCupSprite, w.st(kTeacup).u16(kCupFrames))/2;
        const bool right = e.i32(0x18)>0;
        if (w.tile_collision(e, w.zone().u8(0x240), right ? 3 : 1, 0, (right ? half : -half)*0x10000, 0, true)) {
            cup_breaks(e, arm, w);
            return;
        }
    }
    w.each(kPlayer, false, [&](Ent p) {
        const int id = p.u16(0x196);
        const auto bit = static_cast<int>(1u<<(id & 31));
        if (p.u64(0xf0)==kInCup) {
            if ((e.u8(kCupIn) & bit)!=0) cup_carry(e, arm, p, w);
            return;
        }
        e.u8(kCupIn) &= ~bit;
        p.i32(kPCup) = 0;
        const auto rest = e.u8(kCupRest+id);
        if (rest!=0) {
            rest -= 1;
            return;
        }
        const bool touched = w.check(kTouch, p, e, w.hitbox(e, kCupSprite, 3))!=0;
        int floor = 0;
        for (int i = 0; i<3; ++i) floor = w.check(kSolid, p, e, w.hitbox(e, kCupSprite, i));
        const bool lands = p.i32(0x1c)>=0&&floor==1;
        const int speed = p.i16(0x1a);
        if (((arm.i32(kCupSuck)!=0||speed>=3||speed<=-3)&&touched)||lands) cup_get_in(e, p, w);
    });
}
template <class W> inline void arm_begins(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    keep_at(e, 8, kCupFrom);
    e.i32(0x28) = static_cast<std::int32_t>(e.i32(kCupAngle));
    e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kCupSide));
    e.u8(kCupCount) = 0;
    e.u64(kCupTurn) = 0;
    if (e.i32(kCupAngle)<kHalf ? e.u8(kCupSide)==0 : e.u8(kCupSide)==1) e.i32(kCupMirrored) = 1;
    w.entity(e.u16(kCupOther)).u8(0x54) = 4;
    set_state(e, kCupState, kArmWaits);
}
/** Player 1 got in: off it goes. */
template <class W> inline void arm_waits(Ent e, W& w) {
    const Ent p = w.entity(0);
    cup_place(e, w);
    const Ent cup = w.entity(e.u16(kCupOther));
    const unsigned bit = 1u<<(p.u8(0x196) & 31);
    if ((e.u8(kCupIn) & bit)==0&&(cup.u8(kCupIn) & bit)!=0) {
        const bool down = e.u8(0x56)!=0;
        e.u64(0x18) = 0;
        e.i16(0x1e) = down ? 4 : -4;
        set_state(e, kCupState, down ? kArmDown : kArmUp);
        w.play(w.st(kTeacup).u16(kCupMoveSound));
    }
    e.u8(kCupIn) = static_cast<std::uint8_t>(cup.u8(kCupIn));
}
template <class W> inline void arm_moves(Ent e, bool down, W& w) {
    const std::int32_t y = e.i32(0xc), before = e.i32(0x28);
    for (int k : {0, 4}) e.i32(8+k) += e.i32(0x18+k);
    cup_place(e, w);
    const std::int32_t now = e.i32(0x28), back = wrapped(std::int64_t{before}-now);
    const bool counts_up = (e.u8(kCupSide)!=0)==down;
    bool half = false, there;
    if (counts_up) {
        half = back>1||(before<kHalf&&now>=kHalf);
        if (half) e.u8(kCupCount) += 1;
        there = e.u8(kCupCount)==e.u8(kCupMoves);
        if (there) e.u8(kCupCount) += 1;
    } else {
        half = back<-1||(before>=kHalf&&now<kHalf);
        if (half) e.u8(kCupCount) -= 1;
        there = e.u8(kCupCount)==0;
    }
    if (there) {
        e.u64(0x18) = 0;
        e.i32(0xc) = wrapped(std::int64_t{y}+(down ? y%0x80000 : -(y%0x80000)));
        cup_place(e, w);
        e.u8(0x56) = !down;
        set_state(e, kCupState, kArmWaits);
        if (e.i32(kCupFling)==0) return;
        e.u64(kCupTurn) = 0;
        e.u16(kCupFaster+2) = 0x14;
        set_state(e, kCupState, kArmThrows);
        half = true;
    }
    if (half) w.play(w.st(kTeacup).u16(kCupMoveSound));
}
/** Faster and faster around, and after ten halves the cup flies off. */
template <class W> inline void arm_throws(Ent e, W& w) {
    const Ent cup = w.entity(e.u16(kCupOther));
    const std::int32_t before = e.i32(0x28);
    cup_place(e, w);
    e.i32(kCupTurn) += e.i32(kCupFaster);
    e.i32(kCupFaster) += 0x8000;
    if (e.i16(kCupFaster+2)>=0x30) e.i32(kCupFaster) = 0x300000;
    const std::int32_t now = e.i32(0x28);
    const bool half = wrapped(std::int64_t{before}-now)>1||(before<kHalf&&now>=kHalf);
    if (half) e.u8(kCupCount) += 1;
    if (e.i8(kCupCount)>=10+(e.i32(kCupAngle)>=kHalf)&&before<0x100&&now>=0x100) {
        e.i32(kCupTurn) -= 2*std::int64_t{e.i32(kCupFaster)};
        cup_place(e, w);
        cup.i16(0x1a) = cup.i32(8)<e.i32(8) ? 0x10 : -0x10;
        set_state(e, kCupState, 0);
        cup_part(e, 2, true, e.i32(kCupHandle), e.i32(kCupHandle+4), -2, 0, cup.i32(0x18)/2, w);
        w.play(w.st(kTeacup).u16(kCupThrowSound));
    }
    if (half) w.play(w.st(kTeacup).u16(kCupMoveSound));
}
template <class W> inline void cup_update(Ent e, W& w) {
    const std::uint64_t run = next_state(e, kCupState);
    if (run==kCupItself) cup_itself(e, w);
    else if (run==kArmBegins) arm_begins(e, w);
    else if (run==kArmWaits) arm_waits(e, w);
    else if (run==kArmUp||run==kArmDown) arm_moves(e, run==kArmDown, w);
    else if (run==kArmThrows) arm_throws(e, w);
    const std::uint64_t state = e.u64(kCupState);
    if (e.u8(0x54)!=2||e.i8(kCupType)!=0||state==kArmThrows||state==0||w.on_screen(e)||w.start_on_screen(e, kCupFrom)) return;
    keep_at(e, 8, kCupFrom);
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    set_state(e, kCupState, kArmBegins);
    cup_place(e, w);
}
template <class W> inline void cup_stage_load(W& w) {
    const Static st = w.st(kTeacup);
    st.u16(kCupFrames) = w.sprites("Teacup.bin");
    st.u16(kCupMoveSound) = w.sfx("Stage/Rotate.wav");
    st.u16(kCupHitSound) = w.sfx("Stage/Impact3.wav");
    st.u16(kCupThrowSound) = w.sfx("3K_ICZ/Freeze.wav");
}

// ---------------------------------------------------------------------------------------------------------- PneumaticTube
constexpr int kTubeState = 0x60, kTubeType = 0x80, kTubeFrom = 0xa0, kTubeAt = 0xa8, kTubeOn = 0xc4, kTubeSprite = 0xd0, kTubeClosed = 0xf8, kTubeFast = 0x100,
              kTubeTop = 0x104, kTubeNode = 0x108, kTubeSlot = 0x10c, kTubeRest = 0x130;
constexpr int kTubeFrames = 4, kTubeInSound = 6, kTubeGoSound = 8, kTubeShutSound = 0xa, kTubeTurn = kTubeSprite+0x10, kTubeFrame = kTubeSprite+8, kTubeCount = kTubeSprite+0x16;
constexpr int kPTube = 0x320;   // of the player: the tube's slot
constexpr std::uint64_t kTubeBegins = 0x22dba0, kTubeWaits = 0x22da30, kTubeStarts = 0x22ddb0, kTubeGoes = 0x22dfc0, kTubeStops = 0x22dc10,
                        kTubeEmpties = 0x22d8b0, kTubeShuts = 0x22d740, kTubeShut = 0x22d820, kInTube = 0x22d4e0;
constexpr std::int32_t kTubeSpeed = 0x140000;
constexpr bool is_tube_state(std::uint64_t state) {
    return state==kTubeBegins||state==kTubeWaits||state==kTubeStarts||state==kTubeGoes||state==kTubeStops||state==kTubeEmpties||state==kTubeShuts||state==kTubeShut;
}

template <class W> inline void tube_create(Ent e, std::uint64_t data, W& w) {
    e.u8(0x95) = 1;
    w.platform_create(e);
    if (!w.in_game()) return;
    if (data!=0) e.i32(kTubeType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    keep_at(e, kTubeFrom, 8);
    const bool tube = e.i32(kTubeType)==0;
    e.u8(0x57) = static_cast<std::uint8_t>(tube ? w.layer_group(w.zone().u16(0x244))-1 : w.zone().u8(0x25e));
    set_state(e, kTubeState, tube ? kTubeBegins : 0);
    if (tube&&w.is(w.entity(w.slot(e)+1), kPneumaticTube)) e.i32(kTubeTop) = w.slot(e)+1;
    e.i32(kTubeSlot) = w.slot(e);
    w.anim(e, kTubeSprite, w.st(kPneumaticTube).u16(kTubeFrames), e.u16(kTubeType), true, tube ? 8 : 0);
    e.u16(kTubeFast) = static_cast<std::uint16_t>(e.u16(kTubeTurn));
    e.u16(kTubeTurn) = 0;
    twice_as_big(e);
}
/** 20 px a frame on the longer way to the next node, the other way as it comes. */
template <class W> inline void tube_aim(Ent e, W& w) {
    const Ent node = w.entity(e.u16(kTubeNode));
    const std::int32_t dx = wrapped(std::int64_t{node.i32(8)}-e.i32(kTubeAt)) >> 16, dy = wrapped(std::int64_t{node.i32(0xc)}-e.i32(kTubeAt+4)) >> 16;
    const std::int32_t wide = dx<0 ? -dx : dx, high = dy<0 ? -dy : dy;
    const auto part = [](std::int32_t a, std::int32_t b) { return b==0 ? 0 : (wrapped(std::int64_t{a}*0x10000)/b >> 2)*80; };
    e.i32(0x18) = high<wide ? kTubeSpeed : part(wide, high);
    e.i32(0x1c) = high<wide ? part(high, wide) : kTubeSpeed;
    for (int k : {0, 4})
        if (node.i32(8+k)<e.i32(kTubeAt+k)) e.i32(0x18+k) = -e.i32(0x18+k);
}
template <class W> inline void tube_solid(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, w.hitbox(e, kTubeSprite, 0)); });
}
template <class W> inline void tube_sways(Ent e, W& w) {
    e.i32(kTubeAt+4) = static_cast<std::int32_t>(e.i32(kTubeRest+4));
    e.i32(kTubeAt+4) += std::int64_t{w.sin1024(e.i32(0x28))}*0x100;
    e.i32(0x28) += 7;
}
template <class W> inline void tube_get_in(Ent e, Ent p, W& w) {
    p.i32(8) = static_cast<std::int32_t>(e.i32(8));
    p.i32(kPTube) = w.slot(e);
    set_state(p, 0xf0, kInTube);
    p.u8(0x56) = 0;
}
inline bool tube_has(Ent e, Ent p) { return (e.u8(kTubeOn) & 1u<<(p.u8(0x196) & 31))!=0&&p.i32(8)>=e.i32(8); }
/** What was shut comes off the screen while another tube goes, and back afterwards. */
template <class W> inline void tubes_shown(bool all, int from, int to, W& w) {
    w.each(kPneumaticTube, all, [&](Ent t) {
        if (t.i32(kTubeType)==0&&t.i32(kTubeClosed)!=0&&(t.u8(0x54)==0)==(from==0)) t.u8(0x54) = static_cast<std::uint8_t>(to);
    });
}
inline void tube_begins(Ent e) {
    e.u8(0x5d) = 1;
    const bool shut = e.i32(kTubeClosed)!=0;
    e.u8(0x54) = shut ? 4 : 2;
    keep_at(e, kTubeRest, kTubeFrom);
    set_state(e, kTubeState, shut ? kTubeShut : kTubeWaits);
}
template <class W> inline void tube_waits(Ent e, W& w) {
    tube_sways(e, w);
    w.each(kPlayer, false, [&](Ent p) {
        if (!tube_has(e, p)) return;
        tube_get_in(e, p, w);
        if (p.u16(0x196)!=0) return;
        e.u16(kTubeTurn) = static_cast<std::uint16_t>(e.u16(kTubeFast));
        set_state(e, kTubeState, kTubeStarts);
        w.play(w.st(kPneumaticTube).u16(kTubeInSound));
    });
    tube_solid(e, w);
}
/** It turns faster, then goes off to the PlatformNodes behind it in the scene's list. */
template <class W> inline void tube_starts(Ent e, W& w) {
    tube_sways(e, w);
    w.each(kPlayer, false, [&](Ent p) {
        if (!tube_has(e, p)) return;
        tube_get_in(e, p, w);
        p.i32(0x48) = 0;
    });
    e.u16(kTubeTurn) += 4;
    if (e.u16(kTubeTurn)>=0x100) {
        e.u16(kTubeTurn) = 0x100;
        e.i32(kTubeNode) = 0;
        for (int i = 0; i<4; ++i)
            if (w.is(w.entity(w.slot(e)+i), kPlatformNode)) e.i32(kTubeNode) = w.slot(e)+i;
        tube_aim(e, w);
        e.i32(0x28) = 0;
        set_state(e, kTubeState, kTubeGoes);
        w.play(w.st(kPneumaticTube).u16(kTubeGoSound));
        w.camera_close();
    }
    tube_solid(e, w);
}
template <class W> inline void tube_goes(Ent e, W& w) {
    for (int k : {0, 4}) e.i32(kTubeAt+k) += e.i32(0x18+k);
    const Ent node = w.entity(e.u16(kTubeNode));
    bool there = true;
    for (int k : {0, 4}) there &= e.i32(0x18+k)>0 ? e.i32(kTubeAt+k)>=node.i32(8+k) : e.i32(kTubeAt+k)<=node.i32(8+k);
    if (there) {
        e.i32(kTubeNode) += 1;
        if (w.is(w.entity(e.u16(kTubeNode)), kPlatformNode)) {
            tube_aim(e, w);
        } else {
            e.u64(0x18) = 0;
            for (int k : {0, 4})
                for (int to : {kTubeAt, 8, kTubeRest}) e.i32(to+k) = static_cast<std::int32_t>(node.i32(8+k));
            set_state(e, kTubeState, kTubeStops);
            w.each(kPlayer, false, [&](Ent p) {
                const std::int32_t x = p.i32(8);
                w.platform_stood(e, p, p.u16(0x196), e.u8(kTubeOn));
                p.i32(8) = x;
            });
            e.i32(0x28) = 0;
            w.camera_bound();
        }
    }
    tubes_shown(false, 1, 0, w);
    tube_solid(e, w);
}
template <class W> inline void tube_stops(Ent e, W& w) {
    tube_sways(e, w);
    e.u16(kTubeTurn) -= 8;
    const int slow = 3*e.u16(kTubeFast);
    if (e.u16(kTubeTurn)<=slow) {
        e.u16(kTubeTurn) = static_cast<std::uint16_t>(slow);
        if (e.i32(kTubeFrame)==9||e.i32(kTubeFrame)==10) {
            e.u16(kTubeTurn) = 0;
            w.each(kPlayer, false, [&](Ent p) {
                if (p.u64(0xf0)!=kInTube) return;
                p.u8(0x56) = 1;
                p.i32(0x48) = 1;
                w.anim(p, 0x138, p.u16(0x190), 0, true, 0);
                p.i32(kPTube) = 0;
                set_state(p, 0xf0, kPlayerGround);
            });
            set_state(e, kTubeState, kTubeEmpties);
        }
    }
    tube_solid(e, w);
}
/** When nobody is left in the door. */
template <class W> inline void tube_empties(Ent e, W& w) {
    tube_sways(e, w);
    const int frames = w.st(kPneumaticTube).u16(kTubeFrames);
    const Box door = w.frames_box(frames, 2, 1);
    bool left = true;
    w.each(kPlayer, false, [&](Ent p) { left &= w.check(kTouch, p, e, door)==0; });
    if (left) {
        w.anim(e, kTubeSprite, frames, 2, true, 0);
        set_state(e, kTubeState, kTubeShuts);
    }
    tube_solid(e, w);
}
template <class W> inline void tube_shuts(Ent e, W& w) {
    tube_sways(e, w);
    w.process(e, kTubeSprite);
    const int last = e.u16(kTubeCount)-1;
    if (e.i32(kTubeFrame)==last) {
        w.anim(e, kTubeSprite, w.st(kPneumaticTube).u16(kTubeFrames), 2, false, last);
        set_state(e, kTubeState, kTubeShut);
        w.play(w.st(kPneumaticTube).u16(kTubeShutSound));
    }
    tube_solid(e, w);
}
template <class W> inline void tube_shut(Ent e, W& w) {
    tube_sways(e, w);
    w.anim(e, kTubeSprite, w.st(kPneumaticTube).u16(kTubeFrames), 2, true, 0);
    e.i32(kTubeFrame) = e.u16(kTubeCount)-1;
    tube_solid(e, w);
}
template <class W> inline void tube_state(Ent e, std::uint64_t state, W& w) {
    if (state==kTubeBegins) tube_begins(e);
    else if (state==kTubeWaits) tube_waits(e, w);
    else if (state==kTubeStarts) tube_starts(e, w);
    else if (state==kTubeGoes) tube_goes(e, w);
    else if (state==kTubeStops) tube_stops(e, w);
    else if (state==kTubeEmpties) tube_empties(e, w);
    else if (state==kTubeShuts) tube_shuts(e, w);
    else if (state==kTubeShut) tube_shut(e, w);
}
template <class W> inline void tube_update(Ent e, W& w) {
    if (e.i32(kTubeType)!=0) return;
    w.platform_update(e);
    if (e.i32(kTubeTop)!=0) {
        const Ent top = w.entity(e.u16(kTubeTop));
        for (int k : {0, 4}) top.i32(8+k) = static_cast<std::int32_t>(e.i32(kTubeAt+k));
    }
    if (e.u8(0x54)!=2||w.start_on_screen(e, kTubeAt)||w.start_on_screen(e, kTubeFrom)) return;
    keep_at(e, 8, kTubeFrom);
    keep_at(e, kTubeAt, kTubeFrom);
    e.u64(0x18) = 0;
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    set_state(e, kTubeState, kTubeBegins);
    tubes_shown(true, 0, 4, w);
}
template <class W> inline void tube_late_update(Ent e, W& w) {
    if (e.i32(kTubeType)!=0||e.i32(kTubeClosed)!=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(kPTube)!=e.i32(kTubeSlot)||p.u64(0xf0)!=kInTube) return;
        w.platform_stood(e, p, p.u16(0x196), e.u8(kTubeOn));
        if (p.u64(0x130)!=0) w.camera_update(entity_at(p.u64(0x130)));
    });
}
/** he turns with the tube. */
template <class W> inline void in_tube_state(Ent p, W& w) {
    if (p.i32(kPTube)==0) {
        p.i32(0x48) = 1;
        set_state(p, 0xf0, kPlayerGround);
        return;
    }
    p.i32(0x48) = 0;
    const Ent tube = w.entity(p.u16(kPTube));
    p.i32(0x34) = 0;
    p.i32(0x18) = 0;
    w.anim(p, 0x138, p.u16(0x190), 0x28, true, 0);
    const std::int32_t frame = tube.i32(kTubeFrame)+8, count = p.u16(0x14e);
    p.i32(0x140) = frame>=count ? frame-count : frame;
}
template <class W> inline void tube_draw(Ent e, W& w) {
    const int at = e.i32(kTubeType)==0 ? kTubeAt : 8;
    w.draw_at(e, kTubeSprite, e.i32(at), e.i32(at+4));
}
template <class W> inline void tube_stage_load(W& w) {
    const Static st = w.st(kPneumaticTube);
    st.u16(kTubeFrames) = w.sprites("PneumaticTube.bin");
    st.u16(kTubeInSound) = w.sfx("Global/PeelCharge.wav");
    st.u16(kTubeGoSound) = w.sfx("Global/PeelRelease.wav");
    st.u16(kTubeShutSound) = w.sfx("Stage/Clack2.wav");
}

// ---------------------------------------------------------------------------------------------------------------- Zipline
constexpr int kZipLength = 0x60, kZipState = 0x68, kZipSprite = 0x78, kZipFrom = 0x98, kZipSwings = 0xa8, kZipWay = 0xa9, kZipTurn = 0xaa, kZipLinks = 0xac, kZipEnd = 0xd4,
              kZipLeft = 0xdc, kZipRight = 0xde, kZipHeld = 0xe0, kZipOver = 0xe4, kZipRest = 0xf4, kZipLong = 0x104, kZipOut = 0x106;
constexpr int kZipFrames = 4, kZipBox = 6, kZipReach = 0x220000, kZipStep = 0x15556;
constexpr std::uint64_t kZipBegins = 0x2567c0, kZipHangs = 0x256780, kZipGoes = 0x256800, kHanging = 0x15fa20, kNullGravity = 0x1e31d0;
constexpr std::uint8_t kZipPoses[16] = {1, 1, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 1, 1};

/** player 1 holding on pulls it out, then it goes the way he looks; it swings, and its links are one line. */
template <class W> inline void zip_links(Ent e, W& w) {
    const auto out = e.i16(kZipOut);
    if ((e.u8(kZipHeld) & 1)!=0) {
        e.u8(kZipWay) = static_cast<std::uint8_t>(w.entity(0).u8(0x56));
        if (out<e.i32(kZipLength)) {
            out = static_cast<std::int16_t>(out+1);
            if (out==e.i32(kZipLength)) set_state(e, kZipState, kZipGoes);
        }
    } else if (out>0) {
        out = static_cast<std::int16_t>(out-1);
        if (e.i32(kZipLong)<=0) {
            e.i32(0x28) = 0;
            e.u8(kZipSwings) = 0;
            e.u16(kZipTurn) = 0;
            e.i32(0x18) = 0;
            set_state(e, kZipState, kZipHangs);
        }
    }
    const int length = static_cast<std::int16_t>(out*0x33);
    if (e.i32(0x18)==0) {
        const bool back = e.u8(kZipSwings)!=0;
        e.i16(kZipTurn) = static_cast<std::int16_t>(e.i16(kZipTurn)+(back ? -0x40 : 0x40));
        e.i32(0x28) += e.i16(kZipTurn);
        if (back==(e.i32(0x28)<0)) e.u8(kZipSwings) = !back;
    } else {   // it trails behind
        const auto speed = static_cast<std::int16_t>((e.i32(0x18) >> 16)*0x400), angle = static_cast<std::int16_t>(0-e.i32(0x28));
        if (static_cast<std::int16_t>(angle-speed)<0) e.i32(0x28) += e.i32(0x28)>-0x3000 ? -0x180 : 0x180;
        else if (e.i32(0x28)<0x3000) e.i32(0x28) += 0x180;
        e.u8(kZipSwings) = e.i32(0x18)<0;
        e.u16(kZipTurn) = 0;
    }
    std::int32_t x = e.i32(8), y = e.i32(0xc);
    const int across = w.sin256(e.i32(0x28) >> 8)*length, down = w.cos256(e.i32(0x28) >> 8)*length;
    for (int i = 0; i<6; ++i) {
        e.i32(kZipLinks+8*i) = x;
        e.i32(kZipLinks+8*i+4) = y;
        x = wrapped(std::int64_t{x}+across);
        y = wrapped(std::int64_t{y}+down);
    }
}
template <class W> inline void zip_let_go(Ent e, Ent p, int i, W& w) {
    p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    e.u8(kZipHeld) &= ~(0x11<<i);
    e.i32(kZipOver+4*i) = 0;
    const bool keys = p.i32(0x2b0)==1||p.i32(0x2b4)==1||p.i32(0x2ac)==1;
    e.i32(kZipRest+4*i) = keys||p.u64(0xf0)==kPlayerHurt ? 0x40 : 0x10;
}
/** He jumps off: a ball, a little slower than most. */
template <class W> inline void zip_jump(Ent e, Ent p, int i, W& w) {
    w.play(w.player_sfx(0x124c));
    w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
    if (p.i32(0x1a8)!=2) p.u16(0x148) = static_cast<std::uint16_t>(p.u16(0x148)/2);
    p.i32(0x2c0) = 0;
    p.i32(0x2c4) = 1;
    set_state(p, 0xf0, kPlayerFalling);
    zip_let_go(e, p, i, w);
}
/** a step on the way from the last one over to @p e. */
template <class W> inline void zip_over(Ent e, Ent p, int i, W& w) {
    const auto over = e.i32(kZipOver+4*i);
    if (over==0) return;
    const bool right = over>0;
    over += right ? -kZipStep : kZipStep;
    if (right ? over<=0 : over>=0) {
        over = 0;
        w.play(w.player_sfx(0x1262));
        p.i32(0x308) = p.i32(0x308) ^ 1;
    }
    p.i32(8) += over & ~0xffff;
    if (p.i32(0x2b8)!=1) return;
    if (w.scene(kSceneVersus)!=0) {
        p.i32(0x1c) = -0x4000;
    } else {
        p.i32(0x1c) = -0x38000;
        if (p.i32(0x2b0)!=0) p.i32(0x18) = -0x20000;
        else if (p.i32(0x2b4)!=0) p.i32(0x18) = 0x20000;
    }
    zip_jump(e, p, i, w);
}
/** With his box' top at the middle of the handle, still, and turned with the links. */
template <class W> inline void zip_hang(Ent e, Ent p, W& w) {
    const Box box = w.hitbox(p, 0x138);
    const Static st = w.st(kZipline);
    p.u64(0x18) = 0;
    p.u64(0x30) = 0;
    p.i32(0x28) = 0;
    for (int k : {0, 4}) p.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
    const int top = st.i16(kZipBox+2), bottom = st.i16(kZipBox+6);
    p.i32(0xc) += (std::int64_t{(bottom-top)*0x8000} & ~0xffff)+(top-box.top)*0x10000;
    int angle = (e.i32(0x28) >> 8) & 0xff;
    if ((p.u8(0x56) & 1)!=0) angle = (0-angle) & 0xff;
    w.anim(p, 0x138, p.u16(0x190), 0x21, true, kZipPoses[((angle+8) >> 4) & 0xf]);
}
template <class W> inline void zip_grab(Ent e, Ent p, int i, W& w) {
    Box box = w.hitbox(p, 0x138);
    box.bottom = static_cast<std::int16_t>(box.top+4);
    if (w.touch_boxes(e, w.box_at(w.st(kZipline).address(kZipBox)), p, box)!=1) return;
    p.i32(0x50) = 0;
    zip_hang(e, p, w);
    p.i32(0x48) = 0;
    e.i32(kZipOver+4*i) = 0;
    e.u8(kZipHeld) |= 1<<i;
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    set_state(p, 0x120, kNullGravity);
    set_state(p, 0xf0, kHanging);
    p.i32(0x308) = w.rand(0, 2);
    w.play(w.player_sfx(0x1262));
    e.u8(0x54) = 2;
}
/** Left or right to another handle within 34 px; whether there was one. */
template <class W> inline bool zip_next(Ent e, Ent p, int i, W& w) {
    const bool left = p.i32(0x2b0)==1;
    if (!left&&p.i32(0x2b4)!=1) return false;
    bool found = false;
    w.each(kZipline, false, [&](Ent o) -> bool {
        if (o.p==e.p) return true;
        const std::uint32_t away = left ? e.u32(8)-o.u32(kZipEnd) : o.u32(kZipEnd)-e.u32(8);
        std::int32_t high = wrapped(std::int64_t{e.i32(0xc)}-o.i32(kZipEnd+4));
        if (high<0) high = wrapped(std::int64_t{o.i32(kZipEnd+4)}-e.i32(0xc));
        if (away-1u>static_cast<unsigned>(kZipReach-2)||high>=0x40000) return true;
        e.u8(kZipHeld) &= ~(1<<i);
        e.i32(kZipRest+4*i) = 0x10;
        o.u8(kZipHeld) |= 1<<i;
        o.i32(kZipOver+4*i) = left ? 0x200000 : -0x200000;
        o.i32(kZipRest+4*i) = 0;
        const int frame = p.i32(0x1a8)!=0x20 ? 3 : p.i32(0x308)!=0 ? 6 : left;
        w.anim(p, 0x138, p.u16(0x190), 0x24, false, frame);
        p.i32(8) = static_cast<std::int32_t>(o.i32(kZipEnd));
        if (w.slot(o)<w.current_slot()) zip_over(o, p, i, w);   // it has had its turn
        found = true;
        return false;
    });
    return found;
}
template <class W> inline void zip_holds(Ent e, Ent p, int i, W& w) {
    zip_hang(e, p, w);
    if (e.i32(kZipOver+4*i)==0) {
        if (p.i32(0x2b0)==1) p.u8(0x56) = 1;
        if (p.i32(0x2b4)==1) p.u8(0x56) = 0;
        if (p.i32(0x2b8)==1) {
            p.i32(0x1c) = -0x38000;
            p.i32(0x18) = static_cast<std::int32_t>(e.i32(0x18));
            zip_jump(e, p, i, w);
        } else {
            const bool fixed = (e.u8(kZipHeld) & 0x10<<i)!=0&&p.i32(0x20c)!=1;
            if (fixed||!zip_next(e, p, i, w)) w.anim(p, 0x138, p.u16(0x190), p.i32(0x1a8)==0x20&&p.i32(0x308)==1 ? 0x46 : 0x21, false, 0);
        }
    }
    zip_over(e, p, i, w);
}
/** the entity is at its handle meanwhile. */
template <class W> inline void zip_players(Ent e, W& w) {
    const std::int32_t at[2] = {e.i32(8), e.i32(0xc)};
    keep_at(e, 8, kZipEnd);
    w.each(kPlayer, false, [&](Ent p) {
        const int i = w.slot(p);
        const auto rest = e.i32(kZipRest+4*i);
        if (rest>0) rest -= 1;
        const std::uint64_t state = p.u64(0xf0);
        if ((e.u8(kZipHeld) & 1<<i)==0) {
            if (state!=kHanging&&rest==0) zip_grab(e, p, i, w);
        } else if (state==kPlayerHurt) {
            zip_let_go(e, p, i, w);
        } else if (state==kHanging&&rest==0) {
            zip_holds(e, p, i, w);
        } else {
            e.u8(kZipHeld) &= ~(1<<i);
            if (w.can_act(p)) p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
        }
    });
    for (int k : {0, 1}) e.i32(8+4*k) = at[k];
}
/** back to its start when neither is seen. */
template <class W> inline void zip_away(Ent e, W& w) {
    if (e.u8(0x54)!=2||w.on_screen(e)||w.start_on_screen(e, kZipFrom)) return;
    keep_at(e, 8, kZipFrom);
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    e.u64(0x18) = 0;
    e.i32(kZipSwings) = 0;
    set_state(e, kZipState, kZipBegins);
}
template <class W> inline void zip_hangs(Ent e, W& w) {
    zip_links(e, w);
    zip_players(e, w);
    zip_away(e, w);
}
/** Along its line between the two ends, faster and, turned back, three times so. */
template <class W> inline void zip_goes(Ent e, W& w) {
    for (int k : {0, 4}) e.i32(8+k) += e.i32(0x18+k);
    const auto speed = e.i32(0x18);
    if (e.u8(kZipWay)==0) {
        speed += 0x2000;
        if (speed<0) speed += 0x6000;
    } else {
        speed -= 0x2000;
        if (speed>0) speed -= 0x6000;
    }
    const int from = e.i16(kZipFrom+2), left = from-e.i16(kZipLeft), right = from+e.i16(kZipRight);
    if (e.i16(0xa)<=left) {
        e.i16(0xa) = static_cast<std::int16_t>(left);
        if (speed<0) speed = 0;
    } else if (e.i16(0xa)>=right) {
        e.i16(0xa) = static_cast<std::int16_t>(right);
        if (speed>0) speed = 0;
    }
    zip_hangs(e, w);
}
template <class W> inline void zip_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kZipState);
    if (state==kZipBegins) {
        e.u8(0x5d) = 1;
        e.u8(0x54) = 2;
        keep_at(e, kZipEnd, 8);
        set_state(e, kZipState, kZipHangs);
    } else if (state==kZipHangs) {
        zip_hangs(e, w);
    } else if (state==kZipGoes) {
        zip_goes(e, w);
    }
    zip_players(e, w);   // once more
    zip_away(e, w);
}
template <class W> inline void zip_create(Ent e, W& w) {
    if (!w.in_game()) {
        e.i32(kZipLength) = 0x28;
        e.i32(kZipLeft) = 0x1000020;
        return;
    }
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    keep_at(e, kZipFrom, 8);
    set_state(e, kZipState, kZipBegins);
    w.anim(e, kZipSprite, w.st(kZipline).u16(kZipFrames), 0, true, 0);
}
template <class W> inline void zip_draw(Ent e, W& w) {
    w.set_frame(e, kZipSprite, 1);
    for (int i = 0; i<6; ++i) w.draw_at(e, kZipSprite, e.i32(kZipLinks+8*i), e.i32(kZipLinks+8*i+4));
    w.set_frame(e, kZipSprite, 0);
    w.draw(e, kZipSprite);
    w.set_frame(e, kZipSprite, 2);
    w.draw_at(e, kZipSprite, e.i32(kZipEnd), e.i32(kZipEnd+4));
}
template <class W> inline void zip_stage_load(W& w) {
    const Static st = w.st(kZipline);
    st.u16(kZipFrames) = w.sprites("Zipline.bin");
    const Box handle = w.frame_box(st.u16(kZipFrames), 0, 2);
    std::memcpy(st.at(kZipBox), &handle, sizeof(handle));
}

}  // namespace s3k_lbz
