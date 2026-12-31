// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "aiz_ending.hpp"
#include "hcz_flood.hpp"

namespace s3k_transition {

using namespace s3k_raw;

constexpr std::uint64_t kStepPark = 0x1793a0, kStepWhirl = 0x179420, kStepBubbles = 0x179280;
constexpr std::uint64_t kWhirl = 0x179130, kBubble = 0x179630;
constexpr std::uint64_t kPlayerGround = 0x1ea160, kPlayerAir = 0x1e63a0, kGravityNone = 0x1e31d0, kInputAI = 0x1e3a90, kNoInput = 0x1e4590;
constexpr std::uint64_t kRespawn = 0x1e89e0, kRespawnFly = 0x1eb890;   // a sidekick on its way back
constexpr std::uint64_t kCameraFollow = 0x1c2280, kCameraFollowY = 0x1c2560;
constexpr int kState = 0xf0, kInput = 0x290, kLeft = 0x2b0, kRight = 0x2b4, kSprite = 0x138, kFrames = 0x190, kWay = 0x30c;
constexpr int kPlaceX = 0x24, kMarker = 0x45, kCamera = 0x3c;
constexpr int kStoredY = 0x6040000;   // 1540 px, where Act 1's end lies above Act 2's start

/** no input from the pads any more, the old one kept. */
inline void park(Ent p) {
    for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
    if (p.u64(kInput)!=kNoInput) {
        p.u64(0x378) = p.u64(kInput);
        p.u64(0x380) = p.u64(kInput+8);
    }
    set_state(p, kInput, kNoInput);
}
template <class W> inline void stand(Ent p, int animation, W& w) { w.anim(p, kSprite, p.u16(kFrames), animation, false, 0); }

/** for an ActClear. */
template <class W> inline void recover(Ent e, W& w) {
    const Ent p = w.entity(0), partner = w.entity(1);
    const auto edge = static_cast<std::int32_t>(static_cast<std::uint32_t>(w.screen(0)+w.screen(8)) << 16);
    const auto near = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(edge))-(static_cast<std::uint32_t>(static_cast<std::int32_t>(w.screen(0x10))) << 15));
    const auto turn_back = [](Ent who) {
        set_state(who, kState, kPlayerGround);
        who.i32(0x34) = -0x40000;
        who.i32(kLeft) = 1;
        who.i32(kRight) = 0;
    };
    const auto stands = [edge](Ent who) { return who.i32(8)<edge&&who.i32(0x1e0)!=0&&who.i32(0x34)==0; };
    p.u64(0x2a8) = 0;
    p.u64(0x2b8) = 0;
    bool ready = false, partner_ready = true;
    if (p.i32(8)>=edge) {
        park(p);
        turn_back(p);
    } else {
        if ((p.i32(0x50)==0||p.i32(0x34)!=0)&&p.i32(8)<near) {   // far enough: the other way, to stop him
            if (p.i32(0x1d4)!=0) {
                p.i32(kRight) = 1;
            } else if (p.i32(kLeft)==1) {
                p.i32(kLeft) = 0;
                p.i32(kRight) = 1;
            } else {
                p.i32(kRight) = 0;
            }
        }
        ready = stands(p);
    }
    if (w.is(partner, kPlayer)) {
        partner.u64(0x2a8) = 0;
        partner.u64(0x2b8) = 0;
        if (partner.u64(kState)!=kRespawn&&partner.u64(kState)!=kRespawnFly&&partner.i32(8)>=edge) {
            set_state(partner, kInput, kInputAI);
            stand(partner, 0xb, w);
            turn_back(partner);
        }
        partner_ready = stands(partner);
        if (partner_ready) {
            stand(partner, 0, w);
            partner.u8(0x56) = 0;
        }
    }
    if (ready) {
        stand(p, 0, w);
        p.u8(0x56) = 0;
    }
    e.i32(0x74) += 1;
    if (!(ready&&partner_ready)&&e.i32(0x74)<0xb4) return;
    if (e.i32(0x70)<10) {
        e.i32(0x70) += 1;
        return;
    }
    w.offscreen_reset();
    const auto zone = w.zone();
    if (next_state(zone, 8)!=0) w.run_zone_state(e);
    set_state(zone, 8, 0);
    w.scene(kSceneCard) = 1;
    w.reset(e);
}

/** Where the act's end is: the ActClear with the save icon. */
template <class W> inline void end_place(std::int32_t& x, std::int32_t& y, W& w) {
    w.each(kActClear, true, [&](Ent e) {
        if (e.u8(0x190)!=1) return;
        x = e.i32(8);
        y = e.i32(0xc);
    });
}
template <class W> inline void act_end(W& w) {
    std::int32_t x = 0x36000000, y = kStoredY;
    end_place(x, y, w);
    w.store_act(x, y);
    w.load_scene();
}
template <class W> inline void setup_static_update(W& w) {
    const Static st = w.st(kHCZSetup);
    if (st.i32(0x18)==0) {
        if (w.zone().i32(4)==1&&w.scene(kSceneCard)!=0&&w.act_stored()) {
            std::int32_t x = 0, y = kStoredY;
            end_place(x, y, w);
            w.restore_act(x, y, 1);
            w.st(kHCZTransition).i32(kPlaceX) = 0;
            w.create(kHCZTransition, 0, 0, 0);
        }
        st.i32(0x18) = 1;
    }
    s3k_hcz::setup_palettes(w);
}

