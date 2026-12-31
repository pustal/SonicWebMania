// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "platform_control.hpp"
#include "raw_entity.hpp"

namespace s3k_mgz {

using namespace s3k_raw;

constexpr std::uint64_t kPlayerGround = 0x1ea160, kPlayerRolling = 0x1eba50, kPlayerDropDash = 0x1e7c20;

inline std::int32_t shifted(std::int64_t v, int bits) { return static_cast<std::int32_t>(static_cast<std::uint64_t>(v)<<bits); }
inline std::int32_t plus(std::int32_t a, std::int64_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint64_t>(b)); }
inline Box hazard_box(Ent e, int off) { return {e.i16(off), e.i16(off+2), e.i16(off+4), e.i16(off+6)}; }
inline void hazard_put(Ent e, int off, Box b) { std::memcpy(e.at(off), &b, sizeof(b)); }

constexpr int kFlailPost = 0x60, kFlailBall = 0x80, kFlailLink = 0xa0, kFlailStart = 0xc0, kFlailBox = 0xc8, kFlailLength = 0xd0, kFlailPhase = 0xd2,
              kFlailVertical = 0xd4, kFlailFlip = 0xd8;
constexpr int kFlailSprites = 4, kFlailSound = 6, kFlailPlaceX = 8, kFlailPlaceY = 0x10, kFlailAngleX = 0x18, kFlailAngleY = 0x1c, kFlailBack = 0x20,
              kFlailFront = 0x21, kFlailHeardX = 0x24, kFlailHeardY = 0x28, kFlailRest = 0x2c;

inline void flail_static_load(Static st) {
    std::memset(st.p, 0, 0x30);
    st.i32(4) = -1;
}

template <class W> inline void flail_stage_load(W& w) {
    const Static st = w.st(kSpikeFlail);
    st.u16(kFlailSprites) = w.sprites("SpikeFlail.bin");
    st.u8(2) = 1;
    st.u16(kFlailSound) = w.sfx("Stage/Flail.wav");
    st.i32(kFlailAngleX) = 0;
    st.i32(kFlailAngleY) = 0;
    st.u8(kFlailBack) = w.zone().u8(0x25e);
    st.u8(kFlailFront) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+2);
}

