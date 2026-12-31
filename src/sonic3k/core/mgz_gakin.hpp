// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "debris_fragments.hpp"
#include "flame_mobile.hpp"
#include "hcz_transition.hpp"
#include "mgz_hazards.hpp"

namespace s3k_gakin {

using namespace s3k_raw;

constexpr int kType = 0x60, kTag = 0x68, kState = 0x88, kSprite = 0x98, kStart = 0xb8, kSide = 0x56;

inline void switch_on(Ent e) {
    e.i32(0x70) = e.i32(0x70)^1;
    for (int off : {0x74, 0x7c, 0x6c, 0x78}) e.i32(off) = 1;
}
inline Box box_of(Static st, int off) { return {st.i16(off), st.i16(off+2), st.i16(off+4), st.i16(off+6)}; }
inline void put_box(Static st, int off, Box b) { std::memcpy(st.at(off), &b, sizeof(b)); }
inline int px(Ent e, int off) { return e.i16(off+2); }

// ------------------------------------------------------------------------------------------------------------- the Relief

constexpr int kHits = 0x84, kFlash = 0xc0, kFirstHits = 0xc2, kNotSeen = 0xc4;
constexpr int kReliefSprites = 4, kReliefSpit = 6, kReliefHit = 8, kWallBox = 0xa, kFaceBox = 0x12, kArrowBox = 0x1a;
constexpr std::uint64_t kFaceInit = 0x171ea0, kFaceIdle = 0x171cd0, kArrowMove = 0x171cc0, kArrowFall = 0x171ca0;
constexpr std::uint64_t kPlayerClimb = 0x1e6c50, kPlayerGlideDrop = 0x1e8fc0;
constexpr int kAmy = 0x10, kPlayerCharacter = 0x1a8, kPlayerAnimation = 0x144, kPlayerHammered = 0x368, kPlayerHammerSfx = 0x125e;

inline void relief_static_load(Static st) {
    std::memset(st.p, 0, 0x22);
    st.i32(kReliefSprites) = -1;
    st.u16(kReliefHit) = 0xffff;
}
template <class W> inline void relief_stage_load(W& w) {
    const Static st = w.st(kRelief);
    const std::uint16_t sprites = w.sprites("Relief.bin");
    st.u16(kReliefSprites) = sprites;
    st.u16(kReliefSpit) = w.sfx("Stage/Push.wav");
    st.u16(kReliefHit) = w.sfx("Stage/BossHit.wav");
    put_box(st, kWallBox, w.frames_box(sprites, 0));
    put_box(st, kFaceBox, w.frames_box(sprites, 2));
    put_box(st, kArrowBox, w.frames_box(sprites, 4));
}
template <class W> inline void relief_create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    const int sprites = w.st(kRelief).u16(kReliefSprites);
    if (data!=0) e.i32(kType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x400000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.u8(0x5b) = 1;
    e.i16(kFlash) = 0;
    if (e.u8(kHits)==0) e.u8(kHits) = 3;
    e.u8(kFirstHits) = static_cast<std::uint8_t>(e.u8(kHits));
    e.i32(kStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    switch (e.i32(kType)) {
        case 0:
            e.i32(0x20) = 0x80000;
            w.create(kRelief, 1, e.i32(8), e.i32(0xc)).u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide));
            set_state(e, kState, kFaceInit);
            break;
        case 1:
            e.i32(0x20) = 0x80000;
            w.anim(e, kSprite, sprites, 1, true, 0);
            e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
            set_state(e, kState, 0);
            break;
        case 2:
            e.i32(0x20) = 0x100000;
            e.i32(0x24) = 0x80000;
            e.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
            e.u8(0x54) = 2;
            w.anim(e, kSprite, sprites, 4, true, 0);
            set_state(e, kState, kArrowMove);
            break;
        default: break;
    }
    e.i32(kNotSeen) = 1;
}
template <class W> inline void relief_draw(Ent e, W& w) {
    if (e.i32(kType)!=0) {
        w.draw(e, kSprite);
        return;
    }
    const int sprites = w.st(kRelief).u16(kReliefSprites), flash = e.i16(kFlash);
    w.draw_new(sprites, 0, 0, e.i32(8), e.i32(0xc));
    if (e.u64(kState)==0) return;
    w.draw(e, kSprite);
    if (flash%2==1&&flash>0x32) w.draw_new(sprites, 3, 0, e.i32(8), e.i32(0xc));
}

