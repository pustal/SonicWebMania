// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hcz_flood.hpp"
#include "hcz_transition.hpp"

namespace s3k_lbz {

using namespace s3k_raw;
using s3k_hcz::box_of;
using s3k_hcz::box_put;

constexpr std::uint64_t kPlayerGround = 0x1ea160, kPlayerRolling = 0x1eba50, kPlayerFalling = 0x1e63a0, kNoGravity = 0x1e31a0;

// ------------------------------------------------------------------------------------------------------------ ExhaustPort
// Type, size, speed, the box made of the size, the state, the start, the frames since somebody came out.
constexpr int kPortType = 0x60, kPortSize = 0x64, kPortBox = 0x6c, kPortSpeed = 0x74, kPortState = 0x78, kPortFrom = 0x88, kPortRest = 0x90;
constexpr int kPortInSound = 4, kPortOutSound = 6, kPortRests = 0x10, kPortSmoke = 0x10;
constexpr std::uint64_t kPortIn = 0x251430, kPortOut = 0x251620, kPortWall = 0x251960, kBlown = 0x2512b0;
constexpr int kPBlownTo = 0x318, kPBlownSpeed = 0x31c, kPBlownNow = 0x320;   // of the player: the port's way and 1, the speed, the speed there

/** into a ball, whose middle is lower. */
template <class W> inline void roll_up(Ent p, W& w) {
    w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
    const int side = p.u8(0x5a);
    const std::int64_t by = (side==0||side==1 ? 1 : -1)*std::int64_t{p.i32(0x214)};
    if (side<4) p.i32(side%2==0 ? 0xc : 8) += by;
    if ((side==0||side==2)&&p.u64(0x130)!=0) entity_at(p.u64(0x130)).i32(0xc4) = static_cast<std::int32_t>(by);
    p.i32(0x1d8) = 0;
    set_state(p, 0xf0, kPlayerRolling);
}
/** on he goes; on the ground as fast as he was made, to his left and right by the side he runs on. */
inline void blown_state(Ent p) {
    p.i32(0x30) = static_cast<std::int32_t>(p.i32(0x28));
    if (p.i32(0x50)!=0&&p.i32(0x1e0)==0) p.i32(0x34) = static_cast<std::int32_t>(p.u8(0x5a)>=2 ? p.u32(kPBlownSpeed) : 0u-p.u32(kPBlownSpeed));
    p.i32(kPBlownNow) = static_cast<std::int32_t>(p.i32(0x34));
    p.i32(0x38) = 2;
    set_state(p, 0x110, 0);
    set_state(p, 0x100, 0);
    set_state(p, 0xf0, kBlown);
}
template <class W> inline void port_in(Ent e, W& w) {
    const int way = e.u8(0x56);
    const bool across = way==2||way==3;
    w.each(kPlayer, false, [&](Ent p) {
        if (!w.touch_default(p, e, box_of(e, kPortBox))) return;
        if ((across&&(p.i32(0x50)==0||p.i32(0x1e0)==0))||p.u64(0xf0)==kBlown) {
            p.i32(kPBlownTo) = way+1;
            return;
        }
        if (way<2) {
            p.i32(8) = static_cast<std::int32_t>(e.i32(8));
            p.u16(0x1e) = static_cast<std::uint16_t>(e.u16(kPortSpeed));
        } else if (across) {
            p.u16(0x1a) = static_cast<std::uint16_t>(e.u16(kPortSpeed));
        }
        roll_up(p, w);
        p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
        s3k_transition::park(p);
        set_state(p, 0x120, kNoGravity);
        set_state(p, 0x110, 0);
        set_state(p, 0x100, 0);
        set_state(p, 0xf0, kBlown);
        const auto speed = static_cast<std::int32_t>(e.u32(kPortSpeed)<<16);
        for (int off : {kPBlownSpeed, 0x34, kPBlownNow}) p.i32(off) = speed;
        w.play(w.st(kExhaustPort).u16(kPortInSound));
    });
}
/** Sixteen clouds come out with him. */
template <class W> inline void port_smoke(Ent e, W& w) {
    for (int i = 0; i<e.i16(kPortRest); ++i) {
        const Ent d = w.create(kDebris, 1, e.i32(8), e.i32(0xc));
        w.anim(d, 0x70, w.st(kExplosion).u16(4), 1, true, 1);
        d.u16(0x80) = static_cast<std::uint16_t>(d.u16(0x80)*2);
        d.u8(0x57) = static_cast<std::uint8_t>(w.layer_group(w.zone().u16(0x244))-1);
        d.i32(0x110) = 4*i;
        d.u8(0x5d) = 0;
        for (int off : {0x20, 0x24}) d.u32(off) = d.u32(off)*4;
        d.u64(0x18) = 0;
        const int way = e.u8(0x56);
        if (way>3) continue;
        const int axis = way<2 ? 4 : 0;
        const bool back = way==0||way==2;
        if (way!=0) d.i32(8+axis) += way==2 ? std::int64_t{e.i32(kPortSize)} : -std::int64_t{e.i32(kPortSize+axis)};
        d.i16(0x1a+axis) = back ? -kPortSmoke : kPortSmoke;
        d.i32(8+axis) -= d.i32(0x18+axis);
    }
}
template <class W> inline void port_out(Ent e, W& w) {
    e.i16(kPortRest) = static_cast<std::int16_t>(e.i16(kPortRest)+1);
    if (e.i16(kPortRest)>kPortRests) e.i16(kPortRest) = kPortRests;
    const int way = e.u8(0x56);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(kPBlownTo)!=way+1||p.u64(0xf0)!=kBlown||!w.touch_default(p, e, box_of(e, kPortBox))) return;
        p.u64(0x18) = 0;
        p.i32(0x34) = 0;
        if (way==2||way==3) p.u8(0x56) = way==2;
        if (way<4) p.u16(way<2 ? 0x1e : 0x1a) = static_cast<std::uint16_t>(e.u16(kPortSpeed));
        p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
        for (int off : {0x2c0, 0x50, kPBlownTo, kPBlownSpeed, kPBlownNow, 0x38}) p.i32(off) = 0;
        p.u8(0x5a) = 0;
        w.restore_input(p);
        w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
        set_state(p, 0x110, kPlayerGround);
        set_state(p, 0x100, kPlayerFalling);
        set_state(p, 0xf0, kPlayerFalling);
        if (e.i16(kPortRest)==kPortRests) port_smoke(e, w);
        e.i16(kPortRest) = 0;
        w.play(w.st(kExhaustPort).u16(kPortOutSound));
    });
}
/** A wall; a flat one that is open from above for who jumps in, and lets go who stands over it. */
template <class W> inline void port_wall(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kBlown) return;
        const std::int32_t high = e.i32(kPortSize+4);
        if (e.i32(kPortSize)>high) {
            const auto top = static_cast<std::int32_t>(e.u32(0xc)-static_cast<std::uint32_t>(high));
            if (p.i32(0xc)<top ? p.i32(0x1c)<0 : p.i32(0x50)!=0) return;
        }
        w.check(kSolid, p, e, box_of(e, kPortBox));
    });
}
template <class W> inline void port_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kPortState);
    if (state==kPortIn) port_in(e, w);
    else if (state==kPortOut) port_out(e, w);
    else if (state==kPortWall) port_wall(e, w);
}
template <class W> inline void port_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kPortType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    for (int k : {0, 4}) e.i32(kPortFrom+k) = static_cast<std::int32_t>(e.i32(8+k));
    const int type = e.i8(kPortType);
    if (type==1) e.u16(kPortRest) = kPortRests;
    if (type>=0&&type<3) set_state(e, kPortState, type==0 ? kPortIn : type==1 ? kPortOut : kPortWall);
    const std::int16_t wide = e.i16(kPortSize+2), high = e.i16(kPortSize+6);
    box_put(e, kPortBox, {static_cast<std::int16_t>(-wide), static_cast<std::int16_t>(-high), wide, high});
}
template <class W> inline void port_stage_load(W& w) {
    const Static st = w.st(kExhaustPort);
    st.u16(kPortInSound) = w.sfx("Global/PeelRelease.wav");
    st.u16(kPortOutSound) = w.sfx("Stage/CannonFire.wav");
}

