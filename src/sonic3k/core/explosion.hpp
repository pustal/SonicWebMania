// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_climb.hpp"

namespace s3k_explosion {

using s3k_player::Hitbox;

struct ExplosionAnimator {
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t frame_count = 0;
};

struct ExplosionEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t count = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    ExplosionAnimator anim;
    std::int32_t field_80 = 0;
    std::uint8_t type = 0;
    std::uint8_t spawn_type = 0;
    std::uint64_t parent = 0;
    std::int32_t range_x = 0;
    std::int32_t range_y = 0;
    std::int32_t offset_x = 0;
    std::int32_t offset_y = 0;
    std::uint64_t anchor = 0;
    std::int16_t interval = 0;
    std::int16_t timer = 0;
    std::int32_t hurts = 0;
    std::int32_t silent = 0;
    std::int32_t parameter = 0;
    std::uint16_t ani_id = 0;
    std::int32_t sound_id = 0;
    std::int32_t accel_x = 0;
    std::int32_t accel_y = 0;
    std::uint8_t on_screen = 0;
};

/** The entity a spawner or a following explosion is on. */
struct ExplosionParent {
    std::int32_t x = 0, y = 0;
    std::uint16_t class_id = 0;
    std::uint8_t draw_group = 0;
};

/** What the fiery hurt reads and writes of a player. */
struct ExplosionPlayer {
    std::int32_t x = 0;
    std::int32_t vx = 0;
    std::int8_t shield = 0;
    std::uint64_t state = 0;
    std::int32_t invincibility = 0;
    std::int32_t blink = 0;
};

struct ExplosionStatic {
    std::uint16_t frames = 0xffff;
    Hitbox hitbox{};
    std::uint16_t sfx_explosion = 0xffff;
    std::uint16_t sfx_destroy = 0xffff;
    std::int32_t sound_timer = 0;
    std::int32_t chain[7][2] = {{-0x40000, -0x40000}, {0x40000, -0x40000}, {-0x40000, -0x140000}, {0x40000, -0x140000},
                                {-0x80000, -0x1c0000}, {0x80000, -0x1c0000}, {0, -0x240000}};
};

struct ExplosionContext {
    bool in_editor = false;
    std::uint16_t class_id = 0;        // Explosion static +0
    std::uint8_t draw_group_low = 0;
    std::uint8_t draw_group_high = 0;
    std::int32_t screen_x = 0, screen_y = 0;   // the first screen's position (pixels)
    std::int32_t ring_style = 4;
};

constexpr std::uint64_t kPlayerStateDeath = 0x1e7ac0, kPlayerStateDrown = 0x1e7f80, kPlayerStateHurt = 0x1eaa20;

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
// Adds @p d to the pixel (upper) half of @p v.
inline std::int32_t add_px(std::int32_t v, std::int32_t d) {
    const std::uint32_t u = static_cast<std::uint32_t>(v);
    return static_cast<std::int32_t>((u&0xffffu)|(static_cast<std::uint32_t>(static_cast<std::uint16_t>((u>>16)+d))<<16));
}
inline std::int16_t px(std::int32_t v) { return static_cast<std::int16_t>(static_cast<std::uint32_t>(v)>>16); }
inline bool last_frame(const ExplosionAnimator& a) { return a.frame_id==static_cast<std::int32_t>(a.frame_count)-1; }
}  // namespace detail

/** the static's initial values (ExplosionStatic's defaults). */
inline void static_load(ExplosionStatic& s) { s = ExplosionStatic(); }

/** Create. Engine: set_animation(e, frames, animation, force, frame). */
template <class Engine>
inline void create(ExplosionEntity& e, std::uint64_t data, const ExplosionStatic& s, const ExplosionContext& c, Engine& engine) {
    if (c.in_editor) {
        e.type = 10;
        return;
    }
    if (e.type==10) {
        engine.set_animation(e, s.frames, e.ani_id, true, 0);
        e.active = 4;
        e.visible = 0;
        return;
    }
    e.active = 2;
    e.visible = 1;
    e.draw_group = (e.field_80>0&&((e.field_80-1)&2)!=0) ? c.draw_group_high : c.draw_group_low;
    e.parent = 0;
    e.type = static_cast<std::uint8_t>(data);
    e.silent = 0;
    if (e.type<7) engine.set_animation(e, s.frames, e.type, true, 0);
}

