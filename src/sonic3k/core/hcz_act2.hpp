// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "hang_conveyor.hpp"

namespace s3k_act2 {

using namespace s3k_raw;
using s3k_conveyor::wrap;

constexpr int kCrushX = 0x218, kCrushY = 0x21c, kGroundSpeed = 0x34, kGround = 0x50, kPlayerState = 0xf0;

inline void put_box(std::uint8_t* at, Box b) { std::memcpy(at, &b, sizeof(b)); }

// --- HCZ2WallEvent ---
constexpr int kWallRumble = 4, kWallImpact = 6, kWallBox = 8, kWallLayer = 0x10, kWallState = 0x18;   // the static's
constexpr std::uint64_t kWallWaits = 0x149100, kWallMoves = 0x149190;
constexpr int kWallAt = 0x2040;   // the layer's first line: how far it is scrolled
constexpr int kWallEnd = -0x600;

inline void wall_static_load(Static st) {
    for (int off = 0; off<0x28; off += 4) st.i32(off) = 0;
    st.i32(4) = -1;
}
template <class W> inline void wall_stage_load(W& w) {
    const Static st = w.st(kHCZ2WallEvent);
    st.u16(kWallRumble) = w.sfx("Stage/Rumble.wav");
    st.u16(kWallImpact) = w.sfx("Stage/Impact4.wav");
    put_box(st.at(kWallBox), {-0x410, -0x120, 0x410, 0x120});
    st.u64(kWallLayer) = w.layer_address(w.zone().u16(0x246));
    entity_at(st.u64(kWallLayer)+kWallAt).i32(0) = 0;
    set_state(st, kWallState, kWallWaits);
}
template <class W> inline void wall_create(Ent e, W& w) {
    if (!w.in_game()) return;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x262));
}
/** over once the screen is past it. */
template <class W> inline void wall_late_update(Ent e, W& w) {
    if (w.screen(0)>=0xc00) w.reset(e);
}
template <class W> inline void wall_move(Ent e, W& w) {
    const Static st = w.st(kHCZ2WallEvent);
    const auto zone = w.zone();
    const Ent p = w.entity(0);
    if ((zone.i32(0x14c) & 3)==0) w.shake(0, 0, 1, 1, 1);
    if ((zone.i32(0x14c) & 0xf)==0) w.play(st.u16(kWallRumble));
    const std::int32_t speed = p.i16(0xa)>=0xa88 ? 0x14000 : 0xe000;
    for (int i = 1; i<=2; ++i) w.entity(w.slot(e)+i).i32(8) += speed;
    const Ent layer = entity_at(st.u64(kWallLayer)+kWallAt);
    layer.i32(0) -= speed;
    if (layer.i16(2)<kWallEnd) {
        layer.i16(2) = kWallEnd;
        w.stop(st.u16(kWallRumble));
        w.play(st.u16(kWallImpact));
        w.shake(0, 0, 7, 1, 1);
        w.reset(e);
    }
    w.each(kPlayer, false, [&](Ent q) {
        q.u8(0x58) |= zone.u8(0x254);
        q.i32(0x26c) = static_cast<std::int32_t>(layer.i32(0));
    });
}
template <class W> inline void wall_update(Ent e, W& w) {
    const Static st = w.st(kHCZ2WallEvent);
    const std::uint64_t state = next_state(st, kWallState);
    if (state==kWallMoves) {
        wall_move(e, w);
    } else if (state==kWallWaits) {
        const Ent p = w.entity(0);
        if (w.touch_default(p, e, w.box_at(st.address(kWallBox)))==0||p.i16(0xa)<0x680) return;
        p.u8(0x58) |= w.zone().u8(0x254);
        set_state(st, kWallState, kWallMoves);
    }
}