// ------------------------------------------------------------------------------------------------------------ DoorTrigger
constexpr int kLampTag = 0x68, kLampOn = 0x78, kLampSprite = 0x88, kLampState = 0xa8, kLampFrames = 4;
constexpr Box kLampBox{-12, -12, 12, 12};

template <class W> inline void lamp_break(Ent e, W& w) {
    w.create(kExplosion, 0, e.i32(8), e.i32(0xc)).u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    w.play(w.st(kItemBox).u16(0x1a));
    e.u8(0x5d) = 0;
    set_state(e, kLampState, 0);
    for (int off : {0x74, 0x7c, 0x6c, 0x70, kLampOn}) e.i32(off) = 1;
}
/** Whether the player attacks by rolling or with what only his kind has. */
inline bool attacks(Ent p) {
    const int animation = p.u16(0x144);
    if (animation==0xf) return true;
    switch (p.i32(0x1a8)) {
        case 1: case 16: return animation==0x46;
        case 4: return animation==0x4a||animation==0x47;
        case 8: return animation==0x47||animation==0x46;
        default: return false;
    }
}
template <class W> inline void lamp_update(Ent e, W& w) {
    if (e.u8(0x5d)==0) return;
    if (w.hammer(e, kLampBox)) {
        w.boss_hit(w.hammer_owner(), e);
        lamp_break(e, w);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) -> bool {
        if (p.i32(0x20c)!=0||w.check(kBadnikTouch, p, e, kLampBox)!=1) return true;
        if (!attacks(p)) return false;
        if (w.boss_hit(p, e)&&p.i32(0x50)!=0) p.i32(0x34) = static_cast<std::int32_t>(0u-p.u32(0x34));
        lamp_break(e, w);
        return false;
    });
}
template <class W> inline void lamp_create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    w.anim(e, kLampSprite, w.st(kDoorTrigger).u16(kLampFrames), 0, true, 0);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
}
template <class W> inline void lamp_stage_load(W& w) { w.st(kDoorTrigger).u16(kLampFrames) = w.sprites("DoorTrigger.bin"); }

