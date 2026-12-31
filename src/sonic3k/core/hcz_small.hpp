// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hcz_badniks.hpp"
#include "hang_conveyor.hpp"

namespace s3k_small {

using namespace s3k_raw;
using s3k_conveyor::wrap;

// --- Jawzun ---
constexpr int kJawzFrames = 0xc;   // the static's; its box is at +4
constexpr int kJawzSide = 0x60, kJawzState = 0x68, kJawzStart = 0x78, kJawzSprite = 0x80;
constexpr std::uint64_t kJawzWaits = 0x1285a0, kJawzSwims = 0x1286b0;
constexpr std::int32_t kJawzSpeed = 0x20000, kJawzNear = 0x1800000;
enum JawzSide : int { kJawzBoth, kJawzFromLeft, kJawzFromRight };   // where the player has to be: anywhere, left, right

template <class W> inline void jawz_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5b) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x400000;
    e.i32(0x24) = 0x800000;
    e.i32(0x18) = 0;
    e.i32(kJawzStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kJawzStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    w.anim(e, kJawzSprite, w.st(kJawzun).u16(kJawzFrames), 0, true, 0);
    set_state(e, kJawzState, kJawzWaits);
}
template <class W> inline void jawz_swim(Ent e, W& w) {
    e.i32(8) += e.i32(0x18);
    w.process(e, kJawzSprite);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, s3k_badniks::box(w.st(kJawzun), 4))!=1||w.badnik_break(p, e, 1)) return;
        const Ent boom = w.create(kExplosion, 1, e.i32(8), e.i32(0xc));
        boom.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
        w.reset(e);
    });
    if (!s3k_badniks::gone(e, kJawzStart, w)) return;
    s3k_badniks::go_home(e, kJawzStart);
    jawz_create(e, w);
}
/** the first player's side, or with a second one who is no sidekick the nearest's. */
template <class W> inline void jawz_wait(Ent e, W& w) {
    const bool two = w.player_count()>1&&w.entity(1).i32(0x20c)!=1;
    const Ent p = two ? s3k_badniks::nearest(e, w) : w.entity(0);
    const std::int32_t his = p.i32(8), mine = e.i32(8);
    if (s3k_badniks::apart(his, mine)<kJawzNear) {
        const int side = e.u8(kJawzSide);
        if (his<mine&&(side==kJawzBoth||side==kJawzFromLeft)) {
            e.u8(0x56) = 0;
            e.i32(0x18) = -kJawzSpeed;
        } else if (his>mine&&(side==kJawzBoth||side==kJawzFromRight)) {
            e.u8(0x56) = 1;
            e.i32(0x18) = kJawzSpeed;
        }
    }
    if (e.i32(0x18)==0) {
        e.u8(0x54) = 4;
        e.u8(0x5d) = 0;
        return;
    }
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    set_state(e, kJawzState, kJawzSwims);
    jawz_swim(e, w);
}
template <class W> inline void jawz_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kJawzState);
    if (state==kJawzWaits) jawz_wait(e, w);
    else if (state==kJawzSwims) jawz_swim(e, w);
}
template <class W> inline void jawz_draw(Ent e, W& w) { w.draw(e, kJawzSprite); }
template <class W> inline void jawz_stage_load(W& w) {
    const Static st = w.st(kJawzun);
    st.u16(kJawzFrames) = w.sprites("Jawzun.bin");
    s3k_badniks::box_put(st, 4, {-20, -5, 20, 5});
    w.badnik_class(kJawzun, 1, 1, 1);
}

// --- WaterDrip ---
constexpr int kDripFrames = 4, kDripBox = 6;   // the static's
constexpr int kDripState = 0x60, kDripSprite = 0x70, kDripRate = 0x90, kDripTimer = 0x92;
constexpr std::uint64_t kDripFalls = 0x150660, kDripGrows = 0x150880, kDripSplashes = 0x1508e0, kDripPlace = 0x150930;

