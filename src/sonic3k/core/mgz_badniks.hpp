// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hcz_badniks.hpp"
#include "mgz_gakin.hpp"

namespace s3k_mgz_badniks {

using namespace s3k_raw;
using s3k_badniks::box;
using s3k_badniks::box_put;
using s3k_badniks::go_home;
using s3k_badniks::step;

constexpr int kSide = 0x56, kInvincible = 0x1c4, kBlink = 0x1cc, kPlayerState = 0xf0;

/** Off the screen, and its start too: it waits there again. */
template <class W> inline void back_home(Ent e, int start, int state, std::uint64_t first, W& w) {
    if (w.on_screen(e)||w.start_on_screen(e, start)) return;
    go_home(e, start);
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    set_state(e, state, first);
}

// ---------------------------------------------------------------------------------------------------------- the Harisenbo

constexpr int kHariType = 0x60, kHariState = 0x68, kHariSprite = 0x78, kHariStart = 0x98, kHariAccel = 0xa0, kHariSpeed = 0xa4,
              kHariMost = 0xa8, kHariDown = 0xac;
constexpr int kHariSprites = 4, kHariSfx = 6, kHariBox = 8;
constexpr std::uint64_t kHariInit = 0x126280, kHariFloat = 0x126100;

inline void harisenbo_static_load(Static st) {
    std::memset(st.p, 0, 0x10);
    st.i32(kHariSprites) = -1;
}
template <class W> inline void harisenbo_stage_load(W& w) {
    const Static st = w.st(kHarisenbo);
    st.u16(kHariSprites) = w.sprites("Harisenbo.bin");
    st.u16(kHariSfx) = w.sfx("Stage/Shift.wav");
    box_put(st, kHariBox, w.frames_box(st.u16(kHariSprites), 0, 0));
    w.badnik_class(kHarisenbo, 1, 1, 1);
}
template <class W> inline void harisenbo_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.u8(kHariType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x400000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)-1);
    e.u8(0x5b) = 1;
    e.i32(kHariStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kHariStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    set_state(e, kHariState, kHariInit);
    w.anim(e, kHariSprite, w.st(kHarisenbo).u16(kHariSprites), 0, true, 0);
}
template <class W> inline void harisenbo_draw(Ent e, W& w) { w.draw(e, kHariSprite); }

template <class W> inline void harisenbo_init(Ent e, W& w) {
    const Static st = w.st(kHarisenbo);
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    e.i32(0x18) = e.u8(kSide)!=0 ? 0x8000 : -0x8000;
    e.i32(0x1c) = 0;
    e.i32(kHariSpeed) = 0x10000;
    e.i32(kHariMost) = 0x10000;
    e.i32(kHariAccel) = 0x200;
    e.i32(kHariDown) = 1;
    w.anim(e, kHariSprite, st.u16(kHariSprites), 0, true, 0);
    box_put(st, kHariBox, w.hitbox(e, kHariSprite, 0));
    set_state(e, kHariState, kHariFloat);
}
template <class W> inline void harisenbo_float(Ent e, W& w) {
    const Static st = w.st(kHarisenbo);
    const std::int32_t accel = e.i32(kHariAccel), most = e.i32(kHariMost);
    if (e.i32(kHariDown)!=0) {
        e.i32(kHariSpeed) += accel;
        if (e.i32(kHariSpeed)>=most) {
            e.i32(kHariDown) = 0;
            e.i32(kHariSpeed) -= accel;
        }
    } else {
        e.i32(kHariSpeed) -= accel;
        if (e.i32(kHariSpeed)<=s3k_badniks::less(0, most)) {
            e.i32(kHariDown) = 1;
            e.i32(kHariSpeed) += accel;
            e.i32(0x18) = s3k_badniks::less(0, e.i32(0x18));
            w.anim(e, kHariSprite, st.u16(kHariSprites), 3, true, 0);
            if (e.u8(0x5e)!=0) w.play(st.u16(kHariSfx));
        }
    }
    e.i32(0x1c) = static_cast<std::int32_t>(e.i32(kHariSpeed));
    const int animation = e.u16(kHariSprite+0xc);
    if (e.i32(kHariSpeed)>0) w.anim(e, kHariSprite, st.u16(kHariSprites), 1, false, 0);
    else if (animation==1) w.anim(e, kHariSprite, st.u16(kHariSprites), 2, true, 0);
    else if (animation==3&&e.i32(kHariSprite+8)+1==w.frame_count(e, kHariSprite)/2) e.u8(kSide) = e.u8(kSide)!=1;
    w.process(e, kHariSprite);
}
template <class W> inline void harisenbo_update(Ent e, W& w) {
    switch (next_state(e, kHariState)) {
        case kHariInit: harisenbo_init(e, w); break;
        case kHariFloat: harisenbo_float(e, w); break;
        default: break;
    }
    step(e);
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kBadnikTouch, p, e, box(w.st(kHarisenbo), kHariBox))!=1) return;
        const bool spikes = e.u16(kHariSprite+0xc)==1;
        if (spikes&&p.i32(kInvincible)==0&&p.i32(kBlink)==0&&p.u64(kPlayerState)!=s3k_badniks::kHammerDrop) w.check_hit(p, e);
        else w.badnik_break(p, e, 1);
    });
    if (e.u8(0x54)==2) back_home(e, kHariStart, kHariState, kHariInit, w);
}