/** the player next to it sideways, or the first. */
template <class W> inline Ent nearest_sideways(Ent e, W& w) {
    Ent found = w.entity(0);
    std::int32_t least = 0x7fffffff;
    w.each(kPlayer, false, [&](Ent p) {
        const auto by = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(p.i32(8)))-static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(8))));
        const std::int32_t far = by<0 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(by)) : by;
        if (far>=least) return;
        least = far;
        found = p;
    });
    return found;
}
template <class W> inline void face_idle(Ent e, W& w) {
    if (e.i16(kFlash)>0) e.i16(kFlash) -= 1;
    const Ent p = nearest_sideways(e, w);
    const auto line = [e](int by) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(8)))+static_cast<std::uint32_t>(by)); };
    const bool before = e.u8(kSide)==0 ? p.i32(8)<line(0x100000) : p.i32(8)>line(-0x100000);
    if (px(p, 0xc)<=px(e, 0xc)+0x30) e.i32(kNotSeen) = 0;
    if (e.i32(kNotSeen)!=0||!before) {
        if (e.i32(kSprite+8)!=0) w.process(e, kSprite);
        return;
    }
    const int dx = px(p, 8)-px(e, 8);
    if ((dx<0 ? -dx : dx)>0xc0&&e.i32(kSprite+8)==0) return;
    w.process(e, kSprite);
    if (w.frame_char(e, kSprite, e.i32(kSprite+8))!=0x31) return;
    const Ent arrow = w.create(kRelief, 2, e.i32(8), e.i32(0xc));
    const bool left = e.u8(kSide)==0;
    arrow.i16(0x1a) = -4;
    arrow.i16(0xe) += 0x20;
    arrow.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide));
    arrow.i16(0xa) += left ? 0xe : -0xe;
    if (!left) arrow.i32(0x18) = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(static_cast<std::int32_t>(arrow.i32(0x18))));
    w.play(w.st(kRelief).u16(kReliefSpit));
}
template <class W> inline void face_hit(Ent e, W& w) {
    e.i8(kHits) -= 1;
    if (e.i8(kHits)>0) {
        e.i16(kFlash) = 0x3c;
        w.play(w.st(kRelief).u16(kReliefHit));
        e.i32(kNotSeen) = 0;
        return;
    }
    switch_on(e);
    set_state(e, kState, 0);
    w.create(kExplosion, 1, e.i32(8), e.i32(0xc)).u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f));
    w.play(w.st(kExplosion).u16(0x10));
}
template <class W> inline void relief_players(Ent e, W& w) {
    const Static st = w.st(kRelief);
    if (e.i32(kType)==0) {
        w.each(kPlayer, false, [&](Ent p) {
            if (e.i8(kHits)>0) {
                if (w.check(kBadnikTouch, p, e, box_of(st, kFaceBox))!=0&&e.i16(kFlash)==0&&w.boss_hit(p, e)) face_hit(e, w);
            } else {
                w.each(kPlatformClass, false, [&](Ent on) {
                    if (on.i32(0xb8)!=0&&(on.u8(0xc4)>>w.slot(p) & 1)!=0) p.i32(8) -= on.i32(0xb0);
                });
            }
            w.keep(p);
            if (w.check(kTouch, p, e, box_of(st, kWallBox))==0) return;
            const int side = w.check(kSolid, p, e, box_of(st, kWallBox));
            if (side!=2&&side!=3) w.put_back(p);
            if (side==0||p.u64(0xf0)!=kPlayerClimb) return;
            w.anim(p, 0x138, p.u16(0x190), 0x48, false, 2);
            set_state(p, 0xf0, kPlayerGlideDrop);
        });
    } else if (e.i32(kType)==2) {
        w.each(kPlayer, false, [&](Ent p) {
            if (w.check(kTouch, p, e, box_of(st, kArrowBox))!=1) return;
            const int animation = p.u16(kPlayerAnimation);
            const bool wards = p.i32(kPlayerCharacter)==kAmy&&(animation==4||animation==0xf||animation==0x14||animation==0x46);
            if (!wards) {
                w.check_hit(p, e);
                return;
            }
            if (p.i32(kPlayerHammered)==0) {
                w.play(w.player_sfx(kPlayerHammerSfx));
                p.i32(kPlayerHammered) = 0x1e;
            }
            const auto less = [](std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b)); };
            const int angle = w.atan2(less(p.i32(8), e.i32(8)), less(p.i32(0xc), e.i32(0xc)));
            e.i32(0x18) = w.cos256(angle)*-0x400;
            e.i32(0x1c) = w.sin256(angle)*-0x600;
            e.i32(0x4c) = 0;
            set_state(e, kState, kArrowFall);
        });
    }
}
template <class W> inline void relief_update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kFaceInit:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            w.anim(e, kSprite, w.st(kRelief).u16(kReliefSprites), 2, true, 0);
            set_state(e, kState, kFaceIdle);
            break;
        case kFaceIdle: face_idle(e, w); break;
        case kArrowFall:
            e.u8(0x5d) = e.u8(0x5d)==0;
            e.i32(0x1c) += 0x3800;
            break;
        default: break;
    }
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    relief_players(e, w);
    if (e.u8(0x54)!=2) return;
    if (e.i32(kType)==0) {
        if (w.on_screen(e)||w.start_on_screen(e, kStart)) return;
        e.i32(8) = static_cast<std::int32_t>(e.i32(kStart));
        e.i32(0xc) = static_cast<std::int32_t>(e.i32(kStart+4));
        e.u8(0x54) = 4;
        const bool whole = e.i8(kHits)>0;
        if (whole) e.u8(kHits) = static_cast<std::uint8_t>(e.u8(kFirstHits));
        e.u8(0x5d) = !whole;
        set_state(e, kState, whole ? kFaceInit : 0);
    } else if (e.i32(kType)==2&&!w.on_screen(e)) {
        w.reset(e);
    }
}

