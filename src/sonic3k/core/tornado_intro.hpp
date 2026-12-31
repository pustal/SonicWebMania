// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <initializer_list>

#include "raw_entity.hpp"

namespace s3k_intro {

using namespace s3k_raw;

constexpr std::uint64_t kInit = 0x2dcd00, kStart = 0x2ddf30, kWaitAndJump = 0x2ddfe0, kCatchAndTransform = 0x2dc750,
                        kFlyPast = 0x2dcc30, kCameraCatchUp = 0x2dc670, kPlayerCrossBoundary = 0x2dd7b0,
                        kSelfCrossBoundary = 0x2dd900, kDescend = 0x2dc950, kLand = 0x2dd340, kSlow = 0x2ddaa0;
constexpr std::uint64_t kGround = 0x1ea160, kAir = 0x1e63a0, kNoInput = 0x1e4590, kGravityOff = 0x1e31a0, kGravityNull = 0x1e31d0,
                        kTransforming = 0x1ec280, kSuperDash = 0x1de990;

constexpr int kX = 0xa8, kY = 0xac, kAnchorX = 0xa0, kAnchorY = 0xa4, kAnchorSpeed = 0x1b0, kTimer = 0xbc, kType = 0x80, kSubtype = 0xf5;
constexpr int kOverSea = 0x28, kOvertaken = 0x30, kKept = 0x34, kLoop = 0x38, kLength = 0xf8, kPilot = 0x100, kSize = 0x101;
constexpr int kBody = 0xd0, kPilotSprite = 0x108, kPropeller = 0x128, kWheels = 0x148, kRider = 0x168, kExtra = 0x188;
constexpr int kBobStep = 0x1bc, kBobSpeed = 0x1c0, kBobLimit = 0x1c4, kBobUp = 0x1c8, kBobTurns = 0x1cc;
constexpr int kStill = 0x1d0, kRiderGone = 0x1d4, kExtraGone = 0x1d8;
// Its static.
constexpr int kFrames = 4, kSfxWind = 6, kSkipped = 8, kSkip = 0xc, kSizes = 0x12;
// A player.
constexpr int kBodySprite = 0x138, kSprites = 0x190, kPlayerId = 0x196, kCharacter = 0x1a8, kSuper = 0x1f4, kSidekick = 0x20c, kCamera = 0x130;
// A BoundsMarker.
constexpr int kMarkerType = 0x1a0, kMarkerCamera = 9, kMarkerIsland = 10, kMarkerPlay = 4;

inline std::int32_t wrap(std::int64_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)); }
/** The whole pixels of a position written, its fraction kept. */
inline void pixels(Ent e, int off, int v) { e.u16(off+2) = static_cast<std::uint16_t>(v); }
inline void add_pixels(Ent e, int off, int v) { e.u16(off+2) = static_cast<std::uint16_t>(e.u16(off+2)+v); }

/** the controls let go; with @p keep the input's state is kept for later and the player gets none. */
inline void no_input(Ent p, bool keep) {
    for (int off : {0x2a8, 0x2b0, 0x2b8}) p.u64(off) = 0;
    if (!keep) return;
    if (p.u64(0x290)!=kNoInput) {
        p.u64(0x378) = p.u64(0x290);
        p.u64(0x380) = p.u64(0x298);
    }
    set_state(p, 0x290, kNoInput);
}

/** @p p turns super, or hyper with the super emeralds. @p kind: 0 only with 50 rings and all emeralds, 1 super,
 * 2 hyper, 3 what the emeralds allow. @p at_once leaves the pose out. Whether it did. */
template <class W> inline bool start_super(Ent p, bool at_once, int kind, W& w) {
    if (kind==3) kind = w.all_emeralds(7) ? 2 : 1;
    if (!w.clock_runs()) return false;
    bool free = false;
    if (p.i32(kSuper)<2&&(w.all_emeralds(1)||w.all_emeralds(7))) free = p.i32(0xd0)>=50&&!at_once;
    if (!free&&kind==0) return false;
    w.stop(w.player_sfx(0x127e));
    if (p.i32(kCharacter)==1&&p.i32(0x1e8)==0) p.u16(kSprites) = w.player_sfx(0x123e);   // Super Sonic's sprites
    auto level = [&] {
        const int hyper = w.all_emeralds(7);
        p.i32(0x3a4) = hyper;
        if (hyper!=0) p.i32(0x3a8) = 1;
        if (kind==2) {
            p.i32(0x3a4) = 1;
            p.i32(0x3a8) = 1;
        } else if (kind==1) {
            p.u64(0x3a4) = 0;
        }
    };
    if (!at_once) {
        w.anim(p, kBodySprite, p.u16(kSprites), p.i32(0x1e8)!=0 ? 0xf : 0x37, false, 0);
        p.i32(0x1c4) = 60;
        p.i32(0x320) = p.i32(0x18);
        p.i32(0x324) = p.i32(0x1c);
        p.u64(0x18) = 0;
        p.i32(0x34) = 0;
        p.i32(0x50) = 0;
        set_state(p, 0x100, 0);
        set_state(p, 0x110, 0);
        p.i32(0x4c) = 0;
        set_state(p, 0xf0, kTransforming);
        p.i32(0x1ec) = 1;
        if (w.scene(kSceneSuperMusic)==1&&w.music_ref(0x258)<0) {
            p.i32(0x1c0) = 0;
            w.music_clear();
            w.music_transition(9, 0.035f);
        }
        p.i32(0x2c4) = 0;
        level();
        p.i32(kSuper) = 1;
    } else {
        p.i32(kSuper) = 2;
        level();
        w.physics(p);
        const int id = p.u16(kPlayerId), trails = w.trail_slot();
        if (p.i32(0x3a4)!=0) {
            w.reset_as(w.entity(trails*2+id), kImageTrail, p);
            if (p.i32(kCharacter)==1) w.reset_as(w.entity(trails+id), kSuperSparkle, p);
        } else {
            const Ent sparkle = w.entity(trails+id);
            w.reset_as(sparkle, kSuperSparkle, p);
            sparkle.i32(0x98) = 1;
        }
    }
    p.u64(0x1fc) = 0;
    p.i32(0x1f8) = 60;
    p.u64(0x1ac) = 0;
    if (w.scene(kSceneOptions)&2) set_state(p, 0x2c8, kSuperDash);
    return true;
}