// --- InvisibleBlock ---
constexpr int kBlockWidth = 0x60, kBlockHeight = 0x61, kBlockPlane = 0x64, kNoCrush = 0x68, kActiveNormal = 0x6c, kTimeAttackOnly = 0x70;
constexpr int kNoChibi = 0x74, kBlockBox = 0x78, kHurtType = 0x80, kIgnoreTop = 0x84, kIgnoreBottom = 0x88, kIgnoreLeft = 0x8c;
constexpr int kIgnoreRight = 0x90, kNoPush = 0x94;
constexpr std::uint64_t kPlayerHurt = 0x1eaa20, kPlayerDrown = 0x1e7ac0;

template <class W> inline void block_stage_load(W& w) {   // for a Sonic 3 & Knuckles game
    const Static st = w.st(kInvisibleBlock);
    st.u16(4) = w.sprites_of("3K_Global/ItemBox.bin");
    w.anim_static(kInvisibleBlock, 8, st.u16(4), 2, true, 10);
}
/** seen only while the debug display is on. */
template <class W> inline void block_draw(Ent e, W& w) {
    const std::int64_t x = e.i32(8), y = e.i32(0xc);
    const int width = e.u8(kBlockWidth), height = e.u8(kBlockHeight);
    for (int row = 0; row<=height; ++row)
        for (int i = 0; i<=width; ++i) w.draw_static(kInvisibleBlock, 8, wrap(x+(2*i-width)*0x80000LL), wrap(y+(2*row-height)*0x80000LL));
}
template <class W> inline void block_create(Ent e, W& w) {
    if (w.in_editor()) {
        e.u8(kBlockWidth) = 1;
        e.u8(kBlockHeight) = 1;
        return;
    }
    if (e.i32(kTimeAttackOnly)!=0&&w.scene(kScenePlay)<2) {
        w.reset(e);
        return;
    }
    const int width = e.u8(kBlockWidth), height = e.u8(kBlockHeight);
    e.u8(0x54) = e.i32(kActiveNormal)!=0 ? 2 : 4;
    e.i32(0x20) = (width+5) << 19;
    e.i32(0x24) = (height+5) << 19;
    e.u8(0x5d) = 0;
    const auto right = static_cast<std::int16_t>((width+1)*8), bottom = static_cast<std::int16_t>((height+1)*8);
    put_box(e.at(kBlockBox), {static_cast<std::int16_t>(-right), static_cast<std::int16_t>(-bottom), right, bottom});
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
}
/** Whether the players' shield lets the block hurt them. */
inline bool block_hurts(Ent e, Ent p) {
    const int type = e.u8(kHurtType);
    if (type==0||type>4||(type>1&&p.u8(0xe8)==type)) return false;
    const std::uint64_t state = p.u64(kPlayerState);
    return state!=kPlayerHurt&&state!=kPlayerDrown&&p.i32(0x1c4)==0&&p.i32(0x1cc)==0;
}
template <class W> inline void block_update(Ent e, W& w) {
    bool ignored = false;   // a side that is not solid ends the whole update
    w.each(kPlayer, false, [&](Ent p) {
        const int plane = e.i32(kBlockPlane);
        if (plane>0&&p.u8(0x59)!=((plane-1) & 1)) return true;
        if (e.i32(kNoChibi)!=0&&p.i32(0x1e8)!=0) return true;
        std::uint8_t before[0x3ba];
        const auto size = static_cast<std::size_t>(p.at(0x3ba)-p.p);
        std::memcpy(before, p.p, size);
        const int side = w.check(kSolid, p, e, w.box_at(e.address(kBlockBox)));
        if (side==0) return true;
        const bool crush = e.i32(kNoCrush)==0;
        if (side==1) {
            if (crush) p.i32(kCrushY) |= 1;
            if (e.i32(kIgnoreTop)!=0) {
                if (e.i32(kNoPush)!=0) std::memcpy(p.p, before, size);
                ignored = true;
            }
        } else if (side==4) {
            if (crush) p.i32(kCrushY) |= 2;
            ignored = e.i32(kIgnoreBottom)!=0;
        } else {
            if (crush) p.i32(kCrushX) |= side==2 ? 1 : 2;
            const int animation = p.u16(0x144);
            if (e.i32(kNoPush)!=0&&(animation==0x15||(animation>=5&&animation<=0xe))) w.anim(p, 0x138, p.u16(0x190), 0, false, 0);
            ignored = e.i32(side==2 ? kIgnoreLeft : kIgnoreRight)!=0;
        }
        if (ignored) return false;
        if (e.u8(kHurtType)==5) {
            p.u8(0x2fc) = 1;
        } else if (block_hurts(e, p)) {
            w.hurt(p);
            p.i32(0x18) = p.u8(0x56)!=0 ? 0x20000 : -0x20000;
        }
        return true;
    });
    if (!ignored) e.u8(0x5d) = w.debug();
}

