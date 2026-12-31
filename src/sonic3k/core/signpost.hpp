// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "object_collision.hpp"
#include "player_state_air.hpp"

namespace s3k_signpost {

using s3k_object_collision::Hitbox;
using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInitDelay = 0x1f5b30, kStateFall = 0x1f5150, kStateLanded = 0x1f5440,
                        kStateDone = 0x1f55b0, kStateFakeFalling = 0x1f56d0;
constexpr std::uint64_t kSparkleS3K = 0x1f54f0;    // the Ring's state, this object's
constexpr std::uint64_t kRingSparkle = 0x1f0090, kRingDrawSparkle = 0x1ee3d0;   // the Ring's own
constexpr std::uint64_t kItemBoxFalling = 0x1d4320;
constexpr float kMusicFade = 0.00875f;
constexpr std::int32_t kFoot = 0x180000;           // its floor and walls: 24 px from the middle

/** The SignPost's animators. */
enum Part { kPlate = 0xc8, kLeader = 0xe8, kSide = 0x108, kBack = 0x128, kFront = 0x148 };

struct SignPost {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t landed = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::uint8_t type = 0;
    std::int32_t size_x = 0, size_y = 0;
    std::int32_t offset_x = 0, offset_y = 0;
    std::int32_t extend_top = 0;
    std::int32_t extend_bottom = 0;
    std::int32_t timer = 0;
    std::int32_t spins = 0;
    std::int32_t spin_accel = 0;
    std::int32_t spin_speed = 0;
    std::int32_t sparkle = 0;
    std::int32_t boxes = 0;
    std::int32_t plate_frame = 0;
    std::uint16_t plate_speed = 0;
    std::int32_t debug = 0;
};

/** The player's part the bump reads. */
struct SignPlayer {
    std::int32_t x = 0;
    std::int32_t vel_y = 0;
    std::int32_t on_ground = 0;
    std::uint16_t animation = 0;
};

/** The Ring entity of a sparkle. */
struct SparkleRing {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw;
    std::int32_t timer = 0;
    std::int32_t last_frame = 0;
    std::int32_t sign_group = 0;
    std::int32_t home_x = 0, home_x2 = 0;
    std::uint16_t animation = 0;
    std::uint16_t speed = 0;
    std::uint16_t frame_count = 0;
};

/** The ItemBox's part a sign on a hidden monitor sets. */
struct SignItemBox {
    std::int32_t vel_y = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    std::int32_t is_falling = 0;
    std::int32_t hidden = 0;
};

struct SignPostStatic {
    std::uint16_t frames = 0;
    Hitbox bump;
    Hitbox foot;
    std::uint16_t sfx_sign = 0;
    std::uint16_t sfx_sign_2p = 0;
    std::uint16_t sfx_twinkle = 0;
    std::uint16_t sfx_bounce = 0;
    std::uint16_t sfx_slide = 0;
};

struct Context {
    SignPostStatic* st = nullptr;
    bool in_editor = false;
    std::int32_t mode = 0;                // the scene's +0: 2 time attack, 3 competition
    std::int32_t characters = 1;          // the scene's +4, the leader in the low byte
    std::int32_t ring_style = 4;
    std::int32_t spin_plate = 0;
    std::int32_t mode_350c = 0;
    std::int32_t mode_3510 = 0;
    std::int32_t screen_x = 0, screen_y = 0, screen_width = 0;
    std::uint8_t layers = 0;
    std::int32_t zone_timer = 0;
    std::uint8_t group_25e = 0, group_25f = 0;
    StateSlot* zone_state = nullptr;
    std::int32_t* scene_18 = nullptr;
    std::int32_t* scene_c30b8 = nullptr;
    std::int32_t* scene_b2cac = nullptr;
    std::int32_t* scene_b2cb0 = nullptr;
};

namespace detail {
constexpr std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
constexpr std::int32_t neg(std::int32_t a) { return static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(a)); }
constexpr std::int32_t shl(std::int32_t a, int n) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<n); }
constexpr std::int32_t abs(std::int32_t a) { return a<0 ? neg(a) : a; }
constexpr std::int32_t min(std::int32_t a, std::int32_t b) { return a<b ? a : b; }
constexpr std::int32_t max(std::int32_t a, std::int32_t b) { return a>b ? a : b; }
}  // namespace detail

