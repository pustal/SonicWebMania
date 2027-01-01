// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_ring {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateNormal = 0x1effb0, kStateLinear = 0x1efc00, kStateCircular = 0x1ef8e0,
                        kStateTrack = 0x1f0120, kStatePath = 0x1efff0, kStateAttracted = 0x1ef7d0,
                        kStateLost = 0x1efcc0, kStateSparkle = 0x1f0090, kStateMissionWait = 0x1eff20,
                        kStateLostFX = 0x1efea0, kStateCombi = 0x1ef9b0,
                        kDrawNormal = 0x1ee350, kDrawOscillating = 0x1ee390, kDrawSparkle = 0x1ee3d0;

struct RingEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::int32_t alpha = 0;
    std::uint16_t group = 0;
    std::uint16_t class_id = 0;
    std::int32_t is_permanent = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink_effect = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw;
    std::int32_t type = 0;
    std::int32_t plane_filter = 0;
    std::int32_t ring_amount = 0;
    std::int32_t timer = 0;
    std::int32_t max_frame = 0;
    std::int32_t sparkle_cycle = 0;
    std::uint64_t stored_player = 0;
    std::int32_t move_type = 0;
    std::int32_t amplitude_x = 0, amplitude_y = 0;
    std::int32_t speed = 0;
    std::int32_t draw_x = 0, draw_y = 0;
    std::int32_t frame_id = 0;
    std::int16_t animation_id = 0;
    std::int16_t anim_speed = 0;
    std::int16_t frame_count = 0;
    std::int32_t reborn_timer = 0;
    std::int32_t origin_x = 0, origin_y = 0;
};

struct RingPlayer {
    std::int32_t x = 0, y = 0;
    std::uint8_t collision_plane = 0;
    std::int32_t rings = 0;
    std::int32_t lives = 0;
    std::int32_t ring_extra_life = 0;
    std::int8_t shield = 0;
    std::uint8_t e9 = 0;
    std::int32_t sidekick = 0;
};

/** The statics and scene values the ring reads and writes. */
struct RingContext {
    std::int32_t ring_frame = 0;
    std::int32_t zone_timer = 0;
    std::uint8_t zone_25e = 0, zone_25f = 0;
    std::int32_t ring_style = 4;
    std::int32_t mission_mode = 0;
    std::int32_t mission_flags = 0;
    std::int32_t gift_flag = 0;
    std::int32_t game_mode = 0;           // scene +0
    std::uint8_t scene_seconds = 0, scene_minutes = 0;
    std::int32_t pan_left = 0;
    std::int16_t hitbox_bottom = 8;
    std::uint8_t gravity = 0;
    std::uint8_t collision_layers = 0;
    std::int32_t auto_scroll = 0;
    std::int32_t competition = 0;
    std::int32_t screen_x = 0, screen_y = 0;
    std::int32_t clip_x2 = 0, clip_y2 = 0;
    std::int16_t hitbox_left = -8, hitbox_top = -8, hitbox_right = 8;   // Ring static +4, +6, +8
};

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

/** A Bridge's fields the lost rings bounce on. */
struct RingBridge {
    std::int32_t y = 0;
    std::int32_t center = 0;
    std::int32_t depth = 0;
    std::int32_t start = 0, end = 0;
};

namespace detail {
inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t mul32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t shl32(std::int32_t a, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << n);
}
inline std::int32_t abs32(std::int32_t a) { return a<0 ? sub32(0, a) : a; }
}  // namespace detail

/** Create. @p lost: Create was given data (a lost ring). The engine's set_animation(ring, animation,
 * frame) sets the animator (forced) and its fields here. */
