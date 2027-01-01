// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_hang_point {

using namespace s3k_raw;

constexpr int kOn = 0x60, kSwing = 0x64, kRest = 0x74, kAt = 0x84, kFastest = 0x88, kLength = 0x8c, kSpeed = 0x90, kHome = 0x94;
constexpr int kPole = 8, kFrames = 0x28, kHandle = 0x2a, kBody = 0x32, kSfxRise = 0x3a, kSfxGrab = 0x3c;   // the static's
constexpr std::uint64_t kHanging = 0x15fa20, kHurt = 0x1eaa20, kAir = 0x1e63a0, kNoGravity = 0x1e31d0;
constexpr int kLeft = 0x2b0, kRight = 0x2b4, kDown = 0x2ac, kJump = 0x2b8, kHand = 0x308;
constexpr std::int32_t kSwingStep = 0x15556, kSwingFrom = 0x200000;

inline void static_load(Static st) {
    std::memset(st.p, 0, 0x40);
    st.u16(kFrames) = 0xffff;
    st.u16(kSfxRise) = 0xffff;
    st.u16(kSfxGrab) = 0xffff;
}
template <class W> inline void create(Ent e, W& w) {
    if (e.u8(kSpeed)==0) e.u8(kSpeed) = 2;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x400000;
    e.i32(0x24) = static_cast<std::int32_t>((e.u32(kLength)+0x40) << 16);
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    if (w.in_editor()) return;
    if (w.static_frame_id(kHangPoint, kPole)=='1') e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    else if (w.static_frame_id(kHangPoint, kPole)=='2') e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x260));
    e.u32(kLength) = e.u32(kLength) << 16;
    e.i32(kFastest) = e.u8(kSpeed) << 15;
    for (int k : {0, 4}) e.i32(kHome+k) = static_cast<std::int32_t>(e.i32(8+k));
    if (e.u8(0x56)==1) e.i32(kAt) = static_cast<std::int32_t>(e.i32(kLength));
}
/** The handle, and above it as much of the pole as is out, in pieces of 0x100 pixels. */
template <class W> inline void draw(Ent e, W& w) {
    const std::int32_t x = e.i32(8), y = static_cast<std::int32_t>(e.u32(0xc)+e.u32(kAt));
    const Static st = w.st(kHangPoint);
    w.draw_cut(kHangPoint, kPole, x, y);
    if (e.i32(kLength)==0) return;
    const int out = e.i16(kAt+2), rest = out & 0xff;
    st.i32(kPole+8) = 1;
    const Static piece = w.static_frame(kHangPoint, kPole, st.u16(kFrames));
    piece.i16(6) = static_cast<std::int16_t>(rest);
    piece.i16(0xa) = static_cast<std::int16_t>(-out);
    piece.i16(2) = static_cast<std::int16_t>(0x101-rest);
    w.draw_cut(kHangPoint, kPole, x, y);
    piece.i16(2) = 1;
    piece.i16(6) = 0x100;
    for (int more = out & 0xff00; more>=0x100; more -= 0x100) {
        piece.i16(0xa) = static_cast<std::int16_t>(-more);
        w.draw_cut(kHangPoint, kPole, x, y);
    }
    st.i32(kPole+8) = 0;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kHangPoint);
    st.u16(kFrames) = w.sprites("HangPoint.bin");
    st.u16(kSfxRise) = w.sfx("Stage/HangPointRise.wav");
    const bool egg = w.is_folder("3K_DEZ1")||w.is_folder("3K_DEZ2")||w.is_folder("M3K_DEZ1")||w.is_folder("DLC_DEZ2");
    st.u16(kSfxGrab) = egg ? w.sfx("Stage/Button.wav") : w.player_sfx(0x1262);
    w.anim_static(kHangPoint, kPole, st.u16(kFrames), 0, true, 0);
    for (int i : {0, 1}) {
        const Box box = w.static_hitbox(kHangPoint, kPole, i);
        std::memcpy(st.at(i==0 ? kHandle : kBody), &box, sizeof(box));
    }
    st.u8(2) = 1;
}
template <class W> inline void hush(W& w) {
    const int sfx = w.st(kHangPoint).u16(kSfxRise);
    if (w.sfx_playing(sfx)) w.stop(sfx);
}
template <class W> inline void static_update(W& w) {
    if (w.scene_state()==3) hush(w);
}