/** the leader's plate, by the scene's characters. */
constexpr std::uint16_t leader_animation(std::int32_t characters) {
    switch (characters&0xff) {
        case 2: return 1;
        case 4: return 2;
        case 8: return 8;
        case 0x10: return 3;
        case 0x20: return 4;
        default: return 0;
    }
}

/** Engine: load_frames(path), get_sfx(path). */
template <class Engine>
inline void stage_load(SignPostStatic& s, std::int32_t ring_style, Engine& eng) {
    switch (ring_style) {
        case 0: case 1: s.frames = eng.load_frames("S1_Global/SignPost.bin"); break;
        case 2: s.frames = eng.load_frames("S2_Global/SignPost.bin"); break;
        case 3: s.frames = eng.load_frames("Global/SignPost.bin"); break;
        case 4: case 5: s.frames = eng.load_frames("3K_Global/SignPost.bin"); break;
        default: break;
    }
    s.bump.left = -24, s.bump.top = -22, s.bump.right = 24, s.bump.bottom = 8;
    s.foot.left = -8, s.foot.top = 20, s.foot.right = 8, s.foot.bottom = 24;
    s.sfx_sign = eng.get_sfx("Global/SignPost.wav");
    s.sfx_sign_2p = eng.get_sfx("Global/SignPost2p.wav");
    s.sfx_twinkle = eng.get_sfx("Global/Twinkle.wav");
    s.sfx_bounce = eng.get_sfx("Global/BubbleBounce.wav");
    s.sfx_slide = eng.get_sfx("Global/Slide.wav");
}

template <class Engine>
inline void create(SignPost& e, std::uint64_t data, const Context& c, Engine& eng) {
    using namespace detail;
    if (e.size_x==0) e.size_x = 0x2000000;
    if (e.size_y==0) e.size_y = 0xf00000;
    if (e.extend_top==0) e.extend_top = 0x78;
    if (e.extend_bottom==0) e.extend_bottom = 0x78;
    if (c.in_editor) return;
    if (c.mode==2) return eng.reset(e);
    const std::uint16_t frames = c.st->frames;
    const std::uint16_t eggman = c.mode_350c!=0&&c.mode_3510!=0 ? 9 : 7;
    if (c.spin_plate==1) eng.set_animation(e, kPlate, frames, 5, true, 0);
    else eng.set_animation(e, kPlate, frames, eggman, true, e.type==3 ? 4 : 3);
    eng.set_animation(e, kLeader, frames, leader_animation(c.characters), true, 0);
    eng.set_animation(e, kBack, frames, 6, true, 0);
    eng.set_animation(e, kSide, frames, 6, true, 1);
    eng.set_animation(e, kFront, frames, 6, true, 2);
    e.range_x = 0x400000;
    e.range_y = 0x400000;
    if (c.mode==3) {
        const std::int32_t sx = e.size_x>>1, sy = e.size_y>>1;
        const std::int32_t top = min(neg(shl(e.extend_top, 16)), add(e.offset_y, neg(sy)));
        const std::int32_t bottom = min(shl(e.extend_bottom, 16), add(e.offset_y, sy));
        e.range_x = add(e.range_x, max(abs(add(e.offset_x, neg(sx))), add(e.offset_x, sx)));
        e.range_y = add(e.range_y, max(abs(top), bottom));
    }
    e.visible = 1;
    e.draw_group = c.group_25e;
    e.spin_accel = 0x3000;
    e.spins = 8;
    e.spin_speed = 0x10000;
    e.scale_y = 0x200;
    if (data!=0) e.type = static_cast<std::uint8_t>(data);
    switch (e.type) {
        case 1:
            if (c.mode==3) return eng.reset(e);
            e.active = 5;
            state_set(e.state, 0);
            break;
        case 2:
            if (c.mode!=3) return eng.reset(e);
            e.active = 4;
            state_set(e.state, kStateInitDelay);
            break;
        case 3:
            e.active = 4;
            state_set(e.state, kStateDone);
            break;
        default:
            if (c.mode==3) return eng.reset(e);
            e.active = 4;
            state_set(e.state, kStateInitDelay);
            eng.set_animation(e, kPlate, frames, eggman, true, 0);
            break;
    }
}

/** a sign dropped above the screen at x. Engine: create() a sign of type 1, frame_height(e, part),
 * leader_group() player 1's draw group, play_sfx(sfx). */