// --- HCZSnakePlatform ---
constexpr int kSnakeState = 0x60, kSnakeSprite = 0x70, kSnakeAt = 0x90, kSnakeStart = 0x98, kSnakeMoved = 0xa0, kSnakeStartAngle = 0xa4;
constexpr int kSnakeStartSide = 0xa8, kSnakeSpeed = 0xa9, kSnakeSide = 0xaa, kSnakeAngle = 0x28;
constexpr int kSnakeBox = 6;   // the static's
constexpr std::uint64_t kSnakeWaits = 0x14adf0, kSnakeMoves = 0x14ae30;

template <class W> inline void snake_stage_load(W& w) {
    const Static st = w.st(kHCZSnakePlatform);
    st.u16(4) = w.sprites("Platform.bin");
    put_box(st.at(kSnakeBox), {-16, -16, 16, 16});
}
template <class W> inline void snake_move(Ent e, W& w) {
    for (int off : {0, 4}) {
        e.i32(8+off) = static_cast<std::int32_t>(e.i32(kSnakeAt+off));
        e.u16(8+off) = 0;
    }
    e.i32(kSnakeMoved) = wrap(-static_cast<std::int64_t>(e.i32(0xc)));
    const int speed = e.i8(kSnakeSpeed);
    const auto angle = static_cast<std::int8_t>(e.i32(kSnakeAngle)+speed);
    const Ref<std::uint8_t> side = e.u8(kSnakeSide);
    if (speed>0 ? angle==0 : angle==-1) side = static_cast<std::uint8_t>((side+(speed>0 ? 1 : -1)) & 3);
    if (side<4) {
        const int along = w.cos256(angle<0 ? angle : 0x80) >> 2, x = e.i16(kSnakeStart+2), y = e.i16(kSnakeStart+6);
        const bool level = side==0||side==2, first = side<2;   // the top and the bottom; the top and the right
        e.i16(0xa) = static_cast<std::int16_t>(level ? (first ? x+along : x-along) : first ? x+0x40 : x-0x40);
        e.i16(kSnakeAt+6) = static_cast<std::int16_t>(level ? (first ? y-0x40 : y+0x40) : first ? y+along : y-along);
    }
    e.i32(kSnakeAngle) = angle;
    e.i32(kSnakeAt) = static_cast<std::int32_t>(e.i32(8));
    const Ref<std::int32_t> moved = e.i32(kSnakeMoved);
    moved += e.i32(kSnakeAt+4);
    e.u16(kSnakeMoved) = 0;
    const Static st = w.st(kHCZSnakePlatform);
    w.each(kPlayer, false, [&](Ent p) {
        const int hit = w.check(kSolid, p, e, w.box_at(st.address(kSnakeBox)));
        if (hit==1) {
            p.i32(0xc) += moved;
            p.u16(0xc) = 0;
            if (moved<0) p.i32(kCrushY) |= 1;
        } else if (hit==4&&moved>0) {
            p.i32(kCrushY) |= 1;
        }
    });
}
template <class W> inline void snake_update(Ent e, W& w) {
    const std::uint64_t state = next_state(e, kSnakeState);
    if (state==kSnakeWaits) {
        e.u8(0x54) = 2;
        set_state(e, kSnakeState, kSnakeMoves);
    }
    if (state==kSnakeWaits||state==kSnakeMoves) snake_move(e, w);
    if (w.start_on_screen(e, kSnakeStart)) return;
    e.i32(kSnakeAngle) = static_cast<std::int32_t>(e.i32(kSnakeStartAngle));
    e.u8(kSnakeSide) = static_cast<std::uint8_t>(e.u8(kSnakeStartSide));
    for (int off : {0, 4}) {
        e.i32(8+off) = static_cast<std::int32_t>(e.i32(kSnakeStart+off));
        e.i32(kSnakeAt+off) = static_cast<std::int32_t>(e.i32(kSnakeStart+off));
    }
    e.u8(0x54) = 5;
    set_state(e, kSnakeState, kSnakeWaits);
}
template <class W> inline void snake_create(Ent e, W& w) {
    w.anim(e, kSnakeSprite, w.st(kHCZSnakePlatform).u16(4), 0, true, 4);
    for (int off : {0, 4}) {
        e.i32(kSnakeAt+off) = static_cast<std::int32_t>(e.i32(8+off));
        e.i32(kSnakeStart+off) = static_cast<std::int32_t>(e.i32(8+off));
    }
    e.i32(kSnakeStartAngle) = static_cast<std::int32_t>(e.i32(kSnakeAngle));
    e.u8(kSnakeStartSide) = static_cast<std::uint8_t>(e.u8(kSnakeSide));
    if (!w.in_game()) return;
    e.u8(0x54) = 5;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x5d) = 1;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    if (e.i8(kSnakeSpeed)==0) e.i8(kSnakeSpeed) = 1;
    set_state(e, kSnakeState, kSnakeWaits);
    snake_update(e, w);
}
template <class W> inline void snake_draw(Ent e, W& w) { w.draw_at(e, kSnakeSprite, e.i32(kSnakeAt), e.i32(kSnakeAt+4)); }

