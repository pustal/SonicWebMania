// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_update {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t STATE_CARRIED_BY_OBJECT = 0x15fa20;   // keeps its own direction flip
constexpr std::uint64_t STATE_LOOK_UP = 0x1eb2f0, STATE_CROUCH = 0x1e74e0;
constexpr std::uint64_t STATE_HURT = 0x1eaa20;
constexpr std::uint64_t STATE_1EB880 = 0x1eb880;              // character 0x20's state
constexpr std::uint64_t STATE_FLY = 0x1e80b0, STATE_FLY_CARRY = 0x1e8540;
constexpr std::uint64_t STATE_HAMMER_START = 0x1ea720;        // Amy's super hammer
constexpr std::uint64_t STATE_RESPAWN = 0x1ea790;             // sidekick flying back in
constexpr std::uint64_t STATE_GRAVITY_NULL = 0x1e31d0;
constexpr std::uint64_t STATE_DEBUG_BLOCK = 0x1ec280;
constexpr std::uint64_t STATE_AIR = 0x1e63a0, STATE_GROUND = 0x1ea160;
constexpr std::uint64_t STATE_FLY_TO_PLAYER = 0x1e89e0;
constexpr std::uint64_t STATE_DELAYED_INPUTS = 0x1e2a80;      // player_sidekick.hpp
constexpr std::uint64_t STATE_CAMERA_1C2280 = 0x1c2280;
constexpr std::uint64_t NO_HAMMER_STATES[4] = {0x210790, 0x210ae0, 0x210c60, 0x210660};

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct TileLayer {   // the parts of an engine tile layer this routine touches
    std::int32_t scroll_x = 0;
    std::int32_t scroll_y = 0;
    std::int32_t field_18 = 0;
};

struct UpdateCamera {
    StateSlot state;
    std::int32_t look_offset = 0;
};

struct UpdatePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0;
    std::int32_t scale_y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::uint64_t field_48 = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t field_5b = 0;
    std::uint8_t visible = 0;
    std::uint64_t tile_collisions = 0;
    std::int32_t rings = 0;
    std::uint8_t field_e9 = 0;
    StateSlot state;
    StateSlot slot_100;
    StateSlot slot_110;
    StateSlot gravity_state;
    UpdateCamera* camera = nullptr;
    std::uint16_t animation = 0;
    std::uint16_t sprite_set = 0;
    std::uint16_t field_196 = 0;
    const Hitbox* outer_box = nullptr;
    const Hitbox* inner_box = nullptr;
    std::int32_t character_id = 0;
    std::int32_t field_1c0 = 0;
    std::int32_t invincibility = 0;
    std::int32_t speed_shoes = 0;
    std::int32_t blink_timer = 0;
    std::int32_t camera_timer = 0;
    std::int32_t field_1e0 = 0;
    std::int32_t field_1e4 = 0;
    std::int32_t field_1ec = 0;
    std::int32_t field_1f0 = 0;
    std::int32_t super_state = 0;
    std::int32_t sidekick = 0;
    std::int32_t field_218 = 0;
    std::int32_t field_21c = 0;
    std::int32_t fly_accel = 0;
    std::int32_t field_250 = 0;
    std::int32_t field_26c = 0, field_270 = 0, field_274 = 0, field_278 = 0;
    StateSlot input_parked;
    StateSlot input;
    std::uint8_t controller = 0;
    std::uint8_t field_2fc = 0;
    std::int32_t respawn = 0;
    std::int32_t field_304 = 0;
    std::int32_t field_308 = 0;
    std::int32_t field_368 = 0;
    std::int32_t field_3a4 = 0;
    std::int32_t field_3ac = 0;
    std::uint8_t field_3b9 = 0;
};

struct UpdateContext {
    std::int32_t game_mode = 0;           // scene +0
    std::uint8_t floor_mode = 0;
    std::int32_t scene_4c3408 = 0;
    std::uint16_t player_class = 0;       // Player static +0
    std::int32_t offscreen_timer = 0;
    std::int32_t field_12cc = 0;
    std::uint16_t super_sfx = 0;
    std::int32_t field_1290 = 0, field_1294 = 0;
    std::uint16_t zone_layer_244 = 0;
    std::uint16_t zone_layer_246 = 0;
    std::uint16_t zone_layers_250 = 0;
    std::uint32_t zone_layers_254 = 0;
    std::int32_t screen_x = 0, screen_y = 0, screen_w = 0;
    std::int32_t screen_cx = 0, screen_cy = 0;
    const std::int32_t (*buttons)[36] = nullptr;                   // controller tables
    std::uint8_t frame_flag = 1;          // cleared each update
    bool alt_movement = false;
    StateSlot* music_slot = nullptr;
};

