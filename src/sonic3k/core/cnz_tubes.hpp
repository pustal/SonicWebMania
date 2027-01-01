// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_carriers.hpp"
#include "hcz_flood.hpp"

namespace s3k_cnz {

constexpr std::uint64_t kInTube = 0x1ec560;
constexpr int kTailAnim = 0x158, kPlayerRollSfx = 0x124e;

/** The state: he falls through it on its own; Tails' tails turn with him. */
template <class W> inline void in_tube_state(Ent p, W& w) {
    p.i32(0x50) = 0;
    if (p.i32(0x1a8)!=2) return;
    w.anim(p, kTailAnim, p.u16(0x192), 1, false, 0);
    if (p.i32(0x38)==1) {
        p.i32(kTailAnim+0x30) = static_cast<std::int32_t>(p.i32(0x30));
        p.i32(kTailAnim+0x34) = p.i32(0x34)<0 ? static_cast<std::int32_t>(p.i32(kTailAnim+0x34)) | 1 : p.u8(0x56);
        return;
    }
    const std::int32_t angle = 2*w.atan2(p.i32(0x18), p.i32(0x1c));
    p.i32(kTailAnim+0x30) = (p.u8(0x56) & 1)!=0 ? (angle-0x100) & 0x1ff : angle;
    p.i32(kTailAnim+0x34) = p.u8(0x56);
}

// ------------------------------------------------------------------------------------------------------------- OneWayDoor

template <class W> inline void one_way_door_stage_load(W& w) {
    const auto in = [&](std::initializer_list<const char*> folders) {
        for (const char* name : folders)
            if (w.is_folder(name)) return true;
        return false;
    };
    const char* sprite = in({"3K_HCZ1", "3K_HCZ2"}) ? "3K_HCZ/ButtonDoor.bin"
        : in({"3K_CNZ", "M3K_CNZ", "BR4_3K_CNZ"}) ? "3K_CNZ/OneWayDoor.bin"
        : in({"3K_DEZ1", "3K_DEZ2", "M3K_DEZ1", "BRB_3K_DEZ2", "DLC_DEZ2"}) ? "3K_DEZ/OneWayDoor.bin" : nullptr;
    const Static st = w.st(kOneWayDoor);
    if (sprite!=nullptr) st.u16(4) = w.sprites_of(sprite);
    st.u16(6) = w.sfx("Stage/Clack2.wav");
}

// ----------------------------------------------------------------------------------------------------------- TwistedTubes

constexpr std::uint64_t kTubesEntrance = 0x20b0f0, kTubesIntoLeft = 0x20b890, kTubesIntoRight = 0x20b900, kTubesFirst = 0x20b610, kTubesToLeft = 0x20b520,
                        kTubesToRight = 0x20b700, kTubesOutLeft = 0x20b3a0, kTubesOutRight = 0x20b460;
constexpr int kTubesHeight = 0x70, kTubesTime = 0x74, kTubesPlayer = 0x78, kTubesTop = 0x80, kTubesPart = 0xa0;
constexpr int kTubesBox = 4, kTubesLeft = 0xc, kTubesRight = 0x14, kTubesInside = 0x1c, kTubesSprites = 0x20;   // the static's

inline Box box_in(Static st, int off) { return {st.i16(off), st.i16(off+2), st.i16(off+4), st.i16(off+6)}; }
inline void box_into(Static st, int off, Box b) {
    st.i16(off) = b.left;
    st.i16(off+2) = b.top;
    st.i16(off+4) = b.right;
    st.i16(off+6) = b.bottom;
}
inline void tubes_static_load(Static st) {
    std::memset(st.p, 0, 0x20);
    st.i32(kTubesSprites) = -1;
}
/** @p player the address of whom this one is made to carry, 0 for the scene's own. */
template <class W> inline void tubes_create(Ent e, std::uint64_t player, W& w) {
    e.u8(0x5b) = 1;
    if (w.in_editor()) return;
    if (player!=0) {
        e.u64(kTubesPlayer) = player;
        e.u8(0x54) = 2;
        set_state(e, 0x60, entity_at(player).i32(8)>e.i32(8) ? kTubesIntoRight : kTubesIntoLeft);
        return;
    }
    e.u8(0x5d) = 1;
    e.u8(0x57) = group_of(w, 0x25e);
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = (e.u8(kTubesHeight)+4)*0x200000;
    const int frames = w.st(kTwistedTubes).u16(kTubesSprites);
    w.anim(e, kTubesTop, frames, 0, true, 0);
    w.anim(e, kTubesPart, frames, 0, true, 1);
    set_state(e, 0x60, kTubesEntrance);
}
template <class W> inline void tubes_draw(Ent e, W& w) {
    const std::int32_t x = e.i32(8);
    std::int32_t y = e.i32(0xc);
    w.draw_at(e, kTubesTop, x, y);
    y = wrap(static_cast<std::int64_t>(y)+0x400000);
    for (int i = 0; i<e.u8(kTubesHeight)+2; ++i, y = wrap(static_cast<std::int64_t>(y)+0x200000)) w.draw_at(e, kTubesPart, x, y);
}
template <class W> inline void tubes_entrance(Ent e, W& w) {
    const Static st = w.st(kTwistedTubes);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0xf0)==kInTube) return;
        w.check(kSolid, p, e, box_in(st, kTubesBox));
        int turns = 2;
        if (w.check(kTouch, p, e, box_in(st, kTubesLeft))!=1) {
            if (w.check(kTouch, p, e, box_in(st, kTubesRight))!=1) return;
            turns = 3;
        }
        Ent helper = w.create(kTwistedTubes, p.address(), e.i32(8), wrap(static_cast<std::int64_t>(e.i32(0xc))+0x300000));
        helper.i32(0x44) = 1;
        helper.u8(kTubesHeight) = static_cast<std::uint8_t>(e.u8(kTubesHeight)+turns);
        set_state(p, 0xf0, kInTube);
        for (int off : {0x50, 0x48, 0x4c, 0x18, 0x1c}) p.i32(off) = 0;
        p.u8(0x57) = 1;
        set_state(p, 0x100, 0);
        set_state(p, 0x110, 0);
        set_state(p, 0x120, kNullGravity);
        st.u8(kTubesInside+w.slot(p)) = 1;
        w.play(w.player_sfx(kPlayerRollSfx));
        w.anim(p, 0x138, p.u16(kFrames), 0xf, false, 0);
        p.u16(0x148) = 0xf0;
    });
}
/** The shield around @p p, if he has one, @p over the things or behind them. */
template <class W> inline void tube_shield(Ent p, int over, W& w) {
    if (p.u8(0xe8)!=0) w.entity(static_cast<std::uint16_t>(w.slot(p)+w.shield_slot())).i32(0x38) = over;
}
template <class W> inline void tubes_into(Ent e, bool right, W&) {
    const Ent p = entity_at(e.u64(kTubesPlayer));
    for (int k = 0; k<8; k += 4) {
        const std::int64_t to = k!=0 ? -0x80000 : right ? 0x380000 : -0x380000;
        p.i32(8+k) += wrap(static_cast<std::int64_t>(e.i32(8+k))-p.i32(8+k)+to) >> 3;
    }
    e.i32(kTubesTime) += 1;
    if (e.i32(kTubesTime)!=8) return;
    e.i32(kTubesTime) = 0;
    e.u8(0x56) = right;
    set_state(e, 0x60, right ? kTubesToLeft : kTubesFirst);
}
template <class W> inline void tubes_turn(Ent e, std::uint64_t state, W& w) {
    const Ent p = entity_at(e.u64(kTubesPlayer));
    const auto released = [&] { w.st(kTwistedTubes).u8(kTubesInside+w.slot(p)) = 0; };
    const int way = state==kTubesToLeft ? 1 : -1;
    e.i32(0x28) += 0xa;
    const std::int32_t angle = e.i32(0x28), part = w.cos256(angle);
    p.i32(8) = wrap(static_cast<std::int64_t>(e.i32(8))+way*part*0x3800);
    p.i32(0xc) = wrap(static_cast<std::int64_t>(e.i32(0xc))-part*0x1000);
    p.i32(0x18) = -way*0x40000;
    p.i32(0x1c) = 0x10000;
    if (angle>=0x80) {
        e.i32(0x28) = 0;
        if (state==kTubesToRight) e.u8(kTubesHeight) += -1;
        if (state!=kTubesToRight||e.u8(kTubesHeight)!=0) {
            e.i32(0xc) += state==kTubesFirst ? 0x200000 : 0x100000;
            set_state(e, 0x60, state==kTubesToLeft ? kTubesToRight : kTubesToLeft);
        } else {
            p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
            p.i32(0x1c) = 0;
            set_state(e, 0x60, e.u8(0x56)==1 ? kTubesOutRight : kTubesOutLeft);
            released();
        }
    } else if (state==kTubesToRight&&angle>=0x40&&e.u8(0x56)==1&&e.u8(kTubesHeight)==1) {   // half a turn less for the right
        p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
        p.i32(0x18) = 0xc0000;
        p.i32(0x1c) = 0;
        set_state(e, 0x60, kTubesOutRight);
        released();
    }
    if (w.can_act(p)) return;
    released();
    w.reset(e);
}
template <class W> inline void tubes_out(Ent e, bool right, W& w) {
    const Ent p = entity_at(e.u64(kTubesPlayer));
    tube_shield(p, 1, w);
    p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
    const std::int32_t speed = p.i32(0x18);
    if (right ? speed<0xc0000 : speed>-0xc0000) p.i32(0x18) = speed+(right ? 0x8000 : -0x8000);
    else w.reset(e);
    if (!w.can_act(p)) w.reset(e);
}
template <class W> inline void tubes_run(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kTubesEntrance: tubes_entrance(e, w); break;
        case kTubesIntoLeft:
        case kTubesIntoRight: tubes_into(e, state==kTubesIntoRight, w); break;
        case kTubesFirst:
        case kTubesToLeft:
        case kTubesToRight: tubes_turn(e, state, w); break;
        case kTubesOutLeft:
        case kTubesOutRight: tubes_out(e, state==kTubesOutRight, w); break;
        default: break;
    }
}
template <class W> inline void tubes_update(Ent e, W& w) { tubes_run(e, next_state(e, 0x60), w); }
template <class W> inline void tubes_stage_load(W& w) {
    const Static st = w.st(kTwistedTubes);
    st.u16(kTubesSprites) = w.sprites_of("3K_CNZ/TwistedTubes.bin");
    box_into(st, kTubesBox, {-32, -16, 32, 16});
    box_into(st, kTubesLeft, {-56, 24, -32, 64});
    box_into(st, kTubesRight, {32, 24, 56, 64});
    st.u16(0x22) = w.sfx("Global/PeelRelease.wav");
}