template <class Engine>
inline void create(RingEntity& self, bool lost, const RingContext& c, Engine& engine) {
    using namespace detail;
    self.visible = 1;
    const bool high = self.plane_filter>0&&(sub32(self.plane_filter, 1)&2);
    self.draw_group = static_cast<std::uint8_t>((high ? c.zone_25f : c.zone_25e)+1);
    if (self.type==1) {
        self.draw_fx |= 1;
        self.ring_amount = 5;
    }
    if (lost) {
        self.active = 2;
        engine.set_animation(self, 0, 0);
        return;
    }
    engine.set_animation(self, static_cast<std::uint16_t>(self.type), 0);
    self.active = 4;
    self.amplitude_x >>= 10;
    self.amplitude_y >>= 10;
    std::uint64_t state = kStateNormal, draw = kDrawOscillating;
    switch (self.move_type) {
    case 4:
        self.update_range_x = add32(shl32(abs32(self.amplitude_x), 10), 0x400000);
        self.update_range_y = add32(shl32(abs32(self.amplitude_y), 10), 0x400000);
        state = kStateLinear;
        break;
    case 5:
        self.update_range_x = add32(shl32(abs32(self.amplitude_x), 10), 0x400000);
        self.update_range_y = add32(shl32(abs32(self.amplitude_y), 10), 0x400000);
        state = kStateCircular;
        break;
    case 6:
        self.update_range_x = add32(shl32(abs32(self.amplitude_x), 9), 0x400000);
        self.update_range_y = add32(shl32(abs32(self.amplitude_y), 9), 0x400000);
        state = kStateTrack;
        break;
    default:
        self.update_range_x = 0x400000;
        self.update_range_y = 0x400000;
        if (self.move_type==7) {
            self.active = 0;
            state = kStatePath;
        } else {
            self.origin_x = self.x;
            self.origin_y = self.y;
            draw = kDrawNormal;
        }
        break;
    }
    state_set(self.state, state);
    state_set(self.draw, draw);
}

/** an extra life (through the stats call with the gift flag; none in the modes 1 and 2). */
template <class Engine>
inline void give_life(RingPlayer* p, const RingContext& c, Engine& engine) {
    if (c.gift_flag!=0) {
        engine.jingle_extra_life();
        return;
    }
    if (p->sidekick==1) p = &engine.player1();
    if (static_cast<std::uint32_t>(c.game_mode-1)<=1) return;
    if (p->lives<99) ++p->lives;
    engine.jingle_extra_life();
}

/** Player_GiveRings. */
template <class Engine>
inline void give_rings(RingPlayer* p, std::int32_t amount, bool play_sound, RingContext& c, Engine& engine) {
    using namespace detail;
    if (p->sidekick==1) p = &engine.player1();
    p->rings = add32(p->rings, amount);
    if (p->rings>999) p->rings = 999;
    else if (p->rings<0) p->rings = 0;
    if (p->rings>=p->ring_extra_life) {
        give_life(p, c, engine);
        p->ring_extra_life = add32(p->ring_extra_life, 100);
        if (p->ring_extra_life>300) p->ring_extra_life = 1000;
    }
    if (play_sound) {
        engine.ring_sound(c.pan_left!=0 ? -1.0f : 1.0f);
        c.pan_left = c.pan_left!=0 ? 0 : 1;
    }
    if (c.game_mode==3) p->e9 = 4;
}

/** The sparkles the collection leaves (with ring style 3 four, or eight for a big ring, scattered). */
template <class Engine>
inline void sparkle(const RingEntity& self, const RingContext& c, Engine& engine) {
    if (c.ring_style==3) {
        const int count = self.type==1 ? 8 : 4;
        const std::int32_t r = self.type==1 ? 0x100000 : 0x80000;
        for (int i = 0; i<count; ++i) {
            const std::int32_t dy = engine.rand(-r, r);
            const std::int32_t dx = engine.rand(-r, r);
            RingEntity& s = engine.create_ring(detail::add32(self.x, dx), detail::add32(self.y, dy));
            state_set(s.state, kStateSparkle);
            state_set(s.draw, kDrawSparkle);
            s.active = 2;
            s.visible = 0;
            s.draw_group = self.draw_group==1 ? 1 : c.zone_25f;
            engine.set_animation(s, static_cast<std::uint16_t>(i%3+2), 0);
            std::int32_t frames = static_cast<std::uint16_t>(s.frame_count);
            if (s.animation_id==2) {
                s.alpha = 0xe0;
                frames >>= 1;
            }
            s.max_frame = frames-1;
            s.anim_speed = static_cast<std::int16_t>(engine.rand(6, 8));
            s.timer = 2*i;
        }
    } else {
        RingEntity& s = engine.create_ring(self.x, self.y);
        state_set(s.state, kStateSparkle);
        state_set(s.draw, kDrawSparkle);
        s.active = 2;
        s.visible = 0;
        s.draw_group = self.draw_group==1 ? 1 : c.zone_25f;
        engine.set_animation(s, 2, 0);
        s.timer = 0;
        s.max_frame = static_cast<std::uint16_t>(s.frame_count)-1;
    }
}