/** The explosion sound of the spawners (types 7 to 9): at most once every two frames. */
template <class Engine>
inline void spawn_sound(const ExplosionEntity& e, ExplosionStatic& s, Engine& engine) {
    if (e.silent!=0||e.spawn_type!=2||s.sound_timer<2) return;
    engine.stop_sfx(s.sfx_explosion);
    engine.play_sfx(s.sfx_explosion);
    s.sound_timer = 0;
}

template <class Engine>
inline void spawn_random(ExplosionEntity& e, ExplosionStatic& s, const ExplosionContext& c, Engine& engine) {
    ExplosionEntity& n = engine.create(c.class_id, e.spawn_type, e.x, e.y);
    const std::int32_t rx = detail::px(e.range_x);
    n.x = detail::add_px(n.x, engine.rand(-rx, rx));
    const std::int32_t ry = detail::px(e.range_y);
    n.y = detail::add_px(n.y, engine.rand(-ry, ry));
    n.draw_group = static_cast<std::uint8_t>(e.draw_group+1);
    n.type = e.spawn_type;
    spawn_sound(e, s, engine);
}

/** the fiery hurt. Not with the fire shield, hurt, dead or drowning, invincible or blinking. */
template <class Engine>
inline bool fire_hurt(ExplosionPlayer& p, const ExplosionEntity& e, Engine& engine) {
    if (p.shield==3||p.state==kPlayerStateHurt||p.state==kPlayerStateDeath||p.state==kPlayerStateDrown) return false;
    if (p.invincibility!=0||p.blink!=0) return false;
    p.vx = p.x<=e.x ? -0x20000 : 0x20000;
    engine.hurt(p);
    return true;
}

/** A hurting explosion's players: each the active iterator gives (Player class) that touches it gets the fiery hurt. Engine: for_each_player(f), touch(p, e, hitbox), hurt(p). */
template <class Engine>
inline void hurt_players(ExplosionEntity& e, const ExplosionStatic& s, Engine& engine) {
    if (e.hurts==0) return;
    engine.for_each_player([&](ExplosionPlayer& p) {
        if (engine.touch(p, e, s.hitbox)==1) fire_hurt(p, e, engine);
    });
}

template <class Engine>
inline void update(ExplosionEntity& e, ExplosionStatic& s, const ExplosionContext& c, Engine& engine) {
    using detail::add;
    switch (e.type) {
    case 5:
        if (e.timer>0) {
            --e.timer;
            e.visible = 0;
            if (e.timer!=0) return;
            e.visible = 1;
        }
        e.x = add(e.x, e.vx);
        e.y = add(e.y, e.vy);
        engine.process_animation(e);
        if (engine.frame_id(e)==0x31) {
            e.vy = add(e.vy, -0x8000);
            return;
        }
        break;
    case 6:
        return;
    case 7:
        --e.timer;
        if (e.parent!=0) {
            ExplosionParent* p = engine.parent(e.parent);
            if (p->class_id==0) {
                engine.reset_self(e);
                return;
            }
            e.x = add(e.offset_x, p->x);
            e.y = add(e.offset_y, p->y);
            if (e.on_screen==1) {
                e.x = add(static_cast<std::int32_t>(static_cast<std::uint32_t>(c.screen_x)<<16), e.x);
                e.y = add(e.y, static_cast<std::int32_t>(static_cast<std::uint32_t>(c.screen_y)<<16));
            }
        }
        if (e.timer%e.interval==0) spawn_random(e, s, c, engine);
        if (e.timer>0) return;
        engine.reset_self(e);
        return;
    case 8:
        ++e.timer;
        if (e.timer%4==0) {
            ExplosionEntity& n = engine.create(c.class_id, 2, e.x, e.y);
            n.x = add(n.x, s.chain[e.interval][0]);
            n.y = add(n.y, s.chain[e.interval][1]);
            n.hurts = 1;
            n.draw_group = static_cast<std::uint8_t>(e.draw_group+1);
            ++e.interval;
            spawn_sound(e, s, engine);
        }
        if (e.interval<7) return;
        engine.reset_self(e);
        return;
    case 9:
        --e.timer;
        e.x = add(e.x, e.vx);
        e.y = add(e.y, e.vy);
        if (e.timer%e.interval==0)
            for (std::int32_t i = 0; i<e.count+1; ++i) spawn_random(e, s, c, engine);
        if (e.timer>0) return;
        engine.reset_self(e);
        return;
    case 10:
        if (e.parameter!=0) return;
        if (e.timer>=0) {
            if (--e.timer>=0) return;
            engine.set_animation(e, s.frames, e.ani_id, true, 0);
            e.visible = 1;
            e.active = 2;
            if (e.sound_id==1) engine.play_sfx(s.sfx_destroy);
            else if (e.sound_id==2) engine.play_sfx(s.sfx_explosion);
        }
        engine.process_animation(e);
        e.x = add(e.x, e.vx);
        e.y = add(e.y, e.vy);
        break;
    default:
        engine.process_animation(e);
        e.x = add(e.x, e.vx);
        e.y = add(e.y, e.vy);
        e.vx = add(e.vx, e.accel_x);
        e.vy = add(e.vy, e.accel_y);
        if (detail::last_frame(e.anim)) {
            engine.reset_self(e);
            return;
        }
        hurt_players(e, s, engine);
        return;
    }
    if (detail::last_frame(e.anim)) engine.reset_self(e);
}