template <class Engine>
inline void drop(std::int32_t x, const Context& c, Engine& eng) {
    SignPost& e = eng.create();
    e.x = x;
    const std::int32_t up = eng.frame_height(e, kFront)/2+eng.frame_height(e, kLeader)/2;
    e.y = static_cast<std::int32_t>((static_cast<std::uint32_t>(e.y)&0xffffu)|
                                    static_cast<std::uint32_t>(c.screen_y-up)<<16);
    state_set(e.state, kStateFall);
    e.active = 2;
    eng.play_sfx(c.st->sfx_twinkle);
    e.draw_group = static_cast<std::uint8_t>(eng.leader_group()-1);
}

/** Engine: rand(min, max), create_ring(x, y), ring_animation(ring, animation) from the Ring's frames. */
template <class Engine>
inline void sparkles(SignPost& e, const Context& c, Engine& eng) {
    if ((c.zone_timer&3)!=0) return;
    if (c.ring_style==4) {
        const std::int32_t dy = detail::shl(eng.rand(-16, 16), 16);
        SparkleRing& r = eng.create_ring(e.x, detail::add(e.y, dy));
        state_set(r.state, kSparkleS3K);
        state_set(r.draw, kRingDrawSparkle);
        r.active = 2;
        r.visible = 1;
        r.sign_group = e.draw_group;
        r.draw_group = static_cast<std::uint8_t>(e.draw_group>0 ? e.draw_group-1 : 0);
        eng.ring_animation(r, 2);
        r.vel_x = 0x100000;
        r.timer = 0x20;
        r.last_frame = r.frame_count-1;
        r.home_x = r.x;
        r.home_x2 = r.x;
        return;
    }
    const std::int32_t dy = eng.rand(-0x200000, 0x80000);
    const std::int32_t dx = eng.rand(-0x180000, 0x180000);
    SparkleRing& r = eng.create_ring(detail::add(e.x, dx), detail::add(e.y, dy));
    state_set(r.state, kRingSparkle);
    state_set(r.draw, kRingDrawSparkle);
    r.active = 2;
    r.visible = 0;
    if (c.ring_style==3) {
        eng.ring_animation(r, static_cast<std::uint16_t>(e.sparkle+2));
        std::int32_t count = r.frame_count;
        if (r.animation==2) {
            r.alpha = 0xe0;
            count >>= 1;
        }
        r.last_frame = count-1;
        r.speed = 6;
        e.sparkle = detail::add(e.sparkle, 1)%3;
        return;
    }
    r.draw_group = e.draw_group==1 ? 1 : c.group_25f;
    eng.ring_animation(r, 2);
    r.timer = 0;
    r.last_frame = r.frame_count-1;
}

/** on the sparkle's Ring entity. Engine: animate_ring(r), reset_ring(r). */
template <class Engine>
inline void state_sparkle(SparkleRing& r, const Context& c, Engine& eng) {
    r.vel_x = detail::add(r.vel_x, r.x<r.home_x ? 0x40000 : -0x40000);
    if (r.vel_x>0) r.draw_group = static_cast<std::uint8_t>(detail::max(detail::add(r.sign_group, -1), 0));
    else r.draw_group = static_cast<std::uint8_t>(detail::min(detail::add(r.sign_group, 1), c.group_25f));
    r.x = detail::add(r.x, r.vel_x);
    r.y = detail::add(r.y, r.vel_y);
    eng.animate_ring(r);
    r.timer = detail::add(r.timer, -1);
    if (r.timer<0) eng.reset_ring(r);
}

template <class Engine>
inline void bump(SignPost& e, const Context& c, Engine& eng) {
    eng.for_each_active_player([&](SignPlayer& p) {
        if (e.vel_y<0||p.vel_y>=0||p.on_ground!=0) return;
        bool hit = false;
        if (p.animation==0xf) hit = eng.touch(p, e, c.st->bump);
        else if (p.animation==0x46) hit = eng.touch_tail(p, e, c.st->bump);
        if (!hit) return;
        e.vel_x = detail::add(e.x, detail::neg(p.x))>>4;
        e.vel_y = -0x20000;
        eng.play_sfx(c.st->sfx_twinkle);
        eng.score_bonus(e);
        eng.give_score(p, 100);
    });
}

/** Its floor, on both planes. Engine: tile_collision(e, layers, mode, plane, xoff, yoff, set). */
template <class Engine>
inline bool on_floor(SignPost& e, const Context& c, Engine& eng) {
    return eng.tile_collision(e, c.layers, 0, 0, 0, kFoot, true)||eng.tile_collision(e, c.layers, 0, 1, 0, kFoot, true);
}

