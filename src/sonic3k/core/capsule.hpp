// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_capsule {

using namespace s3k_raw;

constexpr std::uint64_t kStart = 0x1c4ac0, kIdle = 0x1c4920, kBreak = 0x1c38d0, kExplode = 0x1c4770, kResults = 0x1c5150, kFlyOff = 0x9f150;
constexpr std::uint64_t kAnimalPlaced = 0x1bed50;

constexpr int kState = 0x110, kType = 0x120, kTimer = 0x124, kCentreY = 0x128, kButtonY = 0x12c, kHarmless = 0x130, kChecksFloor = 0x134;
constexpr int kTopBox = 0x138, kButtonBox = 0x140, kNearBox = 0x148;
constexpr int kBody = 0x150, kPropeller = 0x170, kFront = 0x190, kButtonSprite = 0x1b0;
constexpr int kLeaveBounds = 0x1d0, kHeight = 0x1d4, kFliesOff = 0x1d8;

inline void static_load(Static st) {
    constexpr std::int32_t table[21] = {0, -1, 0xffff, -20, -12, -4, 4, 12, 20, 2, 1, 2, 1, 2, 1, 0x30, 0x38, 0x20, 0x10, 0x18, 0x28};
    for (int i = 0; i<21; ++i) st.i32(4*i) = table[i];
}

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kCapsule);
    st.u16(4) = w.sprites_of("3K_Global/Capsule.bin");
    st.u16(6) = w.sfx("Global/Destroy.wav");
    st.u16(8) = w.sfx("Global/Spring3.wav");
}

inline void static_update(Static st) {
    if (st.u8(0xa)!=0) st.u8(0xa) -= 1;
}

inline void set_box(Ent e, int off, Box b) {
    e.i16(off) = b.left;
    e.i16(off+2) = b.top;
    e.i16(off+4) = b.right;
    e.i16(off+6) = b.bottom;
}
inline Box box(Ent e, int off) { return {e.i16(off), e.i16(off+2), e.i16(off+4), e.i16(off+6)}; }

template <class W> inline void create(Ent e, bool has_type, std::int32_t type, W& w) {
    if (w.scene(kScenePlay)>=2&&e.i32(kType)<1) {
        w.reset(e);
        return;
    }
    e.u8(0x5b) = 1;
    if (w.in_editor()) return;
    if (has_type) e.i32(kType) = type;
    const int frames = w.st(kCapsule).u16(4);
    const bool hangs = e.i32(kType)==1;
    set_box(e, kTopBox, {-32, -24, 32, 32});
    set_box(e, kButtonBox, hangs ? Box{-16, 24, 16, 40} : Box{-16, -40, 16, -24});
    set_box(e, kNearBox, hangs ? Box{-15, 24, 15, 50} : Box{-15, -50, 15, -24});
    w.anim(e, kBody, frames, 0, true, 0);
    w.anim(e, kButtonSprite, frames, 1, true, 0);
    if (hangs) {
        w.anim(e, kPropeller, frames, 3, true, 0);
        e.i32(0x18) = 0x10000;
        e.i32(0x1c) = 0x4000;
    }
    set_state(e, kState, kStart);
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5d) = 1;
    e.i32(kHeight) = 0x400000;
    e.i32(kFliesOff) = 0;
}

template <class W> inline void idle(Ent e, W& w) {
    if (e.i32(kLeaveBounds)!=0) return;
    const auto zone = w.zone();
    auto far = [](std::int32_t a, std::int32_t b) {
        const std::uint32_t d = static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b);
        return static_cast<std::int32_t>(static_cast<std::int32_t>(d)<0 ? 0-d : d)>=0x1000000;
    };
    for (int i = 0; i<w.player_count(); ++i) {
        const Ent p = w.entity(i);
        if (p.i32(0x20c)==1||far(e.i32(8), p.i32(8))||far(e.i32(0xc), p.i32(0xc))) continue;
        const std::uint32_t right = zone.u32(0x160+4*i) << 16;
        if (static_cast<std::int32_t>(e.u32(8)-right)>=0x1000000) continue;
        zone.i32(0x1e0+4*i) = 1;
        zone.i32(0x1f0+4*i) = 1;
        if (e.i32(kType)!=0) continue;
        const std::int32_t centre = w.screen_centre(i), left = e.i16(0xa)-centre;
        zone.i32(0x150+4*i) = left<0 ? 0 : left;
        zone.i32(0x160+4*i) = zone.i32(0x150+4*i)+2*centre;
    }
}