template <class Engine>
inline void late_update(ExplosionEntity& e, const ExplosionStatic& s, Engine& engine) {
    using detail::add;
    if (e.type!=6) return;
    if (e.timer>0) {
        --e.timer;
        return;
    }
    e.visible = 1;
    if (e.parent!=0) {
        e.offset_x = add(e.offset_x, e.vx);
        e.offset_y = add(e.offset_y, e.vy);
        ExplosionParent* p = engine.parent(e.parent);
        std::int32_t bx = p->x, by = p->y;
        if (e.anchor!=0) engine.anchor(e.anchor, bx, by);
        e.y = add(by, e.offset_y);
        e.x = add(bx, e.offset_x);
        e.draw_group = engine.parent(e.parent)->draw_group;
    } else if (e.anchor!=0) {
        e.offset_x = add(e.offset_x, e.vx);
        e.offset_y = add(e.offset_y, e.vy);
        std::int32_t bx = 0, by = 0;
        engine.anchor(e.anchor, bx, by);
        e.y = add(by, e.offset_y);
        e.x = add(bx, e.offset_x);
    } else {
        e.x = add(e.x, e.vx);
        e.y = add(e.y, e.vy);
    }
    engine.process_animation(e);
    if (detail::last_frame(e.anim)) {
        engine.reset_self(e);
        return;
    }
    hurt_players(e, s, engine);
}

/** Draw (types below 7 and 10). Engine: draw_sprite(e). */
template <class Engine>
inline void draw(ExplosionEntity& e, Engine& engine) {
    if (e.type<7||e.type==10) engine.draw_sprite(e);
}

/** StaticUpdate. */
inline void static_update(ExplosionStatic& s) { ++s.sound_timer; }

template <class Engine>
inline void stage_load(ExplosionStatic& s, const ExplosionContext& c, Engine& engine) {
    switch (c.ring_style) {
    case 0: case 1:
        s.frames = engine.load_frames("S1_Global/Explosions.bin");
        s.sfx_explosion = engine.get_sfx("Stage/Explosion.wav");
        break;
    case 2:
        s.frames = engine.load_frames("S2_Global/Explosions.bin");
        s.sfx_explosion = engine.get_sfx("Stage/Explosion.wav");
        break;
    case 3:
        s.frames = engine.load_frames("Global/Explosions.bin");
        s.sfx_explosion = engine.get_sfx("Stage/Explosion2.wav");
        break;
    case 4: case 5:
        s.frames = engine.load_frames("3K_Global/Explosions.bin");
        s.sfx_explosion = engine.get_sfx("Stage/Explosion2.wav");
        break;
    default:
        break;
    }
    s.sound_timer = 0;
    s.hitbox = engine.hitbox(s.frames);
    s.sfx_destroy = engine.get_sfx("Global/Destroy.wav");
}

}  // namespace s3k_explosion