/** Engine: animate(e, part), for_each_active_item_box(f), touch_item_box(box, e, foot),
 * music_fade_out(speed). */
template <class Engine>
inline void state_fall(SignPost& e, const Context& c, Engine& eng) {
    sparkles(e, c, eng);
    bump(e, c, eng);
    e.vel_y = detail::add(e.vel_y, 0xc00);
    e.x = detail::add(e.x, e.vel_x);
    e.y = detail::add(e.y, e.vel_y);
    eng.animate(e, kPlate);
    bool wall;
    if (e.vel_x<0)
        wall = e.x<detail::shl(detail::add(c.screen_x, 0x20), 16)||
               eng.tile_collision(e, c.layers, 3, 0, -kFoot, 0, true);
    else
        wall = e.x>detail::shl(detail::add(detail::add(c.screen_width, -0x20), c.screen_x), 16)||
               eng.tile_collision(e, c.layers, 1, 0, kFoot, 0, true);
    if (wall) e.vel_x = detail::neg(e.vel_x);
    if (!on_floor(e, c, eng)) return;
    eng.for_each_active_item_box([&](SignItemBox& b) {
        if (b.hidden!=1||!eng.touch_item_box(b, e, c.st->foot)) return;
        eng.play_sfx(c.st->sfx_bounce);
        b.vel_y = -0x50000;
        b.hidden = 0;
        b.is_falling = 1;
        state_set(b.state, kItemBoxFalling);
        b.draw_group = static_cast<std::uint8_t>(e.draw_group+1);
        e.vel_y = -0x20000;
        e.boxes = detail::add(e.boxes, 1);
    });
    if (e.vel_y<0) return;
    eng.play_sfx(c.st->sfx_slide);
    e.vel_y = 0;
    eng.music_fade_out(kMusicFade);
    state_set(e.state, kStateLanded);
}

/** Engine: victory() the players' pose, start_act_clear() an ActClear in slot 0x10. */
template <class Engine>
inline void state_landed(SignPost& e, Engine& eng) {
    e.timer = detail::add(e.timer, 1);
    if (e.timer<0x40) return eng.animate(e, kPlate);
    if (e.landed==0) {
        e.landed = 1;
        e.plate_speed = 0;
        e.plate_frame = 4;
        e.type = 3;
    } else if (e.timer>=0x6b) {
        state_set(e.state, kStateDone);
        eng.start_act_clear();
    }
    eng.victory();
}

template <class Engine>
inline void state_done(SignPost& e, const Context& c, Engine& eng) {
    eng.animate(e, kLeader);
    if (e.debug==1) {
        state_set(*c.zone_state, 0);
        *c.scene_18 = 0;
        *c.scene_c30b8 = 0;
        *c.scene_b2cac = 0;
        *c.scene_b2cb0 = 0;
    }
    if (!on_floor(e, c, eng)) state_set(e.state, kStateFakeFalling);
}

template <class Engine>
inline void state_fake_falling(SignPost& e, const Context& c, Engine& eng) {
    e.active = 2;
    e.y = detail::add(e.y, e.vel_y);
    e.vel_y = detail::add(e.vel_y, 0x3800);
    if (eng.tile_collision(e, c.layers, 0, 0, 0, kFoot, true)&&e.vel_y>=0) {
        e.vel_y = 0;
        state_set(e.state, kStateDone);
    }
    if (!eng.on_screen(e)) eng.reset(e);
}

/** Engine: run_state(e, callback) for the states left out. */
template <class Engine>
inline void update(SignPost& e, const Context& c, Engine& eng) {
    if (e.state.callback==0) return;
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case kStateFall: state_fall(e, c, eng); break;
        case kStateLanded: state_landed(e, eng); break;
        case kStateDone: state_done(e, c, eng); break;
        case kStateFakeFalling: state_fake_falling(e, c, eng); break;
        default: eng.run_state(e, e.state.callback); break;
    }
}

template <class Engine>
inline void draw(SignPost& e, Engine& eng) {
    if (e.state.callback==0) return;
    e.draw_fx = 0;
    eng.draw(e, kBack);
    eng.draw(e, e.plate_frame==4 ? kLeader : kPlate);
    eng.draw(e, kFront);
}

}  // namespace s3k_signpost