template <class W> inline void breaks(Ent e, W& w) {
    set_state(e, kState, kExplode);
    const auto zone = w.zone();
    const Static animals = w.st(kAnimals);
    const std::int32_t types[2] = {animals.i32(8), animals.i32(0xc)};   // the zone's two animals; here always the same
    const bool hangs = e.i32(kType)==1;
    if (hangs) {
        animals.i32(8) = 0;
        animals.i32(0xc) = 5;
    }
    for (int i = 0; i<10; ++i) {
        const int dx = (w.rand(0, 0x30)&~3)-24;
        const Ent a = w.create_with(kAnimals, animals.i32(8+4*(i&1))+1, e.i32(8)+dx*0x10000, e.i32(0xc)+(hangs ? 0x60000 : -0x20000));
        set_state(a, 0x60, kAnimalPlaced);
        a.i32(0x70) = hangs ? 8*i+2 : 4*i+8;   // when it leaves
        a.i32(0x78) = hangs ? 4 : 1;
        a.u8(0x56) = static_cast<std::uint8_t>((i^i>>1)&1);
        a.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
        if (!hangs) continue;
        a.u8(0x57) = static_cast<std::uint8_t>(zone.u8(0x25e)-1);
        w.anim(a, 0x80, animals.u16(4), static_cast<std::uint16_t>(2*a.u16(0x74)), true, 0);
        a.i32(0x1c) = 0;
        a.i32(0x18) = w.rand_zone(0, 0x21)<0x10 ? -0x20000 : 0x20000;
        a.i32(0x38) = w.slot(e);
        a.i32(0xa8) = a.i32(8)-e.i32(8);
        a.i32(0xac) = a.i32(0xc)-e.i32(0xc);
        a.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    }
    animals.i32(8) = types[0];
    animals.i32(0xc) = types[1];
    struct Piece {
        int dx, vx, vy;
    };
    constexpr Piece pieces[5] = {{-28, -3, -1}, {-16, -2, -2}, {0, 0, -3}, {16, 2, -2}, {28, 3, -1}};
    for (int i = 0; i<5; ++i) {
        const Piece& p = pieces[i];
        const Ent d = w.create(kDebris, 2, e.i32(8)+p.dx*0x10000, e.i32(0xc)+(hangs ? 0x40000 : -0x70000));
        w.anim(d, 0x70, w.st(kCapsule).u16(4), 2, true, i);
        d.i32(0x18) = p.vx*0x10000;
        d.i32(0x1c) = p.vy*0x10000;
        d.i32(0xf4) = 0x3800;
        d.i32(0xf8) = 1;
        d.i32(0x110) = 2;
        d.u8(0x5b) = 2;
        d.u8(0x57) = zone.u8(0x25f);
        d.i32(0x20) = 0x800000;
        d.i32(0x24) = 0x800000;
    }
    w.st(kCapsule).u8(0xa) = 2;
}

template <class W> inline void explode(Ent e, W& w) {
    e.i32(kBody+8) = 1;
    if (e.i32(kTimer)%3==0) {
        const int kind = w.rand(0, 0x100)>0xc0 ? 3 : 1;
        const int dy = w.rand(-24, 24), dx = w.rand(-24, 24);
        const Ent x = w.create(kExplosion, static_cast<std::uint64_t>(w.scene(kSceneVersus)!=0 ? kind : 0), e.i32(8)+dx*0x10000, e.i32(0xc)+dy*0x10000);
        x.u8(0x57) = w.zone().u8(0x25f);
        w.play(w.st(kCapsule).u16(6));
    }
    e.i32(kTimer) += 1;
    if (e.i32(kTimer)!=20) return;
    e.i32(kTimer) = 0;
    set_state(e, kState, kResults);
    w.music_fade(0.0175f);
}

/** the results come in slot 16. */
template <class W> inline void results(Ent e, W& w) {
    e.i32(kTimer) += 1;
    if (e.i32(kTimer)!=80) return;
    e.i32(kTimer) = 0;
    set_state(e, kState, e.i32(kFliesOff)!=0&&e.i32(kType)==1 ? kFlyOff : 0);
    w.zone().i32(0x18) = 0;
    w.reset_slot(16, kActClear);
}

/** away to the left. */
template <class W> inline void fly_off(Ent e, W& w) {
    if (e.i32(0x18)>(w.scene(kSceneVersus)!=0 ? -0x30000 : -0x10000)) e.i32(0x18) -= 0x1000;
    if (!w.on_screen_now(e)) w.reset(e);
}