template <class W> inline void drip_create(Ent e, std::uint64_t data, W& w) {
    if (!w.in_game()) return;
    if (e.u16(kDripRate)==0) e.u16(kDripRate) = 0x40;
    e.u8(0x54) = 4;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x5d) = data==1;
    if (data==1) {
        e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
        w.anim(e, kDripSprite, w.st(kWaterDrip).u16(kDripFrames), 0, true, 0);
    }
    set_state(e, kDripState, data==1 ? kDripGrows : kDripPlace);
}
/** It hits something: a splash, but in the Egg Mobile's zone (3K_EMZ) four droplets, @p push and up. */
template <class W> inline void drip_hit(Ent e, std::int32_t push, std::int32_t gravity, W& w) {
    const int frames = w.st(kWaterDrip).u16(kDripFrames);
    if (!w.is_folder("3K_EMZ")) {
        set_state(e, kDripState, kDripSplashes);
        w.anim(e, kDripSprite, frames, 1, true, 0);
        return;
    }
    for (int i = 0; i<4; ++i) {
        const Ent drop = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
        w.anim(drop, 0x70, frames, 1, false, 0);
        const int r = w.rand(0, 0xffff) & 0xffff;
        drop.i32(0x18) = push+((r & 0x1ff)-0x100)*0x100;
        drop.i32(0x10c) = r;
        drop.i32(0x1c) = -(e.i32(0x1c)>>2);
        drop.i32(0xf4) = gravity;
        e.i32(0x1c) -= 0x1000;
    }
    w.reset(e);
}
template <class W> inline void drip_fall(Ent e, W& w) {
    e.i32(0xc) += e.i32(0x1c);
    e.i32(0x1c) += 0xc00;
    for (int plane = 0; plane<2; ++plane) {
        const std::int32_t feet = w.st(kWaterDrip).i16(kDripBox+6)*0x10000;
        if (!w.tile_collision(e, w.zone().u8(0x240), 0, plane, 0, feet, true)) continue;
        drip_hit(e, 0, 0x800, w);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) -> bool {
        if (w.check(kTouch, p, e, s3k_badniks::box(w.st(kWaterDrip), kDripBox))==0) return true;
        drip_hit(e, p.i32(0x18)>>2, 0xc00, w);
        return false;
    });
}
template <class W> inline void drip_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kDripState);
    if (state==kDripFalls) drip_fall(e, w);
    else if (state==kDripGrows) {
        w.process(e, kDripSprite);
        if (e.i32(kDripSprite+8)==e.u8(kDripSprite+0x18)) set_state(e, kDripState, kDripFalls);   // where it loops
    } else if (state==kDripSplashes) {
        w.process(e, kDripSprite);
        if (e.i32(kDripSprite+8)==2) w.reset(e);
    } else if (state==kDripPlace) {
        e.u16(kDripTimer) -= 1;
        if (static_cast<std::int16_t>(e.u16(kDripTimer))>=0) return;
        e.u16(kDripTimer) = static_cast<std::uint16_t>(e.u16(kDripRate)*4);
        w.create(kWaterDrip, 1, e.i32(8), e.i32(0xc));
    }
}
template <class W> inline void drip_draw(Ent e, W& w) { w.draw(e, kDripSprite); }
template <class W> inline void drip_stage_load(W& w) {
    const Static st = w.st(kWaterDrip);
    st.u16(kDripFrames) = w.sprites("WaterDrip.bin");
    s3k_badniks::box_put(st, kDripBox, {-3, -3, 3, 3});
}

inline void drip_static_load(Static st) {
    std::memset(st.p, 0, 0xe);
    st.u16(kDripFrames) = 0xffff;
}