template <class W> inline void flail_create(Ent e, W& w) {
    const int frames = w.st(kSpikeFlail).u16(kFlailSprites);
    const bool vertical = e.i32(kFlailVertical)!=0;
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(0x20) = vertical ? 0x400000 : 0x1000000;
    e.i32(0x24) = vertical ? 0x1000000 : 0x400000;
    e.i32(kFlailStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kFlailStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.i32(0x10) = 0x200;
    e.i32(0x14) = 0x200;
    w.anim(e, kFlailPost, frames, 0, true, e.i32(kFlailVertical));
    w.anim(e, kFlailBall, frames, 1, true, 0);
}

/** Its offset along the swing at @p angle, @p length pixels out; the ball hangs 0x22 px behind the last link. */
template <class W> inline std::int32_t flail_offset(int angle, int length, W& w) { return shifted(static_cast<std::int64_t>(w.cos512(angle))*length, 7); }
inline int flail_length(Ent e) { return e.u8(kFlailLength)*16+0x22; }

/** how large the ball is, 0x200 its own size: larger as it comes to the front. */
template <class W> inline std::int32_t flail_size(Ent e, W& w) {
    const std::int32_t out = flail_offset(0, flail_length(e), w);
    const std::uint32_t reach = static_cast<std::uint32_t>(out<0 ? -static_cast<std::int64_t>(out) : out);
    const std::uint32_t pixels = reach>>16;
    if (pixels==0) return 0x200;
    const std::int32_t depth = static_cast<std::int32_t>(static_cast<std::uint32_t>(shifted(w.sin512(e.i32(0x28)), 7))*pixels)>>16;
    return (static_cast<std::int32_t>(reach/pixels*static_cast<std::uint32_t>(depth))>>16)+0x200;
}

template <class W> inline void flail_box(Ent e, W& w) {
    const int at = flail_offset(e.i32(0x28), flail_length(e), w)>>16;
    const int size = shifted(flail_size(e, w), 16)/512;
    const int width = shifted(size*std::int64_t{0x38}, 0)>>17, height = shifted(size*std::int64_t{0x36}, 0)>>17;
    const bool vertical = e.i32(kFlailVertical)!=0;
    const int x = vertical ? 0 : at, y = vertical ? at : 0;
    hazard_put(e, kFlailBox, {static_cast<std::int16_t>(x-width), static_cast<std::int16_t>(y-height), static_cast<std::int16_t>(x+width),
                              static_cast<std::int16_t>(y+height)});
}

template <class W> inline void flail_update(Ent e, W& w) {
    const Static st = w.st(kSpikeFlail);
    const bool vertical = e.i32(kFlailVertical)!=0;
    e.i32(0x28) = (st.i32(vertical ? kFlailAngleY : kFlailAngleX)+e.u16(kFlailPhase))&0x1ff;
    st.i32(vertical ? kFlailHeardY : kFlailHeardX) = 1;
    st.i32(vertical ? kFlailPlaceY : kFlailPlaceX) = static_cast<std::int32_t>(e.i32(8));
    st.i32((vertical ? kFlailPlaceY : kFlailPlaceX)+4) = static_cast<std::int32_t>(e.i32(0xc));
    flail_box(e, w);
    w.each(kPlayer, false, [&](Ent p) {
        if (p.i32(0x1c4)!=0||w.check(kTouch, p, e, hazard_box(e, kFlailBox))!=1) return;
        // Knocked away from the ball, not from the post.
        const int axis = vertical ? 0xc : 8;
        const std::int32_t place = e.i32(axis);
        e.i32(axis) += flail_offset(e.i32(0x28), flail_length(e), w);
        w.check_hit(p, e);
        e.i32(axis) = place;
    });
}

template <class W> inline void flail_draw(Ent e, W& w) {
    const Static st = w.st(kSpikeFlail);
    const bool vertical = e.i32(kFlailVertical)!=0, front = w.draw_group()==st.u8(kFlailFront), near = e.i32(0x28)<0x100;
    const int links = e.u8(kFlailLength);
    auto at = [&](int off, int length) {
        const std::int32_t out = flail_offset(e.i32(0x28), length, w);
        w.draw_at(e, off, plus(e.i32(8), vertical ? 0 : out), plus(e.i32(0xc), vertical ? out : 0));
    };
    auto link = [&](int i) {
        w.anim(e, kFlailLink, st.u16(kFlailSprites), i%3+2, true, 0);
        at(kFlailLink, (i+1)*16);
    };
    if (near&&front) {
        for (int i = 0; i<links; ++i) link(i);
        at(kFlailBall, flail_length(e));
    } else if (!near&&!front) {
        at(kFlailBall, flail_length(e));
        for (int i = links-1; i>=0; --i) link(i);
    }
    e.i32(0x10) = 0x200;
    e.i32(0x14) = 0x200;
    if (front) return;
    const std::uint8_t side = e.u8(0x56);
    if (e.i32(kFlailFlip)!=0) e.u8(0x56) = vertical ? 1 : 2;
    w.draw(e, kFlailPost);
    e.u8(0x56) = side;
}

template <class W> inline void flail_static_update(W& w) {
    const Static st = w.st(kSpikeFlail);
    w.each(kSpikeFlail, false, [&](Ent e) { w.draw_list(st.u8(kFlailFront), e); });
    if (w.scene_state()==3) return;
    st.i32(kFlailAngleX) = shifted(w.zone().i32(0x14c), 2)&0x1ff;
    st.i32(kFlailAngleY) += w.cos512(st.i32(kFlailAngleY))/136+6;
    st.i32(kFlailAngleY) &= 0x1ff;
    if (st.i16(kFlailRest)>0) st.i16(kFlailRest) -= 1;
    auto heard = [&](int place) {
        w.play_heard(st.u16(kFlailSound), st.i16(place+2), st.i16(place+6));
        st.i16(kFlailRest) = 3;
    };
    if (st.i32(kFlailHeardX)!=0&&st.i16(kFlailRest)==0) {
        const int a = st.i32(kFlailAngleX);
        if ((a>=0x17f&&a<=0x182)||(a>=0x7f&&a<=0x82)) heard(kFlailPlaceX);
        st.i32(kFlailHeardX) = 0;
        st.i32(kFlailHeardY) = 0;
    }
    if (st.i32(kFlailHeardY)!=0&&st.i16(kFlailRest)==0) {
        const int a = st.i32(kFlailAngleY);
        if ((a>=0xff&&a<=0x102)||a<3||a>0x1fe) heard(kFlailPlaceY);
        st.i32(kFlailHeardY) = 0;
    }
}

constexpr int kColType = 0x80, kColCollision = 0x95, kColPlace = 0xa0, kColDrawn = 0xa8, kColTimer = 0xbc, kColBox = 0xc8, kColSprite = 0xd0,
              kColWay = 0xf8, kColOffset = 0x100, kColBands = 0x108, kColThorns = 0x128, kColSpeed = 0x148, kColWave = 0x14c;
constexpr int kColSprites = 4, kColImpact = 6, kColFirst = 8, kColStrikes = 0x10, kColSeen = 0x14, kColHeard = 0x18, kColChannel = 0x20;
constexpr std::uint64_t kColFalling = 0x1755d0, kColFollowing = 0x175670, kColRising = 0x1756d0, kColComing = 0x175720, kColLeaving = 0x1757e0,
                        kColCrossing = 0x175850, kColToAndFro = 0x175930;
constexpr float kColCrossSpeed = 0x1.e1e1e2p7f;   // 65536/272: the way across in so many frames

inline void column_static_load(Static st) {
    std::memset(st.p, 0, 0x28);
    st.i32(4) = -1;
}
template <class W> inline void column_stage_load(W& w) {
    const Static st = w.st(kSpikeColumn);
    st.u16(kColSprites) = w.sprites("SpikeColumn.bin");
    st.u16(kColImpact) = w.sfx("Stage/Impact4.wav");
    st.u64(kColFirst) = 0;
}

template <class W> inline void column_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    const Static st = w.st(kSpikeColumn);
    const int frames = st.u16(kColSprites);
    if (data!=0) e.i32(kColType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(kColPlace) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kColPlace+4) = static_cast<std::int32_t>(e.i32(0xc));
    const int type = e.i32(kColType);
    if (type==1||type==2) {
        e.u8(0x54) = 2;
        e.u8(kColCollision) = 5;
        w.platform_create(e);
        w.anim(e, kColSprite, frames, 1, true, 0);
        hazard_put(e, kColBox, w.hitbox(e, kColSprite));
        w.anim(e, kColBands, frames, 2, true, 0);
        e.i16(kColPlace+6) += w.frame_height(e, kColSprite, frames)/2*4;
        w.anim(e, kColThorns, frames, 3, true, 0);
        if (e.i32(kColWay)==0) e.i16(kColWay+2) = 0x50;
        e.i32(kColTimer) = 0;
        set_state(e, 0x60, type==2 ? kColComing : kColToAndFro);
    } else if (type==0) {
        e.u8(kColCollision) = 6;
        w.platform_create(e);
        w.anim(e, kColSprite, frames, 0, true, 0);
        hazard_put(e, kColBox, w.hitbox(e, kColSprite));
        if (st.u64(kColFirst)==0) {
            st.u64(kColFirst) = e.address();
            set_state(e, 0x60, kColRising);
            e.u8(0x54) = 2;
        } else {
            const Ent first = entity_at(st.u64(kColFirst));
            for (const int axis : {0, 4}) {
                e.i32(kColOffset+axis) = static_cast<std::int32_t>(e.i32(8+axis));
                e.i32(kColOffset+axis) -= first.i32(8+axis);
            }
            set_state(e, 0x60, kColFollowing);
        }
    }
}