// --- Bridge ---
constexpr int kPlanks = 0x60, kSlant = 0x68, kBurnFrom = 0x6c, kStanding = 0x6d, kLevel = 0x6e, kStandAt = 0x70, kDepth = 0x74;
constexpr int kSag = 0x78, kStander = 0x80, kBridgeLeft = 0x88, kBridgeRight = 0x8c, kPlankSprite = 0x90;
constexpr std::uint64_t kPlayerDead = 0x1eaba0;
constexpr std::uint64_t kNobody = ~0ULL, kLeft = ~0ULL-1;   // the stander: nobody, one just gone

template <class W> inline void bridge_stage_load(W& w) { w.st(kBridge).u16(4) = w.sprites("Bridge.bin"); }
template <class W> inline void bridge_create(Ent e, W& w) {
    const Ref<std::uint8_t> planks = e.u8(kPlanks);
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = planks << 19;
    e.i32(0x24) = 0x800000;
    planks = static_cast<std::uint8_t>(planks+1);
    const std::int64_t half = planks << 19, x = e.i32(8);
    e.u64(kStander) = kNobody;
    e.i32(kBridgeLeft) = wrap(x-half);
    e.u8(kBurnFrom) = 0xff;
    e.i32(kBridgeRight) = wrap(x+half);
    w.anim(e, kPlankSprite, w.st(kBridge).u16(4), 0, true, 0);
    if (!w.in_game()) return;
    const auto zone = w.zone();
    int group = zone.u8(0x25e);
    switch (static_cast<std::int16_t>(w.frame_id(e, kPlankSprite))) {   // the sprite's own wish
        case '1': group = zone.u8(0x25f); break;
        case '2': group = zone.u8(0x260)-1; break;
        case '3': group = zone.u8(0x261)-1; break;
        default: break;
    }
    e.u8(0x57) = static_cast<std::uint8_t>(group);
}
/** How far a plank further on lies lower. */
inline std::int32_t bridge_step(Ent e) { return wrap(static_cast<std::int64_t>(e.i32(kSlant))*0x10000)/8; }
/** The deepest the bridge goes where someone stands. */
template <class W> inline std::int32_t bridge_depth(Ent e, W& w) {
    const std::int32_t width = wrap(static_cast<std::int64_t>(e.i32(kBridgeRight))-e.i32(kBridgeLeft));
    const std::int32_t sine = w.sin512((e.i32(kStandAt) >> 8)/(width >> 16));
    return wrap(static_cast<std::int64_t>(width >> 13)*sine);
}
constexpr int kBreaks = 0xb0;   // the Bridge's: it breaks
constexpr int kBreakDelays = 8;   // the static's, one per plank