// ----------------------------------------------------------------------------------------------------------- the Togemane

constexpr int kTogeState = 0x60, kTogeSprite = 0x70, kTogeType = 0x90, kTogeStart = 0x94, kTogeLeft = 0x9c, kTogeRight = 0x9e,
              kTogeThrown = 0xa0, kTogeSpring = 0xa8, kTogeWait = 0xb0;
constexpr int kTogeSprites = 4, kTogeSfx = 6, kTogeBody = 8, kTogeTop = 0x10, kTogeSpike = 0x18;
constexpr int kSpringBox = 0xa8, kSpringSfx = 6;
constexpr std::uint64_t kTogeInit = 0x12f5b0, kTogeIdle = 0x12f240, kTogeFlies = 0x12f5e0;
constexpr std::uint64_t kPlayerHurt = 0x1eaa20, kPlayerRise = 0x1e7c20, kPlayerHeld = 0x1e80b0, kPlayerAir = 0x1e63a0;
constexpr int kFirstSpike = 25, kNextSpike = 72, kRested = -8;

inline void togemane_static_load(Static st) {
    std::memset(st.p, 0, 0x20);
    st.i32(kTogeSprites) = -1;
}
template <class W> inline void togemane_stage_load(W& w) {
    const Static st = w.st(kTogemane);
    const std::uint16_t sprites = w.sprites("Togemane.bin");
    st.u16(kTogeSprites) = sprites;
    st.u16(kTogeSfx) = w.sfx("Stage/Shot.wav");
    box_put(st, kTogeBody, w.frames_box(sprites, 0, 0));
    box_put(st, kTogeTop, w.frames_box(sprites, 0, 1));
    box_put(st, kTogeSpike, w.frames_box(sprites, 4, 0));
    w.badnik_class(kTogemane, 1, 1, 1);
}
template <class W> inline void togemane_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    const int sprites = w.st(kTogemane).u16(kTogeSprites);
    if (data!=0) e.u8(kTogeType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.i32(kTogeStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kTogeStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.u64(kTogeSpring) = 0;
    if (e.u8(kTogeType)!=0) {
        e.i32(0x20) = 0x100;
        e.i32(0x24) = 0x100;
        e.u8(0x54) = 2;
        set_state(e, kTogeState, kTogeFlies);
        w.anim(e, kTogeSprite, sprites, 4, true, 0);
        return;
    }
    set_state(e, kTogeState, kTogeInit);
    w.anim(e, kTogeSprite, sprites, 0, true, 0);
    w.each(kSpring, true, [&](Ent spring) {
        if (w.touch_boxes(e, w.hitbox(e, kTogeSprite, 0), spring, box(spring, kSpringBox))==0) return;
        spring.u8(0x54) = 0;
        e.u64(kTogeSpring) = spring.address();
    });
}
/** The plant, and the spikes that have grown again. */
template <class W> inline void togemane_draw(Ent e, W& w) {
    w.draw(e, kTogeSprite);
    if (e.u8(kTogeType)!=0) return;
    const int sprites = w.st(kTogemane).u16(kTogeSprites);
    w.draw_new(sprites, 2, e.i16(kTogeLeft)<=0, e.i32(8), e.i32(0xc));
    w.draw_new(sprites, 3, e.i16(kTogeRight)<=0, e.i32(8), e.i32(0xc));
}

/** Lets the left or the right spike fly from where it was drawn. */
template <class W> inline void spike(Ent e, bool right, W& w) {
    const Static st = w.st(kTogemane);
    const Pivot from = w.frame_pivot(st.u16(kTogeSprites), right ? 3 : 2, 0);
    const Ent s = w.create(kTogemane, 1, e.i32(8), e.i32(0xc));
    const Pivot own = w.pivot(s, kTogeSprite, st.u16(kTogeSprites));
    s.i16(0x1a) = right ? 2 : -2;
    s.i16(0x1e) = -2;
    s.i16(0xa) += right ? 2*from.x-own.x : from.x-own.x;
    s.i16(0xe) += right ? 2*from.y+own.y : from.y-own.y;
    w.play(st.u16(kTogeSfx));
}
template <class W> inline void spike_wait(Ent e, int timer, bool his_side, W& w) {
    if (!his_side) {
        e.i16(timer) = kFirstSpike;
        return;
    }
    e.i16(timer) -= 1;
    if (e.i16(timer)<=kRested) e.i16(timer) = kNextSpike;
    else if (e.i16(timer)==0) spike(e, timer==kTogeRight, w);
}
template <class W> inline void togemane_idle(Ent e, W& w) {
    const Ent p = s3k_gakin::nearest_sideways(e, w);
    const std::int16_t start = e.i16(kTogeStart+6);
    const int dx = p.i16(0xa)-e.i16(0xa);
    if ((dx<0 ? -dx : dx)<=0x40&&p.i16(0xe)<=e.i16(0xe)+0x40) {
        const int ducked = start-8;
        if (e.i16(0xe)>ducked) e.i16(0xe) -= 1;
        if (e.i16(0xe)<=ducked) e.i16(0xe) = static_cast<std::int16_t>(ducked);
    } else {
        if (e.i16(0xe)<start) e.i16(0xe) += 1;
        if (e.i32(0xc)>=e.i32(kTogeStart+4)) {
            e.i16(0xe) = start;
            e.i16(kTogeLeft) = kFirstSpike;
            e.i16(kTogeRight) = kFirstSpike;
            return;
        }
    }
    spike_wait(e, kTogeLeft, p.i32(8)<=e.i32(8), w);
    spike_wait(e, kTogeRight, p.i32(8)>=e.i32(8), w);
}

/** What the plant does with one player; whether his wait for the next throw goes on. */
template <class W> inline bool togemane_player(Ent e, Ent p, int i, W& w) {
    const Static st = w.st(kTogemane);
    const bool thrown = (e.u8(kTogeThrown)>>i & 1)!=0;
    const std::int32_t feet = w.hitbox(p, 0x138, 0).bottom;
    const auto standing = [&](int b) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(0xc)))+static_cast<std::uint32_t>((st.i16(b+2)-feet)*0x10000));
    };
    const std::int32_t face = standing(kTogeTop), top = standing(kTogeBody);
    Box wide = box(st, kTogeTop);
    if (thrown) {
        wide.left = static_cast<std::int16_t>(wide.left-0x10);
        wide.right = static_cast<std::int16_t>(wide.right+0x10);
    }
    const auto on_face = [&] { return w.check(kTouch, p, e, wide)!=0&&p.i32(0xc)>face; };
    const auto on_body = [&] { return w.check(kBadnikTouch, p, e, box(st, kTogeBody))!=0&&!thrown; };

    const bool insta = w.entity(w.shield_slot()+p.u16(0x196)).u64(0x68)==s3k_badniks::kInstaShield;
    bool lands = false, attacked = false;
    if (!insta&&p.i16(0xe)<=e.i16(0xe)-0x12) {   // from above the spring comes first
        lands = on_face();
        if (!lands) attacked = on_body();
    } else {
        attacked = on_body();
        if (!attacked) lands = on_face();
    }
    if (attacked) {
        if (w.badnik_break(p, e, 0)) {
            if (e.u64(kTogeSpring)!=0) entity_at(e.u64(kTogeSpring)).u8(0x54) = 4;
            w.reset(e);
            return true;
        }
        lands = p.i32(kBlink)!=0&&p.u64(kPlayerState)!=kPlayerHurt;
    }
    if (!lands||(e.u8(kTogeThrown)>>i & 1)!=0) return true;

    p.i16(0x1e) = 0;
    p.i32(0x50) = 0;
    w.anim(e, kTogeSprite, st.u16(kTogeSprites), 1, false, 0);
    if (e.i32(kTogeSprite+8)!=w.frame_count(e, kTogeSprite)-2) {   // it gives way: first 3 px too high, a pixel a frame
        std::int32_t y = e.i32(kTogeSprite+8)==0 ? s3k_badniks::less(top, 0x40001) : static_cast<std::int32_t>(p.i32(0xc));
        if (y<top) y = s3k_badniks::less(y, -0x10000);
        p.i32(0xc) = y<top ? y : top;
        return false;
    }
    set_state(p, 0x110, 0);
    set_state(p, 0x100, 0);
    e.u8(kTogeThrown) |= 1<<i;
    e.i32(kTogeWait+4*i) = 0x10;
    p.i16(0x1e) = -6;
    p.i32(0xc) = face;
    p.i32(0x2c0) = 0;
    w.play(w.st(kSpring).u16(kSpringSfx));
    const std::uint64_t state = p.u64(kPlayerState);
    const int animation = p.u16(0x144);
    if (state==kPlayerRise||animation==0x47||animation==0x48) return false;
    if (state==kPlayerHeld) w.anim(p, 0x138, p.u16(0x190), 0xf, true, 0);
    set_state(p, kPlayerState, kPlayerAir);
    return false;
}
template <class W> inline void togemane_players(Ent e, W& w) {
    if (e.u8(kTogeType)!=0) {
        w.each(kPlayer, false, [&](Ent p) {
            if (s3k_badniks::shot_touch(p, e, box(w.st(kTogemane), kTogeSpike), w)==1) w.projectile_hurt(p, e);
        });
        return;
    }
    int i = 0;
    w.each(kPlayer, false, [&](Ent p) {
        // His own box, whatever is put over it.
        const std::uint64_t over = p.u64(0x198);
        p.u64(0x198) = w.hitbox_at(p, 0x138, 0);
        const Ref<std::int32_t> wait = e.i32(kTogeWait+4*i);
        if (togemane_player(e, p, i, w)&&wait>0) {
            wait -= 1;
            if (wait==0) e.u8(kTogeThrown) &= ~(1<<i);
        }
        p.u64(0x198) = over;
        ++i;
    });
    if (e.u16(kTogeSprite+0xc)==1&&e.i32(kTogeSprite+8)==w.frame_count(e, kTogeSprite)-1)
        w.anim(e, kTogeSprite, w.st(kTogemane).u16(kTogeSprites), 0, true, 0);
}
template <class W> inline void togemane_update(Ent e, W& w) {
    switch (next_state(e, kTogeState)) {
        case kTogeInit:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            set_state(e, kTogeState, kTogeIdle);
            break;
        case kTogeIdle: togemane_idle(e, w); break;
        case kTogeFlies:
            e.i32(0x1c) += 0x1c00;
            if (!w.on_screen(e)) w.reset(e);
            break;
        default: break;
    }
    step(e);
    togemane_players(e, w);
    w.process(e, kTogeSprite);
    if (e.u8(0x54)==2&&e.u8(kTogeType)==0) back_home(e, kTogeStart, kTogeState, kTogeInit, w);
}

}  // namespace s3k_mgz_badniks