/** @p p stands on the plane's nose. */
template <class W> inline void put_on(Ent e, Ent p, W& w) {
    auto size = [](int v) { return v<0 ? -v : v; };
    p.i32(8) = e.i32(8);
    p.i32(0xc) = e.i32(0xc);
    const Box plane = w.hitbox(e, kBody);
    const int x = size(plane.right)-size(plane.left);
    add_pixels(p, 8, p.u8(0x56)!=0 ? -x : x);
    add_pixels(p, 0xc, -(size(plane.top)+size(w.hitbox(p, kBodySprite).bottom)));
}
/** the plane bobs; its half waves are counted. */
inline void bob(Ent e) {
    const int up = e.i32(kBobUp);
    const std::int32_t step = e.i32(kBobStep);
    e.i32(kBobSpeed) += up!=0 ? step : -static_cast<std::int64_t>(step);
    if (up!=0 ? e.i32(kBobSpeed)>=e.i32(kBobLimit) : e.i32(kBobSpeed)<=wrap(-static_cast<std::int64_t>(e.i32(kBobLimit)))) {
        e.i32(kBobUp) = up==0;
        e.i32(kBobSpeed) += up!=0 ? -static_cast<std::int64_t>(step) : step;
        e.u8(kBobTurns) += 1;
    }
    e.i32(0x1c) = e.i32(kBobSpeed);
}
inline void start_bob(Ent e) {
    const int type = e.i32(kType);
    const bool wide = type==0||type==3||(type==1&&e.u8(kSubtype)!=0);
    e.i32(kBobSpeed) = wide ? 0xc000 : 0x8000;
    e.i32(kBobLimit) = wide ? 0xc000 : 0x8000;
    e.i32(kBobStep) = wide ? 0x1000 : 0x800;
    e.u8(kBobTurns) = 0;
    e.i32(kBobUp) = 0;
}

/** A splash (a Debris) at @p at, by the plane's sprites (animation 11) or the Debris' own. */
template <class W> inline Ent splash(Ent at, bool big, W& w) {
    const Ent d = w.create(kDebris, 1, at.i32(8), at.i32(0xc));
    w.anim(d, 0x70, big ? w.st(kTornado).u16(kFrames) : w.st(kDebris).u16(4), big ? 0xb : 0, true, 0);
    if (big) d.u8(0x56) = 1;
    d.u8(0x54) = 2;
    d.i32(0x20) = -1;
    d.i32(0x24) = -1;
    return d;
}
/** the super player's wake: behind it over the sea, below it past the island's marker. */
template <class W> inline void wake(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (p.i32(kSuper)==0||p.i32(kSuper)==3||p.i32(kSuper)==4) return;
    const std::int32_t count = p.i32(0x308);
    p.i32(0x308) += 1;
    auto place = [&](Ent d) {
        const Box b = w.hitbox(p, kBodySprite);
        add_pixels(d, 8, 2*b.left);
        add_pixels(d, 0xc, b.bottom/6+b.bottom);
    };
    if (e.i32(kOverSea)==0) {
        if (count%6!=0) return;
        const Ent d = splash(p, true, w);
        place(d);
        d.u8(0x57) = p.u8(0x57);
    } else if (p.i32(0x308)%4==0) {
        const Ent d = splash(p, false, w);
        place(d);
        d.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)+1);
    }
}
/** The splash at the screen's bottom, below @p at. */
template <class W> inline void bottom_splash(Ent at, Ent p, bool big, W& w) {
    const Ent d = splash(at, big, w);
    d.i32(0xc) = wrap(static_cast<std::int64_t>(w.screen(4)+w.screen(0xc))*0x10000);
    d.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)+1);
}