namespace detail {
inline std::int32_t wrap_add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t wrap_sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
// |p - s - c| as the original computes it: decided by the sign of the wrapped difference.
inline std::int32_t screen_distance(std::int32_t pos, std::int32_t screen, std::int32_t centre) {
    const std::int32_t d = wrap_sub(wrap_sub(pos, screen), centre);
    return d<0 ? wrap_sub(wrap_add(screen, centre), pos) : d;
}
template <class P, class E>
void run(StateSlot& s, P* owner, E& e) {
    if (s.timer!=0) --s.timer;
    if (s.callback!=0) e.run_state(s.callback, owner);
}
// true when every player (entity iteration over the Player class) has the field at or below 0
template <class E, class F>
bool none_of_players(const UpdateContext& c, E& e, F field) {
    bool all = true;
    e.for_each_player(c.player_class, [&](const UpdatePlayer& o) { all = field(o)<=0 ? all : false; });
    return all;
}
}  // namespace detail

/** a sidekick off screen for 240 frames comes back flying (the results and AIZ's fire run it, too). */
template <class E>
void sidekick_offscreen(UpdatePlayer& p, UpdateContext& c, E& e) {
    using namespace detail;
    if (p.sidekick==1 && e.entity_class(0)==c.player_class) {
        const bool near = screen_distance(p.x>>16, c.screen_x, c.screen_cx)<wrap_add(c.screen_cx, 0x60) &&
                          screen_distance(p.y>>16, c.screen_y, c.screen_cy)<wrap_add(c.screen_cy, 0x60);
        if (near) c.offscreen_timer = 0;
        else ++c.offscreen_timer;
        if (c.offscreen_timer>=0xf0) {
            c.offscreen_timer = 0;
            state_set(p.state, STATE_RESPAWN);
            p.respawn = 1;
            p.x = -0x400000;
            p.y = -0x400000;
            p.field_308 = 0;
            state_set(p.slot_100, 0);
            state_set(p.slot_110, 0);
            state_set(p.input, STATE_DELAYED_INPUTS);
            p.scale_x = 0x200;
            p.scale_y = 0x200;
            p.vx = 0;
            p.field_5b &= 0xfb;
            p.vy = 0;
            p.ground_vel = 0;
            p.field_48 = 0;
            p.blink_timer = 0;
            p.visible = 1;
            p.field_1c0 = 0;
        }
    }
}