inline void bridge_static_load(Static st) {
    constexpr int delays[8] = {6, 14, 10, 12, 4, 8, 2, 0};
    st.i32(0) = 0;
    st.i32(4) = 0xffff;
    for (int i = 0; i<8; ++i) st.i32(kBreakDelays+4*i) = delays[i];
}
/** Every plank, along the bridge's curve (without its slant), from the left and then from the right: f(x, down, number). */
template <class W, class F> inline void bridge_planks(Ent e, W& w, F f) {
    const std::int64_t left = e.i32(kBridgeLeft), right = e.i32(kBridgeRight);
    const std::int32_t at = e.i32(kStandAt), sag = e.i32(kSag);
    const auto curve = [&](std::int32_t from_end, std::int32_t length) {
        return wrap(static_cast<std::int64_t>(w.sin512(wrap(from_end*128LL)/length))*sag) >> 9;
    };
    int i = 0;
    for (; i<at >> 20; ++i) f(wrap(left+0x80000+i*0x100000LL), curve(0x80000+i*0x100000, at), i);
    f(wrap(left+0x80000+i*0x100000LL), sag, i);
    const std::int32_t length = wrap(right-left-at);
    for (int k = 0; ++i<e.u8(kPlanks); ++k) f(wrap(right-0x80000-k*0x100000LL), curve(0x80000+k*0x100000, length), i);
}
/** a plank bursts after its delay, with an explosion. */
template <class W> inline void bridge_burst(std::int32_t x, std::int32_t y, int plank, W& w) {
    const Static st = w.st(kBridge);
    const std::int32_t delay = plank<8 ? static_cast<std::int32_t>(st.i32(kBreakDelays+4*plank)) : 0;
    const Ent boom = w.create(kExplosion, 6, x, y);
    boom.u8(0x5d) = 0;
    boom.i16(0xaa) = static_cast<std::int16_t>(delay);
    w.anim(boom, 0x60, w.st(kExplosion).u16(4), 1, true, 0);
    boom.u8(0x57) = w.zone().u8(0x25f);
    const Ent piece = w.create(kDebris, 2, x, y);
    w.anim(piece, 0x70, st.u16(4), 0, true, 0);
    piece.i32(0xfc) = 0;
    piece.i32(0x110) = delay;
    piece.i32(0xf4) = 0x3800;
    piece.u8(0x57) = w.zone().u8(0x25e);
}
template <class W> inline void bridge_update(Ent e, W& w) {
    if (e.u8(kBreaks)!=0) {
        const std::int32_t y = e.i32(0xc);
        bridge_planks(e, w, [&](std::int32_t x, std::int32_t down, int i) { bridge_burst(x, wrap(static_cast<std::int64_t>(y)+down), i, w); });
        w.reset(e);
        return;
    }
    const std::int32_t step = bridge_step(e);
    const Ref<std::uint8_t> level = e.u8(kLevel), standing = e.u8(kStanding);
    const Ref<std::uint64_t> stander = e.u64(kStander);
    const Ref<std::int32_t> at = e.i32(kStandAt), depth = e.i32(kDepth), sag = e.i32(kSag);
    const auto sagged = [&] { return wrap(static_cast<std::int64_t>(level)*depth) >> 7; };
    if (standing!=0) {
        if (level<0x80) level += 8;
    } else if (level!=0) {
        level -= 8;
        stander = kNobody;
    } else {
        depth = 0;
    }
    standing = 0;
    sag = sagged();
    w.each(kPlayer, false, [&](Ent p) {
        const int feet = w.hitbox(p, 0x138).bottom;
        const std::int32_t left = e.i32(kBridgeLeft), right = e.i32(kBridgeRight), x = p.i32(8), y = e.i32(0xc);
        const Ref<std::int32_t> fall = p.i32(0x1c);
        const std::uint64_t self = p.address();
        const std::int32_t along = wrap(static_cast<std::int64_t>(x)-left);
        const std::int64_t lower = wrap(static_cast<std::int64_t>(along >> 20)*step);
        const auto land = [&] {
            if (p.i32(kGround)==0) {
                p.i32(kGroundSpeed) = static_cast<std::int32_t>(p.i32(0x18));
                p.i32(kGround) = 1;
            }
            p.i32(0x250) = -1;
        };
        if (p.u64(kPlayerState)==kPlayerDead) return;
        if (x<=left||x>=right) {
            if (stander==self) {
                stander = kLeft;
                level = 0x20;
            }
            return;
        }
        if (stander==self) {
            at = along;
            depth = bridge_depth(e, w);
            if (p.i32(0xc)<=wrap(lower-0x300000+y)) return;
            if (fall<0) {
                stander = kLeft;
                return;
            }
            standing += 1;
            p.i32(0xc) = wrap((-8LL-feet)*0x10000+sag+lower+y);
            land();
            fall = 0;
            return;
        }
        if (standing==0) at = along;
        if (fall<0) return;
        const std::int32_t far = wrap(static_cast<std::int64_t>(right)-at-left);
        const std::int32_t angle = along>at ? wrap((static_cast<std::int64_t>(right)-x)*128)/far : wrap(along*128LL)/at;
        const std::int32_t deep = wrap((wrap(static_cast<std::int64_t>(w.sin512(angle))*sag) >> 9)-0x80000LL);
        const int top = static_cast<int>(lower >> 16)+(deep >> 16);
        const bool slow = fall<0x8000;
        const Box box{-0x400, static_cast<std::int16_t>(slow ? top-8 : top), 0x400, static_cast<std::int16_t>(slow ? top : top+8)};
        if (w.check(kTouch, p, e, box)==0) return;
        standing += 1;
        p.i32(0xc) = wrap(y-feet*0x10000LL+lower+deep);
        land();
        const auto lead = [&] {
            stander = self;
            if (fall<0x10000) level = 0x80;
        };
        if (p==w.entity(0)) {   // the first player's place counts
            if (stander<kLeft) {
                at = wrap(static_cast<std::int64_t>(p.i32(8))-e.i32(kBridgeLeft));
                depth = bridge_depth(e, w);
                sag = sagged();
            }
            lead();
        } else if (stander==kNobody) {
            lead();
        } else if (stander==kLeft) {
            stander = self;
        }
        fall = 0;
    });
}
template <class W> inline void bridge_draw(Ent e, W& w) {
    const std::int64_t step = bridge_step(e);
    const std::int32_t at = e.i32(kStandAt), sag = e.i32(kSag);
    const int planks = e.u8(kPlanks), before = at >> 20;
    const std::int64_t left = e.i32(kBridgeLeft), right = e.i32(kBridgeRight), y = e.i32(0xc);
    const auto plank = [&](std::int64_t x, int i, std::int32_t down) { w.draw_at(e, kPlankSprite, wrap(x), wrap(y+i*step+down)); };
    const auto curve = [&](std::int32_t from_end, std::int32_t length) {   // from the end to where the bridge is deepest
        return wrap(static_cast<std::int64_t>(w.sin512(wrap(from_end*128LL)/length))*sag) >> 9;
    };
    int i = 0;
    for (; i<before; ++i) plank(left+0x80000+i*0x100000LL, i, curve(0x80000+i*0x100000, at));
    plank(left+0x80000+i*0x100000LL, i, sag);
    const std::int32_t length = wrap(right-left-at);
    for (int k = 0; ++i<planks; ++k) plank(right-0x80000-k*0x100000LL, planks-1-k, curve(0x80000+k*0x100000, length));
}

}  // namespace s3k_act2
