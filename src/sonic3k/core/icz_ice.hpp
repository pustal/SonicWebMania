// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_carriers.hpp"
#include "debris_fragments.hpp"
#include "icz_setup.hpp"

namespace s3k_icz {

using s3k_fragments::burst;

// --- IceColumn ---
constexpr int kColumnSprites = 4, kColumnLands = 6, kColumnBreaks = 8, kColumnPeriod = 0xc, kColumnPause = 0x10, kColumnTop = 0x18, kColumnBody = 0x48,
              kColumnBottom = 0x78, kColumnPieces = 0xa8, kColumnStatic = 0x1a8;
constexpr int kColumnCount = 0xf5, kColumnLook = 0xf6, kColumnWay = 0xf7, kColumnResponse = 0xf8, kColumnBreakBy = 0xf9, kColumnStays = 0xfc,
              kColumnOnlyKnux = 0x100, kColumnIfKnux = 0x104, kColumnSpeed = 0x10c, kColumnShake = 0x110;
constexpr int kTimer2 = 0xbc, kStartAt = 0xa0, kDrawnAt = 0xa8, kBoxAt = 0xc8, kShownAt = 0xd0;   // of both of the Platforms
constexpr int kOwnState = 0x60, kOwnCollision = 0x70;
constexpr std::uint64_t kColumnWaits = 0x2252c0, kColumnAlways = 0x225340, kColumnNever = 0x225410, kColumnRange = 0x225420, kColumnTouch = 0x225610,
                        kColumnFalls = 0x225040, kColumnRises = 0x225180, kColumnBackUp = 0x225740, kColumnBackDown = 0x2257f0;
constexpr int kColumnNear = 0x280000, kGravity = 0x3800, kRiseGravity = 0x1c00, kFastRoll = 0x48000, kRollAnimation = 0xf;

// --- BreakableIce ---
constexpr int kIceSprites = 4, kIceBreaks = 6, kIceWallBreaks = 8, kIceLands = 0xa, kIcePieces = 0xc, kIceWallPieces = 0x15c, kIceStatic = 0x2ac;
constexpr int kIceType = 0x60, kIceCount = 0x61, kIceMore = 0x62, kIceState = 0x68, kIceShown = 0x78, kIceStart = 0x98, kIceKept = 0xa0, kIceBox = 0xa8,
              kIceBuilt = 0xb0, kIceSolid = 0xb4, kIceFall = 0xb8, kIceTimer = 0xbc, kIceLink = 0xbe;
constexpr std::uint64_t kIceCovers = 0x220dc0, kIceWaits = 0x221040, kIceGone = 0x221190, kIceFreezes = 0x2211d0, kIceFrozen = 0x221240, kIceBuilds = 0x2217e0,
                        kIceBursts = 0x2215b0, kIceDrops = 0x221660, kIceWall = 0x221970, kPlayerFrozen = 0x220c10;
constexpr int kFrozenAnimation = 0x16, kKnuxDrill = 0x47;

// --- IceBlock ---
constexpr int kBlockSprites = 4, kBlockPushed = 6, kBlockTurns = 8, kBlockBreaks = 0xa, kBlockPlaces = 0xc, kBlockStatic = 0x3c;
constexpr int kBlockType = 0x80, kBlockOuter = 0xf6, kBlockInner = 0xfe, kBlockDebris = 0x106, kBlockStood = 0xc4, kBlockSlides = 0x30;
constexpr std::uint64_t kBlockWaits = 0x2230d0, kBlockRests = 0x222ff0, kBlockMoves = s3k_mgz::kIceBlockAlways, kBlockPushable = 0x2239f0, kBlockIdle = 0x15fa20,
                        kBlockLift = 0x223c90, kBlockSinks = 0x223b40, kBlockRises = 0x223be0, kBlockStopped = 0x223d50, kSolidPlatform = 0x1a78a0;
constexpr int kPushAnimation = 0x15, kPushTime = 0x10, kShakeTime = 0x10;

inline std::int32_t length(std::int32_t v) { return v<0 ? low32(-static_cast<std::int64_t>(v)) : v; }
/** Before it falls it shakes, a pixel to either side. */
template <class W> inline int shaken(W& w) { return w.zone().i32(0x14c)%2>0 ? -1 : 1; }

/** A Platform is drawn elsewhere than it rests: while this lives it lies where it is drawn. */
struct AtDrawn {
    Ent e;
    std::int32_t x, y;
    explicit AtDrawn(Ent of) : e(of), x(of.i32(8)), y(of.i32(0xc)) {
        e.i32(8) = static_cast<std::int32_t>(e.i32(kDrawnAt));
        e.i32(0xc) = static_cast<std::int32_t>(e.i32(kDrawnAt+4));
    }
    void step() const {
        e.i32(8) += e.i32(0x18);
        e.i32(0xc) += e.i32(0x1c);
    }
    ~AtDrawn() {
        e.i32(kDrawnAt) = static_cast<std::int32_t>(e.i32(8));
        e.i32(kDrawnAt+4) = static_cast<std::int32_t>(e.i32(0xc));
        e.i32(8) = x;
        e.i32(0xc) = y;
    }
    AtDrawn(const AtDrawn&) = delete;
    AtDrawn& operator=(const AtDrawn&) = delete;
};
inline void back_to_start(Ent e, int start) {
    e.i32(8) = static_cast<std::int32_t>(e.i32(start));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(start+4));
}
inline void keep_place(Ent e, int to) {
    e.i32(to) = static_cast<std::int32_t>(e.i32(8));
    e.i32(to+4) = static_cast<std::int32_t>(e.i32(0xc));
}

/** A piece a static's table holds: its animation, the place and the speed in the table's units. */
struct Piece {
    int animation;
    std::int32_t x, y, vx, vy;
};
/** @p n pieces, each number times @p unit. */
template <std::size_t N> inline void pieces(Static st, int at, const Piece (&list)[N], int unit, int frame = 0) {
    for (const Piece& p : list) {
        st.i32(at) = p.animation;
        st.i32(at+4) = frame;
        st.i32(at+8) = p.x*unit;
        st.i32(at+0xc) = p.y*unit;
        st.i32(at+0x10) = p.vx*unit;
        st.i32(at+0x14) = p.vy*unit;
        st.u8(at+0x18) = 0;
        at += s3k_fragments::kFragmentSize;
    }
}