// -------------------------------------------------------------------------------------------------------------- the Gakin

constexpr int kHealth = 0xc0, kBlink = 0xc2, kTimer = 0xc4, kWoken = 0xc8, kAccel = 0xcc, kSpeed = 0xd0, kMost = 0xd4, kDown = 0xd8;
constexpr int kSprites = 4, kSfxHit = 6, kSfxRumble = 8, kSfxRumbleEnd = 0xa, kSfxBreak = 0xc, kLoopEnd = 0x10, kChannel = 0x14, kHeard = 0x18,
              kHitBox = 0x1a, kDrillBox = 0x22, kBodyBox = 0x2a, kPlaces = 0x34, kFall = 0x54;
constexpr std::uint64_t kInit = 0x1702d0, kIdle = 0x170200, kDrillStart = 0x16ff50, kRise = 0x1703f0, kDrillUp = 0x16fff0, kInCeiling = 0x170600,
                        kDrillDown = 0x16fd60, kOutOfCeiling = 0x170330, kAboveGround = 0x1704d0, kBeforeRestart = 0x170580, kDestroy = 0x16fad0;
constexpr std::uint64_t kActEnd = 0x172120;
constexpr int kSounds = 0x7f;   // as the tag: the rumble's end is to come
constexpr float kMusicSpeed = 0.0175f;

