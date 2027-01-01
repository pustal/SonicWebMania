// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_spikes {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateHurt = 0x1eaa20, kStateAir = 0x1e63a0, kStateRoll = 0x1eba50;
constexpr std::uint64_t kInvalidStates[7] = {0x1e7bf0, 0x1e7ac0, 0x1e7f80, 0x1ea790, 0x1e89e0, 0x1eb890, 0x1ec280};

struct SpikesEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t alpha = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    std::int32_t type = 0;
    std::int32_t moving = 0;
    std::uint8_t count = 0;
    std::uint8_t stagger = 0;
    std::uint8_t timer = 0;
    std::int32_t plane_filter = 0;
    std::int32_t move_state = 0;
    std::int32_t move_offset = 0;
    std::int32_t offset_x = 0, offset_y = 0;
    std::int16_t hitbox_left = 0, hitbox_top = 0, hitbox_right = 0, hitbox_bottom = 0;
};

/** The player fields the Spikes use. */
struct SpikesPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::uint16_t class_id = 0;
    std::int32_t interaction = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    StateSlot next_air_state;
    StateSlot next_ground_state;
    std::uint16_t animation = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t invincible_timer = 0;
    std::int32_t blink_timer = 0;
    std::int32_t character = 0;
    std::int32_t underwater = 0;
    std::int32_t field_1e0 = 0;
    std::int32_t field_218 = 0;
    std::int32_t field_21c = 0;
    std::int32_t sidekick = 0;
    std::int32_t apply_jump_cap = 0;
    std::int32_t field_2c4 = 0;
    std::uint8_t death_flag = 0;
    std::int32_t field_388 = 0, field_38c = 0;
};

struct SpikesContext {
    bool in_editor = false;
    std::uint8_t draw_group_low = 0;
    std::uint8_t draw_group_high = 0;
    std::int32_t zone_timer = 0;
    std::uint16_t player_class = 0;          // Player static +0 (0 without it)
    std::uint16_t sfx_move = 0;
    std::uint16_t sfx_spike = 0;
    std::uint16_t sfx_hurt = 0;
    std::uint16_t sfx_pimpom = 0;
    std::uint16_t sfx_1282 = 0, sfx_1286 = 0;
};

namespace detail {
inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t shl32(std::int32_t a, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << n);
}
}  // namespace detail

/** Create, with @p data (non-zero) in place of the type. */
inline void create(SpikesEntity& e, std::uint64_t data, const SpikesContext& c) {
    using namespace detail;
    e.draw_fx = 1;
    if (c.in_editor) return;
    const std::int32_t t = data!=0 ? static_cast<std::int32_t>(data) : e.type;
    const std::int32_t flip = t&1, vertical = (t >> 1)&1;
    e.active = 4;
    e.type = vertical;
    e.visible = 1;
    e.draw_group = e.plane_filter>0&&((e.plane_filter-1)&2) ? c.draw_group_high : c.draw_group_low;
    e.alpha = 0x80;
    const std::int16_t half = static_cast<std::int16_t>(e.count*8);
    if (vertical==0) {
        e.update_range_x = shl32(e.count+6, 20);
        e.update_range_y = 0x600000;
        e.direction = static_cast<std::uint8_t>(flip*2);
        e.vel_y = flip ? 0x80000 : -0x80000;
        e.type = flip ? 4 : 1;
        e.hitbox_left = static_cast<std::int16_t>(-half);
        e.hitbox_right = half;
        e.hitbox_top = -16;
        e.hitbox_bottom = 16;
    } else {
        e.update_range_x = 0x600000;
        e.update_range_y = shl32(e.count+6, 20);
        e.direction = static_cast<std::uint8_t>(flip);
        e.vel_x = sub32(shl32(flip^1, 20), 0x80000);
        e.type = (flip^1)+2;
        e.hitbox_left = -16;
        e.hitbox_right = 16;
        e.hitbox_top = static_cast<std::int16_t>(-half);
        e.hitbox_bottom = half;
    }
    if (e.moving==1) {
        e.move_state = 1;
        e.x = sub32(e.x, shl32(e.vel_x, 2));
        e.y = sub32(e.y, shl32(e.vel_y, 2));
    }
}