template <class Engine>
inline bool collect(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t saved_x = self.x, saved_y = self.y;
    if (self.draw_x!=0) {
        self.x = self.draw_x;
        self.y = self.draw_y;
    }
    bool done = false, gone = false;
    engine.for_each_player([&](RingPlayer& found) {
        RingPlayer* p = &found;
        if (engine.touch(*p, self)==1) {
            if (self.plane_filter>0&&(sub32(self.plane_filter, 1)&1)!=p->collision_plane) return false;
            if (p->sidekick!=0) p = &engine.player1();
            if (self.type==1) {
                const std::int32_t hundreds = self.ring_amount/100*100;
                p->ring_extra_life = add32(p->ring_extra_life, hundreds);
                p->ring_extra_life = add32(p->ring_extra_life, hundreds);
                give_rings(p, self.ring_amount, true, c, engine);
            } else {
                give_rings(p, 1, true, c, engine);
            }
            sparkle(self, c, engine);
            done = true;
            if (c.mission_mode==4&&(c.mission_flags&2)&&self.move_type==0) {
                self.reborn_timer = c.scene_minutes*60+c.scene_seconds;
                self.x = self.origin_x;
                self.y = self.origin_y;
                state_set(self.state, kStateMissionWait);
                state_set(self.draw, 0);
            } else {
                engine.reset(self);
                self.group = 0x8000;
                gone = true;
            }
            return true;
        }
        if (self.state.callback!=kStateAttracted&&p->shield%5==4&&engine.circle(self, *p)) {
            self.draw_x = 0;
            state_set(self.state, kStateAttracted);
            state_set(self.draw, kDrawNormal);
            self.active = 2;
            self.stored_player = engine.player_id(*p);
            done = true;
            return true;
        }
        return false;
    });
    if (!done) {
        self.x = saved_x;
        self.y = saved_y;
    }
    return !gone;
}

/** The end of every placed ring's state: the collection, then (if it stays) the Zone's ring frame. */
template <class Engine>
inline void collect_and_frame(RingEntity& self, RingContext& c, Engine& engine) {
    collect(self, c, engine);
    self.frame_id = c.ring_frame;
}

// State_Normal.
template <class Engine>
inline void state_normal(RingEntity& self, RingContext& c, Engine& engine) {
    collect_and_frame(self, c, engine);
}

// State_Linear: Sin1024(timer * speed) times the amplitude, both ways.
template <class Engine>
inline void state_linear(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    self.draw_x = add32(mul32(engine.sin1024(mul32(c.zone_timer, self.speed)), self.amplitude_x), self.x);
    self.draw_y = add32(mul32(engine.sin1024(mul32(c.zone_timer, self.speed)), self.amplitude_y), self.y);
    collect_and_frame(self, c, engine);
}

// State_Circular: Cos1024 and Sin1024 of timer * speed + angle * 4.
template <class Engine>
inline void state_circular(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t a = add32(mul32(c.zone_timer, self.speed), shl32(self.angle, 2));
    self.draw_x = add32(mul32(engine.cos1024(a), self.amplitude_x), self.x);
    const std::int32_t b = add32(mul32(c.zone_timer, self.speed), shl32(self.angle, 2));
    self.draw_y = add32(mul32(engine.sin1024(b), self.amplitude_y), self.y);
    collect_and_frame(self, c, engine);
}