inline void static_load(Static st) {
    std::memset(st.p, 0, 0x5c);
    st.i32(kSprites) = -1;
    st.i32(kSfxRumble) = -1;
    st.u16(kSfxBreak) = 0xffff;
    int at = kPlaces;   // of 320 px; the last one is never taken
    for (int x : {0x30, 0x48, 0x60, 0x78, 0xc8, 0xe0, 0xf8, 0x11}) {
        st.i32(at) = x;
        at += 4;
    }
    st.i32(kFall) = 0x30;
    st.i32(kFall+4) = 0x18;
}
template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kGakin);
    st.u16(kSprites) = w.sprites("Gakin.bin");
    st.u16(kSfxHit) = w.sfx("Stage/BossHit.wav");
    st.u16(kSfxRumble) = w.sfx("Stage/RumbleShort.wav");
    st.u16(kSfxRumbleEnd) = w.sfx("Stage/RumbleEnd.wav");
    st.u16(kSfxBreak) = w.sfx("Stage/LedgeBreak3.wav");
    st.i32(kLoopEnd) = 0x16e4;
    w.stop(st.u16(kSfxRumble));
    int off = kHitBox;
    for (int id = 0; id<3; ++id, off += 8) put_box(st, off, w.frames_box(st.u16(kSprites), 0, id));
    st.u8(2) = 1;
    w.badnik_class(kGakin, 0, 0, 1);
}
/** the rumble runs out once nobody has kept it up for two frames. */
template <class W> inline void static_update(W& w) {
    const Static st = w.st(kGakin);
    if (st.i16(kHeard)<=0) return;
    st.i16(kHeard) -= 1;
    if (st.i16(kHeard)==0&&w.sfx_playing(st.u16(kSfxRumble))) w.play(st.u16(kSfxRumble));
}
template <class W> inline void create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    if (data!=0) e.i32(kType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    e.u8(0x5b) = 1;
    e.i32(kStart) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kStart+4) = static_cast<std::int32_t>(e.i32(0xc));
    e.i16(kHealth) = 6;
    e.i32(kWoken) = 0;
    set_state(e, kState, kInit);
    w.anim(e, kSprite, w.st(kGakin).u16(kSprites), 0, true, 0);
}
template <class W> inline void draw(Ent e, W& w) {
    const bool blinks = (e.u8(kBlink) & 1)!=0;
    const auto colours = [&w](int bank) {
        for (int i = 0x90; i<0xa0; ++i) w.palette(0, i, w.palette_entry(bank, i));
    };
    if (blinks) colours(2);
    w.draw(e, kSprite);
    if (blinks) colours(1);
}

inline void hover_start(Ent e) {
    e.i32(kSpeed) = 0xc000;
    e.i32(kMost) = 0xc000;
    e.i32(kAccel) = 0x1000;
    e.i32(kDown) = 1;
}
inline void hover(Ent e) {
    const int sign = e.i32(kDown)!=0 ? 1 : -1;
    const std::int64_t step = static_cast<std::int64_t>(sign)*e.i32(kAccel);
    e.i32(kSpeed) += step;
    const bool turns = sign>0 ? e.i32(kSpeed)>=e.i32(kMost) : e.i32(kSpeed)<=static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(kMost))));
    if (turns) {
        e.i32(kDown) = sign<0;
        e.i32(kSpeed) -= step;
    }
    e.i32(0x1c) = static_cast<std::int32_t>(e.i32(kSpeed));
}
/** the rumble gives way to its end shortly before it is over. */
template <class W> inline void rumble_end(Ent e, W& w) {
    if (e.u8(kTag)!=kSounds) return;
    const Static st = w.st(kGakin);
    const std::uint32_t at = w.channel_pos(st.i32(kChannel)), end = st.u32(kLoopEnd);
    if (at>end+1||at<end-0x401) return;
    w.stop(st.u16(kSfxRumble));
    w.play(st.u16(kSfxRumbleEnd));
    e.u8(kTag) += 1;
}
/** every seventh frame a stone falls from above the screen. */
template <class W> inline void rubble(Ent e, W& w) {
    if (w.zone().i32(0x14c)%7!=0) return;
    const int ground = w.ground_layer();
    const auto word = [](int v) { return static_cast<std::int16_t>(v); };
    std::int16_t x = word(w.layer_width(ground)*16+w.screen(8)), y = word(w.layer_height(ground)*16+w.screen(0xc));
    int screen = 0;
    w.each(kPlayer, false, [&](Ent p) {
        if (p.u64(0x130)!=0) {
            const std::int32_t sx = w.screen_place(screen, 0), sy = w.screen_place(screen, 1);
            if (sy<y) y = word(sy);
            if (sx<x) x = word(sx);
        }
        ++screen;
    });
    y = word(y-0x20);
    x = word(x+w.rand(0, 0x200)-0x40);
    const Ent d = w.create(kDebris, 2, x*0x10000, y*0x10000);
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)+1);
    d.i32(s3k_fragments::kGravity) = 0x3800;
    int animation = w.rand(0, 3);
    if (e.i32(kType)==1&&animation==0&&w.rand(0, 2)==0) {
        animation = 4;
        d.i32(s3k_fragments::kHurts) = 1;
    }
    w.anim(d, s3k_fragments::kSprite, w.st(kDebris).u16(s3k_fragments::kSpritesFile), animation, true, 0);
}
template <class W> inline void rumbles(Ent e, W& w) {
    if (e.i16(kTimer)%6==0) w.shake(0, 0, 2, 1, 1);
    w.st(kGakin).i16(kHeard) = 2;
    rubble(e, w);
}
/** The rumble once, its channel kept for its end. */
template <class W> inline void rumble_once(W& w) {
    const Static st = w.st(kGakin);
    st.i32(kChannel) = w.play_channel(st.u16(kSfxRumble));
    st.i16(kHeard) = 2;
}
template <class W> inline void rumble_loop(W& w) {
    const Static st = w.st(kGakin);
    w.play_loop(st.u16(kSfxRumble), 1);
    st.i16(kHeard) = 2;
}
template <class W> inline bool knuckles(W& w) { return static_cast<std::uint8_t>(w.scene(kScenePlayers))==4; }
inline int drill_time(Ent e) { return e.i32(kType)==0 ? 0xbf : 0x7f; }