constexpr const char* kSeaLayers[2] = {"Intro", "Intro Mask"};
/** @p factor of a line's parallax, in whole pixels. */
inline int parallax(std::int32_t factor, std::int32_t by) { return wrap(static_cast<std::int64_t>(factor)*by)/256; }

/** the way around: six screens before the right bound everything moves back by the scene's width; the sea's
 * lines are then moved on, and once the island is near they all go with the first. */
template <class W> inline void go_around(Ent e, W& w) {
    const auto zone = w.zone();
    if (e.i32(kLoop)==0) {
        zone.i32(0x1f0) = 0;
        if (e.i16(0xa)>=zone.i32(0x160)-6*w.screen(8)) {
            const std::int32_t width = wrap(static_cast<std::int64_t>(w.layer_width(w.ground_layer())) << 20);
            const std::int64_t back = -static_cast<std::int64_t>(width);
            e.i32(kX) += back;
            e.i32(kAnchorX) += back;
            e.i32(kKept) = width;
            w.each(kDebris, true, [&](Ent d) { w.move_debris(d, back); });
            w.each(kPlayer, true, [&](Ent p) {
                p.i32(8) += back;
                if (e.u8(0xc4)&1u << (p.u8(kPlayerId)&31)) p.i32(8) += e.i32(0x18);
                if (p.u64(kCamera)==0) return;
                const Ent camera = entity_at(p.u64(kCamera));
                camera.i32(8) += back;
                w.follow(camera);
            });
            w.each(kImageTrail, false, [&](Ent t) {
                t.i32(8) += back;
                for (int off = 0x74; off<0xa8; off += 8) t.i32(off) += back;
            });
            w.each(kSuperSparkle, false, [&](Ent s) { s.i32(8) += back; });
            for (const char* name : kSeaLayers) {
                const int layer = w.layer_named(name);
                for (int i = 0; i<w.layer_lines(layer); ++i)
                    w.layer_x(layer, i) = static_cast<std::int16_t>(w.layer_x(layer, i)+parallax(w.layer_parallax(layer, i), width >> 16));
            }
            e.i32(kLoop) = 1;
        }
        w.scene(kSceneRightBound) = zone.i32(0x160);
    } else if (e.i32(kLoop)==1) {
        zone.i32(0x1f0) = 0;
        const int layer = w.layer_named(kSeaLayers[0]);
        if (layer<0||w.screen(0)-0x173<e.i16(kKept+2)-w.layer_width(layer)*16-e.i32(kLength)) return;
        for (int i = 0; i<w.layer_lines(layer); ++i) {
            w.layer_line(layer, i) = static_cast<std::int32_t>(w.layer_line(layer, 0));
            w.layer_parallax(layer, i) = static_cast<std::int32_t>(w.layer_parallax(layer, 0));
        }
        e.i32(kLoop) = 2;
        zone.i32(0x1f0) = 1;
    }
}

/** @p p (not Sonic, whose way is another) leaves the plane with a leap; the camera goes with it again. */
template <class W> inline void leap(Ent e, Ent p, W& w) {
    const bool tails = p.i32(kCharacter)==2;
    p.u8(0x5d) = 1;
    p.i32(8) = e.i32(kAnchorX);
    if (tails) add_pixels(p, 8, -0x20);
    p.i32(8) += e.i32(0x18);
    p.i32(0x50) = 0;
    p.i32(0x18) = 0x70000;
    p.i32(0x1c) = -0x60000;
    for (int off : {0x2b4, 0x2b8, 0x2bc}) p.i32(off) = 1;
    w.anim(p, kBodySprite, p.u16(kSprites), 0xf, true, 0);
    if (p.u64(kCamera)!=0) {
        const Ent camera = entity_at(p.u64(kCamera));
        camera.u64(0x70) = p.address();
        camera.i32(0xac) = 0x20;
        if (tails) add_pixels(camera, 8, -0x18);
    }
    if (w.st(kTornado).i32(kSkipped)==0&&p.i32(kSidekick)==0) w.play(w.player_sfx(0x124c));
}
/** the sidekicks move again. */
template <class W> inline void free_sidekicks(W& w) {
    w.each(kPlayer, true, [](Ent p) {
        if (p.i32(kSidekick)==0) return;
        p.i32(kSidekick) = 1;
        set_state(p, 0x100, kAir);
        p.i32(0x2b8) = 0;
        set_state(p, 0x110, kGround);
    });
}
constexpr std::uint64_t kHudMoveIn = 0x1cfa90;
constexpr int kHudParts[4] = {0x70, 0x78, 0x80, 0x88}, kHudTarget = 0xb0;
inline void hud_slide_in(Ent hud) {
    hud.i32(kHudTarget) = static_cast<std::int32_t>(hud.i32(kHudParts[0]));
    int behind = 256;
    for (int part : kHudParts) {
        hud.i32(part) += -static_cast<std::int64_t>(behind)*0x10000;
        behind += 32;
    }
    set_state(hud, 0x60, kHudMoveIn);
}
inline void hud_move_in(Ent hud) {
    const std::int32_t target = hud.i32(kHudTarget);
    for (int part : kHudParts)
        if (hud.i32(part)<target) hud.i32(part) += 0x80000;
        else if (part==kHudParts[3]) set_state(hud, 0x60, 0);
}
/** The end of the scene (here and in Knuckles' part, aiz_intro.hpp): the title card, the HUD and the clock. */
template <class W> inline void start_act(W& w) {
    w.scene(kSceneCard) = 1;
    w.title_card("ANGEL ISLAND");
    w.scene(kSceneCard) = 0;
    w.each(kHUD, true, [&](Ent hud) {
        hud.u8(0x5d) = 1;
        hud_slide_in(hud);
    });
    w.start_clock();
    w.intro_flag() = 0;
}