/** a crusher on the screen strikes: the sound comes from about their middle. */
template <class W> inline void column_strike(Ent e, W& w) {
    const std::int32_t x = e.i32(kColDrawn), y = e.i32(kColDrawn+4);
    if (!w.place_on_screen(e, x, y)) return;
    const Static st = w.st(kSpikeColumn);
    st.i32(kColSeen) += 1;
    if (st.i32(kColHeard)==0) {
        st.i32(kColHeard) = x;
        st.i32(kColHeard+4) = y;
    } else {
        st.i32(kColHeard) += plus(x, -static_cast<std::int64_t>(st.i32(kColHeard)))/2;
        st.i32(kColHeard+4) += plus(y, -static_cast<std::int64_t>(st.i32(kColHeard+4)))/2;
    }
}

template <class W> inline void column_turn(Ent e, W& w) {
    e.i32(0x28) -= 2;
    if (e.i32(0x28)<0) e.i32(0x28) += 0x200;
    w.process(e, kColBands);
}

/** Its states; false for one that is not its own. */
template <class W> inline bool column_state(Ent e, std::uint64_t callback, W& w) {
    const Static st = w.st(kSpikeColumn);
    switch (callback) {
        case kColRising:
            e.i32(0x1c) = 0;
            e.i16(kColDrawn+6) -= 1;
            if (e.i32(kColDrawn+4)<=e.i32(kColPlace+4)) {
                e.i32(0x1c) = 0x1a000;
                set_state(e, 0x60, kColFalling);
                e.i32(kColDrawn+4) = static_cast<std::int32_t>(e.i32(kColPlace+4));
            }
            return true;
        case kColFalling: {
            e.i32(0x1c) += 0x3800;
            const std::int32_t to = plus(plus(e.i32(kColWay+4), e.i32(kColPlace+4)), shifted(w.frame_height(e, kColSprite, st.u16(kColSprites)), 16));
            if (plus(e.i32(0x1c), e.i32(kColDrawn+4))<to) return true;
            e.i32(kColDrawn+4) = to;
            set_state(e, 0x60, kColRising);
            e.i32(0x1c) = 0;
            st.i32(kColStrikes) = 1;
            if (e.u8(0x5e)!=0) column_strike(e, w);
            return true;
        }
        case kColFollowing: {
            if (st.u64(kColFirst)==0) return true;
            const Ent first = entity_at(st.u64(kColFirst));
            for (const int axis : {0, 4}) {
                e.i32(kColDrawn+axis) = static_cast<std::int32_t>(first.i32(kColDrawn+axis));
                e.i32(kColDrawn+axis) += e.i32(kColOffset+axis);
            }
            if (st.i32(kColStrikes)!=0) column_strike(e, w);
            return true;
        }
        case kColToAndFro: {
            e.i32(kColDrawn+4) = plus(shifted(w.cos256(w.zone().i32(0x14c)), 13), e.i32(kColPlace+4));
            const bool left = e.u8(0x56)!=0;
            const int end = e.i16(kColPlace+2)+(left ? -e.i16(kColWay+2) : +e.i16(kColWay+2));
            e.i16(kColDrawn+2) += left ? -1 : 1;
            if (left ? e.i16(kColDrawn+2)<=end : e.i16(kColDrawn+2)>=end) {
                e.i16(kColDrawn+2) = static_cast<std::int16_t>(end);
                e.u8(0x56) = !left;
            }
            column_turn(e, w);
            return true;
        }
        case kColComing:
            e.i32(kColTimer) += 1;
            if (e.i32(kColTimer)<=0x10) {
                e.i16(kColDrawn+6) -= 4;
            } else if (e.i32(kColTimer)>=0x50) {
                e.i32(kColPlace+4) = static_cast<std::int32_t>(e.i32(0xc));
                e.i32(kColTimer) = 0;
                const int speed = static_cast<int>(static_cast<float>(w.screen(8)-0x30)*kColCrossSpeed);
                e.i32(kColSpeed) = e.u8(0x56)!=0 ? -speed : speed;
                e.i32(kColWave) = 0;
                set_state(e, 0x60, kColCrossing);
            }
            column_turn(e, w);
            return true;
        case kColCrossing: {
            const int wave = w.sin256(e.i32(kColWave));
            e.i32(kColWave) += 4;
            e.i32(kColDrawn+4) = plus(shifted(wave, 11), e.i32(kColPlace+4));
            e.i32(kColDrawn) += e.i32(kColSpeed);
            const bool left = e.u8(0x56)!=0;
            const int end = left ? w.screen(0)+0x30 : w.screen(0)+w.screen(8)-0x30;
            if (left ? e.i16(kColDrawn+2)<=end : e.i16(kColDrawn+2)>=end) {
                e.i16(kColDrawn+2) = static_cast<std::int16_t>(end);
                e.i32(0x18) = 0;
                e.i32(kColTimer) = 0;
                set_state(e, 0x60, kColLeaving);
            }
            column_turn(e, w);
            return true;
        }
        case kColLeaving:
            e.i32(kColTimer) += 1;
            if (e.i32(kColTimer)>=0x40) e.i16(kColDrawn+6) += 2;
            if (e.i32(kColTimer)>=0x80) w.reset(e);
            column_turn(e, w);
            return true;
        default: return false;
    }
}