inline bool valid_player(const SpikesPlayer& p, const SpikesContext& c) {
    if (p.class_id!=c.player_class||p.death_flag!=0) return false;
    for (std::uint64_t s : kInvalidStates)
        if (p.state.callback==s) return false;
    return true;
}

template <class Engine>
inline void hurt(const SpikesEntity& e, SpikesPlayer& p, std::int32_t speed_x, std::int32_t speed_y,
                 const SpikesContext& c, Engine& engine) {
    using namespace detail;
    if (p.state.callback==kStateHurt) return;
    if (!valid_player(p, c)) return;
    if (p.invincible_timer!=0||p.blink_timer>0) return;
    const std::uint16_t anim = p.animation;
    if (p.character==0x10&&(anim==0xf||anim==0x14||anim==0x46)) {
        // Amy's hammer.
        const std::int32_t speed = speed_x<0 ? sub32(0, speed_x) : speed_x;
        bool bounced = false;   // off the ground, the animation and the sound
        bool slowed = false;    // a quarter of the x speed less first
        if (speed<0x20000) {
            switch (e.type) {
                case 1:
                    if (anim==0x46) {
                        p.vel_y = -0x48000;
                        p.vel_x = (p.direction&1) ? 0x28000 : -0x28000;
                        p.blink_timer = 0x3c;
                        state_set(p.state, kStateHurt, 0);
                        engine.stop_sfx(c.sfx_1282);
                    } else {
                        p.vel_y = -0x48000;
                        p.vel_x = (p.direction&1) ? -0x48000 : 0x48000;
                        state_set(p.state, kStateAir, 0);
                    }
                    slowed = bounced = true;
                    break;
                case 2:
                    p.vel_y = -0x40000;
                    p.vel_x = -0x28000;
                    state_set(p.state, kStateAir, 0);
                    bounced = true;
                    break;
                case 3:
                    p.vel_y = -0x40000;
                    p.vel_x = 0x28000;
                    state_set(p.state, kStateAir, 0);
                    bounced = true;
                    break;
                case 4:
                    p.vel_y = 0x20000;
                    state_set(p.state, kStateAir, 0);
                    bounced = true;
                    break;
                default: break;
            }
        } else {
            if (e.type!=1) return;
            if (anim==0x46) {
                p.vel_y = -0x48000;
                p.vel_x = (p.direction&1) ? -0x48000 : 0x48000;
                state_set(p.state, kStateAir, 0);
                slowed = bounced = true;
            } else {
                if (speed_y>0x28000) {
                    p.vel_y = -0x20000;
                    state_set(p.state, kStateAir, 0);
                    p.on_ground = 0;
                    p.apply_jump_cap = 0;
                    p.field_2c4 = 0;
                    engine.play_sfx(c.sfx_pimpom);
                }
                p.field_1e0 = 1;
                state_set(p.state, kStateRoll, 0);
                state_set(p.next_ground_state, kStateRoll, 0);
                state_set(p.next_air_state, kStateAir, 0);
                return;
            }
        }
        if (slowed) p.vel_x = sub32(p.vel_x, p.vel_x >> 2);
        if (bounced) {
            p.on_ground = 0;
            p.apply_jump_cap = 0;
            p.field_2c4 = 0;
            std::uint16_t sfx;
            if (p.state.callback==kStateHurt) {
                engine.set_animation(p, p.ani_frames, 0x16);
                sfx = c.sfx_spike;
            } else {
                engine.set_animation(p, p.ani_frames, 0x47);
                sfx = c.sfx_1286;
            }
            engine.play_sfx(sfx);
        }
        if (p.animation!=0x47) engine.play_sfx(c.sfx_pimpom);
        if (p.underwater!=0) {
            p.vel_x >>= 1;
            p.vel_y >>= 1;
        }
        return;
    }
    p.vel_x = p.x<=e.x ? -0x20000 : 0x20000;
    const std::uint8_t shield = p.shield;
    engine.player_hurt(p);
    if (p.death_flag==1) {
        p.death_flag = 2;
    } else {
        // Only a shield or a sidekick takes the hit with the spike sound in place of the hurt one.
        if (!state_set(p.state, kStateHurt, 0)) return;
        if (shield==0&&p.sidekick!=1) return;
        engine.stop_sfx(c.sfx_hurt);
    }
    engine.play_sfx(c.sfx_spike);
}