template <class W> inline int who(W& w) { return w.scene(kScenePlayers)&0xff; }
inline void move(Ent e) {
    e.i32(kX) += e.i32(0x18);
    e.i32(kY) += e.i32(0x1c);
    e.i32(kAnchorX) += e.i32(kAnchorSpeed);
}

template <class W> inline void init(Ent e, W& w) {
    const auto zone = w.zone();
    e.u8(0x5d) = 1;
    e.u8(0x54) = 2;
    for (const char* name : kSeaLayers) {
        const int layer = w.layer_named(name);
        if (layer<0) continue;
        w.layer_group(layer, 0);
        for (int i = 0; i<w.layer_lines(layer); ++i) {
            const std::int32_t line = w.layer_parallax(layer, i);
            const std::int32_t start = wrap(static_cast<std::int64_t>(wrap(-static_cast<std::int64_t>(w.layer_width(layer))*line))*32)/256;
            w.layer_line(layer, i) = 0;
            w.layer_x(layer, i) = static_cast<std::int16_t>(
                start-parallax(wrap(static_cast<std::int64_t>(w.layer_parallax(layer, 0))-line), e.i32(kLength)));
        }
    }
    std::int32_t x = 0, y = 0;
    w.each(kPlayer, true, [&](Ent p) {
        if (p.i32(kSidekick)!=0) p.i32(kSidekick) = 2;
        if (p.u16(kPlayerId)!=0) {   // waits unseen above the plane
            p.i32(8) = x;
            p.i32(0xc) = y;
            add_pixels(p, 8, 8);
            add_pixels(p, 0xc, 4);
            no_input(p, true);
            p.u8(0x5d) = 0;
            return;
        }
        put_on(e, p, w);
        no_input(p, true);
        const Ent camera = entity_at(p.u64(kCamera));
        if (camera) {
            camera.i32(8) = p.i32(8);
            camera.i32(0xc) = p.i32(0xc);
            camera.i32(0xf8) += static_cast<std::int64_t>(w.screen(8))*16;
            zone.i32(0x160) += static_cast<std::int64_t>(w.screen(8))*8;
            w.camera_free();
            w.each(kBoundsMarker, true, [&](Ent m) {
                if (m.i32(kMarkerType)!=kMarkerCamera||m.u8(0x90)!=2) return true;
                camera.i32(0xfc) = m.i16(0xe);
                camera.i32(0x100) = w.screen(0xc)+m.i16(0xe);
                camera.i32(0xc) = m.i32(0xc);
                pixels(camera, 0xc, w.screen(0x14)/2+m.i16(0xe));
                w.follow(camera);
                camera.u64(0x70) = e.address();
                return false;
            });
        }
        const std::int32_t to_middle = w.screen(8)/2*0x200;
        e.i32(0x18) = (static_cast<std::int32_t>(static_cast<std::uint32_t>(to_middle-(who(w)==1 ? 0x6800 : 0x14000)) >> 16)+12)*0x10000;
        e.i32(0x1c) = 0x60000;
        e.i32(kAnchorSpeed) = 0x90000;
        e.i32(kAnchorSpeed+4) = 0;
        e.i32(kKept) = 0xc0000;
        const std::int32_t from_x = e.i32(kX), from_y = e.i32(kY);
        pixels(e, kX, w.screen(0)-0x30);
        add_pixels(e, kY, -(w.screen(0x14)+w.screen(0xc)/3));
        p.i32(8) += static_cast<std::int64_t>(e.i32(kX))-from_x;
        p.i32(0xc) += static_cast<std::int64_t>(e.i32(kY))-from_y;
        add_pixels(e, kAnchorX, 0x40);
        e.i32(8) = e.i32(kAnchorX);
        e.i32(0xc) = e.i32(kAnchorY);
        if (who(w)==2) {
            add_pixels(p, 8, 0x940);
            if (camera) add_pixels(camera, 8, 0x940);
            p.u8(0x5d) = 0;
        } else if (who(w)==8) {
            p.i32(0x2ac) = 1;
            set_state(p, 0x100, 0);
        }
        x = p.i32(8);
        y = p.i32(0xc);
    });
    set_state(e, 0x60, kStart);
    if (who(w)==2) {
        add_pixels(e, kX, 0x940);
        add_pixels(e, kAnchorX, 0x940);
    } else {
        w.each(kInvisibleBlock, true, [](Ent b) {
            if (b.i32(0x84)!=0&&b.i32(0x88)!=0&&b.i32(0x8c)!=0&&b.i32(0x90)!=0) b.u8(0x54) = 0;
        });
    }
    w.ani_tiles(8, 2, 0);
    w.act_clear_flag() = 1;
}