// --- Decoration ---
constexpr int kDecoFrames = 4;   // the static's
constexpr int kDecoSprite = 0x60, kDecoType = 0x80, kDecoFrame = 0x81, kDecoTurn = 0x84, kDecoTimes = 0x88, kDecoSpacing = 0x90;
constexpr int kDecoAdditive = 0x98, kDecoReverseX = 0x9c, kDecoReverseY = 0xa0, kDecoAngle = 0xa4, kDecoRange = 0xa8, kDecoWater = 0xb1;
enum DecoWater : int { kAnyLevel, kAboveWater, kBelowWater };

inline std::int32_t fixed_mul(std::int32_t a, std::int32_t b) { return wrap(static_cast<std::int64_t>(a)*b>>16); }

template <class W> inline void deco_create(Ent e, W& w) {
    const int frames = w.st(kDecoration).u16(kDecoFrames);
    e.u8(0x5b) = 1;
    if (w.in_editor()) {
        w.anim(e, kDecoSprite, frames, e.u8(kDecoType), true, e.u8(kDecoFrame));
        return;
    }
    const int range = e.i32(kDecoRange);
    if (range>=0&&range<4) {
        static const std::uint8_t active[4] = {4, 5, 6, 2};
        e.u8(0x54) = active[range];
    }
    e.u8(0x5d) = 1;
    if (e.i32(kDecoTurn)!=0) {
        e.u8(0x5b) |= 2;
        e.i32(0x30) = static_cast<std::int32_t>(e.i32(kDecoAngle));
    }
    if (e.i32(kDecoAdditive)!=0) {
        e.u8(0x5c) = 3;
        e.i32(0x2c) = 0xe0;
    }
    for (int axis = 0; axis<8; axis += 4)
        e.i32(0x20+axis) = wrap(static_cast<std::int64_t>(fixed_mul(e.i32(kDecoTimes+axis), e.i32(kDecoSpacing+axis)))+0x800000);
    w.anim(e, kDecoSprite, frames, e.u8(kDecoType), true, e.u8(kDecoFrame));
    // The frame's character says where it is drawn.
    struct Group { int off, more; };
    static const Group groups[8] = {{0x25f, 0}, {0x260, -1}, {0x261, -1}, {0x260, 1}, {0x261, 1}, {0x25e, 1}, {0x25f, -2}, {0x25e, -1}};
    const int id = w.frame_id(e, kDecoSprite)-'1';
    const Group group = id>=0&&id<8 ? groups[id] : Group{0x25e, 0};
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(group.off)+group.more);
}
template <class W> inline void deco_update(Ent e, W& w) {
    w.process(e, kDecoSprite);
    e.i32(0x30) = wrap(static_cast<std::int64_t>(e.i32(0x30))+e.i32(kDecoTurn)) & 0x1ff;
    const int water = e.u8(kDecoWater);
    if (!w.has(kWater)||(water!=kAboveWater&&water!=kBelowWater)) return;
    const std::int64_t height = w.frame_height(e, kDecoSprite, w.st(kDecoration).u16(kDecoFrames))*0x10000LL;
    const std::int32_t level = w.st(kWater).i32(4);
    e.u8(0x5d) = water==kAboveWater ? wrap(e.i32(0xc)+height)<level : wrap(e.i32(0xc)-height)>=level;
}
template <class W> inline void deco_draw(Ent e, W& w) {
    const int side = e.u8(0x56);
    if (e.i32(kDecoReverseX)!=0&&side<4) e.u8(0x56) = static_cast<std::uint8_t>(side^(e.i32(kDecoReverseY)!=0 ? 3 : 1));
    const bool additive = e.i32(kDecoAdditive)!=0;
    if (additive) {   // for as long as it is drawn the sprites' colours are the third bank's
        w.palette_copy(0, 0xa0, 1, 0xa0, 0x10);
        w.palette_copy(2, 0xa0, 0, 0xa0, 0x10);
    }
    const int columns = (e.i32(kDecoTimes)>>16)+1, rows = (e.i32(kDecoTimes+4)>>16)+1;
    const std::int32_t step = e.i32(kDecoSpacing);
    const std::int32_t left = wrap(static_cast<std::int64_t>(e.i32(8))-(wrap(static_cast<std::int64_t>(step)*(columns-1)>>16)>>1));
    std::int32_t y = e.i32(0xc);
    for (int row = 0; row<rows; ++row) {
        std::int32_t x = left;
        for (int i = 0; i<columns; ++i) {
            w.draw_at(e, kDecoSprite, x, y);
            x = wrap(static_cast<std::int64_t>(x)+step);
        }
        y = wrap(static_cast<std::int64_t>(y)+e.i32(kDecoSpacing+4));
    }
    if (additive) w.palette_copy(1, 0xa0, 0, 0xa0, 0x10);
    e.u8(0x56) = static_cast<std::uint8_t>(side);
}
template <class W> inline void deco_stage_load(W& w) {   // the acts of some zones have their own
    char name[] = "Decoration1.bin";
    name[10] = static_cast<char>('1'+w.zone().u8(4));
    w.st(kDecoration).u16(kDecoFrames) = w.sprites(w.zone().i32(0x898)!=0 ? name : "Decoration.bin");
}