template <class W> inline void create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 0;
    const Static st = w.st(kHCZTransition);
    if (st.i32(kPlaceX)!=0) return;
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(0x1a0)==kMarker) st.i32(kPlaceX) = m.i16(0xa);
    });
}
template <class W> inline void update(Ent e, W& w) {
    constexpr std::uint64_t steps[] = {kStepPark, kStepWhirl, kStepBubbles};
    s3k_aiz_ending::sequence_start(e, steps, w);
    const Ent seq = w.entity(s3k_aiz_ending::kSequenceSlot);
    if (seq.u16(0x3e)!=0) seq.u8(s3k_aiz_ending::kSkip) = 0;
    e.u8(0x54) = 0;
}

template <class W> inline bool step_whirl(W& w) {
    if (w.zone().i32(0x224)!=0) return false;
    w.each(kPlayer, false, [&](Ent p) {
        set_state(p, kState, kWhirl);
        w.anim(p, kSprite, p.u16(kFrames), 0x1e, false, 0);
        p.u64(0x48) = 0;
        p.i32(0x50) = 0;
        set_state(p, 0x100, 0);
        set_state(p, 0x120, kGravityNone);
        park(p);
        p.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
        p.i32(0x1c) = 0x20000;
        auto d = static_cast<std::int16_t>(p.u16(0xa)-w.st(kHCZTransition).u16(kPlaceX));
        if (d<0) p.i32(kWay) = 1;
        // The slower the further off, towards the side he is on.
        d = static_cast<std::int16_t>(static_cast<std::uint16_t>(2*static_cast<std::uint16_t>(d)));
        const int far = static_cast<std::int16_t>(d<0 ? -d : d), speed = 0x10000-far*16;
        p.i32(0x18) = (d<0 ? -16 : 16)*(speed<0 ? 0 : speed);
    });
    set_state(w.entity(kCamera), 0x60, kCameraFollowY);
    return true;
}
template <class W> inline bool step_bubbles(Ent seq, W& w) {
    if (seq.i32(s3k_aiz_ending::kStepTimer)>=0x30) return true;
    const Ent b = w.create(kWater, 7, 0x1200000, w.st(kWater).i32(4)+0x80000);
    set_state(b, 0x60, kBubble);
    b.i32(0x1c) = 0x20000;
    b.i32(0x9c) = 0xbf;
    b.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x262));
    const int down = w.rand(0, 0xffff) & 0x1f;
    b.i16(0xa) += static_cast<std::int8_t>(w.rand(0, 0xffff));
    b.i16(0xe) += down;
    w.anim(b, 0x108, w.st(kWater).u16(0x8c), 0xf, false, down & 3);
    return false;
}
/** One of the steps, for s3k_aiz_ending::sequence_late_update. */
template <class W> inline bool step(std::uint64_t which, Ent seq, W& w) {
    switch (which) {
        case kStepPark: w.each(kPlayer, false, [](Ent p) { park(p); }); return true;
        case kStepWhirl: return step_whirl(w);
        case kStepBubbles: return step_bubbles(seq, w);
        default: return false;
    }
}
/** Drawn to the place's middle, twice as fast in the frame he passes it. */
template <class W> inline void draw_in(Ent e, int way, W& w) {
    const bool right = e.i32(8)<static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(w.st(kHCZTransition).i32(kPlaceX))) << 16);
    const std::int32_t by = right ? 0x10000 : -0x10000;
    e.i32(0x18) += by;
    if (e.u8(way)==right) return;
    e.u8(way) = right;
    e.i32(0x18) += by;
}
template <class W> inline void whirl(Ent p, W& w) {
    draw_in(p, kWay, w);
    int bottom = 0x828;
    w.each(kBoundsMarker, true, [&](Ent m) {
        if (m.i32(0x1a0)==kMarker) bottom = m.i16(0xe);
    });
    if (p.i16(0xe)<bottom) return;
    set_state(p, kState, kPlayerAir);
    p.i32(0x4c) = 1;
    p.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    p.i32(0x18) = 0;
    w.restore_input(p);
    set_state(w.entity(kCamera), 0x60, kCameraFollow);
}
template <class W> inline void bubble(Ent b, W& w) {
    draw_in(b, 0x96, w);
    b.i32(8) += b.i32(0x18);
    b.i32(0xc) += b.i32(0x1c);
    const std::int32_t t = b.i32(0x9c);
    b.u8(0x5d) = ~t & 1;
    b.i32(0x9c) = t-1;
    if (t-1<0) w.reset(b);
}

}  // namespace s3k_transition