/** the plane comes down into the picture. */
template <class W> inline void start(Ent e, W& w) {
    const Ent p = w.entity(0);
    move(e);
    e.i32(0x1c) += -0x1800;
    if (e.i32(0x1c)<=0) {
        e.i32(0x18) = static_cast<std::int32_t>(e.i32(kKept));
        e.i32(kAnchorSpeed) = static_cast<std::int32_t>(e.i32(kKept));
        start_bob(e);
        set_state(e, 0x60, who(w)==1 ? kWaitAndJump : kSelfCrossBoundary);
    }
    go_around(e, w);
    put_on(e, p, w);
}
/** after four half waves Sonic jumps off. */
template <class W> inline void wait_and_jump(Ent e, W& w) {
    const Ent p = w.entity(0);
    move(e);
    bob(e);
    if (e.u8(kBobTurns)==4) {
        p.i32(8) += e.i32(0x18);
        p.i32(0x50) = 0;
        p.i32(0x18) = 0x100000;
        p.i32(0x1c) = -0x40000;
        p.i32(0x2b8) = 1;
        p.i32(0x2bc) = 1;
        w.anim(p, kBodySprite, p.u16(kSprites), 0xf, true, 0);
        e.i32(kBobSpeed) = wrap(-static_cast<std::int64_t>(e.i32(kBobLimit)));
        e.i32(kTimer) = 0;
        e.i32(kBobUp) = e.i32(kBobUp)==0;
        e.u8(kBobTurns) += 1;
        set_state(e, 0x60, kCatchAndTransform);
        if (w.st(kTornado).i32(kSkipped)==0) w.play(w.player_sfx(0x124c));
    }
    go_around(e, w);
}
/** he falls behind to the screen's left edge, turns super there and is off after 80 frames. */
template <class W> inline void catch_and_transform(Ent e, W& w) {
    const Ent p = w.entity(0);
    move(e);
    if (p.i32(0x18)<=0xa0000) p.i32(0x18) += -0x3800;
    const std::int32_t low = wrap(static_cast<std::int64_t>(w.screen(0xc)-0x30+w.screen(4))*0x10000);
    if (p.i32(0xc)>=low) {
        p.i32(0x1c) = 0;
        p.i32(0xc) = low;
    }
    const std::int32_t left = wrap(static_cast<std::int64_t>(w.screen(0)-0x14)*0x10000);
    if (p.i32(8)<=left) {
        p.i32(8) = left;
        add_pixels(p, 8, -0x14);
        p.i32(0x18) = 0;
        e.i32(kTimer) += 1;
        if (e.i32(kTimer)==10) {
            if (w.st(kTornado).i32(kSkipped)==0)
                w.play_at(w.player_sfx(0x127a), static_cast<std::int16_t>(w.screen(0x10)/4+w.screen(0)), static_cast<std::int16_t>(w.screen(0x14)+w.screen(4)));
            p.i32(0xd0) = 99;
            start_super(p, true, 3, w);
            p.i32(0x3a4) = 0;
        }
        if (e.i32(kTimer)>=80) {
            p.i32(0x1c) = 0;
            p.i32(0x18) = wrap(static_cast<std::int64_t>(e.i32(kAnchorSpeed))+0x40000);
            w.anim(p, kBodySprite, p.u16(kSprites), 0xb, true, 0);
            p.u16(kBodySprite+0x10) = static_cast<std::uint16_t>(p.u16(kBodySprite+0x10)/2);
            set_state(p, 0x120, kGravityOff);
            p.i32(0x308) = 0;
            p.i32(0x2bc) = 0;
            no_input(p, false);
            add_pixels(p, 8, 0x14);
            set_state(e, 0x60, kFlyPast);
        }
    }
    bob(e);
    go_around(e, w);
}
/** Super Sonic out of the picture on the right; the camera speeds up. */
template <class W> inline void fly_past(Ent e, W& w) {
    const Ent p = w.entity(0);
    set_state(p, 0x120, kGravityOff);
    move(e);
    if (p.i32(8)>=wrap(static_cast<std::int64_t>(w.screen(8)+0x60+w.screen(0))*0x10000)) {
        e.i32(kAnchorSpeed) = wrap(static_cast<std::int64_t>(p.i32(0x18))+0x40000);
        set_state(e, 0x60, kCameraCatchUp);
    }
    wake(e, w);
    bob(e);
    go_around(e, w);
}
/** until it has him, a little ahead. */
template <class W> inline void camera_catch_up(Ent e, W& w) {
    const Ent p = w.entity(0);
    set_state(p, 0x120, kGravityOff);
    move(e);
    if (w.screen(0x10)+2*p.i16(0x1a)+w.screen(0)>=p.i16(0xa)) {
        e.i32(kAnchorSpeed) = static_cast<std::int32_t>(p.i32(0x18));
        e.i32(kAnchorX) = p.i32(8)&~0xffff;
        set_state(e, 0x60, kPlayerCrossBoundary);
    }
    wake(e, w);
    bob(e);
    go_around(e, w);
}
/** at the island's marker the camera is Sonic's, and the plane is the one to come. */
template <class W> inline void player_cross_boundary(Ent e, W& w) {
    const Ent p = w.entity(0);
    set_state(p, 0x120, kGravityOff);
    move(e);
    if (e.i32(kLoop)!=0)
        w.each(kBoundsMarker, true, [&](Ent m) {
            if (m.i32(kMarkerType)!=kMarkerIsland||p.i32(8)<m.i32(8)) return true;
            if (p.u64(kCamera)!=0) entity_at(p.u64(kCamera)).u64(0x70) = p.address();
            e.i32(kOverSea) = 1;
            e.u8(kBobTurns) = 0;
            set_state(e, 0x60, kSelfCrossBoundary);
            w.music_transition(5, 0.0175f);
            return false;
        });
    wake(e, w);
    bob(e);
    go_around(e, w);
}
/** the plane itself comes to the marker. */
template <class W> inline void self_cross_boundary(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (who(w)==1) set_state(p, 0x120, kGravityOff);
    if (who(w)==8) set_state(p, 0x100, 0);
    move(e);
    if (e.i32(0x1c)>=0)
        w.each(kBoundsMarker, true, [&](Ent m) {
            const std::int32_t x = m.i32(8);
            if (m.i32(kMarkerType)!=kMarkerIsland||e.i32(8)>=x||e.i32(8)<wrap(static_cast<std::int64_t>(x)-0xc000000)) return true;
            e.i32(0x1c) = 0;
            e.i32(kTimer) = 0;
            e.i32(kOverSea) = 1;
            e.i32(kOvertaken) = 0;
            if (who(w)==2||who(w)==8) e.i32(kAnchorSpeed) += -0x8000;
            p.i32(0x31c) = -32;
            set_state(e, 0x60, kDescend);
            return false;
        });
    wake(e, w);
    bob(e);
    go_around(e, w);
}
/** The camera moves ahead of Super Sonic by @p on, every other frame from the 32nd on. */
template <class W> inline void lead_camera(Ent p, bool on, W& w) {
    const std::int32_t count = p.i32(0x31c);
    if (count>=0&&(count&1)==0&&on) entity_at(p.u64(kCamera)).i32(0xac) += (w.screen(8)-0x13f)/105;
    p.i32(0x31c) += 1;
}
/** down to the water. */
template <class W> inline void descend(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (who(w)==1) {
        set_state(p, 0x120, kGravityOff);
        lead_camera(p, true, w);
    }
    move(e);
    e.i32(kY) += 0x8000;
    if ((who(w)==2||who(w)==8)&&e.i32(kOvertaken)==0&&w.screen(0)-0x20+w.screen(0x10)<=e.i16(0xa)) {
        e.i32(kAnchorSpeed) = static_cast<std::int32_t>(e.i32(0x18));
        e.i32(kOvertaken) = 1;
        e.u8(0x57) = static_cast<std::uint8_t>(p.u8(0x57)+1);
    }
    const std::int32_t water = w.zone().i32(0x180);
    if (e.i16(kY+2)>=water-0x1c) {
        e.i32(kY) = wrap(static_cast<std::int64_t>(water-0x1c)*0x10000);
        const std::int32_t count = e.i32(kTimer);
        e.i32(kTimer) += 1;
        if (count%6==0) bottom_splash(p, p, true, w);
    }
    if (e.i32(kLoop)!=0)
        w.each(kBoundsMarker, true, [&](Ent m) {
            if (m.i32(kMarkerType)!=kMarkerIsland||e.i32(8)<wrap(static_cast<std::int64_t>(m.i32(8))+0x800000)) return true;
            e.i32(0x1c) = 0;
            e.i32(kStill) = 1;
            e.i32(kWheels+8) = 0;
            set_state(e, 0x60, kLand);
            return false;
        });
    wake(e, w);
    go_around(e, w);
}
/** The plane on the water: slower and slower, on the ground below it. */
template <class W> inline void glide(Ent e, W& w) {
    if (e.i32(0x18)>0) {
        e.i32(0x18) += -0xe00;
        if (e.i32(0x18)<=0) e.i32(0x18) = 0;
        e.i32(kAnchorSpeed) = static_cast<std::int32_t>(e.i32(0x18));
        e.i32(kAnchorSpeed+4) = static_cast<std::int32_t>(e.i32(0x1c));
    }
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    e.i32(8) = static_cast<std::int32_t>(e.i32(kX));
    e.i32(0xc) = static_cast<std::int32_t>(e.i32(kY));
    w.tile_collision(e, w.zone().u8(0x240), 0, 0, 0x400000, 0x1c0000, true);
    e.i32(kX) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kY) = static_cast<std::int32_t>(e.i32(0xc));
    e.i32(8) = x;
    e.i32(0xc) = y;
}
/** and when it is slow the others leap off. */
template <class W> inline void land(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (who(w)==1) {
        set_state(p, 0x120, kGravityOff);
        std::int32_t end = 0;
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(kMarkerType)==kMarkerIsland) end = wrap(static_cast<std::int64_t>(m.i32(0x94))+m.i32(8));
        });
        if (w.screen(0)+w.screen(8)<(end >> 16)) lead_camera(p, p.i32(0x18)>0, w);
    }
    move(e);
    glide(e, w);
    if (e.i16(0x1a)>=2) {
        const std::int32_t count = e.i32(kTimer);
        e.i32(kTimer) += 1;
        if (count%4==0) bottom_splash(e, p, false, w);
    }
    if (e.i32(0x18)<0x1aaaa) {
        if (who(w)==2||who(w)==8) {
            if (who(w)==8) {
                p.i32(0x2ac) = 0;
                leap(e, w.entity(1), w);
            }
            e.i32(kRiderGone) = 1;
            leap(e, p, w);
        } else {
            w.each(kPlayer, true, [&](Ent q) {
                if (q.i32(kSidekick)==0) return;
                e.i32(kRiderGone) = 1;
                q.u8(0x5d) = 1;
                q.u8(0x54) = 2;
                no_input(q, true);
                q.i32(kSidekick) = 2;
                w.zone().i32(0x1e0) = 0;
                w.zone().i32(0x1e4) = 0;
                q.i32(8) = wrap(static_cast<std::int64_t>(e.i32(8))+e.i32(0x18));
                q.i32(0x50) = 0;
                q.i32(0x18) = 0xce000;
                q.i32(0x1c) = -0x60000;
                q.i32(0x2b8) = 1;
                q.i32(0x2bc) = 1;
                w.anim(q, kBodySprite, q.u16(kSprites), 0xf, true, 0);
            });
        }
        set_state(e, 0x60, kSlow);
    }
    go_around(e, w);
}
/** Tails (as the player) goes on ashore, where the act starts; for Sonic Knuckles' part does that. */
template <class W> inline void slow(Ent e, W& w) {
    const Ent p = w.entity(0);
    const auto zone = w.zone();
    move(e);
    zone.i32(0x1e0) = 0;
    zone.i32(0x1e4) = 0;
    glide(e, w);
    const int players = who(w);
    bool over;
    if (players!=2) free_sidekicks(w);
    if (players==2||players==8) {
        const Ent camera = entity_at(p.u64(kCamera));
        p.i32(0x2b8) = 0;
        if (camera&&p.i32(0x50)!=0&&camera.i32(0xac)>0&&(zone.i32(0x14c)&1)==0) camera.i32(0xac) += -1;
        over = false;
        w.each(kBoundsMarker, false, [&](Ent m) {
            if (m.i32(kMarkerType)!=kMarkerPlay||p.i16(0xa)<m.i16(0xa)+w.screen(0x10)-m.i16(0x96)) return;
            w.each(kPlayer, true, [&](Ent q) {
                no_input(q, false);
                w.restore_input(q);
            });
            over = true;
        });
        if (over) {
            w.pause_allowed() = 0;
            w.act_clear_flag() = 0;
            start_act(w);
            w.ani_tiles(8, 1, 0);
        }
    } else {
        over = e.i32(0x18)<=0;
    }
    if (over) {
        e.i32(0x18) = 0;
        e.i32(0x1c) = 0;
        set_state(e, 0x60, 0);
        for (const char* name : kSeaLayers) {
            const int layer = w.layer_named(name);
            if (layer>=0) w.layer_group(layer, 0x10);
        }
        e.u8(0x54) = 4;
    }
}