/** may @p p break @p e? If so he bounces off it. */
inline bool can_break(Ent p, Ent e) {
    const int animation = p.u16(0x144);
    bool breaks = animation==0x14||animation==kRollAnimation||p.i32(0x1c4)!=0;
    switch (p.i32(0x1a8)) {
        case 1: breaks = breaks||animation==0x46; break;
        case 2: breaks = breaks||(animation>=0x4b&&animation<=0x4e&&p.i32(0xc)>e.i32(0xc)); break;   // Tails flies from below
        case 4: breaks = breaks||animation==kKnuxDrill||animation==0x4a; break;
        case 8: breaks = breaks||animation==0x46||animation==0x47; break;
        default: break;
    }
    if (!breaks) return false;
    const std::int32_t vy = p.i32(0x1c);
    if (vy>0) p.i32(0x1c) = p.i32(0xc)<e.i32(0xc) ? -vy : vy-0x10000;
    else if (p.i32(0xc)>e.i32(0xc)) p.i32(0x1c) += 0x10000;
    return true;
}

// ---------------------------------------------------------------- IceColumn
inline void column_static_load(Static st) {
    std::memset(st.p, 0, kColumnStatic);
    st.i32(kColumnSprites) = -1;
    st.u16(kColumnBreaks) = 0xffff;
    constexpr Piece list[9] = {{5, 0xc, 0x34, -4, -3}, {5, 0xf0, 0x28, 0, -2}, {5, 8, 0x18, -2, -2}, {5, 0xec, 0xc, 3, -2}, {5, 0xa, 0xfc, -3, -2},
                               {5, 0x10, 0xe0, 2, -2}, {5, 0xf4, 0xec, -2, -2}, {5, 8, 0xcc, 1, -1}, {5, 0xec, 0xd0, -1, -1}};
    pieces(st, kColumnPieces, list, 1);
    for (int i = 0; i<9; ++i) {   // the places stay pixels, the speeds do not
        st.i32(kColumnPieces+0x1c*i+0x10) = list[i].vx*0x10000;
        st.i32(kColumnPieces+0x1c*i+0x14) = list[i].vy*0x10000;
    }
}
template <class W> inline void column_stage_load(W& w) {
    const Static st = w.st(kIceColumn);
    st.u16(kColumnSprites) = w.sprites("IceColumn.bin");
    st.u16(kColumnLands) = w.sfx("Stage/Impact2.wav");
    st.u16(kColumnBreaks) = w.sfx("Stage/LedgeBreak3.wav");
    st.i32(kColumnPeriod) = 0x58;
    st.i32(kColumnPause) = 0x22;
    for (int i = 0; i<3; ++i) {
        const int at = kColumnTop+0x30*i, frames = st.u16(kColumnSprites);
        w.anim_static(kIceColumn, at, frames, i, true, 0);
        const Box b = w.static_hitbox(kIceColumn, at, 1);
        std::memcpy(st.at(at+0x28), &b, sizeof(b));
        // The top's size for all three: the original asks for it each time.
        st.i32(at+0x20) = w.static_frame_side(kIceColumn, kColumnTop, frames, false);
        st.i32(at+0x24) = w.static_frame_side(kIceColumn, kColumnTop, frames, true);
    }
}
template <class W> inline void column_static_update(W& w) {
    for (int at : {kColumnTop, kColumnBody, kColumnBottom}) w.process_static(kIceColumn, at);
}
/** Half of a segment's height. */
inline int column_half(Static st) { return static_cast<std::int16_t>(st.i32(kColumnBody+0x24)/2); }