// ---------------------------------------------------------------------------------------------------------- ReversingDoor
// Type 0 stands up and turns to the left, 1 lies to the left and turns up, 2 and 3 the same to the right.
constexpr int kDoorType = 0x60, kDoorLength = 0x61, kDoorTag = 0x64, kDoorLinks = 0x68, kDoorOn = 0x80, kDoorState = 0x88, kDoorSprite = 0x98,
              kDoorFrom = 0xb8, kDoorUp = 0xc0, kDoorSide = 0xc1, kDoorFrames = 4;
constexpr std::uint64_t kDoorBegins = 0x252cc0, kDoorWaits = 0x252c20, kDoorTurns = 0x252e40;

/** the hinge first, then all of it, up and to the side. */
template <class W> inline void door_solid(Ent e, W& w) {
    constexpr Box hinge{-8, -8, 8, 8};
    Box box = hinge;
    const int up = e.u8(kDoorUp), side = e.u8(kDoorSide), type = e.i8(kDoorType);
    if (up!=0) box.top = static_cast<std::int16_t>(-8-16*up);
    if (side!=0&&(type==0||type==1)) box.left = static_cast<std::int16_t>(-8-16*side);
    if (side!=0&&(type==2||type==3)) box.right = static_cast<std::int16_t>(16*side+8);
    for (const Box& b : {hinge, box}) w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, b); });
}
template <class W> inline void door_begins(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    const int type = e.i8(kDoorType);
    if (type>=0&&type<4) {
        e.u8(type%2==0 ? kDoorUp : kDoorSide) = static_cast<std::uint8_t>(e.u8(kDoorLength));
        e.u8(type%2==0 ? kDoorSide : kDoorUp) = 0;
    }
    set_state(e, kDoorState, kDoorWaits);
    if (e.i32(kDoorTag)<=0) return;
    w.each(kDoorTrigger, true, [&](Ent t) {
        if (t.u8(kLampTag)!=e.i32(kDoorTag)) return;
        s3k_hcz::link(e, kDoorLinks, t.address(kLampOn), w);
        s3k_hcz::reach(e, t);
        for (int off : {0x20, 0x24}) e.u32(off) = 2*(e.u32(off)+(std::uint32_t{e.u8(kDoorLength)} << 20));
    });
}
inline Ref<std::int32_t> door_link(Ent e, int i) {
    std::uint64_t address;
    std::memcpy(&address, entity_at(e.u64(kDoorLinks)+8*static_cast<std::uint64_t>(i)).p, sizeof(address));
    return {entity_at(address).p};
}
inline int door_links(Ent e) { return static_cast<int>((e.u64(kDoorLinks+8)-e.u64(kDoorLinks))/8); }
template <class W> inline void door_waits(Ent e, W& w) {
    for (int i = 0, n = door_links(e); i<n; ++i) {
        if (door_link(e, i)==0) continue;
        e.i32(kDoorOn) = i;
        set_state(e, kDoorState, kDoorTurns);
        break;
    }
    door_solid(e, w);
}
/** A tile a frame goes from the one arm to the other; then the trigger counts again. */
template <class W> inline void door_turns(Ent e, W& w) {
    const int type = e.i8(kDoorType);
    if (type>=0&&type<4) {
        const auto less = e.u8(type%2==0 ? kDoorUp : kDoorSide), more = e.u8(type%2==0 ? kDoorSide : kDoorUp);
        if (less!=0) less = static_cast<std::uint8_t>(less-1);
        if (more<e.u8(kDoorLength)) more = static_cast<std::uint8_t>(more+1);
        if (more==e.u8(kDoorLength)) set_state(e, kDoorState, kDoorWaits);
    }
    if (e.u64(kDoorState)==kDoorWaits&&type>=0&&type<4) e.u8(kDoorType) = static_cast<std::uint8_t>(type ^ 1);
    if (e.u64(kDoorState)!=kDoorTurns) door_link(e, e.i32(kDoorOn)) = 0;
    door_solid(e, w);
}
template <class W> inline void door_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kDoorState);
    if (state==kDoorBegins) door_begins(e, w);
    else if (state==kDoorWaits) door_waits(e, w);
    else if (state==kDoorTurns) door_turns(e, w);
}
template <class W> inline void door_draw(Ent e, W& w) {
    const int type = e.i8(kDoorType);
    w.anim(e, kDoorSprite, w.st(kReversingDoor).u16(kDoorFrames), type, true, 0);
    for (int i = 1; i<=e.u8(kDoorUp); ++i) w.draw_at(e, kDoorSprite, e.i32(8), static_cast<std::int32_t>(e.u32(0xc)-0x100000u*static_cast<unsigned>(i)));
    if (type<0||type>3) return;
    for (int i = 1; i<=e.u8(kDoorSide); ++i)
        w.draw_at(e, kDoorSprite, static_cast<std::int32_t>(e.u32(8)+(type<2 ? 0u-0x100000u : 0x100000u)*static_cast<unsigned>(i)), e.i32(0xc));
}
template <class W> inline void door_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kDoorType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-2);
    for (int k : {0, 4}) e.i32(kDoorFrom+k) = static_cast<std::int32_t>(e.i32(8+k));
    set_state(e, kDoorState, kDoorBegins);
    w.anim(e, kDoorSprite, w.st(kReversingDoor).u16(kDoorFrames), 0, true, 0);
}
template <class W> inline void door_stage_load(W& w) { w.st(kReversingDoor).u16(kDoorFrames) = w.sprites("ReversingDoor.bin"); }