template <class W> inline void run_state(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kInit: init(e, w); break;
        case kStart: start(e, w); break;
        case kWaitAndJump: wait_and_jump(e, w); break;
        case kCatchAndTransform: catch_and_transform(e, w); break;
        case kFlyPast: fly_past(e, w); break;
        case kCameraCatchUp: camera_catch_up(e, w); break;
        case kPlayerCrossBoundary: player_cross_boundary(e, w); break;
        case kSelfCrossBoundary: self_cross_boundary(e, w); break;
        case kDescend: descend(e, w); break;
        case kLand: land(e, w); break;
        case kSlow: slow(e, w); break;
        default: break;
    }
}

/** The first frame of the plane's size ('0', '1', '2') in the animation at @p off, or the @p next one; false if there is
 * none. */
template <class W> inline bool size_frame(Ent e, int off, W& w, int next = 0) {
    const std::uint16_t want = w.st(kTornado).u16(kSizes+2*e.u8(kSize));
    for (int i = 0, n = e.u16(off+0x16); i<n; ++i) {
        e.i32(off+8) = i;
        if (w.frame_char(e, off, i)!=want) continue;
        w.anim(e, off, w.st(kTornado).u16(kFrames), e.u16(off+0xc), true, i+next);
        return true;
    }
    return false;
}

