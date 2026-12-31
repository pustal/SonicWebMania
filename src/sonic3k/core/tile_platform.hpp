// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"

namespace s3k_tile_platform {

using namespace s3k_raw;

constexpr int kFrom = 0x98, kPlace = 0xa8, kBox = 0xc8, kSize = 0xf4, kTiles = 0xfc, kLayer = 0x2a;
constexpr int kEntitySize = 0x300, kMostTiles = (kEntitySize-kTiles)/2;

template <class W> inline void stage_load(W& w) { w.st(kTilePlatform).u16(kLayer) = w.zone().u16(0x246); }

template <class W> inline void create(Ent e, W& w) {
    e.u8(0x95) = 2;
    w.platform_create(e);
    if (w.in_editor()) return;
    for (int i = 0; i<2; ++i) {
        const std::int32_t size = e.i32(kSize+4*i);
        const auto half = static_cast<std::int16_t>(size>>17);
        e.i32(0x20+4*i) += 2*static_cast<std::int64_t>(size);
        e.i16(kBox+2*i) = static_cast<std::int16_t>(-half);
        e.i16(kBox+4+2*i) = half;
        e.i32(kSize+4*i) += 0x80000;
    }
    const int width = e.i32(kSize)>>20, height = e.i32(kSize+4)>>20;
    const int left = (e.i32(kFrom)>>20)-(e.i32(kSize)>>21), top = (e.i32(kFrom+4)>>20)-(e.i32(kSize+4)>>21);
    const int layer = w.st(kTilePlatform).u16(kLayer);
    for (int y = 0; y<height; ++y)
        for (int x = 0; x<width; ++x) {
            const int tile = w.tile_at(layer, left+x, top+y);
            if (y*width+x<kMostTiles) e.u16(kTiles+2*(y*width+x)) = static_cast<std::uint16_t>(tile);
        }
}

constexpr std::uint64_t kTiles2 = 0x1aa210, kFalls = 0x1ab910, kFallsStood = 0x1ab630;
constexpr std::uint64_t kPlayerClimb = 0x1e6c50, kPlayerPullup = 0x1eaba0, kPlayerHammer = 0x1e7c10;

template <class W> inline void tiles(Ent e, W& w) {
    e.u16(0xc4) = 0;   // who stands on it, who pushes it to the left
    e.u8(0xc6) = 0;    // and to the right
    w.each(kPlayer, false, [&](Ent p) {
        const auto touches = [&](int left, int top, int right, int bottom) {
            return w.check(kTouch, p, e, {static_cast<std::int16_t>(e.i16(kBox)-left), static_cast<std::int16_t>(e.i16(kBox+2)-top),
                                          static_cast<std::int16_t>(e.i16(kBox+4)+right), static_cast<std::int16_t>(e.i16(kBox+6)+bottom)})!=0;
        };
        if (!touches(16, 16, 16, 16)) return;
        const int bit = 1<<(w.slot(p) & 31);
        p.u8(0x58) |= w.zone().u8(0x254);
        for (int off : {0, 4}) p.i32(0x26c+off) = static_cast<std::int32_t>(e.u32(kFrom+off)-e.u32(kPlace+off));
        if (p.u16(0x144)==0x15&&p.i32(0x50)!=0) {
            if (p.i32(0x2b4)!=0) e.u8(0xc5) |= bit;
            if (p.i32(0x2b0)!=0) e.u8(0xc6) |= bit;
        }
        const std::uint64_t state = p.u64(0xf0);
        const bool climbs = state==kPlayerClimb||state==kPlayerPullup;
        bool near;
        if (climbs) {   // on the side of it
            const int top = state==kPlayerPullup ? 16 : 0;
            near = p.i32(8)>=e.i32(8) ? touches(0, top, 16, 0) : touches(16, top, 0, 0);
        } else {
            switch (p.u8(0x5a)) {
                case 0: near = touches(0, 16, 0, 0); break;
                case 1: near = touches(16, 0, 0, 0); break;
                case 2: near = touches(0, 0, 0, 16); break;
                case 3: near = touches(0, 0, 16, 0); break;
                default: near = touches(16, 16, 16, 16); break;
            }
        }
        if (!near||(p.i32(0x50)!=1&&!climbs)) return;
        e.u8(0xc4) |= bit;
        if (p.i32(0x20c)==0) {
            e.i32(0xb8) = 1;
            if (e.u64(0x60)==kFallsStood&&e.i32(0xbc)==0) e.i32(0xbc) = p.i32(0x1a8)==0x10&&state==kPlayerHammer ? 1 : 30;
        }
        w.move(p, static_cast<std::int32_t>(e.u32(0xb0) & 0xffff0000u), static_cast<std::int32_t>(e.u32(0xb4) & 0xffff0000u), 0);
    });
}
inline void falls(Ent e) {
    if (e.i32(0xbc)>0) {
        e.i32(0xbc) -= 1;
        return;
    }
    e.i32(kPlace) += e.i32(0x18);
    e.i32(kPlace+4) += e.i32(0x1c);
}
/** Such a state or collision of a Platform. */
template <class W> inline bool run(Ent e, std::uint64_t callback, W& w) {
    if (callback==kTiles2) tiles(e, w);
    else if (callback==kFalls) falls(e);
    else return false;
    return true;
}
template <class W> inline void draw(Ent e, W& w) { w.draw_tiles(e, kTiles, e.i32(kSize)>>20, e.i32(kSize+4)>>20, kPlace); }

}  // namespace s3k_tile_platform