// State_Track: back and forth along the amplitude, by the timer's bits and the direction.
template <class Engine>
inline void state_track(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t t = shl32(c.zone_timer, 7);
    const std::int32_t low = t&0xffff;
    const std::uint8_t phase = static_cast<std::uint8_t>((t >> 16)&1);
    const std::int32_t px = mul32(low, self.amplitude_x) >> 6, py = mul32(low, self.amplitude_y) >> 6;
    const std::int32_t ax = shl32(self.amplitude_x, 15), ay = shl32(self.amplitude_y, 15);
    std::int32_t dx, dy;
    if (phase==self.direction) {
        dy = sub32(py, ay);
        dx = sub32(px, ax);
    } else {
        dy = sub32(ay, py);
        dx = sub32(ax, px);
    }
    self.draw_x = add32(dx, self.x);
    self.draw_y = add32(self.y, dy);
    collect_and_frame(self, c, engine);
}

template <class Engine>
inline void state_path(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    self.draw_x = add32(self.draw_x, self.vel_x);
    self.draw_y = add32(self.draw_y, self.vel_y);
    std::int32_t tx = 0, ty = 0;
    engine.entity_position(static_cast<std::uint16_t>(self.speed), tx, ty);
    if (self.vel_x>0 ? self.draw_x>tx : self.draw_x<tx) self.draw_x = tx;
    if (self.vel_y>0 ? self.draw_y>ty : self.draw_y<ty) self.draw_y = ty;
    collect_and_frame(self, c, engine);
}

// State_Attracted: the stored player's lightning shield pulls it (0xc000 towards, 0x3000 when already
// moving towards it); without the shield it is lost.
template <class Engine>
inline void state_attracted(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    RingPlayer& p = engine.player_of(self.stored_player);
    if (p.shield%5!=4) {
        state_set(self.state, kStateLost);
        self.alpha = 0x100;
        self.anim_speed = 0x80;
        self.ink_effect = 2;
    } else {
        if (self.x>p.x) self.vel_x = add32(self.vel_x, self.vel_x>0 ? -0xc000 : -0x3000);
        else self.vel_x = add32(self.vel_x, self.vel_x<0 ? 0xc000 : 0x3000);
        if (self.y>p.y) self.vel_y = add32(self.vel_y, self.vel_y>0 ? -0xc000 : -0x3000);
        else self.vel_y = add32(self.vel_y, self.vel_y<0 ? 0xc000 : 0x3000);
        self.x = add32(self.x, self.vel_x);
        self.y = add32(self.y, self.vel_y);
    }
    collect_and_frame(self, c, engine);
}

// State_Sparkle: hidden while its timer runs, then animated until its last frame, then gone.
template <class Engine>
inline void state_sparkle(RingEntity& self, Engine& engine) {
    using namespace detail;
    self.x = add32(self.x, self.vel_x);
    self.y = add32(self.y, self.vel_y);
    if (self.timer>0) {
        self.visible = 0;
        --self.timer;
        return;
    }
    self.visible = 1;
    engine.process_animation(self);
    if (self.frame_id>=self.max_frame) engine.reset(self);
}

inline void draw_direction(RingEntity& self) { self.direction = self.frame_id>8 ? 1 : 0; }

// ---------------------------------------------------------------------------------------------------------------
// The lost rings.
// ---------------------------------------------------------------------------------------------------------------