/** Who holds on draws it down; without him it goes back to where it was. */
template <class W> inline void move(Ent e, W& w) {
    bool still = !(e.u8(kOn)==2&&w.entity(1).i32(0x20c)==1);   // not with Tails alone, whom nobody steers
    for (int i = 0; i<4; ++i) still = still&&e.i32(kSwing+4*i)==0;
    const std::int32_t length = e.i32(kLength), fastest = e.i32(kFastest);
    const auto at = e.i32(kAt), speed = e.i32(0x1c);
    const bool up = e.u8(0x56)!=0;
    const auto down_by = [&](int by) {
        speed += by;
        if (speed>fastest) speed = fastest;
        at += static_cast<std::int32_t>(speed);
        if (at<=length) return;
        at = length;
        speed = 0;
    };
    const auto up_by = [&](int by) {
        speed -= by;
        if (speed<-fastest) speed = -fastest;
        at += static_cast<std::int32_t>(speed);
    };
    const auto works = [&] { e.u8(kOn) = static_cast<std::uint8_t>(e.u8(kOn) | e.u8(kOn) << 4); };
    const bool held = e.u8(kOn)!=0&&still;
    if (at>length||(held&&up)) {
        if (at>0) {
            up_by(0x1800);
            works();
        } else {
            e.u8(kOn) = e.u8(kOn) & 0xf;
        }
    } else if (held) {
        if (at<length) {
            down_by(0x1800);
            works();
        } else {
            e.u8(kOn) = e.u8(kOn) & 0xf;
        }
    } else {
        e.u8(0x54) = 4;
        if (!up&&at>0) up_by(0x1000);
        else if (up&&at<length) down_by(0x1000);
    }
    if (at>=0) return;
    at = 0;
    speed = 0;
}
/** One without a pole rises with who holds on, along under what is above it. */
template <class W> inline void rise(Ent e, W& w) {
    const Static st = w.st(kHangPoint);
    const auto stands = [&] { e.u64(0x18) = 0; };
    if (e.u8(0x54)!=2) {
        e.i32(kAt) = 0;
        stands();
        hush(w);
        return;
    }
    for (int k : {0, 4}) e.i32(8+k) += e.i32(0x18+k);
    if (w.tile_collision(e, w.zone().u8(0x240), 2, 0, 0, st.i16(kBody+2)*0x10000-0x10000, true)) stands();
    else e.i32(0x1c) -= 0x1c00/e.u8(kSpeed);
    if (!w.start_on_screen(e, 8)&&!w.start_on_screen(e, kHome)) {
        w.stop(st.u16(kSfxRise));
        stands();
        for (int k : {0, 4}) e.i32(8+k) = static_cast<std::int32_t>(e.i32(kHome+k));
        e.u8(0x54) = 4;
        hush(w);
    } else if (!w.sfx_playing(st.u16(kSfxRise))) {
        w.play_loop(st.u16(kSfxRise), 0x1213f);
    }
}