template <class W> inline void create(Ent e, int data, W& w) {
    if (!w.in_game()) return;
    const std::int32_t type = e.i8(kType);
    e.i32(kType) = 0x13;
    e.u8(0x95) = 0;
    w.platform_create(e);
    e.i32(kType) = data!=0 ? data : type;
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    e.u8(0x5b) = 1;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = w.zone().u8(0x25e);
    e.i32(kAnchorX) = static_cast<std::int32_t>(e.i32(8));
    e.i32(kAnchorY) = static_cast<std::int32_t>(e.i32(0xc));
    if (e.i32(kType)==0) set_state(e, 0x60, kInit);
    e.i32(kStill) = 0;
    e.i32(kRiderGone) = 0;
    e.i32(kExtraGone) = 1;
    // the parts.
    const int frames = w.st(kTornado).u16(kFrames);
    constexpr int parts[5] = {kBody, kPilotSprite, kPropeller, kWheels, kExtra};
    for (int i = 0; i<5; ++i) {
        w.anim(e, parts[i], frames, i, true, 0);
        size_frame(e, parts[i], w);
    }
    int rider = e.u8(kPilot)+4;
    if (e.u8(kPilot)==0) rider = who(w)==2||who(w)==4 ? (w.is_folder("3K_AIZ1") ? 6 : 5) : 6;
    w.anim(e, kRider, frames, rider, true, 0);
    size_frame(e, kRider, w);
}