template <class Engine>
inline void update(SpikesEntity& e, const SpikesContext& c, Engine& engine) {
    using namespace detail;
    switch (e.move_state) {
        case 1:
            if (shl32(e.stagger, 6)!=(c.zone_timer&0x40)) break;
            [[fallthrough]];
        case 3:
            if (static_cast<std::uint8_t>(c.zone_timer&0x3f)!=e.timer) break;
            e.move_state = e.move_state+1;
            if (e.on_screen==1) engine.play_sfx(c.sfx_move);
            break;
        case 2:
            if (e.move_offset<0x200000) {
                e.move_offset = add32(e.move_offset, 0x80000);
                e.x = add32(e.x, e.vel_x);
                e.y = add32(e.y, e.vel_y);
            } else {
                e.move_state = 3;
            }
            break;
        case 4:
            if (e.move_offset>0) {
                e.move_offset = add32(e.move_offset, -0x80000);
                e.x = sub32(e.x, e.vel_x);
                e.y = sub32(e.y, e.vel_y);
            } else {
                e.move_state = 1;
            }
            break;
        case 5:
            if (e.move_offset<0x280000) {
                e.move_offset = add32(e.move_offset, 0x80000);
                e.x = sub32(e.x, e.vel_x);
                e.y = sub32(e.y, e.vel_y);
            } else {
                e.move_state = 6;
            }
            break;
        default: break;
    }
    e.x = sub32(e.x, e.offset_x);
    e.y = sub32(e.y, e.offset_y);
    if (e.move_state!=1) {
        engine.for_each_player([&](SpikesPlayer& p) {
            if (e.plane_filter>0&&p.collision_plane!=static_cast<std::uint8_t>((e.plane_filter-1)&1)) return;
            if (p.interaction==0) return;
            const std::int32_t speed_x = p.vel_x, speed_y = p.vel_y;
            const int side = engine.check_box(p, e);
            if (side==0) return;
            if (side==4) {
                p.field_21c |= 2;
            } else if (side==1) {
                p.field_21c |= 1;
                if (e.move_offset==0x80000) p.on_ground = 0;
            }
            bool points;
            switch (side) {
                case 1:
                    p.field_21c |= 1;
                    if ((p.vel_y>=0 ? 1 : 0)==p.field_38c&&e.move_state!=2) return;
                    p.x = add32(p.x, e.offset_x);
                    p.y = add32(p.y, e.offset_y);
                    points = e.type==1;
                    break;
                case 2:
                    p.field_218 |= 1;
                    if ((p.vel_x>=0 ? 1 : 0)==p.field_388&&e.move_state!=2) return;
                    points = e.type==2;
                    break;
                case 3:
                    p.field_218 |= 2;
                    if ((p.vel_x<=0 ? 1 : 0)==p.field_388&&e.move_state!=2) return;
                    points = e.type==3;
                    break;
                case 4:
                    p.field_21c |= 2;
                    if ((p.vel_y<=0 ? 1 : 0)==p.field_38c&&e.move_state!=2) return;
                    points = e.type==4;
                    break;
                default: return;
            }
            if (points) hurt(e, p, speed_x, speed_y, c, engine);
        });
    }
    e.x = add32(e.x, e.offset_x);
    e.y = add32(e.y, e.offset_y);
}

template <class F>
inline void draw(const SpikesEntity& e, F&& draw_sprite) {
    using namespace detail;
    const int pairs = e.count >> 1;
    if (e.type==1||e.type==4) {
        std::int32_t x = add32(sub32(e.x, shl32(e.count, 19)), 0x100000);
        for (int i = 0; i<pairs; ++i) {
            draw_sprite(0, x, e.y);
            x = add32(x, 0x200000);
        }
        if (e.count&1) draw_sprite(0, sub32(x, 0x100000), e.y);
    } else if (e.type==2||e.type==3) {
        std::int32_t y = add32(sub32(e.y, shl32(e.count, 19)), 0x100000);
        for (int i = 0; i<pairs; ++i) {
            draw_sprite(1, e.x, y);
            y = add32(y, 0x200000);
        }
        if (e.count&1) draw_sprite(1, e.x, sub32(y, 0x100000));
    }
}

}  // namespace s3k_spikes