template <class W> inline void column_create(Ent e, W& w) {
    e.u8(0x95) = e.u8(kColumnResponse)==0 ? 4 : 1;
    w.platform_create(e);
    if (!w.in_game()) return;
    const Static st = w.st(kIceColumn);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    keep_place(e, kStartAt);
    e.u64(0x108) = 0;
    const int top = st.i16(kColumnBody+0x2a), bottom = st.i16(kColumnBody+0x2e);
    e.u16(0x26) += static_cast<std::int16_t>((top<0 ? -top : top)+(bottom<0 ? -bottom : bottom))*e.u8(kColumnCount);
    if (e.i32(0x80)==1) e.u8(0x54) = 2;
    set_state(e, kOwnState, kColumnWaits);
}
inline void column_select(Ent e) {
    const int response = e.u8(kColumnResponse);
    set_state(e, kOwnState, response==1 ? kColumnAlways : response==2 ? kColumnTouch : response==3 ? kColumnRange : kColumnNever);
}
template <class W> inline bool column_broken(Ent e, W& w) {
    bool broken = false;
    w.each(kIceBlock, false, [&](Ent o) {
        if (e.u8(kColumnBreakBy)!=2) return;
        const AtDrawn at(o);
        broken |= w.touch_boxes(o, w.box_at(o.address(kBoxAt)), e, w.box_at(e.address(kBoxAt)))!=0;
    });
    if (broken) return true;
    const Box box = w.box_at(e.address(kBoxAt));
    const bool only_knux = e.i32(kColumnOnlyKnux)!=0;
    bool at_once = false;
    w.each(kPlayer, false, [&](Ent p) {
        if ((e.u8(kColumnBreakBy)!=1&&!only_knux)||(only_knux&&p.i32(0x1a8)!=4)) {
            w.check(kSolid, p, e, box);
        } else if (only_knux) {
            if (w.check(kTouch, p, e, box)!=0) {
                if (p.u16(0x144)==kSlideAnimation) w.anim(p, 0x138, p.u16(0x190), 0xb, true, 0);
                at_once = true;
                return false;
            }
        } else if (p.u16(0x144)==kRollAnimation&&p.i32(0x50)==1&&length(p.i32(0x34))>=kFastRoll) {
            if (w.check(kTouch, p, e, box)!=0) broken = true;
        }
        return true;
    });
    return at_once||broken||(!only_knux&&e.u8(kColumnBreakBy)==1&&w.hammer(e, box));
}
template <class W> inline void column_collide(Ent e, W& w) {
    const AtDrawn at(e);
    if (e.u8(kColumnResponse)==0&&e.u8(kColumnBreakBy)==0) {
        w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, w.box_at(e.address(kBoxAt))); });
        return;
    }
    if (!column_broken(e, w)) return;
    const Static st = w.st(kIceColumn);
    const Ent d = burst(st.address(kColumnPieces), 9, e.i32(8), e.i32(0xc), kGravity, 1, 0, 1, 0, w);
    d.i32(s3k_fragments::kDelay) = 0;
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
    for (int off : {0x20, 0x24}) d.i32(off) = low32(static_cast<std::int64_t>(d.i32(off))*4);
    w.play(st.u16(kColumnBreaks));
    w.reset(e);
}
/** Where it comes to rest: for good, or it goes back. */
template <class W> inline void column_lands(Ent e, int way, std::uint64_t back, W& w) {
    e.i32(0x1c) = 0;
    e.i32(kTimer2) = 0;
    if (e.i32(kColumnStays)!=0) {
        e.u64(0x18) = 0;
        e.i16(0x1e) = static_cast<std::int16_t>(way);
        set_state(e, kOwnState, back);
    } else {
        column_select(e);
    }
    if (w.on_screen(e)) w.play(w.st(kIceColumn).u16(kColumnLands));
}
/** In range or not: @p way is where the player has to be. */
template <class W> inline void column_range(Ent e, W& w) {
    const Ent p = w.entity(0);
    const int way = e.u8(kColumnWay);
    if (way<=3) {
        const bool from_left = way>=2, down = (way & 1)!=0;
        const std::int32_t px = p.i32(8), x = e.i32(8), y = e.i32(0xc), start = e.i32(kStartAt+4);
        const bool there = from_left ? px<=low32(static_cast<std::int64_t>(x)-kColumnNear) : px>=low32(static_cast<std::int64_t>(x)+kColumnNear);
        const bool away = from_left ? px>=low32(static_cast<std::int64_t>(x)+kColumnNear) : px<=low32(static_cast<std::int64_t>(x)-kColumnNear);
        if (there&&y==start) {
            e.i32(0x1c) = down ? static_cast<std::int32_t>(e.i32(kColumnSpeed)) : 0;
            set_state(e, kOwnState, down ? kColumnFalls : kColumnRises);
        } else if (e.i32(kColumnStays)==0&&(down ? y>start : y<start)&&away) {
            e.i32(0x1c) = down ? -0x10000 : 0x10000;
            e.i32(kTimer2) = static_cast<std::int32_t>(w.st(kIceColumn).i32(kColumnPause));
            set_state(e, kOwnState, down ? kColumnBackUp : kColumnBackDown);
        }
    }
    column_collide(e, w);
}
template <class W> inline void column_state(Ent e, std::uint64_t state, W& w) {
    const Static st = w.st(kIceColumn);
    switch (state) {
        case kColumnWaits:
            e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kColumnWay));
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            e.i32(kTimer2) = 0;
            e.i16(kColumnSpeed+2) = 8;
            if ((e.u8(kColumnWay) & 0xfd)==0) e.i32(kColumnSpeed) = low32(-static_cast<std::int64_t>(e.i32(kColumnSpeed)));
            column_select(e);
            if (e.i32(kColumnIfKnux)!=0&&(w.scene(kScenePlayers) & 0xff)!=4) e.u8(0x5d) = e.u8(0x54) = 0;
            break;
        case kColumnAlways:
            e.i32(kTimer2) += 1;
            if (e.i32(kTimer2)>length(low32(static_cast<std::int64_t>(st.i32(kColumnPeriod))-0x18))) {
                e.u64(kColumnShake) = 0;
                e.i16(kColumnShake+6) = (w.zone().i32(0x14c) & 1)!=0 ? 1 : -1;
            }
            if (e.i32(kTimer2)<st.i32(kColumnPeriod)) break;
            e.i32(0x1c) = static_cast<std::int32_t>(e.i32(kColumnSpeed));
            if (e.i32(0x1c)>0) {
                set_state(e, kOwnState, kColumnFalls);
            } else {
                e.i32(0x1c) = e.i32(kColumnSpeed)/2;
                set_state(e, kOwnState, kColumnRises);
            }
            e.u64(kColumnShake) = 0;
            break;
        case kColumnRange: column_range(e, w); break;
        case kColumnTouch:
            w.each(kPlayer, false, [&](Ent p) {
                const bool above = (e.u8(kColumnWay) & 0xfd)!=0;   // it hangs over them
                Box b = w.box_at(e.address(kBoxAt));
                if (above) b.bottom = static_cast<std::int16_t>(b.bottom+1);
                else b.top = static_cast<std::int16_t>(b.top-1);
                if (w.check(kTouch, p, e, b)==0||w.check(kSolid, p, e, b)!=(above ? 4 : 1)||(p.i32(0x50)!=0)==above) return;
                e.i32(0x1c) = 0;
                set_state(e, kOwnState, kColumnRises);
            });
            break;
        case kColumnFalls: case kColumnRises: {
            const AtDrawn at(e);
            at.step();
            const bool falls = state==kColumnFalls;
            if (!falls) e.i32(0x1c) -= kRiseGravity;
            if (w.tile_collision(e, w.zone().u8(0x240), falls ? 0 : 2, 0, 0, e.i16(falls ? kBoxAt+6 : kBoxAt+2)*0x10000, true))
                column_lands(e, falls ? -1 : 1, falls ? kColumnBackUp : kColumnBackDown, w);
            break;
        }
        case kColumnBackUp: case kColumnBackDown: {
            e.i32(kTimer2) += 1;
            if (e.i32(kTimer2)<st.i32(kColumnPause)) break;
            const AtDrawn at(e);
            at.step();
            const std::int32_t start = e.i32(kStartAt+4);
            if (state==kColumnBackUp ? e.i32(0xc)>start : e.i32(0xc)<start) break;
            e.i32(0xc) = start;
            e.i32(kTimer2) = 0;
            column_select(e);
            break;
        }
        default: break;
    }
}
constexpr bool is_column_state(std::uint64_t state) { return state>=kColumnFalls&&state<=kColumnBackDown; }