// -------------------------------------------------------------------------------------------------------- LBZFlamethrower
constexpr int kFlameState = 0x60, kFlameBody = 0x70, kFlameFire = 0x90, kFlameEvery = 0xb0, kFlameAfter = 0xb2, kFlameFrames = 4;
constexpr std::uint64_t kFlameBegins = 0x22cc60;   // the state is never run

template <class W> inline void flame_update(Ent e, W& w) {
    const auto out = [&] { return e.i32(kFlameFire+8)>=e.u16(kFlameFire+0x16)-1; };
    if (e.i32(kFlameFire+8)==e.u16(kFlameFire+0x16)-1) {
        e.u8(0x54) = 4;
        if (static_cast<std::int32_t>(e.u16(kFlameAfter)+w.zone().u32(0x14c))%e.u16(kFlameEvery)==0) {
            e.u8(0x54) = 2;
            w.anim(e, kFlameFire, w.st(kLBZFlamethrower).u16(kFlameFrames), 1, true, 0);
            w.play(w.st(kShield).u16(0x12));
        }
    } else {
        w.process(e, kFlameFire);
    }
    w.each(kPlayer, false, [&](Ent p) {
        w.check(kSolid, p, e, {-16, -16, 16, 16});
        if (!out()&&w.check(kTouch, p, e, w.hitbox(e, kFlameFire))==1) w.fire_hurt(p, e);
    });
}
template <class W> inline void flame_create(Ent e, W& w) {
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5b) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    w.anim(e, kFlameBody, w.st(kLBZFlamethrower).u16(kFlameFrames), 0, false, 0);
    w.anim(e, kFlameFire, w.st(kLBZFlamethrower).u16(kFlameFrames), 1, true, 8);
    if (w.in_game()) set_state(e, kFlameState, kFlameBegins);
}
template <class W> inline void flame_draw(Ent e, W& w) {
    w.draw(e, kFlameBody);
    w.draw(e, kFlameFire);
}
template <class W> inline void flame_stage_load(W& w) {
    char name[] = "LBZFlamethrower1.bin";
    name[15] = static_cast<char>('1'+w.zone().u8(4));
    w.st(kLBZFlamethrower).u16(kFlameFrames) = w.sprites(w.zone().i32(0x898)!=0 ? name : "LBZFlamethrower.bin");
}

}  // namespace s3k_lbz