template <class W> inline void column_update(Ent e, W& w) {
    w.platform_update(e);
    e.i32(kColDrawn) += e.i32(0x18);
    e.i32(kColDrawn+4) += e.i32(0x1c);
}

template <class W> inline void column_draw(Ent e, W& w) {
    const std::int32_t x = e.i32(kColDrawn), y = e.i32(kColDrawn+4);
    if (e.i32(kColType)==0) {
        w.draw_at(e, kColSprite, x, y);
        return;
    }
    const int frames = w.st(kSpikeColumn).u16(kColSprites);
    int angle = e.i32(0x28);
    auto thorns = [&](bool back) {
        for (int row = 0; row<5; ++row, angle -= 0x10)
            for (int i = 0; i<6; ++i, angle += 0x55) {
                const int a = angle%0x200, frame = (((a-2)>>1)/8+0x18)%32;
                if ((frame==0||frame==1||frame==14||frame==15)==back)
                    w.draw_new(frames, 3, frame, plus(x, -static_cast<std::int64_t>(shifted(w.sin512(a)*3, 10))), plus(y, (row*16-29)*0x10000));
            }
    };
    thorns(true);
    w.draw_at(e, kColSprite, x, y);
    angle = e.i32(0x28);
    int frame = e.i32(kColBands+8);
    const int count = w.frame_count(e, kColBands);
    for (int i = 0; i<5; ++i) {
        w.draw_new(frames, e.u16(kColBands+0xc), frame, x, plus(y, (i*16-28)*0x10000));
        if (++frame>count-1) frame -= 4;
    }
    thorns(false);
}