template <class W> inline void column_update(Ent e, W& w) {
    const Static st = w.st(kIceColumn);
    w.anim(e, kShownAt, st.u16(kColumnSprites), 1, true, 0);
    const Box kept = w.box_at(st.address(kColumnBody+0x28));
    const int reach = column_half(st)*e.u8(kColumnCount), look = e.u8(kColumnLook);
    Box b = kept;
    b.bottom = static_cast<std::int16_t>(b.bottom+reach+(look==2||look==3 ? st.i32(kColumnBottom+0x24) : 0));
    b.top = static_cast<std::int16_t>(b.top-reach-(look==1||look==3 ? st.i32(kColumnTop+0x24) : 0));
    std::memcpy(e.at(kBoxAt), &b, sizeof(b));
    // The Platform's own collision asks the sprite for its box: it gets the whole column's for the time.
    w.put_hitbox(e, kShownAt, 1, b);
    w.platform_update(e);
    w.put_hitbox(e, kShownAt, 1, kept);
    column_collide(e, w);
    if (e.u8(0x54)!=2||e.u8(kColumnResponse)==1||w.on_screen(e)||w.start_on_screen(e, kStartAt)) return;
    back_to_start(e, kStartAt);
    keep_place(e, kDrawnAt);
    e.i32(kTimer2) = 0;
    e.u8(0x5d) = 0;
    e.u8(0x54) = 4;
    set_state(e, kOwnState, kColumnWaits);
}
template <class W> inline void column_draw(Ent e, W& w) {
    const Static st = w.st(kIceColumn);
    const int half = column_half(st), look = e.u8(kColumnLook);
    const std::int32_t sx = e.i32(kColumnShake), sy = e.i32(kColumnShake+4), x = e.i32(kDrawnAt);
    std::int32_t y = low32(static_cast<std::int64_t>(e.i32(kDrawnAt+4))+static_cast<std::int64_t>(half)*e.u8(kColumnCount)*0x10000);
    const auto show = [&](int part, std::int32_t at) { w.draw_turned(e, kIceColumn, part, low32(static_cast<std::int64_t>(x)+sx), low32(static_cast<std::int64_t>(at)+sy)); };
    if (look==2||look==3) show(kColumnBottom, low32(static_cast<std::int64_t>(y)+static_cast<std::int64_t>(st.i32(kColumnBottom+0x24))*0x10000));
    for (int i = 0; i<=e.u8(kColumnCount); ++i) {
        if (i%2==0) e.u8(0x5b) = e.u8(0x56) = 1;
        show(kColumnBody, y);
        e.u8(0x56) = static_cast<std::uint8_t>(e.u8(kColumnWay));
        y = low32(static_cast<std::int64_t>(y)-half*0x20000);
        e.u8(0x5b) = 0;
    }
    if (look==1||look==3) show(kColumnTop, y);
}

// ---------------------------------------------------------------- BreakableIce
constexpr Piece kWallPieces[12] = {{0, 12, 8, -4, -3}, {0, -4, 8, 3, -3}, {0, -4, 8, 4, -3}, {0, -12, 8, -4, -3}, {0, 12, 0, 0, -2}, {0, 4, 0, -2, -2},
                                   {0, 4, 0, 3, -2}, {0, -12, 0, -3, -2}, {1, 12, -8, 2, -2}, {1, -4, 8, -2, -2}, {1, -4, -8, 1, -1}, {1, -12, -8, -1, -1}};