template <class E>
void update(UpdatePlayer& p, UpdateContext& c, E& e) {
    using namespace detail;
    c.frame_flag = 0;
    if (p.state.callback!=STATE_CARRIED_BY_OBJECT) {
        if (c.floor_mode==2) p.direction |= 2;
        else p.direction &= 0xfd;
    }
    if (p.field_196==0) c.field_12cc = 0;
    run(p.input_parked, &p, e);
    run(p.input, &p, e);

    sidekick_offscreen(p, c, e);

    if (UpdateCamera* cam = p.camera) {
        if (p.camera_timer>0) {
            const bool done = --p.camera_timer==0;
            const std::int32_t px = static_cast<std::int16_t>(static_cast<std::uint32_t>(p.x)>>16);
            bool release = done;
            if (!done) {
                if (p.vx>0) release = px>=wrap_add(wrap_add(c.screen_w, -0x20), c.screen_x);
                else if (p.vx<0) release = px<=wrap_add(c.screen_x, 0x20);
            }
            if (release) state_set(cam->state, STATE_CAMERA_1C2280);
        } else if (p.state.callback!=STATE_LOOK_UP && p.state.callback!=STATE_CROUCH) {
            if (cam->look_offset>0) cam->look_offset -= 2;
            else if (cam->look_offset<0) cam->look_offset += 2;
        }
    }

    // invincibility
    if (p.invincibility>0) {
        if (--p.invincibility==0) {
            e.restore_shield(p);
            if (!(c.game_mode==1 && p.sidekick!=0) &&
                none_of_players(c, e, [](const UpdatePlayer& o) { return o.invincibility; }))
                e.music(1, 1);
        }
    } else if (p.invincibility<0) {
        ++p.invincibility;
    }

    // speed shoes (negative: slowed down)
    bool shoes_ended = false;
    if (p.speed_shoes>0) {
        if (--p.speed_shoes==0) {
            e.update_physics(p);
            if (none_of_players(c, e, [](const UpdatePlayer& o) { return o.speed_shoes; })) {
                if (c.scene_4c3408==3) e.music(2, 1);
                else if (c.music_slot) run<UpdatePlayer>(*c.music_slot, nullptr, e);
            }
            shoes_ended = true;
        }
    } else if (p.speed_shoes<0) {
        if (++p.speed_shoes==0) {
            e.update_physics(p);
            shoes_ended = true;
        }
    }
    if (shoes_ended && c.game_mode==3) p.field_e9 = p.rings>0 ? 4 : 0;

    // blinking after a hit
    if (p.state.callback!=STATE_HURT && p.blink_timer>0) {
        --p.blink_timer;
        p.visible = (p.blink_timer&4)==0;
    }
    if (p.blink_timer<0) {
        ++p.blink_timer;
        p.visible = 1;
    }
    if (p.character_id==0x20 && p.state.callback!=STATE_1EB880 && p.field_304==0) {
        c.field_1290 = 0;
        c.field_1294 = 0;
    }
    if (p.field_368>0) --p.field_368;
    e.super_form(p);

    if (p.character_id==2) {
        if (p.state.callback!=STATE_FLY && p.state.callback!=STATE_FLY_CARRY && p.fly_accel!=0) p.fly_accel = 0;
    } else if (p.character_id==8) {   // super Amy's hammer on button 8
        if (c.buttons[p.controller][25]!=0 && p.super_state==2 && p.field_3a4==1 && e.hammer_allowed()) {
            bool blocked = false;
            for (std::uint64_t s : NO_HAMMER_STATES) blocked |= p.state.callback==s;
            if (!blocked) {
                const std::uint16_t a = p.animation;
                if (a<=4 || a==0x19 || a==0x1a) {
                    e.set_animation(p.sprite_set, 0x48, p, false, 0);
                    state_set(p.state, STATE_HAMMER_START);
                    p.field_3b9 = 0;
                } else if ((a>=5 && a<=0xf) || a==0x14 || a==0x15 || a==0x30 || a==0x46) {
                    e.hammer_queue();
                }
            }
        }
    }

    // plane switching against the zone's two collision layer sets
    if (p.field_218==3 || p.field_21c==3) p.field_2fc = 1;
    const std::uint8_t layers = p.collision_layers;
    p.field_218 = 0;
    p.field_21c = 0;
    if ((c.zone_layers_254&layers)!=0) {
        TileLayer& layer = e.tile_layer(c.zone_layer_246);
        layer.scroll_x = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.field_26c))>>16;
        layer.scroll_y = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.field_270))>>16;
        const std::int32_t left = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.hitbox(p, 0)->left+1)<<16);
        const std::int32_t right = wrap_sub(static_cast<std::int32_t>(static_cast<std::uint32_t>(e.hitbox(p, 0)->right)<<16), 0x10000);
        const std::int32_t bottom = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.hitbox(p, 0)->bottom)<<16);
        bool hit = e.tile_collision(p, static_cast<std::uint16_t>(c.zone_layers_254), left, bottom) ||
                   e.tile_collision(p, static_cast<std::uint16_t>(c.zone_layers_254), right, bottom);
        bool done = false;
        if (!hit && p.tile_collisions!=c.zone_layer_246) {
            p.collision_layers |= static_cast<std::uint8_t>(c.zone_layers_250);
            done = true;
        }
        if (!done) {
            const auto dx = static_cast<std::uint16_t>((static_cast<std::uint32_t>(p.field_274)>>16)-(static_cast<std::uint32_t>(p.field_26c)>>16));
            const auto dy = static_cast<std::uint16_t>((static_cast<std::uint32_t>(p.field_278)>>16)-(static_cast<std::uint32_t>(p.field_270)>>16));
            if (dx!=0 || dy!=0)
                e.move(p, static_cast<std::int32_t>(static_cast<std::uint32_t>(dx)<<16), static_cast<std::int32_t>(static_cast<std::uint32_t>(dy)<<16));
            hit = e.tile_collision(p, c.zone_layers_250, left, bottom) || e.tile_collision(p, c.zone_layers_250, right, bottom);
            if (hit || p.tile_collisions==c.zone_layer_244) {
                if (e.tile_layer(c.zone_layer_246).field_18>0 && p.on_ground!=0)
                    p.collision_layers &= static_cast<std::uint8_t>(~c.zone_layers_250);
            }
        }
    }

    if (p.respawn!=0) {
        state_set(p.state, STATE_RESPAWN);
        state_set(p.gravity_state, STATE_GRAVITY_NULL);
    }
    if (p.field_1ec!=0 && p.state.callback!=STATE_DEBUG_BLOCK) {
        if (p.state.callback==STATE_AIR || p.state.callback==STATE_GROUND) {
            state_set(p.state, STATE_DEBUG_BLOCK);
        } else {
            e.reset_entity(9);
            p.field_1ec = 0;
            e.stop_sfx(c.super_sfx);
            p.super_state = 3;
            e.update_physics(p);
        }
    }
    if (p.state.callback!=STATE_FLY_TO_PLAYER) run(p.state, &p, e);

    if (p.field_1f0==0 && p.class_id==c.player_class) {
        if (p.field_250>=0) p.field_250 = 0;
        p.field_1e4 = 0;
        if (p.field_3ac==0) {
            if (p.outer_box==nullptr) {
                p.outer_box = e.hitbox(p, 0);
                const Hitbox* inner = e.hitbox(p, 1);
                p.field_1e0 = p.on_ground;
                p.inner_box = inner;
                e.process_movement(p, p.outer_box, inner, c.alt_movement);
                p.outer_box = nullptr;
            } else {
                p.field_1e0 = p.on_ground;
                e.process_movement(p, p.outer_box, p.inner_box, c.alt_movement);
            }
            p.collision_layers &= static_cast<std::uint8_t>(~c.zone_layers_254);
        }
        if (p.on_ground==1) {
            if (p.collision_mode==0) p.field_21c |= 1;
            else if (p.collision_mode==2) p.field_21c |= 2;
        }
    }
}

}  // namespace s3k_player_update