// ---------------------------------------------------------------------------------------------------------- TransportTube

constexpr std::uint64_t kTubeCorner = 0x1b6510, kTubeExit = 0x1b5e00, kTubeEnd = 0x1b6300, kTubeOnWay = 0x1b6170;
constexpr int kTubeType = 0x70, kTubeWays = 0x71, kTubeCount = 0x74, kTubeSpeeds = 0x78, kTubeChoice = 0xb8, kTubeTimers = 0xd8, kTubeComes = 0xe8;
constexpr int kTubeNext = 4;       // the static's
constexpr int kTubeNear = 0xc0;    // pixels, squared

inline void tube_static_load(Static st) {
    std::memset(st.p, 0, 0x1c);
    st.i32(0x14) = -1;
    st.u16(0x18) = 0xffff;
}
inline void tube_ways(Ent e) {
    constexpr std::int8_t ways[8][2] = {{0, -16}, {0, 16}, {-16, 0}, {16, 0}, {12, -12}, {-12, -12}, {12, 12}, {-12, 12}};
    e.i32(kTubeCount) = 0;
    for (int i = 0; i<8; ++i) {
        if ((e.u8(kTubeWays) & 1 << i)==0) continue;
        const int at = kTubeSpeeds+8*e.i32(kTubeCount);
        e.i32(at) = ways[i][0];
        e.i32(at+4) = ways[i][1];
        e.i32(kTubeCount) += 1;
    }
}
template <class W> inline void tube_create(Ent e, W& w) {
    e.u8(0x5b) = 1;
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0xc00000;
    e.i32(0x24) = 0xc00000;
    constexpr std::uint64_t states[7] = {kTubeCorner, 0x1b6670, kTubeEnd, kTubeEnd, kTubeOnWay, 0x1b5fd0, kTubeExit};
    if (e.u8(kTubeType)<7) set_state(e, 0x60, states[e.u8(kTubeType)]);
    tube_ways(e);
}
/** One of its ways, but not the one to where the player came from, @p x and @p y. */
template <class W> inline void tube_choose(Ent e, std::int32_t x, std::int32_t y, W& w) {
    const std::int32_t count = e.i32(kTubeCount);
    std::int32_t back = 0, least = 0xffff;
    for (std::int32_t i = 0; i<count; ++i) {
        const std::int32_t far = mag(wrap(static_cast<std::int64_t>(x)-e.i32(kTubeSpeeds+8*i)))+mag(wrap(static_cast<std::int64_t>(y)-e.i32(kTubeSpeeds+8*i+4)));
        if (far>=least) continue;
        least = far;
        back = i;
    }
    int at = kTubeChoice;
    for (std::int32_t i = 0; i<count; ++i) {
        if (i==back) continue;
        e.i32(at) = i;
        at += 4;
    }
    const int way = kTubeSpeeds+8*e.i32(kTubeChoice+4*w.rand(0, count-1));
    e.i32(0x18) = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(way)) << 16);
    e.i32(0x1c) = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.i32(way+4)) << 16);
}
template <class W> inline void tube_players(Ent e, bool corner, W& w) {
    const Static st = w.st(kTransportTube);
    for (int i = 0; i<w.player_count(); ++i) {
        const Ent p = w.entity(i);
        const bool inside = p.u64(0xf0)==kInTube;
        if (!corner&&!(inside&&w.can_act(p))) continue;
        const auto dx = static_cast<std::int16_t>(wrap(static_cast<std::int64_t>(p.i32(8))-e.i32(8)) >> 16),
                   dy = static_cast<std::int16_t>(wrap(static_cast<std::int64_t>(p.i32(0xc))-e.i32(0xc)) >> 16);
        const bool near = dx*dx+dy*dy<kTubeNear;
        const auto timer = e.i32(kTubeTimers+4*i);
        if (timer!=0) {
            if (!near) timer += -1;
            continue;
        }
        if (!near||(corner&&(!inside||st.i32(kTubeNext+4*i)!=0))) continue;
        timer = 1;
        if (corner) tube_choose(e, dx-p.i16(0x1a), dy-p.i16(0x1e), w);
        for (int k = 0; k<8; k += 4) p.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
        if (corner) {
            for (int k = 0; k<8; k += 4) p.i32(0x18+k) = static_cast<std::int32_t>(e.i32(0x18+k));
            continue;
        }
        p.u8(0x57) = group_of(w, 0x260);
        p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
        p.i32(0x4c) = 1;
        set_state(p, 0xf0, kAir);
        p.i32(0x2c0) = 0;
        tube_shield(p, 0, w);
        w.play(st.u16(0x18));
    }
}
inline bool tube_near(Ent e, Ent p) {
    const auto dx = static_cast<std::int16_t>(wrap(static_cast<std::int64_t>(p.i32(8))-e.i32(8)) >> 16),
               dy = static_cast<std::int16_t>(wrap(static_cast<std::int64_t>(p.i32(0xc))-e.i32(0xc)) >> 16);
    return dx*dx+dy*dy<kTubeNear;
}
/** The player with the number @p i flies to the tube that comes next on his way, which waits for him. */
template <class W> inline void tube_sends(Ent p, int i, std::int32_t speed, W& w) {
    const Ent next = w.entity((w.current_slot()+w.st(kTransportTube).i32(kTubeNext+4*i)) & 0xffff);
    const int angle = w.atan2(wrap(static_cast<std::int64_t>(next.i32(8))-p.i32(8)) >> 16, wrap(static_cast<std::int64_t>(next.i32(0xc))-p.i32(0xc)) >> 16);
    p.i32(0x18) = w.cos256(angle)*speed;
    p.i32(0x1c) = w.sin256(angle)*speed;
    next.u64(kTubeComes+8*i) = p.address();
}
/** An end of a row of tubes, in the order of their slots: type 2 is the first, type 3 the last. Who comes along the row is at its end here,
 * who does not begins it. */