inline void ice_static_load(Static st) {
    std::memset(st.p, 0, kIceStatic);
    st.i32(kIceSprites) = -1;
    st.i32(8) = -1;
    constexpr Piece lump[12] = {{1, 0, 0, -4, -3}, {1, 0, 0, 3, -3}, {1, 0, 0, 4, -3}, {1, 0, 0, -4, -3}, {1, 0, 0, 0, -2}, {1, 0, 0, -2, -2},
                                {0, 16, 8, 3, -2}, {0, -16, 8, -3, -2}, {0, 16, -8, 2, -2}, {0, -16, -8, -2, -2}, {0, 0, 8, 1, -1}, {0, 0, -8, -1, -1}};
    pieces(st, kIcePieces, lump, 0x10000);
    pieces(st, kIceWallPieces, kWallPieces, 0x10000);
}
template <class W> inline void ice_stage_load(W& w) {
    const Static st = w.st(kBreakableIce);
    st.u16(kIceSprites) = w.sprites("BreakableIce.bin");
    st.u16(kIceBreaks) = w.sfx("Stage/BossHit.wav");
    st.u16(kIceWallBreaks) = w.sfx("Stage/LedgeBreak3.wav");
    st.u16(kIceLands) = w.sfx("Stage/Impact2.wav");
}
template <class W> inline void ice_create(Ent e, std::int64_t data, W& w) {
    if (!w.in_game()) return;
    e.u8(0x5d) = 1;
    e.u8(0x54) = 4;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    if (data!=0) e.i8(kIceType) = static_cast<std::int8_t>(data);
    switch (e.i8(kIceType)) {
        case 0: set_state(e, kIceState, kIceFreezes); break;
        case 1: set_state(e, kIceState, kIceCovers); break;
        case 2:
            e.u8(0x54) = 5;
            e.i32(0x24) = low32(static_cast<std::int64_t>(w.layer_height(w.zone().u16(0x244)))<<20);
            set_state(e, kIceState, kIceBuilds);
            break;
        default: break;
    }
    e.i32(kIceTimer) = 0;   // and the link
    keep_place(e, kIceStart);
    keep_place(e, kIceKept);
    e.u64(kIceBuilt) = 0;   // and that it cannot be broken
    w.anim(e, kIceShown, w.st(kBreakableIce).u16(kIceSprites), e.i8(kIceType), true, 0);
    const Box b = w.hitbox(e, kIceShown, 0);
    std::memcpy(e.at(kIceBox), &b, sizeof(b));
}
template <class W> inline Box ice_box(Ent e, W& w) { return w.box_at(e.address(kIceBox)); }
template <class W> inline Ent ice_burst(Ent e, int table, W& w) {
    const Ent d = burst(w.st(kBreakableIce).address(table), 12, e.i32(8), e.i32(0xc), kGravity, 0, 0, 2, 3, w);
    d.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25f)+1);
    return d;
}
/** the lump bursts and what it covered is free. */
template <class W> inline void ice_break(Ent e, W& w) {
    ice_burst(e, kIcePieces, w).i32(s3k_fragments::kDelay) = 0;
    e.i16(kIceTimer) = 0;
    e.u8(0x5d) = 0;
    if (e.u16(kIceLink)!=0) w.entity(e.u16(kIceLink)).i32(0x4c) = 1;
    set_state(e, kIceState, kIceGone);
    w.play(w.st(kBreakableIce).u16(kIceBreaks));
}
/** What lies under it is not to be touched until it breaks: a monitor, else a spring, else a button. */
template <class W> inline void ice_covers(Ent e, W& w) {
    for (Cls c : {kItemBox, kSpring, kButton}) {
        w.each(c, true, [&](Ent o) {
            const Box his = w.box_at(c==kSpring ? o.address(0xa8) : w.st(kItemBox).address(4));
            if (w.touch_boxes(e, ice_box(e, w), o, his)==0) return;
            o.i32(0x4c) = 0;
            e.u16(kIceLink) = static_cast<std::uint16_t>(w.slot(o));
        });
        if (e.u16(kIceLink)!=0) break;
    }
    if (e.u16(kIceLink)!=0&&e.u8(kIceCount)!=0) {   // neither is there before something else brings it
        w.entity(e.u16(kIceLink)).u8(0x54) = 0;
        e.u8(0x5d) = 0;
    }
    set_state(e, kIceState, kIceWaits);
}
template <class W> inline void ice_waits(Ent e, W& w) {
    if (e.u8(0x5d)==0) return;
    if (w.hammer(e, ice_box(e, w))) {
        ice_break(e, w);
        return;
    }
    w.each(kPlayer, false, [&](Ent p) {
        const std::int32_t vy = p.i32(0x1c);
        if (w.check(kSolid, p, e, ice_box(e, w))!=1||vy<=0||!can_break(p, e)||p.u16(0x144)==kKnuxDrill) return true;
        ice_break(e, w);
        p.i32(0x50) = 0;
        p.i32(0x1c) = -0x30000;
        return false;
    });
}
/** The ice round a player: thrown with him until it breaks. */
template <class W> inline void ice_frozen(Ent e, W& w) {
    const Ent p = w.entity(e.i8(kIceCount));
    if (p.u64(0xf0)==s3k_cnz::kHurt) return;
    p.i32(0x4c) = 0;
    set_state(p, 0xf0, kPlayerFrozen);
    w.anim(p, 0x138, p.u16(0x190), kFrozenAnimation, true, 0);
    e.i32(0x1c) += kGravity;
    w.movement(e, ice_box(e, w), ice_box(e, w));
    const Box b = ice_box(e, w);
    const int id = p.u16(0x196);
    const auto reach = [](int v) { return static_cast<std::int64_t>(v<0 ? -v : v)*0x10000; };
    const std::int32_t left = low32(w.zone().i32(0x190+4*id)+reach(b.left));
    if (e.i32(8)<left) {
        e.i32(8) = left;
        e.i32(0x18) = 0;
    }
    const std::int32_t right = low32(w.zone().i32(0x1a0+4*id)-reach(b.right));
    if (e.i32(8)>right) {
        e.i32(8) = right;
        e.i32(0x18) = 0;
    }
    e.i32(0x34) = 0;
    p.i32(8) = static_cast<std::int32_t>(e.i32(8));
    p.i32(0xc) = static_cast<std::int32_t>(e.i32(0xc));
    const int timer = e.i16(kIceTimer);
    e.i16(kIceTimer) += 1;
    bool breaks = timer>=0x80, hurts = breaks;   // no one freed him
    w.each(kPlayer, false, [&](Ent o) {
        if (o.u16(0x196)==e.i8(kIceCount)||o.u64(0xf0)==kPlayerFrozen) return;
        if (w.check(kBadnikTouch, o, e, ice_box(e, w))==0||!can_break(o, e)) return;
        w.play(w.st(kBreakableIce).u16(kIceBreaks));
        breaks = true;
        hurts = false;
        p.i32(0x1cc) = 0x3c;
    });
    if (!w.is(p, kPlayer)) {
        hurts = false;
    } else if (!breaks) {
        if (!w.hammer(e, ice_box(e, w))) return;
    }
    if (p.u8(0x56)==1) p.i16(0xa) += 1;
    if (hurts) w.hit(p, e);
    else set_state(p, 0xf0, kPlayerAir);
    p.i32(0x48) = static_cast<std::int32_t>(e.i32(0x48));
    ice_burst(e, kIcePieces, w).i16(s3k_fragments::kWait) = 1;
    p.u64(0x4c) = 1;
    w.reset(e);
}
/** The wall's other blocks, from the lowest up, each knowing the one under it. */
template <class W> inline void ice_builds(Ent e, W& w) {
    Ent below = e;
    std::int32_t up = 0;
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    for (int i = 0; i<e.i8(kIceCount); ++i) {
        const Box b = ice_box(e, w);
        up = low32(static_cast<std::int64_t>(up)+(b.top-b.bottom)*0x10000);
        const Ent n = w.create(kBreakableIce, 2, e.i32(8), low32(static_cast<std::int64_t>(e.i32(0xc))+up));
        n.u16(kIceLink) = static_cast<std::uint16_t>(w.slot(below));
        n.u8(0x54) = 2;
        n.i8(kIceCount) = static_cast<std::int8_t>(e.i8(kIceCount)-i-1);
        set_state(n, kIceState, kIceWall);
        if (e.u8(kIceMore)!=0&&i==e.i8(kIceCount)-1) {   // the top one holds
            n.i32(kIceSolid) = 1;
            w.anim(n, kIceShown, w.st(kBreakableIce).u16(kIceSprites), n.i8(kIceType), true, 1);
            const Box own = w.hitbox(n, kIceShown, 0);
            std::memcpy(e.at(kIceBox), &own, sizeof(own));
        }
        below = n;
    }
    e.i32(kIceBuilt) = 1;
    set_state(e, kIceState, kIceWall);
}
template <class W> inline int ice_solid(Ent e, Ent p, W& w) {
    const int side = w.check(kSolid, p, e, ice_box(e, w));
    if (side==4&&p.u64(0xf0)!=s3k_cnz::kRolling) p.i32(0x21c) |= 2;
    return side;
}
template <class W> inline void ice_wall(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) {
        const std::int32_t vx = p.i32(0x18), vy = p.i32(0x1c), ground = p.i32(0x34);
        const int side = ice_solid(e, p, w);
        if (e.u16(kIceLink)!=0&&w.entity(e.u16(kIceLink)).u64(kIceState)!=kIceWall) return true;
        if ((side!=2&&side!=3)||e.i32(kIceSolid)!=0||p.i32(0x50)==0||p.u64(0xf0)!=s3k_cnz::kRolling||length(ground)<0x60000) return true;
        p.i32(0x1c) = vy;
        p.i32(0x18) = vx;
        p.i32(0x34) = ground;
        keep_place(e, kIceKept);
        set_state(e, kIceState, kIceBursts);
        return false;
    });
    if (e.u16(kIceLink)==0) return;
    const Ent below = w.entity(e.u16(kIceLink));
    const std::uint64_t his = below.u64(kIceState);
    if (his!=0&&!(his==kIceDrops&&below.i16(kIceTimer)==0)) return;
    e.i16(kIceTimer) = his==0 ? 0x18 : 7;
    keep_place(e, kIceKept);
    set_state(e, kIceState, kIceDrops);
}
template <class W> inline void ice_drops(Ent e, W& w) {
    w.each(kPlayer, false, [&](Ent p) { ice_solid(e, p, w); });
    if (e.u16(kIceLink)==0) return;
    const Ent below = w.entity(e.u16(kIceLink));
    e.i16(kIceTimer) -= 1;
    if (e.i16(kIceTimer)>0) return;
    e.i32(0xc) += 0x40000;
    const std::int32_t floor = below.i32(kIceKept+4);
    if (e.i32(0xc)<floor) return;
    e.i32(0xc) = floor;
    if (below.u64(kIceState)==0) e.u16(kIceLink) = 0;
    w.shake(0, 0, 3, 1, 1);
    w.play(w.st(kBreakableIce).u16(kIceLands));
    set_state(e, kIceState, kIceWall);
}
template <class W> inline void ice_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kIceCovers: ice_covers(e, w); break;
        case kIceWaits: ice_waits(e, w); break;
        case kIceGone: {
            const int timer = e.i16(kIceTimer);
            e.i16(kIceTimer) -= 1;
            if (timer<=0) w.reset(e);
            break;
        }
        case kIceFreezes: {
            const Ent p = w.entity(e.i8(kIceCount));
            e.i32(8) = static_cast<std::int32_t>(p.i32(8));
            e.i32(0xc) = static_cast<std::int32_t>(p.i32(0xc));
            e.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)+1);
            e.u8(0x58) = static_cast<std::uint8_t>(p.u8(0x58));
            e.i32(0x48) = static_cast<std::int32_t>(p.i32(0x48));
            p.i32(0x48) = 0;
            set_state(e, kIceState, kIceFrozen);
            break;
        }
        case kIceFrozen: ice_frozen(e, w); break;
        case kIceBuilds: ice_builds(e, w); break;
        case kIceWall: ice_wall(e, w); break;
        case kIceDrops: ice_drops(e, w); break;
        case kIceBursts:
            e.u8(0x5d) = 0;
            set_state(e, kIceState, 0);
            ice_burst(e, kIceWallPieces, w).i32(s3k_fragments::kDelay) = 0;
            w.play(w.st(kBreakableIce).u16(kIceWallBreaks));
            break;
        default: break;
    }
}
template <class W> inline void ice_update(Ent e, W& w) {
    ice_state(e, next_state(e, kIceState), w);
    if (e.u8(kIceType)!=0) {
        e.i32(8) += e.i32(0x18);
        e.i32(0xc) += e.i32(0x1c);
        e.i32(0x1c) += e.i32(kIceFall);
    }
    if (e.u8(kIceType)!=2||w.on_screen_now(e)) return;
    if (e.i32(kIceBuilt)==0) {
        e.u8(0x5d) = 0;
        set_state(e, kIceState, kIceGone);
    } else if (!w.start_on_screen(e, kIceStart)) {
        back_to_start(e, kIceStart);
        e.u8(0x5d) = 0;
        e.u8(0x54) = 5;
        set_state(e, kIceState, kIceBuilds);
    }
}
/** the player in the ice. */
inline void frozen_state(Ent p) { p.i32(0x34) = 0; }