template <class W> inline void column_static_update(W& w) {
    const Static st = w.st(kSpikeColumn);
    if (st.i32(kColStrikes)!=0&&st.i32(kColSeen)!=0)
        st.i32(kColChannel) = w.play_heard(st.u16(kColImpact), st.i16(kColHeard+2), st.i16(kColHeard+6));
    st.i32(kColSeen) = 0;
    st.u64(kColHeard) = 0;
    st.i32(kColStrikes) = 0;
}

constexpr int kWheelSide = 0x56, kWheelTag = 0x68, kWheelUsed = 0x6c, kWheelOn = 0x70, kWheelChanged = 0x74, kWheelSpun = 0x78, kWheelHeld = 0x7c,
              kWheelStand = 0x88, kWheelSprite = 0xa8, kWheelSpin = 0xc8, kWheelFrames = 0xe8, kWheelTurn = 0xec, kWheelBefore = 0xf0, kWheelState = 0xf8;
constexpr int kWheelSprites = 4, kWheelBox = 6, kWheelRumble = 0xe, kWheelBounce = 0x10, kWheelSound = 0x12, kWheelLoop = 0x14, kWheelRest = 0x18,
              kWheelCurve = 0x1c;
constexpr std::uint64_t kWheelStart = 0x168d40, kWheelMain = 0x168d70;
constexpr int kAnimSpindash = 0x14, kAnimDropDash = 0x46;

inline void wheel_static_load(Static st) {
    constexpr std::int32_t curve[32] = {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 6, 6, 7, 8, 9, 10, 11, 12, 14, 15, 17, 19, 22, 26};
    std::memset(st.p, 0, 0x1c);
    st.i32(kWheelSprites) = 0xffff;
    st.u16(kWheelRumble) = 0xffff;
    st.u16(kWheelBounce) = 0xffff;
    st.u16(kWheelSound) = 0xffff;
    std::memcpy(st.at(kWheelCurve), curve, sizeof(curve));
}
template <class W> inline void wheel_stage_load(W& w) {
    const Static st = w.st(kDashWheel);
    st.u16(kWheelSprites) = w.sprites("Wheel.bin");
    const Box box = w.frames_box(st.u16(kWheelSprites), 0);
    std::memcpy(st.at(kWheelBox), &box, sizeof(box));
    st.u16(kWheelBounce) = w.sfx("Stage/Bumper3.wav");
    st.u16(kWheelRumble) = w.sfx("Stage/Rumble.wav");
    st.u16(kWheelSound) = w.sfx("3K_MGZ/WheelSpin.wav");
    if (w.has(kSoundboard)) s3k_soundboard::add(w.st(kSoundboard), s3k_platform_control::kRumbleCheck, s3k_platform_control::kRumbleUpdate, w);
    st.i32(kWheelLoop) = 0x352b;
}
template <class W> inline void wheel_create(Ent e, W& w) {
    if (w.in_editor()) return;
    const int frames = w.st(kDashWheel).u16(kWheelSprites);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 3;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    w.anim(e, kWheelStand, frames, 0, true, 0);
    w.anim(e, kWheelSpin, frames, 1, true, 0);
    w.anim(e, kWheelSprite, frames, 2, true, 0);
    e.u8(0x57) = w.zone().u8(0x25e);
    set_state(e, kWheelState, kWheelStart);
}