inline void deco_static_load(Static st) {
    st.i32(0) = 0;
    st.u16(kDecoFrames) = 0xffff;
}

// --- ForceUnstick ---
constexpr int kUnstickWidth = 0x60, kUnstickHeight = 0x61, kUnstickClimb = 0x64, kUnstickBox = 0x68;
constexpr int kUnstickSprite = 8;   // the static's, one of the item boxes' animations
constexpr int kBoxFrames = 0x18;    // ItemBox's static
constexpr std::uint64_t kPlayerClimb = 0x1e6c50, kPlayerDrop = 0x1e8fc0;

template <class W> inline void unstick_create(Ent e, W& w) {
    if (w.in_editor()) return;
    e.u8(0x54) = 4;
    e.i32(0x20) = e.u8(kUnstickWidth)<<19;
    e.i32(0x24) = e.u8(kUnstickHeight)<<19;
    e.u8(0x5d) = 0;
    const auto right = static_cast<std::int16_t>((e.u8(kUnstickWidth)+1)*8), bottom = static_cast<std::int16_t>((e.u8(kUnstickHeight)+1)*8);
    const Box b{static_cast<std::int16_t>(-right), static_cast<std::int16_t>(-bottom), right, bottom};
    std::memcpy(e.at(kUnstickBox), &b, sizeof(b));
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
}
template <class W> inline void unstick_update(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kTouch, p, e, w.box_at(e.address(kUnstickBox)))!=1) return;
        p.u8(0x5a) = 0;
        if (e.i32(kUnstickClimb)!=1||p.u64(0xf0)!=kPlayerClimb) return;
        w.anim(p, 0x138, p.u16(0x190), 0x48, false, 2);
        set_state(p, 0xf0, kPlayerDrop);
    });
    e.u8(0x5d) = w.debug();
}
/** seen in the debug mode only. */
template <class W> inline void unstick_draw(Ent e, W& w) {
    w.st(kForceUnstick).i32(kUnstickSprite+8) = e.i32(kUnstickClimb)!=0 ? 9 : 6;
    w.anim_static(kForceUnstick, kUnstickSprite, w.st(kItemBox).u16(kBoxFrames), 2, true, 6);
    const int width = e.u8(kUnstickWidth), height = e.u8(kUnstickHeight);
    const std::int64_t x = e.i32(8), y = e.i32(0xc);
    for (int row = 0; row<=height; ++row)
        for (int i = 0; i<=width; ++i) w.draw_static(kForceUnstick, kUnstickSprite, wrap(x+(2*i-width)*0x80000LL), wrap(y+(2*row-height)*0x80000LL));
}
template <class W> inline void unstick_stage_load(W& w) {
    w.anim_static(kForceUnstick, kUnstickSprite, w.st(kItemBox).u16(kBoxFrames), 2, true, 6);
}
inline void unstick_static_load(Static st) { std::memset(st.p, 0, 0x28); }

}  // namespace s3k_small