template <class W> inline void tube_end(Ent e, W& w) {
    const Static st = w.st(kTransportTube);
    for (int i = 0; i<w.player_count(); ++i) {
        const Ent p = w.entity(i);
        const auto timer = e.i32(kTubeTimers+4*i);
        if (timer!=0) {
            if (!tube_near(e, p)) timer += -1;
            continue;
        }
        if (p.u64(0xf0)!=kInTube||!tube_near(e, p)) continue;
        if (e.u64(kTubeComes+8*i)==0) {
            st.i32(kTubeNext+4*i) = e.u8(kTubeType)==2 ? 1 : -1;
            tube_sends(p, i, 0x2000, w);
        } else {
            st.i32(kTubeNext+4*i) = 0;
            e.u64(kTubeComes+8*i) = 0;
        }
        timer = 1;
    }
}
template <class W> inline void tube_on_way(Ent e, W& w) {
    for (int i = 0; i<w.player_count(); ++i) {
        if (e.u64(kTubeComes+8*i)==0) continue;
        const Ent p = entity_at(e.u64(kTubeComes+8*i));
        const bool inside = p.u64(0xf0)==kInTube;
        if (inside&&!tube_near(e, p)) continue;
        e.u64(kTubeComes+8*i) = 0;
        if (!inside) continue;
        for (int k = 0; k<8; k += 4) p.i32(8+k) = static_cast<std::int32_t>(e.i32(8+k));
        tube_sends(p, i, 0x1200, w);
    }
}
template <class W> inline void tube_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, 0x60);
    if (state==kTubeEnd) tube_end(e, w);
    else if (state==kTubeOnWay) tube_on_way(e, w);
    if (state==kTubeCorner||state==kTubeExit) tube_players(e, state==kTubeCorner, w);
}
template <class W> inline void tube_stage_load(W& w) {
    const Static st = w.st(kTransportTube);
    st.u16(0x16) = w.sfx("Global/PeelRelease.wav");
    st.u16(0x18) = w.sfx("Stage/CannonFire.wav");
}