template <class W> inline void move(Ent e, W& w) {
    const std::int32_t lowest = w.screen(4)*0x10000+e.i32(kHeight);
    const int layers = w.zone().u8(0x240);
    auto floor = [&](std::int32_t x) { return w.tile_collision(e, layers, 0, 0, x, 0x900000, false); };
    if (e.i32(kChecksFloor)==1&&(floor(-0x300000)||floor(0x300000))) e.i32(kCentreY) -= e.i32(0x1c);
    else if (e.i32(kCentreY)<lowest) e.i32(kCentreY) += e.i32(0x1c);
    if (e.u64(kState)!=kFlyOff) {
        const std::int32_t speed = e.i32(0x18);
        bool turn;
        if (speed>0) turn = e.i32(8)>(w.screen(8)-48+w.screen(0))*0x10000||w.tile_collision(e, layers, 1, 0, 0x400000, 0, true);
        else turn = e.i32(8)<(w.screen(0)+48)*0x10000||w.tile_collision(e, layers, 3, 0, -0x400000, 0, true);
        if (turn) e.i32(0x18) = -speed;
    }
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) = w.sin256(e.i32(0x28))*0x400+e.i32(kCentreY);
    e.i32(0x28) = (e.i32(0x28)+6)&0xff;
}

/** Type 0 and a player @p p. */
template <class W> inline void stood(Ent e, Ent p, W& w) {
    w.check(kSolid, p, e, box(e, kTopBox));
    const bool waiting = e.u64(kState)==kIdle;
    const bool down = w.check(kSolid, p, e, box(e, kButtonBox))==1;
    if (!waiting) return;
    if (down) {
        e.i32(kButtonY) = 0x80000;
        w.stop_clock();
        e.u8(0x54) = 2;
        set_state(e, kState, kBreak);
    } else if (w.check(kTouch, p, e, box(e, kNearBox))==1) {   // the button gives way to the feet
        const std::int32_t y = (w.hitbox(p, 0x138).bottom+48)*0x10000-e.i32(0xc)+p.i32(0xc);
        e.i32(kButtonY) = y>0x80000 ? 0x80000 : y<0 ? 0 : y;
        e.u16(kButtonY) = 0;
    } else if (e.i32(kButtonY)>0) {
        e.i32(kButtonY) -= 0x10000;
    }
}
template <class W> inline void update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kStart:
            e.i32(kCentreY) = e.i32(0xc);
            set_state(e, kState, kIdle);
            break;
        case kIdle: idle(e, w); break;
        case kBreak: breaks(e, w); break;
        case kExplode: explode(e, w); break;
        case kResults: results(e, w); break;
        case kFlyOff: fly_off(e, w); break;
        default: break;
    }
    if (e.i32(kType)!=1) {
        if (e.i32(kHarmless)==0) w.each(kPlayer, false, [&](Ent p) { stood(e, p, w); });
        return;
    }
    w.process(e, kPropeller);
    move(e, w);
    if (e.i32(kHarmless)!=0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (w.check(kSolid, p, e, box(e, kTopBox))==1) {   // carried on top
            p.i32(8) += e.i32(0x18);
            p.i32(0xc) += 0x10000;
        }
        const bool waiting = e.u64(kState)==kIdle;
        const bool hit = w.check(kSolid, p, e, box(e, kButtonBox))==4;
        if (!waiting) return;
        if (hit) {
            e.i32(0x18) = 0;
            e.u8(0x54) = 2;
            set_state(e, kState, kBreak);
            e.i32(kButtonY) = -0x80000;
        } else if (w.check(kTouch, p, e, box(e, kNearBox))!=0) {   // the button gives way to a head
            const std::int32_t y = (w.hitbox(p, 0x138).top-48)*0x10000-e.i32(0xc)+p.i32(0xc);
            e.i32(kButtonY) = y<-0x80000 ? -0x80000 : y>0 ? 0 : y;
            e.u16(kButtonY) = 0;
        } else if (e.i32(kButtonY)<0) {
            e.i32(kButtonY) += 0x10000;
        }
    });
}

template <class W> inline void draw(Ent e, W& w) {
    const bool hangs = e.i32(kType)==1;
    if (hangs) e.u8(0x56) = 2;
    w.draw_at(e, kButtonSprite, e.i32(8), e.i32(0xc)+e.i32(kButtonY));
    w.draw(e, kBody);
    w.draw(e, kFront);   // no sprite in this game
    if (!hangs) return;
    e.u8(0x56) = 0;
    w.draw(e, kPropeller);
    e.u8(0x56) = 1;
    w.draw(e, kPropeller);
    e.u8(0x56) = 0;
}

}  // namespace s3k_capsule