template <class W> inline void idle(Ent e, W& w) {
    if (e.i32(kWoken)==0) {
        const int dx = px(w.entity(0), 8)-px(e, 8);
        const bool wakes = e.i32(kType)==0 ? (dx<0 ? -dx : dx)<=0x60 : w.screen(0)+w.screen(8)>=w.zone().i32(0x160);
        if (wakes) {
            e.i32(kWoken) = 1;
            set_state(e, kState, kDrillStart);
        }
    }
    hover(e);
}
template <class W> inline void drill_start(Ent e, W& w) {
    const int last = w.frame_count(e, kSprite)-1, frame = e.i32(kSprite+8);
    w.process(e, kSprite);
    if (frame!=last||e.i32(kSprite+8)!=w.loop_index(e, kSprite)) {
        hover(e);
        return;
    }
    e.i32(0x1c) = -0x10000;
    set_state(e, kState, kRise);
}
template <class W> inline void rise(Ent e, W& w) {
    const Static st = w.st(kGakin);
    if (w.tile_collision(e, w.zone().u8(0x240), 2, 0, 0, st.i16(kDrillBox+2)*0x10000, false)) {
        e.i32(0x1c) = -0x20000;
        e.i16(kTimer) = 0;
        set_state(e, kState, kDrillUp);
        rumble_loop(w);
    }
    w.process(e, kSprite);
}
template <class W> inline void drill_up(Ent e, W& w) {
    const int type = e.i32(kType);
    if ((w.zone().u8(0x14c) & 1)==0) e.i16(0xe) += 3;
    w.process(e, kSprite);
    e.i16(kTimer) += 1;
    if (e.i16(kTimer)>=drill_time(e)) {
        if (type==0) switch_on(e);
        if (e.u8(kTag)==kSounds) rumble_once(w);
        e.i32(0x1c) = 0;
        e.i16(kTimer) = 0;
        e.u8(kSide) = 2;
        if (type!=0) {   // somewhere else, right above the screen's top
            e.i16(0xa) = static_cast<std::int16_t>(w.screen(0));
            const int place = w.rand(0, 7);
            const float unit = static_cast<float>(static_cast<std::int32_t>(w.screen(8)))*204.8f;
            e.i32(8) += static_cast<std::int32_t>(unit*static_cast<float>(static_cast<std::int32_t>(w.st(kGakin).i32(kPlaces+4*place))));
            const int height = w.frame_height(e, kSprite, w.st(kGakin).u16(kSprites));
            e.i16(0xe) += height/4-height/2-height;
        }
        set_state(e, kState, kInCeiling);
    }
    rumbles(e, w);
}
template <class W> inline void in_ceiling(Ent e, W& w) {
    rumble_end(e, w);
    if (e.i32(kType)==0) {
        if (e.u8(kTag)==kSounds||e.u8(kTag)==kSounds+1||!w.has(kDashWheel)||w.st(kDashWheel).u16(0x18)==1) {
            w.reset(e);
            return;
        }
        rubble(e, w);
    } else {
        e.i16(kTimer) += 1;
        if (e.i16(kTimer)>=0x3f) {
            e.i16(kTimer) = 0;
            e.i32(0x1c) = 0x20000;
            e.u8(kTag) = kSounds;
            set_state(e, kState, kDrillDown);
            rumble_loop(w);
            if (knuckles(w)) {   // a column rises on the other side
                const int left = w.screen(0), width = w.screen(8);
                const bool right = px(e, 8)<=width/2+left;
                const Ent column = w.create(kSpikeColumn, 2, (right ? left-0x30+width : left+0x30)*0x10000, (w.screen(4)+w.screen(0xc))*0x10000);
                column.i16(s3k_mgz::kColDrawn+6) += w.frame_height(column, s3k_mgz::kColSprite, w.st(kSpikeColumn).u16(s3k_mgz::kColSprites));
                column.u8(kSide) = right;
            }
        }
    }
    w.process(e, kSprite);
}
template <class W> inline void drill_down(Ent e, W& w) {
    const Static st = w.st(kGakin);
    if ((w.zone().u8(0x14c) & 1)==0) e.i16(0xe) -= 3;
    e.i16(kTimer) += 1;
    if (e.i16(kTimer)>=drill_time(e)) {
        e.i32(0x1c) = 0x40000;
        e.i16(kTimer) = 0;
        e.u8(kTag) = kSounds;
        set_state(e, kState, kOutOfCeiling);
        rumble_once(w);
        w.play(st.u16(kSfxBreak));
        const int height = w.frame_height(e, kSprite, st.u16(kSprites));
        const auto y = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(e.i32(0xc)))+(static_cast<std::uint32_t>(height-height/3) << 16));
        const Ent d = s3k_fragments::burst(w.st(kDebris).address(s3k_fragments::kTable), 10, e.i32(8), y, 0x3800, 1, 2, 0, 0, w);
        d.i32(s3k_fragments::kDelay) = 0;
        d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
    }
    w.process(e, kSprite);
    rumbles(e, w);
}
template <class W> inline void out_of_ceiling(Ent e, W& w) {
    rumble_end(e, w);
    e.i16(kTimer) += 1;
    if (e.i16(kTimer)>=w.st(kGakin).i32(kFall+(knuckles(w) ? 4 : 0))) {
        e.i32(0x18) = 0;
        e.i32(0x1c) = -0x10000;
        e.i16(kTimer) = knuckles(w) ? 0x3f : 0;
        e.u8(kTag) = kSounds;
        set_state(e, kState, kAboveGround);
    }
    w.process(e, kSprite);
}
template <class W> inline void above_ground(Ent e, W& w) {
    e.i16(kTimer) += 1;
    if (e.i16(kTimer)>=0x3f) {
        e.i16(kTimer) = 0;
        set_state(e, kState, kBeforeRestart);
        hover_start(e);
        if (knuckles(w)) hover(e);
        else e.u64(0x18) = 0;
    }
    w.process(e, kSprite);
}
template <class W> inline void before_restart(Ent e, W& w) {
    e.i16(kTimer) += 1;
    w.process(e, kSprite);
    if (e.i16(kTimer)>=0x3f) e.u8(kSide) = 0;
    if (e.i16(kTimer)<0x5e) {
        hover(e);
        return;
    }
    e.i32(0x1c) = -0x10000;
    set_state(e, kState, kRise);
}
template <class W> inline void destroy(Ent e, W& w) {
    const int sprites = w.st(kGakin).u16(kSprites);
    const bool alone = w.scene(kSceneMode34f8)==0;   // no row of bosses
    e.u64(0x18) = 0;
    e.i16(kTimer) += 1;
    if (e.i16(kTimer)==0x40) {
        w.anim(e, kSprite, sprites, 1, true, 0);
        for (int i = w.frame_count(e, kSprite)-1; i>=0; --i) {
            const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
            w.anim(d, s3k_fragments::kSprite, sprites, 1, true, i);
            d.i32(s3k_fragments::kGravity) = 0x3800;
            d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
            d.i32(0x20) = 0x400000;
            d.i32(0x24) = 0x400000;
            d.u64(s3k_fragments::kBlink) = 1;
            d.u8(kSide) = static_cast<std::uint8_t>(e.u8(kSide));
            const Static speeds = w.st(kDebris);
            const int at = s3k_fragments::kSpeeds+8*(i+1);
            d.i32(0x18) = (d.u8(kSide) & 1)!=0 ? -speeds.i32(at) : static_cast<std::int32_t>(speeds.i32(at));
            d.i32(0x1c) = static_cast<std::int32_t>(speeds.i32(at+4));
            if (w.frame_char(d, s3k_fragments::kSprite, d.i32(s3k_fragments::kSprite+8))==0x31) d.u8(kSide) = e.u8(kSide)==0;
        }
        e.u8(0x5d) = 0;
        if (alone) {
            w.music_transition(0, kMusicSpeed);
        } else {
            w.layer_group(w.layer_called("BG Act 1"), 0x10);
            w.each(kBoundsMarker, true, [&](Ent m) {
                if (m.i32(0x1a0)==0&&m.i32(0xa8)!=0) w.release_lock(m, 1);
            });
        }
    }
    if (e.i16(kTimer)<0xb8) return;
    if (alone) {
        w.signpost_drop(e.i32(8));
        if (w.first_act()) {
            const auto zone = w.zone();
            zone.i32(0x18) = 1;
            set_state(zone, 8, kActEnd);
        }
    }
    w.reset(e);
}
template <class W> inline void act_end(W& w) {
    std::int32_t x = 0x2e000000, y = 0x5000000;
    s3k_transition::end_place(x, y, w);
    w.store_act(x, y);
    w.load_scene();
}