// ---------------------------------------------------------------- IceBlock
inline void block_static_load(Static st) {
    std::memset(st.p, 0, kBlockStatic);
    st.i32(kBlockSprites) = -1;
    st.i32(8) = -1;
    constexpr std::int32_t places[6][2] = {{-20, -9}, {20, -12}, {20, 0}, {12, 12}, {-8, 9}, {-4, -6}};
    for (int i = 0; i<6; ++i)
        for (int k = 0; k<2; ++k) st.i32(kBlockPlaces+8*i+4*k) = places[i][k] & 0xff;
}
template <class W> inline void block_stage_load(W& w) {
    const Static st = w.st(kIceBlock);
    st.u16(kBlockSprites) = w.sprites("IceBlock.bin");
    st.u16(kBlockPushed) = w.sfx("Stage/Push.wav");
    st.u16(kBlockTurns) = w.sfx("Stage/Impact3.wav");
    st.u16(kBlockBreaks) = w.sfx("Stage/Impact5.wav");
}
template <class W> inline void block_create(Ent e, std::int64_t data, W& w) {
    e.u8(0x95) = 1;
    w.platform_create(e);
    if (!w.in_game()) return;
    if (data!=0) e.i32(kBlockType) = static_cast<std::int8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e));
    keep_place(e, kStartAt);
    set_state(e, kOwnState, kBlockWaits);
}
/** a player who stood on it stands on it still, in one of his states on the ground, his feet no lower than its top. */
template <class W> inline bool block_pressed(Ent e, Ent p, W& w) {
    Box b = w.box_at(e.address(kBoxAt));
    const int top = b.top;
    b.top = static_cast<std::int16_t>(top-e.i16(0x1e)-1);
    if ((e.u8(kBlockStood) & 1<<(p.u8(0x196) & 31))==0||w.check(kTouch, p, e, b)==0) return false;
    bool grounded = false;
    for (std::uint64_t state : {0x1e9f70u, 0x1e8fc0u, 0x1ebb40u, 0x1eba50u, 0x1e74e0u, 0x1ea160u}) grounded |= p.u64(0xf0)==state;
    const int feet = w.hitbox(p, 0x138).bottom;
    const std::int32_t at = low32(static_cast<std::int64_t>(p.i32(0xc))+(feet>=1 ? feet-1 : 1-feet)*0x10000);
    return grounded&&at<=low32(static_cast<std::int64_t>(e.i32(0xc))-(top<0 ? -top : top)*0x10000+0x10000);
}
template <class W> inline void block_waits(Ent e, W& w) {
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    e.i32(kTimer2) = 0;
    e.u64(0x18) = 0;
    e.u64(kBlockSlides) = 0;
    e.i32(0x28) = 0;
    set_state(e, kOwnCollision, kSolidPlatform);
    const std::uint32_t type = e.u32(kBlockType);
    if (type<4) set_state(e, kOwnState, type==0 ? kBlockRests : type==1 ? kBlockPushable : type==2 ? kBlockIdle : kBlockLift);
    w.anim(e, kShownAt, w.st(kIceBlock).u16(kBlockSprites), 0, true, 0);
    const Box b = w.hitbox(e, kShownAt, 1);
    std::memcpy(e.at(kBoxAt), &b, sizeof(b));
    if (type>1) return;
    Box sensors{static_cast<std::int16_t>(b.left/16), b.top, static_cast<std::int16_t>(b.right/16), static_cast<std::int16_t>(b.bottom-1)};
    std::memcpy(e.at(kBlockOuter), &sensors, sizeof(sensors));
    sensors.left = static_cast<std::int16_t>(sensors.left+1);
    sensors.right = static_cast<std::int16_t>(sensors.right-1);
    std::memcpy(e.at(kBlockInner), &sensors, sizeof(sensors));
    e.u8(0x58) = static_cast<std::uint8_t>(w.zone().u8(0x240));
    e.i32(0x48) = static_cast<std::int32_t>(w.scene(kSceneTileMode));
    e.u16(kBlockDebris) = 0;
    // A wall it is frozen to: the ice between them.
    int wall = w.tile_collision(e, e.u8(0x58), 1, e.u8(0x59), (b.left-1)*0x10000, 0, false) ? 1 : 0;
    if (wall==0) wall = w.tile_collision(e, e.u8(0x58), 3, e.u8(0x59), (b.right+1)*0x10000, 0, false) ? 2 : 0;
    if (wall==0) return;
    const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    e.u16(kBlockDebris) = static_cast<std::uint16_t>(w.slot(d));
    w.anim(d, s3k_fragments::kSprite, w.st(kDebris).u16(s3k_fragments::kSpritesFile), 6, true, 0);
    d.u64(s3k_fragments::kBlink) = 0;
    d.i32(s3k_fragments::kGravity) = 0;
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57)-1);
    d.u8(0x56) = static_cast<std::uint8_t>(wall-1);
}
/** It broke on an invisible block: six pieces, and it waits at its start for another go. */
template <class W> inline void block_breaks(Ent e, W& w) {
    const Static st = w.st(kIceBlock), debris = w.st(kDebris);
    for (int i = 5; i>=0; --i) {
        const auto place = [&](int k) { return low32(static_cast<std::int64_t>(e.i32(8+4*k))+st.i8(kBlockPlaces+8*i+4*k)*0x10000); };
        const Ent d = w.create(kDebris, 2, place(0), place(1));
        w.anim(d, s3k_fragments::kSprite, debris.u16(s3k_fragments::kSpritesFile), 7, true, 1);
        d.i32(0x78) = 1;
        d.i16(0x80) = 1;
        d.i32(s3k_fragments::kAnimating) = 1;
        d.u64(s3k_fragments::kGravity) = kGravity;
        const std::int32_t vx = debris.i32(s3k_fragments::kSpeeds+8*(i+2));
        d.i32(0x18) = (d.u8(0x56) & 1)!=0 ? low32(-static_cast<std::int64_t>(vx)) : vx;
        d.i32(0x1c) = static_cast<std::int32_t>(debris.i32(s3k_fragments::kSpeeds+8*(i+2)+4));
    }
    back_to_start(e, kStartAt);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    set_state(e, kOwnCollision, 0);
    set_state(e, kOwnState, kBlockWaits);
}
/** Against a wall on the ground, @p vx its speed before. */
template <class W> inline void block_hits_wall(Ent e, std::int32_t vx, W& w) {
    const Static st = w.st(kIceBlock);
    if (vx!=0&&length(vx)<0x10000) {
        e.i32(0x34) = low32(-static_cast<std::int64_t>(vx));
        set_state(e, kOwnState, kBlockMoves);
        w.play(st.u16(kBlockTurns));
        return;
    }
    w.each(kInvisibleBlock, false, [&](Ent o) {
        Box b = w.box_at(e.address(kBoxAt));
        b.left = static_cast<std::int16_t>(b.left-4);
        b.right = static_cast<std::int16_t>(b.right+4);
        if (w.touch_boxes(e, b, o, w.box_at(o.address(0x78)))!=0) block_breaks(e, w);
        if (e.i32(0x18)==0) w.play(st.u16(kBlockBreaks));
    });
}
template <class W> inline void block_moves(Ent e, W& w) {
    if (e.i32(kTimer2)==0) {
        e.i32(0x1c) += kGravity;
    } else {
        e.i32(kTimer2) -= 1;
        e.i16(kDrawnAt+2) = static_cast<std::int16_t>(e.i16(kStartAt+2)+(e.i32(kTimer2)!=0 ? shaken(w) : 0));
        if (e.i32(kTimer2)!=0) return;
    }
    const std::int32_t vx = e.i32(0x18), vy = e.i32(0x1c);
    const AtDrawn at(e);
    const bool landed = e.i32(0x50)!=0;
    if (e.u32(0x28)-8<=0xf0) e.i32(kBlockSlides) = 1;
    if (e.i32(kBlockSlides)!=0) e.i32(0x34) += low32(static_cast<std::int64_t>(w.sin256(e.i32(0x28)))*0x2000)>>8;
    w.movement(e, w.box_at(e.address(kBlockOuter)), w.box_at(e.address(kBlockInner)));
    if (!landed&&e.i32(0x50)!=0) {
        e.i32(0x34) = vy;
        w.each(kGenericTrigger, false, [&](Ent t) {   // which way it goes from here
            if (t.u8(0x68)!=2||w.touch_boxes(e, Box{}, t, w.box_at(t.address(kTriggerBox)))==0) return;
            const std::int32_t speed = e.i32(0x34);
            if (t.i32(kTriggerParam)!=0 ? speed>0 : speed<0) e.i32(0x34) = low32(-static_cast<std::int64_t>(speed));
        });
    }
    w.each(kBreakableIce, false, [&](Ent o) {
        if (o.u8(kIceType)!=1||w.touch_boxes(e, w.box_at(e.address(kBlockOuter)), o, w.box_at(o.address(kIceBox)))==0) return;
        if (o.u16(kIceLink)!=0) {
            const Ent covered = w.entity(o.u16(kIceLink));
            covered.u8(0x54) = 4;
            covered.i32(0x4c) = 1;
        }
        w.reset(o);
    });
    const std::int32_t way = e.i32(0x18);
    const int ahead = way>0 ? e.i16(kBoxAt+4)-2 : e.i16(kBoxAt)+2;
    const bool wall = w.tile_collision(e, e.u8(0x58), way>0 ? 3 : 1, e.u8(0x59), ahead*0x10000, (e.i16(kBoxAt+2)+8)*0x10000, false);
    if (wall&&e.i32(0x18)!=0) e.u8(0x56) = e.i32(0x18)>0;
    if (e.i32(0x50)==0) {
        if (wall) e.i32(0x18) = 0;
        e.i32(kBlockSlides) = 0;
    } else if (wall) {
        if (e.u32(0x28)-0x18>0xc8) {
            e.u64(0x18) = 0;
            e.i32(0x34) = 0;
            set_state(e, kOwnState, kBlockStopped);
        }
        block_hits_wall(e, vx, w);
    }
    if (w.has(kICZSetup)) {
        w.each(kPlayer, false, [&](Ent p) {
            if ((e.u8(kBlockStood) & 1<<(p.u16(0x196) & 31))!=0) w.st(kICZSetup).i32(kSlideEnds+4*p.u16(0x196)) = 2;
        });
    }
}
template <class W> inline void block_pushed(Ent e, W& w) {
    const Ent p = w.entity(0);
    Box b = w.box_at(e.address(kBoxAt));
    b = {static_cast<std::int16_t>(b.left-1), static_cast<std::int16_t>(b.top/4), static_cast<std::int16_t>(b.right+1), static_cast<std::int16_t>(b.bottom/4)};
    if (w.check(kTouch, p, e, b)==0||p.u16(0x144)!=kPushAnimation) {
        e.i32(kTimer2) = 0;
        return;
    }
    const std::int32_t timer = e.i32(kTimer2);
    e.i32(kTimer2) += 1;
    if (timer<kPushTime) return;
    e.u64(0x18) = 0;
    e.i32(0x34) = p.u8(0x56)!=0 ? -0x8000 : 0x8000;
    set_state(e, kOwnState, kBlockMoves);
    e.i32(kTimer2) = 0;
    e.i32(0x50) = 1;
    w.play(w.st(kIceBlock).u16(kBlockPushed));
}
template <class W> inline void block_state(Ent e, std::uint64_t state, W& w) {
    const auto down = [&](std::uint64_t next) {
        e.u64(0x18) = 0;
        e.i16(0x1e) = 1;
        set_state(e, kOwnState, next);
    };
    switch (state) {
        case kBlockWaits: block_waits(e, w); break;
        case kBlockMoves: block_moves(e, w); break;
        case kBlockPushable: block_pushed(e, w); break;
        case kBlockRests: {
            const AtDrawn at(e);
            if (block_pressed(e, w.entity(0), w)&&e.i32(0xc)==e.i32(kStartAt+4)) {
                e.i32(kTimer2) = kShakeTime;
                down(kBlockMoves);
                if (e.u16(kBlockDebris)!=0) w.entity(e.u16(kBlockDebris)).i32(s3k_fragments::kGravity) = kGravity;
            }
            break;
        }
        case kBlockLift: {
            const AtDrawn at(e);
            at.step();
            if (block_pressed(e, w.entity(0), w)&&e.i32(0xc)==e.i32(kStartAt+4)) down(kBlockSinks);
            break;
        }
        case kBlockSinks: {
            const AtDrawn at(e);
            at.step();
            if (!block_pressed(e, w.entity(0), w)) set_state(e, kOwnState, kBlockRises);
            break;
        }
        case kBlockRises: {
            const AtDrawn at(e);
            at.step();
            e.i32(0x1c) -= kRiseGravity;
            if (e.i32(0xc)>e.i32(kStartAt+4)) break;
            e.u64(0x18) = 0;
            e.i32(0xc) = static_cast<std::int32_t>(e.i32(kStartAt+4));
            set_state(e, kOwnState, kBlockLift);
            break;
        }
        case kBlockStopped: {
            const AtDrawn at(e);
            w.each(kPlayer, false, [&](Ent p) { block_pressed(e, p, w); });
            break;
        }
        default: break;
    }
}
constexpr bool is_block_state(std::uint64_t state) { return state>=kBlockRests&&state<=kBlockStopped; }

template <class W> inline void block_update(Ent e, W& w) {
    w.platform_update(e);
    if (e.u8(0x54)!=2||(e.u8(kBlockStood) & 1)!=0) return;
    const AtDrawn at(e);
    if (w.on_screen(e)||w.start_on_screen(e, kStartAt)) return;
    back_to_start(e, kStartAt);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    set_state(e, kOwnState, kBlockWaits);
}
template <class W> inline void block_draw(Ent e, W& w) { w.draw_at(e, kShownAt, e.i32(kDrawnAt), e.i32(kDrawnAt+4)); }

}  // namespace s3k_icz