template <class Engine>
inline void bounce(RingEntity& self, std::int32_t xo, std::int32_t yo, const RingContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t vx = self.vel_x, vy = self.vel_y;
    std::uint32_t sides = 0;
    engine.for_each_platform([&](auto& platform) {
        sides |= 1u << (engine.platform_side(self, platform)&31);
    });
    engine.for_each_bridge([&](RingBridge& b) {
        if (self.x<=b.start||self.x>=b.end||self.vel_y<0) return;
        const std::int32_t d = sub32(self.x, b.start);
        std::int32_t v;
        if (d>b.center) v = shl32(sub32(b.end, self.x), 7)/sub32(sub32(b.end, b.center), b.start);
        else v = shl32(d, 7)/b.center;
        const std::int32_t off = sub32(mul32(engine.sin512(v), b.depth) >> 9, 0x80000);
        const std::int16_t top = static_cast<std::int16_t>(off >> 16);
        Hitbox h;
        h.left = -0x400;
        h.right = 0x400;
        if (self.vel_y<0x8000) {
            h.bottom = top;
            h.top = static_cast<std::int16_t>(top-8);
        } else {
            h.top = top;
            h.bottom = static_cast<std::int16_t>(top+8);
        }
        if (engine.bridge_touch(b, h, self)==1) {
            self.y = add32(sub32(b.y, shl32(c.hitbox_bottom, 16)), off);
            sides |= 2;
        }
    });
    engine.for_each_spike([&](auto& spike) {
        sides |= 1u << (engine.spike_box(spike, self)&31);
    });
    if (vx>0) {
        if ((sides&4)||engine.tile_collision(self, c.collision_layers, 1, self.collision_plane, xo, 0)==1)
            self.vel_x = sub32(0, vx);
    } else {
        if ((sides&8)||engine.tile_collision(self, c.collision_layers, 3, self.collision_plane, sub32(0, xo), 0)==1)
            self.vel_x = sub32(0, vx);
    }
    if (vy>0) {
        if (!(sides&2)&&engine.tile_collision(self, c.collision_layers, 0, self.collision_plane, 0, yo)!=1) return;
        if (c.gravity!=0) {
            self.vel_y = sub32(0, vy);
        } else {
            const std::int32_t v = sub32(vy >> 2, vy);
            self.vel_y = v>-0x10000 ? -0x10000 : v;
        }
    } else {
        if (!(sides&16)&&engine.tile_collision(self, c.collision_layers, 2, self.collision_plane, 0, sub32(0, yo))!=1)
            return;
        if (c.gravity==2) {
            const std::int32_t v = sub32(vy >> 2, vy);
            self.vel_y = v<0x10000 ? 0x10000 : v;
        } else {
            self.vel_y = sub32(0, vy);
        }
    }
}

/** State_Lost. The engine's reset(ring) leaves the ring zeroed, as ResetEntity does. */
template <class Engine>
inline void state_lost(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    if (c.gravity==0) self.vel_y = add32(self.vel_y, 0x1800);
    else if (c.gravity==2) self.vel_y = add32(self.vel_y, -0x1800);
    self.x = add32(self.x, self.vel_x);
    self.y = add32(self.y, self.vel_y);
    if (self.move_type==0) {
        bounce(self, 0x80000, 0x80000, c, engine);
    } else if (c.gravity==0) {
        if (self.vel_y>0&&engine.tile_collision(self, c.collision_layers, 0, self.collision_plane, 0, 0x80000)==1) {
            const std::int32_t v = sub32(self.vel_y >> 2, self.vel_y);
            self.vel_y = v>-0x10000 ? -0x10000 : v;
        }
    } else if (c.gravity==2) {
        if (self.vel_y>0&&engine.tile_collision(self, c.collision_layers, 2, self.collision_plane, 0, -0x80000)==1) {
            const std::int32_t v = sub32(self.vel_y, self.vel_y >> 2);
            self.vel_y = v<0x10000 ? 0x10000 : v;
        }
    }
    engine.process_animation(self);
    self.timer = add32(self.timer, 1);
    if ((self.timer&7)==0&&static_cast<std::uint16_t>(self.anim_speed)>0x40)
        self.anim_speed = static_cast<std::int16_t>(self.anim_speed-0x10);
    std::int32_t t = self.timer;
    if (t>63) {
        collect(self, c, engine);
        t = self.timer;
    }
    if (t>255) engine.reset(self);
    else if (t>=240) self.alpha = add32(self.alpha, -16);
}

/** State_LostFX: falls, grows, gone after 64 frames. */
template <class Engine>
inline void state_lost_fx(RingEntity& self, Engine& engine) {
    using namespace detail;
    self.vel_y = add32(self.vel_y, 0x1800);
    self.x = add32(self.x, self.vel_x);
    self.y = add32(self.y, self.vel_y);
    engine.process_animation(self);
    self.scale_x = add32(self.scale_x, 0x10);
    self.scale_y = add32(self.scale_y, 0x10);
    self.timer = add32(self.timer, 1);
    if (self.timer>0x40) engine.reset(self);
}

/** State_Combi: a hyper ring's big ring, wobbling (its scale by Sin256 of its turning angle, squashing
 * after 240 frames), bouncing within its size, sparkling every 16th angle, collected after 72 frames, gone after
 * 256. */