template <class W> inline void beaten(Ent e, W& w) {
    e.i32(kBlink) = 0;
    s3k_flame_mobile::explosion_spawner(Ent{}, e.i32(8), e.i32(0xc), e.u8(0x57)+1, 0x20, 0x20, 0x60, 3, 2, w);
    set_state(e, kState, kDestroy);
    if (w.scene(kSceneMode34f8)==0) w.stop_clock();
    else w.scene(kSceneBossRush) = static_cast<std::int32_t>((static_cast<std::uint32_t>(static_cast<std::int32_t>(w.scene(kSceneBossRush))) & ~0xff00u) | 0x500u);
    w.give_score(w.entity(0), 1000);
}
template <class W> inline void hit_players(Ent e, W& w) {
    const Static st = w.st(kGakin);
    const int type = e.i32(kType);
    if (type!=0&&e.i16(kHealth)<=0) return;
    if (e.i16(kBlink)>0) e.i16(kBlink) -= 1;
    if (type==1&&e.i32(kWoken)==0) return;
    w.each(kPlayer, false, [&](Ent p) {
        if (e.i16(kBlink)>0) return;
        if (w.check(kBadnikTouch, p, e, box_of(st, kHitBox))!=0) {
            if (!w.boss_hit(p, e)) return;
            e.i16(kBlink) = 0x20;
            if (type!=0) e.i16(kHealth) -= 1;
            if (w.scene(kSceneOneHit)!=0) e.i16(kHealth) = 0;
            if (type!=0&&e.i16(kHealth)<=0) beaten(e, w);
            else w.play(st.u16(kSfxHit));
        } else if (w.check(kTouch, p, e, box_of(st, kDrillBox))!=0||w.check(kTouch, p, e, box_of(st, kBodyBox))!=0) {
            w.check_hit(p, e);
        }
    });
}
template <class W> inline void update(Ent e, W& w) {
    switch (next_state(e, kState)) {
        case kInit:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            hover_start(e);
            set_state(e, kState, kIdle);
            break;
        case kIdle: idle(e, w); break;
        case kDrillStart: drill_start(e, w); break;
        case kRise: rise(e, w); break;
        case kDrillUp: drill_up(e, w); break;
        case kInCeiling: in_ceiling(e, w); break;
        case kDrillDown: drill_down(e, w); break;
        case kOutOfCeiling: out_of_ceiling(e, w); break;
        case kAboveGround: above_ground(e, w); break;
        case kBeforeRestart: before_restart(e, w); break;
        case kDestroy: destroy(e, w); break;
        default: break;
    }
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    hit_players(e, w);
}

}  // namespace s3k_gakin