/** A spinning player starts it; the first moment switches what it drives. */
inline void wheel_spin(Ent e, Ent p) {
    if (e.i32(kWheelHeld)==0) {
        e.i32(kWheelOn) = e.i32(kWheelOn)^1;
        e.i32(kWheelChanged) = 1;
    }
    e.i32(kWheelHeld) = 1;
    e.i32(kWheelUsed) = 1;
    e.i32(kWheelSpun) = 1;
    e.u8(kWheelTurn) = p.u8(0x56)!=0 ? 0x20 : 0xe0;
    e.i32(kWheelFrames) = 0x3c;
}

template <class W> inline void wheel_main(Ent e, W& w) {
    const Static st = w.st(kDashWheel);
    auto curve = [&](int i) { return static_cast<std::int32_t>(st.i32(kWheelCurve+4*i)); };
    const Box own{st.i16(kWheelBox), st.i16(kWheelBox+2), st.i16(kWheelBox+4), st.i16(kWheelBox+6)};
    Box surface = own;   // it gets narrower with every player at the rim
    e.i32(kWheelUsed) = 0;
    e.i32(kWheelChanged) = 0;
    w.each(kPlayer, false, [&](Ent p) {
        const bool right = e.u8(kWheelSide)==1;
        bool behind = right ? p.i32(8)>e.i32(8) : p.i32(8)<e.i32(8);
        const Box around{static_cast<std::int16_t>(own.left-1), own.top, static_cast<std::int16_t>(own.right+1), own.bottom};
        if (w.check(kTouch, p, e, around)==1&&!behind&&p.i32(0x50)!=0) {
            if (p.i16(0x144)==kAnimSpindash) wheel_spin(e, p);
            if (p.u64(0xf0)==kPlayerRolling) {   // who rolls against its side stands up
                set_state(p, 0xf0, kPlayerGround);
                w.update_player(p);
                w.check(kSolid, p, e, around);
                behind = true;
                p.i16(0xa) += e.u8(kWheelSide)==1 ? 1 : -1;
            }
        }
        std::int32_t d = plus(e.i32(8), -static_cast<std::int64_t>(p.i32(8)));
        if (d<0) d = plus(p.i32(8), -static_cast<std::int64_t>(e.i32(8)));
        d >>= 16;
        if (d>=32) d = 31;
        surface.top = static_cast<std::int16_t>(curve(d)-0x24);
        surface.bottom = static_cast<std::int16_t>(-4-surface.top);
        if (d>=31) {
            surface.right = static_cast<std::int16_t>(surface.right-1);
            surface.left = static_cast<std::int16_t>(surface.left+1);
        }
        if (w.check(kSolid, p, e, surface)!=1||behind) return;
        p.i32(0xc) += 0x40000;
        const int speed = p.i16(0x1a)<0 ? -p.i16(0x1a) : p.i16(0x1a);
        if (speed+d<=31) p.i32(0xc) += (curve(speed+d)-curve(d))*0x10000;
        auto spins = [&] { return p.u16(0x144)==kAnimSpindash||p.u16(0x144)==kAnimDropDash; };
        if (!spins()&&(e.i32(kWheelFrames)<1||e.i32(kWheelFrames)>0x2b)) return;
        w.play(st.u16(kWheelBounce));
        if (spins()) {
            wheel_spin(e, p);
            w.anim(p, 0x138, p.u16(0x190), p.u16(0x144), true, 0);
            if (p.u64(0xf0)!=kPlayerDropDash) set_state(p, 0x110, kPlayerGround);
        }
        const int angle = w.atan2(plus(p.i32(8), -static_cast<std::int64_t>(e.i32(8))), plus(p.i32(0xc), -static_cast<std::int64_t>(e.i32(0xc))));
        p.i32(0x18) = w.cos256(angle)*0x700;
        p.i32(0x1c) = w.sin256(angle)*0x700;
        p.i32(0x2c0) = 0;
        p.i32(0x50) = 0;
    });
    const int frames = st.u16(kWheelSprites);
    if (e.i32(kWheelBefore)<=-4&&e.i32(kWheelFrames)==0x3c) w.play(st.u16(kWheelSound));
    if (e.i32(kWheelUsed)==0) e.i32(kWheelHeld) = 0;
    if (e.i32(kWheelFrames)==1) {   // it comes to rest at a quarter
        w.anim(e, kWheelSpin, frames, 1, true, 0);
        const std::int32_t turned = plus(e.i32(0x30), e.u8(kWheelSide)!=0 ? -0xc0 : 0x40);
        const int eighth = turned/64%8, n = eighth<0 ? -eighth : eighth;
        w.anim(e, kWheelSprite, frames, 2, true, n&1);
        e.i32(0x30) = n/2*0x80;
    }
    e.i32(kWheelFrames) -= 1;
    if (e.i32(kWheelFrames)>0) {
        e.i32(0x30) = (e.i32(0x30)+e.u8(kWheelTurn))&0xff;
        w.process(e, kWheelSpin);
    } else {
        w.anim(e, kWheelSpin, frames, 1, true, 0);
    }
    e.i32(kWheelBefore) = static_cast<std::int32_t>(e.i32(kWheelFrames));
}