template <class W> inline void update(Ent e, W& w) {
    const Static st = w.st(kTornado);
    if (w.entity(0).u64(0x290)==kNoInput&&st.i32(kSkipped)==0&&(w.start_pressed()||st.i32(kSkip)!=0)) {
        w.stop(st.u16(kSfxWind));
        w.fade_out(10, 0);
        if (w.music_ref(0x250)==-1) w.music_fade(0.035f);
        w.music_ref(0x250) = -1;
        if (w.music_ref(0x24c)==0) w.scene(kSceneMusicKept) = 1;
        st.i32(kSkipped) = 1;
        st.i32(kSkip) = 1;
    }
    if (e.u64(0x60)!=0) w.platform_update(e);
    e.i32(kPilotSprite+8) = e.u8(0x56)+2*e.u8(kSize);
    auto turn = [&](int off, int next) {
        w.process(e, off);
        if (w.frame_char(e, off, e.i32(off+8))!=st.u16(kSizes+2*e.u8(kSize))&&size_frame(e, off, w, next)) w.process(e, off);
    };
    turn(kPropeller, 0);
    if (e.i32(kStill)==0) turn(kWheels, 1);   // the original gives the frame after the one it found
}
template <class W> inline void static_update(W& w) {
    if (w.zone().i32(0x14c)!=3) return;
    w.st(kTornado).i32(kSkipped) = 0;
    w.st(kTornado).i32(kSkip) = 0;
}

template <class W> inline void draw(Ent e, W& w) {
    const std::int32_t x = e.i32(kX), y = e.i32(kY);
    auto by = [](std::int32_t v, int px) { return wrap((static_cast<std::int64_t>(static_cast<std::int16_t>((v >> 16)+px))*0x10000)|(v&0xffff)); };
    const Box b = w.hitbox(e, kBody, 1);
    if (e.i32(kRiderGone)==0) w.draw_at(e, kRider, by(x, b.left), by(y, b.top));
    if (e.i32(kExtraGone)==0) w.draw_at(e, kExtra, wrap(static_cast<std::int64_t>(x)+e.i32(0x1a8)), wrap(static_cast<std::int64_t>(y)+e.i32(0x1ac)));
    w.draw_at(e, kWheels, by(x, b.right), by(y, b.bottom));
    w.draw_at(e, kBody, x, y);
    const std::uint8_t direction = e.u8(0x56);
    e.u8(0x56) = 0;
    w.draw_at(e, kPilotSprite, x, y);
    e.u8(0x56) = direction;
    w.draw_at(e, kPropeller, x, y);
}

template <class W> inline void stage_load(W& w) {
    const Static st = w.st(kTornado);
    st.u16(kFrames) = w.sprites_of("3K_Cutscenes/Tornado.bin");
    st.u16(kSfxWind) = w.sfx("Stage/Wind.wav");
}
inline void static_load(Static st) {
    st.i32(kSkipped) = 0;
    st.i32(kSkip) = 0;
    st.i32(0x10) = 0x300000;
    st.i32(0x14) = 0x320031;
}

}  // namespace s3k_intro