template <class Engine>
inline void state_combi(RingEntity& self, RingContext& c, Engine& engine) {
    using namespace detail;
    self.vel_y = add32(self.vel_y, 0x1200);
    self.x = add32(self.x, self.vel_x);
    self.y = add32(self.y, self.vel_y);
    self.angle = add32(self.angle, static_cast<std::uint16_t>(self.anim_speed) >> 6);
    std::int32_t sx, sy;
    if (self.timer>0xf0) {
        sx = self.scale_x;
        sy = self.scale_y;
        if (sx>sy) {
            sx = add32(sx, 8);
            sy = sub32(sy, sy >> 3);
        } else {
            sx = sub32(sx, sx >> 3);
            sy = add32(sy, 8);
        }
        self.scale_x = sx;
    } else {
        self.scale_x = add32(sub32(0, engine.sin256(self.angle)) >> 1, 0x180);
        sx = self.scale_x;
        sy = add32(engine.sin256(self.angle) >> 1, 0x180);
    }
    self.scale_y = sy;
    const std::int32_t xr = shl32(sx, 11), yr = shl32(sy, 11);
    bounce(self, xr, yr, c, engine);
    if ((self.angle&0xf)==0) {
        const std::int32_t ry = add32(self.y, engine.rand(sub32(0, yr), yr));
        const std::int32_t rx = add32(self.x, engine.rand(sub32(0, xr), xr));
        RingEntity& s = engine.create_ring(rx, ry);
        state_set(s.state, kStateSparkle);
        state_set(s.draw, kDrawSparkle);
        s.active = 2;
        s.visible = 0;
        engine.set_animation(s, 2, 0);
        s.timer = 0;
        s.max_frame = static_cast<std::uint16_t>(s.frame_count)-1;
        self.sparkle_cycle = add32(self.sparkle_cycle, 1)%3;
    }
    engine.process_animation(self);
    self.timer = add32(self.timer, 1);
    if ((self.timer&7)==0&&static_cast<std::uint16_t>(self.anim_speed)>0x80)
        self.anim_speed = static_cast<std::int16_t>(self.anim_speed-8);
    std::int32_t t = self.timer;
    if (t>0x47) {
        collect(self, c, engine);
        t = self.timer;
    }
    if (t>0xff) engine.reset(self);
}

namespace detail {
/** One circle of Ring_LoseRings: @p count rings from the angle @p angle on, 0x10 apart, at speed << @p shift. */
template <class Engine>
inline void lost_circle(std::int32_t x, std::int32_t y, std::int32_t count, std::int32_t angle, int shift,
                        std::uint8_t plane, std::uint8_t draw_group, const RingContext& c, Engine& engine) {
    for (std::int32_t i = 0; i<count; ++i) {
        RingEntity& s = engine.create_lost_ring(x, y);
        s.vel_x = shl32(engine.cos256(angle), shift);
        s.vel_y = shl32(engine.sin256(angle), shift);
        s.anim_speed = 0x200;
        s.collision_plane = plane;
        s.ink_effect = 2;
        s.alpha = 0x100;
        s.is_permanent = 1;
        state_set(s.state, kStateLost);
        state_set(s.draw, kDrawNormal);
        s.draw_group = draw_group;
        angle = add32(angle, 0x10);
        s.move_type = 0;
        s.vel_x = add32(s.vel_x, c.auto_scroll/2);
    }
}

/** The start angle of a circle of @p count rings centred on @p centre. */
inline std::int32_t circle_start(std::int32_t centre, std::int32_t count) {
    return add32(sub32(centre, shl32(count&~1, 3))-8, shl32(count&1, 4));
}
}  // namespace detail

/** Ring_LoseRings: @p count rings from (@p x, @p y): the next 16 in a fast circle (speed << 10, upwards),
 * the next 16 beyond them in a slow one (<< 9, turned by the gravity), and in competition 16 more as an effect
 * (<< 11, the big ring's animation, State_LostFX). The engine's create_lost_ring(x, y) is CreateEntity with data
 * (Create's lost-ring branch). */