// --------------------------------------------------------------------------------------------------------------- TrapDoor

constexpr int kTrapSprite = 0x60, kTrapTouch = 6, kTrapFloor = 0xe;

inline void trap_static_load(Static st) {
    std::memset(st.p, 0, 0x18);
    st.u16(4) = 0xffff;
    st.u16(0x16) = 0xffff;
}
template <class W> inline void trap_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    w.anim(e, kTrapSprite, w.st(kTrapDoor).u16(4), 0, true, 0);
    e.u8(0x57) = group_of(w, 0x25f);
}
template <class W> inline void trap_update(Ent e, W& w) {
    const Static st = w.st(kTrapDoor);
    w.each(kPlayer, false, [&](Ent p) {
        w.check(kPlatform, p, e, box_in(st, kTrapFloor));
        if (w.touch_default(p, e, box_in(st, kTrapTouch))==0) return;
        w.anim(e, kTrapSprite, st.u16(4), 1, true, 0);
        if (!w.sfx_playing(st.u16(0x16))) w.play(st.u16(0x16));
    });
    w.process(e, kTrapSprite);
}
template <class W> inline void trap_stage_load(W& w) {
    const Static st = w.st(kTrapDoor);
    st.u16(4) = w.sprites_of("3K_CNZ/TrapDoor.bin");
    st.u16(0x16) = w.sfx("3K_CNZ/TrapDoor.wav");
    box_into(st, kTrapTouch, {-32, 0, 32, 16});
    box_into(st, kTrapFloor, {-32, -8, 32, 0});
}

}  // namespace s3k_cnz