template <class W> inline void wheel_update(Ent e, W& w) {
    const std::uint64_t callback = next_state(e, kWheelState);
    if (callback==kWheelStart) {
        e.u8(0x54) = 2;
        e.u8(0x5d) = 1;
        set_state(e, kWheelState, kWheelMain);
    } else if (callback==kWheelMain) {
        wheel_main(e, w);
    }
    if (e.u8(0x54)!=2||w.on_screen(e)) return;
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    e.u64(kWheelSpun) = 0;
    e.u64(kWheelUsed) = 0;
    set_state(e, kWheelState, kWheelStart);
}
template <class W> inline void wheel_draw(Ent e, W& w) {
    for (const int off : {kWheelStand, kWheelSprite, kWheelSpin}) w.draw(e, off);
}
template <class W> inline void wheel_static_update(W& w) {
    const Static st = w.st(kDashWheel);
    if (st.i16(kWheelRest)>0) st.i16(kWheelRest) -= 1;
}

constexpr int kSandState = 0x60, kSandType = 0x70, kSandSize = 0x74, kSandBox = 0x78, kSandHolds = 0x80;
constexpr std::uint64_t kSandSink = 0x1b3b10;

template <class W> inline void sand_create(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25f);
    e.u8(kSandHolds) = 0;
    e.u8(0x76) = 0;
    if (e.i32(kSandType)!=4) return;
    const int half = e.u16(kSandSize)*8;
    hazard_put(e, kSandBox, {static_cast<std::int16_t>(-half), -0x20, static_cast<std::int16_t>(half), 0x20});
    set_state(e, kSandState, kSandSink);
}

template <class W> inline void sand_sink(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const int bit = 1<<(w.slot(p)&7);
        const Box body = w.hitbox(p, 0x138), own = hazard_box(e, kSandBox);
        const Box box{static_cast<std::int16_t>(own.left-body.left), own.top, static_cast<std::int16_t>(own.right-body.right),
                      static_cast<std::int16_t>(own.bottom+body.top-body.bottom)};
        const bool held = (e.u8(kSandHolds)&bit)!=0;
        if (!held) {
            const bool fast = p.i16(0x1e)>1;
            if (!fast&&p.i32(0x1c)<=0) return;
            if (w.check(fast ? kSolid : kTouch, p, e, box)==0) return;
            e.u8(kSandHolds) |= bit;
            p.i32(0x50) = 1;
            p.i32(0x1c) = 0;
            p.i16(0xe) += 1;
            set_state(p, 0xf0, kPlayerGround);
        } else if (w.check(kTouch, p, e, box)!=0&&p.i32(0x1c)>=0) {
            p.i16(0xe) += 1;
            p.i32(0x1c) = 0;
            p.i32(0x50) = 1;
        } else {
            e.u8(kSandHolds) &= ~bit;
        }
    });
}
template <class W> inline void sand_update(Ent e, W& w) {
    e.u8(0x5d) = w.debug();
    if (next_state(e, kSandState)==kSandSink) sand_sink(e, w);
}

}  // namespace s3k_mgz