// --- The players ---
template <class W> inline void lets_go(Ent h, Ent p, int id, W& w) {
    p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    h.u8(kOn) = static_cast<std::uint8_t>(h.u8(kOn) & ~(0x11 << id));
    h.i32(kSwing+4*id) = 0;
    const bool pushed = p.i32(kLeft)==1||p.i32(kRight)==1||p.i32(kDown)==1||p.u64(0xf0)==kHurt;
    h.i32(kRest+4*id) = pushed ? 0x40 : 0x10;
}
template <class W> inline void jumps_off(Ent h, Ent p, int id, W& w) {
    if (w.scene(kSceneVersus)!=0) {
        p.i32(0x1c) = -0x4000;
    } else {
        p.i32(0x1c) = -0x38000;
        if (p.i32(kLeft)!=0) p.i32(0x18) = -0x20000;
        else if (p.i32(kRight)!=0) p.i32(0x18) = 0x20000;
    }
    w.play(w.player_sfx(0x124c));
    w.anim(p, 0x138, p.u16(0x190), 0xf, false, 0);
    p.i32(0x2c0) = 0;
    p.u16(0x148) = 0x30;
    p.i32(0x2c4) = 1;
    set_state(p, 0xf0, kAir);
    lets_go(h, p, id, w);
}
/** On the way over from the one before, to either side of its handle. */
template <class W> inline void swings(Ent h, Ent p, int id, W& w) {
    const auto over = h.i32(kSwing+4*id);
    if (over==0) return;
    const bool right = over>0;
    over += right ? -kSwingStep : kSwingStep;
    if (right ? over<=0 : over>=0) {
        over = 0;
        w.play(w.st(kHangPoint).u16(kSfxGrab));
        p.i32(kHand) = p.i32(kHand)^1;
    }
    p.i32(8) += static_cast<std::int32_t>(over) & ~0xffff;
    if (p.i32(kJump)==1) jumps_off(h, p, id, w);
}
/** He hangs from the middle of the handle by the top of his box. */
template <class W> inline void hangs(Ent e, Ent p, int top, W& w) {
    const Static st = w.st(kHangPoint);
    p.u64(0x18) = 0;
    p.u64(0x30) = 0;
    p.i32(0x28) = 0;
    const int high = st.i16(kHandle+2), low = st.i16(kHandle+6);
    p.i32(8) = static_cast<std::int32_t>(e.i32(8));
    p.i32(0xc) = static_cast<std::int32_t>(e.u32(0xc)+static_cast<std::uint32_t>((low-high)*0x8000 & ~0xffff)+static_cast<std::uint32_t>((high-top)*0x10000));
}
template <class W> inline void takes(Ent e, Ent p, int id, W& w) {
    const Static st = w.st(kHangPoint);
    const Box his = w.hitbox(p, 0x138);
    const Box hands{his.left, his.top, his.right, static_cast<std::int16_t>(his.top+4)};
    if (w.touch_boxes(e, w.box_at(st.address(kHandle)), p, hands)!=1) return;
    p.i32(0x50) = 0;
    hangs(e, p, his.top, w);
    p.i32(0x48) = 0;
    e.i32(kSwing+4*id) = 0;
    if (e.u8(kOn)==0) {
        if (e.u8(0x56)!=1) e.i32(0x1c) = 0;
        else if (e.i32(kAt)<=e.i32(kLength)) e.i32(0x1c) = 0x20000;
    }
    e.u8(kOn) = static_cast<std::uint8_t>(e.u8(kOn) | 1 << id);
    w.anim(p, 0x138, p.u16(0x190), 0x21, false, 0);
    set_state(p, 0x100, 0);
    set_state(p, 0x110, 0);
    set_state(p, 0x120, kNoGravity);
    set_state(p, 0xf0, kHanging);
    p.i32(kHand) = w.rand(0, 2);
    w.play(st.u16(kSfxGrab));
    e.u8(0x54) = 2;
}
/** He reaches for the next one on that side, if it hangs near enough; true if he swings over. */
template <class W> inline bool reaches(Ent e, Ent p, int id, bool right, W& w) {
    bool found = false;
    w.each(kHangPoint, false, [&](Ent n) -> bool {
        if (n.p==e.p) return true;
        const std::uint32_t apart = right ? n.u32(8)-e.u32(8) : e.u32(8)-n.u32(8);
        const auto over = static_cast<std::int32_t>(e.u32(0xc)-n.u32(0xc)-n.u32(kAt));
        if (apart-1>0x21fffe||(over<0 ? -over : over)>=0x40000) return true;
        e.u8(kOn) = static_cast<std::uint8_t>(e.u8(kOn) & ~(1 << id));
        e.i32(kRest+4*id) = 0x10;
        n.u8(kOn) = static_cast<std::uint8_t>(n.u8(kOn) | 1 << id);
        n.i32(kRest+4*id) = 0;
        n.i32(kSwing+4*id) = right ? -kSwingFrom : kSwingFrom;
        const int frame = p.i32(0x1a8)!=0x20 ? 3 : p.i32(kHand)!=0 ? 6 : right ? 0 : 1;
        w.anim(p, 0x138, p.u16(0x190), 0x24, false, frame);
        p.i32(8) = static_cast<std::int32_t>(n.i32(8));
        if (w.slot(n)<w.current_slot()) swings(n, p, id, w);   // it had its turn already
        found = true;
        return false;
    });
    return found;
}
template <class W> inline void holds(Ent e, Ent p, int id, W& w) {
    hangs(e, p, w.hitbox(p, 0x138).top, w);
    if (e.i32(kSwing+4*id)==0) {
        if (e.i32(kLength)>=0) {
            if (p.i32(kLeft)==1) p.u8(0x56) = 1;
            if (p.i32(kRight)==1) p.u8(0x56) = 0;
        }
        if (p.i32(kJump)==1) {
            jumps_off(e, p, id, w);
            return;
        }
        const int way = e.u8(0x56);
        const bool there = (e.u8(kOn) & 0x10 << id)==0&&(way==0 ? e.i32(kAt)>=e.i32(kLength) : way==1 ? e.i32(kAt)<=0 : true);
        const bool over = (there||p.i32(0x20c)==1)&&(p.i32(kLeft)==1 ? reaches(e, p, id, false, w) : p.i32(kRight)==1&&reaches(e, p, id, true, w));
        if (!over) w.anim(p, 0x138, p.u16(0x190), p.i32(0x1a8)==0x20&&p.i32(kHand)==1 ? 0x46 : 0x21, false, 0);
    }
    swings(e, p, id, w);
}
template <class W> inline void player(Ent e, Ent p, W& w) {
    const int id = w.slot(p);
    if (!w.can_act(p)) return;
    const auto rest = e.i32(kRest+4*id);
    if (rest>0) rest -= 1;
    const std::uint64_t state = p.u64(0xf0);
    if ((e.u8(kOn) & 1 << id)==0) {
        if (state!=kHanging&&rest==0) takes(e, p, id, w);
    } else if (state==kHurt) {
        lets_go(e, p, id, w);
    } else if (state==kHanging&&rest==0) {
        holds(e, p, id, w);
    } else {
        e.u8(kOn) = static_cast<std::uint8_t>(e.u8(kOn) & ~(1 << id));
        if (w.can_act(p)) p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    }
}
template <class W> inline void update(Ent e, W& w) {
    if (e.i32(kLength)>0) move(e, w);
    const bool pole = e.i32(kLength)>=0;
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    if (pole) e.i32(0xc) += e.i32(kAt);
    else rise(e, w);
    w.each(kPlayer, false, [&](Ent p) { player(e, p, w); });
    if (!pole) return;
    e.i32(0xc) = y;
    e.i32(8) = x;
}

}  // namespace s3k_hang_point