template <class Engine>
inline void lose_rings(std::int32_t x, std::int32_t y, std::int32_t count, std::uint8_t plane, std::uint8_t draw_group,
                       const RingContext& c, Engine& engine) {
    using namespace detail;
    const std::int32_t inner = count<=16 ? count : 16;
    std::int32_t outer = sub32(count, 16), extra = sub32(outer, 16);
    outer = outer>16 ? 16 : outer<0 ? 0 : outer;
    extra = extra>16 ? 16 : extra<0 ? 0 : extra;
    const std::uint8_t outer_centre = static_cast<std::uint8_t>(shl32(c.gravity, 6)-shl32(outer&~1, 3)-0x40);
    if (outer>0)
        lost_circle(x, y, outer, add32(outer_centre-8, shl32(outer&1, 4)), 9, plane, draw_group, c, engine);
    if (inner>0) lost_circle(x, y, inner, circle_start(0xc0, inner), 10, plane, draw_group, c, engine);
    if (c.competition==0||extra<=0) return;
    std::int32_t angle = circle_start(0xc0, extra);
    for (std::int32_t i = 0; i<extra; ++i) {
        RingEntity& s = engine.create_lost_ring(x, y);
        s.vel_x = shl32(engine.cos256(angle), 11);
        s.vel_y = shl32(engine.sin256(angle), 11);
        engine.set_animation(s, 1, 0);
        s.scale_x = 0x100;
        s.anim_speed = 0x200;
        s.scale_y = 0x100;
        s.draw_fx = 5;
        state_set(s.state, kStateLostFX);
        state_set(s.draw, kDrawNormal);
        angle = add32(angle, 0x10);
    }
}

/** Ring_LoseHyperRings: with the hyper ring, rings / 4 big rings (1..8) sharing the @p count, spread
 * 0x20 apart upwards at 3 × the speed (State_Combi). */
template <class Engine>
inline void lose_hyper_rings(std::int32_t x, std::int32_t y, std::int32_t count, std::uint8_t plane, Engine& engine) {
    using namespace detail;
    std::int32_t n = count >> 2;
    n = n>8 ? 8 : n<1 ? 1 : n;
    const std::int32_t each = count/n;
    std::int32_t angle = add32(sub32(0xc0, shl32(n&~1, 4))-0x10, shl32(n&1, 5));
    for (std::int32_t i = 0; i<n; ++i) {
        RingEntity& s = engine.create_lost_ring(x, y);
        engine.set_animation(s, 1, 0);
        s.type = 1;
        s.vel_x = shl32(mul32(engine.cos256(angle), 3), 8);
        s.vel_y = shl32(mul32(engine.sin256(angle), 3), 8);
        s.anim_speed = 0x180;
        s.angle = shl32(i, 6);
        s.collision_plane = plane;
        s.is_permanent = 1;
        s.draw_fx = 5;
        s.alpha = 0x100;
        s.ring_amount = each;
        state_set(s.state, kStateCombi);
        state_set(s.draw, kDrawNormal);
        angle = add32(angle, 0x20);
    }
}

/** the hitbox around the position's pixel within the first screen (its position to the clip edges). */
inline bool on_screen(const RingEntity& self, const RingContext& c) {
    const std::int32_t x = static_cast<std::int16_t>(static_cast<std::uint32_t>(self.x)>>16);
    const std::int32_t y = static_cast<std::int16_t>(static_cast<std::uint32_t>(self.y)>>16);
    return x+c.hitbox_right>=c.screen_x&&x+c.hitbox_left<=detail::add32(c.screen_x, c.clip_x2)&&
           y+c.hitbox_bottom>=c.screen_y&&y+c.hitbox_top<=detail::add32(c.screen_y, c.clip_y2);
}

template <class Engine>
inline void state_mission_wait(RingEntity& self, const RingContext& c, Engine& engine) {
    const std::int32_t now = c.scene_minutes*60+c.scene_seconds;
    if (static_cast<std::uint32_t>(detail::sub32(now, self.reborn_timer))>=20) {
        state_set(self.state, 0);
        create(self, false, c, engine);
        return;
    }
    if (on_screen(self, c)) self.reborn_timer = now;
}

}  // namespace s3k_ring
