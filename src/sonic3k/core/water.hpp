// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>
#include <string>

#include "player_state_air.hpp"

namespace s3k_water {

using s3k_player::StateSlot;
using s3k_player::state_set;

// The states and draws Create sets, and the other entities' states the water sets.
constexpr std::uint64_t kStateWater = 0x1ba610, kDrawWater = 0x1b82e0, kStatePool = 0x1ba550, kDrawPool = 0x1b81a0,
                        kStateBubbler = 0x1b9c60, kDrawSprite = 0x1b80b0, kStateHeightTrigger = 0x1ba310,
                        kStateType5 = 0x1b93d0, kStateSplash = 0x1ba580, kStateBubble = 0x1b93e0,
                        kStateCountdown = 0x1ba020, kDrawCountdown = 0x1b80d0;
constexpr std::uint64_t kPlayerFlyToPlayer = 0x1e89e0, kPlayerFlyCarryTail = 0x1ec560, kPlayerRunOnWater = 0x1b8d50,
                        kDustPuff = 0x1c74b0, kShieldLightningFlash = 0x1f3b50, kPlayerStateGround = 0x1ea160,
                        kPlayerState1eba50 = 0x1eba50;
// The breath bubbles' and countdown numbers' states, and the player states they look at or set.
constexpr std::uint64_t kStateBubbleHeld = 0x1b93c0, kStateBubbleBreathed = 0x1b9b40, kStateCountdownEnd = 0x1ba240;
constexpr std::uint64_t kPlayerStateAir = 0x1e63a0, kPlayerState1ec820 = 0x1ec820, kPlayerState1eaa20 = 0x1eaa20,
                        kPlayerState1e69b0 = 0x1e69b0, kPlayerState1e7c10 = 0x1e7c10, kPlayerState15fa20 = 0x15fa20;
constexpr std::uint64_t kPlayerRideStates[4] = {0x197900, 0x197820, 0x1979e0, 0x197740};
enum Type : std::uint8_t { kWaterLevel = 0, kPool = 1, kBubbler = 2, kHeightTrigger = 3, kBubbler4 = 4, kType5 = 5,
                           kSplash = 6, kBubble = 7, kCountdown = 8 };
enum Shield : std::uint8_t { kShieldBubble = 2, kShieldFire = 3, kShieldLightning = 4 };
enum Animator { kEntityAnimator, kWakeAnimator };
constexpr std::int32_t kSurfaceUnreachable = 0x7fffffff;
constexpr std::int32_t kAirWarning1 = 360, kAirWarning2 = 660, kAirWarning3 = 960, kAirCountdown = 1080,
                       kAirDrowned = 1800;

inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t mul32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t px(std::int32_t v) {return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16);}

/** A Water entity's fields: the one updated, a pool, or one the water makes. */
struct WaterEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t angle = 0;
    std::int32_t alpha = 0;
    std::int32_t field_44 = 0;
    std::int32_t tile_collisions = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw;
    std::uint8_t type = 0;
    std::uint64_t link = 0;
    std::int32_t link_x = 0;
    std::int8_t bubble_index = 0;
    std::int8_t duds_left = 0;
    std::uint8_t flags_96 = 0;
    std::uint8_t size_offset = 0;
    std::uint8_t num_duds = 0;
    std::int32_t number = 0;
    std::uint8_t breathing = 0;
    std::int32_t size_x = 0, size_y = 0;
    std::int32_t height_left = 0, height_right = 0;
    std::int32_t destroy_on_trigger = 0;
    std::uint64_t tagged_button = 0;
    std::int32_t button_tag = 0;
    std::uint8_t color_r = 0, color_g = 0, color_b = 0;
    std::uint8_t priority = 0;
    std::int32_t speed = 0;
    std::int16_t hitbox_l = 0, hitbox_t = 0, hitbox_r = 0, hitbox_b = 0;
    std::int32_t popping = 0;
    std::int32_t pop_timer = 0;
    std::int32_t field_dc = 0;
    std::uint16_t players = 0;
    std::int32_t extra_vx = 0, extra_vy = 0;
    std::int32_t alt_vx = 0, alt_vy = 0;
    std::int32_t surface_waves = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t frame_count = 0;
    std::uint8_t loop_index = 0;
};

/** The player fields the water uses. */
struct WaterPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t interaction = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    StateSlot next_air_state;
    std::int32_t air_timer = 0;
    std::int32_t invincible_timer = 0;
    std::int32_t underwater = 0;
    std::int32_t sidekick = 0;
    std::uint8_t death_type = 0;
    std::int32_t field_304 = 0;
    std::int32_t field_3a4 = 0;
};

/** The player fields running on the water uses. */
struct RunPlayer {
    std::int32_t y = 0;
    std::int32_t vx = 0;
    StateSlot state;
    std::uint16_t animation = 0;
    std::int32_t jumping = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_press = 0;
};

/** A dust puff the fire shield leaves. */
struct WaterDust {
    std::int32_t vy = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
    std::uint16_t frame = 0;
};

/** A player's shield entity. */
struct WaterShield {
    std::uint8_t visible = 0;
    StateSlot state;
};

/** The player fields the breath bubbles and the countdown numbers use. */
struct BreathPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_vel = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    std::uint16_t animation = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t character = 0;
    std::int32_t air_timer = 0;
    std::int32_t underwater = 0;
    std::int32_t sidekick = 0;
};

/** The Water static's fields. */
struct WaterStatic {
    std::uint16_t class_id = 0;
    std::uint8_t active = 0;
    std::int32_t level = 0;                     // +4: the surface, with its waves
    std::int32_t base_level = 0;
    std::int32_t target_level = 0;
    std::int32_t level_speed = 0;
    std::int32_t breath_timer[4] = {};
    std::int32_t bubble_timer[4] = {};
    std::int32_t field_34[4] = {};
    std::int32_t bubble_sizes[18] = {};
    std::uint16_t ani_frames = 0;
    std::uint16_t big_bubble_frames = 0;
    std::uint16_t wake_frames = 0;
    std::int16_t hitbox_bubble[4] = {};
    std::int16_t hitbox_player[4] = {};
    std::uint16_t sfx_splash = 0;
    std::uint16_t sfx_breathe = 0;
    std::uint16_t sfx_warning = 0;
    std::uint16_t sfx_drown_alert = 0;
    std::uint16_t sfx_drown = 0;
    std::uint16_t sfx_skim = 0;
    std::uint16_t sfx_dna_grab = 0;
    std::uint16_t sfx_dna_burst = 0;
    std::uint16_t sfx_level_l = 0;
    std::uint16_t sfx_level_r = 0;
    std::int32_t channel_l = 0;
    std::int32_t channel_r = 0;
    std::int32_t level_sounds = 0;
    std::int32_t level_moving = 0;
    std::int32_t level_volume = 0;
    std::uint8_t palette_bank = 0;
    std::uint32_t saved_palette[256] = {};
    std::uint8_t palette_flash = 0;
    std::uint8_t no_splash = 0;
    std::int32_t run_x[4] = {};
    std::uint8_t run_direction[4] = {};
    std::int32_t skim_playing = 0;
};

/** The other statics and scene values the water reads. */
struct WaterContext {
    std::int32_t game_mode = 0;                 // scene +0
    std::int32_t stage_kind = 0;
    std::int32_t field_4c34dc = 0;
    std::int32_t zone_timer = 0;
    std::uint8_t zone_group_25e = 0, zone_group_260 = 0, zone_group_261 = 0, zone_group_262 = 0;
    std::int32_t player_count = 0;
    std::uint16_t shield_slot = 0;
    std::uint16_t dust_class = 0;               // Dust static +0
    std::uint8_t zone_layers = 0;
    std::int32_t field_4c3510 = 0;
    std::uint8_t scene_state = 0;
};

/** Where a splash goes: its pool, or the water level. */
struct PoolRef {
    std::uint64_t handle = 0;
    std::int32_t y = 0, size_y = 0;
};

namespace detail {

inline bool mode_1_or_3(std::int32_t mode) {return (static_cast<std::uint32_t>(mode-1)&~2u)==0;}

// The x of a breath bubble or a number: 6 px ahead of the player.
inline void ahead(WaterEntity& e, const WaterPlayer& p) {
    if (p.direction==0) {
        e.x = add32(e.x, 0x60000);
    } else {
        e.x = add32(e.x, -0x60000);
        e.angle = 0x100;
    }
}

template <class Engine>
inline void splash(WaterPlayer& p, const WaterStatic& w, const PoolRef* pool, bool group_first, Engine& engine) {
    if (!pool) {
        engine.create_water(kSplash, p.x, w.level);
    } else {
        WaterEntity& e = engine.create_water(kSplash, p.x, sub32(pool->y, pool->size_y>>1));
        // Entering sets the draw group first, leaving the link first: the same result.
        if (group_first) {
            e.draw_group = p.draw_group;
            e.link = pool->handle;
        } else {
            e.link = pool->handle;
            e.draw_group = p.draw_group;
        }
    }
    engine.play_sfx(w.sfx_splash);
}

}  // namespace detail

// a player under water lets out a round of breath bubbles every 60 frames, one every 512 frames or, at
// random one round in four, after 8..24 frames.
template <class Engine>
inline void breathe(WaterPlayer& p, WaterStatic& w, const WaterContext& c, std::int32_t slot, Engine& engine) {
    std::int32_t& round = w.breath_timer[slot];
    std::int32_t& next = w.bubble_timer[slot];
    const bool new_round = round<=0;
    if (!new_round) {
        --round;
        if (next>0) {
            --next;
            return;
        }
    } else {
        if (engine.rand(0, 3)==1) next = engine.rand(0, 16)+8;
        else next = 0x200;
        round = 0x3c;
    }
    WaterEntity& e = engine.create_water(kBubble, p.x, p.y);
    detail::ahead(e, p);
    e.vy = c.field_4c34dc!=0 ? -0x8800 : -0x10000;
    e.link_x = e.x;
    e.link = engine.handle(p);
    e.draw_group = static_cast<std::uint8_t>(p.draw_group+1);
    if (!new_round) next = 0x200;
}

// the countdown number n above a player.
template <class Engine>
inline void countdown(WaterPlayer& p, const WaterContext& c, std::int32_t n, Engine& engine) {
    WaterEntity& e = engine.create_water(kCountdown, p.x, p.y);
    detail::ahead(e, p);
    e.vy = -0x8800;
    e.link = engine.handle(p);
    e.link_x = e.x;
    e.number = n;
    e.draw_group = static_cast<std::uint8_t>(c.zone_group_261+1);
}

// State_Water (the water level, type 0).
template <class Engine>
inline void state_water(WaterEntity& self, WaterStatic& w, const WaterContext& c, Engine& engine) {
    engine.process_animation(self);
    w.level = add32(w.base_level, mul32(engine.sin(add32(c.zone_timer, c.zone_timer)), self.size_x));
    for (std::uint16_t slot = 0; static_cast<std::int32_t>(slot)<c.player_count; ++slot) {
        WaterPlayer& p = engine.player(slot);
        if (p.interaction==0) continue;
        if (p.state.callback==kPlayerFlyToPlayer) {
            std::int32_t tx, ty;
            if (engine.fly_target(p, tx, ty)) {
                p.x = tx;
                p.y = ty;
            }
        }
        w.run_x[slot] = 0;   // the arrays hold four players
        const std::int32_t acts = engine.can_act(p);
        if (!((acts==1&&p.state.callback!=kPlayerFlyCarryTail)||p.state.callback==kPlayerFlyToPlayer)) continue;

        std::uint16_t underwater = 0;
        PoolRef pool_found;
        bool has_pool = false;
        engine.for_each_active_water([&](WaterEntity& e, std::uint64_t handle) {
            if (e.type!=kPool) return;
            if (engine.touch_pool(e, handle, p)==1) {
                e.link = engine.handle(p);
                pool_found = PoolRef{handle, e.y, e.size_y};
                has_pool = true;
                underwater = engine.slot_of_entity(handle);
            } else if (e.link==engine.handle(p)) {
                e.link = 0;
                if (!has_pool) {
                    pool_found = PoolRef{handle, e.y, e.size_y};
                    has_pool = true;
                }
            }
        });
        if (p.y>w.level) underwater = 1;
        if (engine.can_act(p)==0&&p.state.callback!=kPlayerFlyToPlayer) underwater = 0;
        const std::uint16_t now = p.field_304!=1 ? underwater : 0;
        const std::int32_t before = p.underwater;

        if (now!=0) {
            p.underwater = now;
            if (before==0) {   // entering the water
                engine.update_physics(p);
                if (p.vy!=0) {
                    if (w.no_splash==0) detail::splash(p, w, has_pool ? &pool_found : nullptr, true, engine);
                    p.vy >>= 2;
                }
                p.vx >>= 1;
                p.air_timer = 0;
                w.breath_timer[slot] = 0x34;
                w.field_34[slot] = 0;
                continue;
            }
            if (p.invincible_timer<=0) {
                std::uint8_t shield = p.shield;
                if (shield==kShieldFire) {
                    WaterShield& sh = engine.entity_shield(static_cast<std::uint16_t>(c.shield_slot+engine.slot_of(p)));
                    p.shield = 0;
                    engine.reset(sh);
                    std::int32_t dx = static_cast<std::int16_t>((p.x>>16)-12);
                    for (int k = 0; k<4; ++k) {
                        const std::int32_t x = static_cast<std::int32_t>((static_cast<std::uint32_t>(p.x)&0xffffu)|
                                                                         (static_cast<std::uint32_t>(dx)<<16));
                        WaterDust& d = engine.create_dust(c.dust_class, x, w.level);
                        state_set(d.state, kDustPuff, 0);
                        d.draw_group = p.draw_group;
                        d.vy = -0x20000;
                        d.frame = static_cast<std::uint16_t>(engine.rand(0, 3));
                        dx = static_cast<std::int16_t>(dx+12);
                    }
                    shield = p.shield;
                }
                if (shield==kShieldLightning) {
                    WaterShield& sh = engine.entity_shield(static_cast<std::uint16_t>(c.shield_slot+engine.slot_of(p)));
                    p.shield = 0;
                    const std::uint32_t white = engine.palette(0, 0x10);
                    for (int i = 0; i<0x100; ++i) {
                        w.saved_palette[i] = engine.palette(w.palette_bank, static_cast<std::uint8_t>(i));
                        engine.set_palette(w.palette_bank, static_cast<std::uint8_t>(i), white);
                    }
                    state_set(sh.state, kShieldLightningFlash, 0);
                    w.palette_flash = 1;
                }
            }
            if (p.shield==kShieldBubble||p.field_3a4!=0) continue;
            breathe(p, w, c, slot, engine);
            const std::int32_t t = ++p.air_timer;
            const bool alert = detail::mode_1_or_3(c.game_mode);
            switch (t) {
            case kAirWarning1: case kAirWarning2: case kAirWarning3:
                if (p.sidekick==0) engine.play_sfx(w.sfx_warning);
                break;
            case kAirCountdown:
                countdown(p, c, 5, engine);
                if (alert) engine.play_sfx(w.sfx_drown_alert);
                else if (p.sidekick==0) engine.drown_jingle(7);
                break;
            case 1200: case 1320: case 1440: case 1560: case 1680:
                countdown(p, c, (1680-t)/120, engine);
                if (alert) engine.play_sfx(w.sfx_drown_alert);
                break;
            case 1140: case 1260: case 1380: case 1500: case 1620: case 1740:
                if (alert) engine.play_sfx(w.sfx_drown_alert);
                break;
            case kAirDrowned:
                p.death_type = 3;
                p.draw_group = c.zone_group_261;
                break;
            default:
                break;
            }
            continue;
        }

        if (before!=0) {   // leaving the water
            PoolRef left;
            const bool has_left = before>1;
            if (has_left) left = engine.water_at(static_cast<std::uint16_t>(before));
            p.underwater = 0;
            engine.update_physics(p);
            if (p.vy!=0) {
                if (w.no_splash==0) {
                    detail::splash(p, w, has_left ? &left : nullptr, false, engine);
                    engine.for_each_water([&](WaterEntity& e) {
                        if (e.type==kCountdown&&e.link==engine.handle(p)) engine.reset(e);
                    });
                }
                if (p.vy>=-0x40000) {
                    p.vy = add32(p.vy, p.vy);
                    if (p.vy<-0x100000) p.vy = -0x100000;
                }
            }
        } else if (p.state.callback==kPlayerRunOnWater) {
            w.run_x[slot] = p.x;
            w.run_direction[slot] = p.direction&1;
        } else {
            const std::int16_t bottom = engine.hitbox_bottom(p);
            const std::int32_t speed = p.vx<0 ? sub32(0, p.vx) : p.vx;   // 32 bits: -0x80000000 stays negative
            if (p.vy==0&&speed>=0x70000) {
                std::int32_t d = add32(sub32(px(bottom), w.level), p.y);
                if (d<0) d = sub32(sub32(w.level, p.y), px(bottom));
                if (static_cast<std::int32_t>(static_cast<std::uint32_t>(d)&0xffff0000u)<=0) {
                    p.y = sub32(w.level, px(bottom));
                    state_set(p.state, kPlayerRunOnWater, 0);
                    state_set(p.next_air_state, 0, 0);
                    p.direction = p.vx<=0 ? static_cast<std::uint8_t>(p.direction|1)
                                          : static_cast<std::uint8_t>(p.direction&0xfe);
                    w.run_x[slot] = p.x;
                    w.run_direction[slot] = p.direction&1;
                }
            }
        }
        if (p.sidekick==0&&p.air_timer>=kAirCountdown) {
            p.air_timer = 0;
            engine.music(7, 0);
        }
    }
}

// State_Splash: on its pool's surface, or the water level's; it goes when its animation ends.
template <class Engine>
inline void state_splash(WaterEntity& self, const WaterStatic& w, Engine& engine) {
    if (self.link==0) self.y = w.level;
    else if (self.link!=1) self.y = engine.pool_surface(self.link);
    engine.process_animation(self);
    if (engine.frame_id(self)==static_cast<std::int32_t>(engine.frame_count(self))-1) engine.reset(self);
}

// the player's state running on the water: the air control steers it, a jump leaves; it stays on the
// surface while it is on it and fast enough, slowing down without input, else it goes back to the ground state
//.
template <class Engine>
inline void state_run_on_water(RunPlayer& p, const WaterStatic& w, Engine& engine) {
    engine.air_control(p);
    if (p.jump_press!=0) {
        engine.jump_start(p);
        if (p.jumping!=0) return;
    }
    const std::int16_t bottom = engine.hitbox_bottom(p);
    std::int32_t d = add32(sub32(px(bottom), w.level), p.y);
    if (d<0) d = sub32(sub32(w.level, p.y), px(bottom));
    const std::int32_t speed = p.vx<0 ? sub32(0, p.vx) : p.vx;
    if (static_cast<std::int32_t>(static_cast<std::uint32_t>(d)&0xffff0000u)>0||speed<0x70000) {
        state_set(p.state, p.animation==15 ? kPlayerState1eba50 : kPlayerStateGround, 0);
        return;
    }
    p.y = sub32(w.level, px(bottom));
    if (p.input_left!=0||p.input_right!=0) return;
    if (p.vx>0) {
        const std::int32_t v = p.vx-0xc00;
        p.vx = v<=0 ? 0 : v;
    } else if (p.vx<0) {
        const std::int32_t v = p.vx+0xc00;
        p.vx = v>=0 ? 0 : v;
    }
}

namespace detail {
inline std::int32_t distance32(std::int32_t a, std::int32_t b) {
    const std::int32_t d = sub32(a, b);
    return d>=0 ? d : sub32(b, a);
}
}  // namespace detail

template <class Engine>
inline void state_height_trigger(WaterEntity& self, WaterStatic& w, Engine& engine) {
    if (self.tagged_button!=0) return;
    bool hit = false;
    std::int32_t hit_x = 0;
    for (int kind = 0; kind<2; ++kind)
        engine.for_each_entity(kind, [&](std::uint16_t slot, std::int32_t x, std::int32_t y) {
            if (slot!=0) return;
            if (detail::distance32(self.x, x)<self.range_x&&detail::distance32(self.y, y)<self.range_y) {
                hit = true;
                hit_x = x;
            }
        });
    if (!hit) return;
    w.target_level = hit_x>self.x ? self.height_right : self.height_left;
    if (self.speed>=0) {
        w.level_speed = static_cast<std::int32_t>(static_cast<std::uint32_t>(self.speed)<<15);
    } else {
        w.level = w.target_level;
        w.base_level = w.target_level;
        if (self.speed==-1) w.level_speed = 0;
    }
    if (self.destroy_on_trigger!=0) engine.reset(self);
}

// Create. @p data is the CreateEntity data (0 for a scene's entity, whose type is set).
template <class Engine>
inline void create(WaterEntity& self, std::uint64_t data, std::int32_t in_editor, WaterStatic& w,
                   const WaterContext& c, Engine& engine) {
    self.visible = 1;
    if (in_editor==1) return;
    if (data!=0) self.type = static_cast<std::uint8_t>(data);
    switch (self.type) {
    case kWaterLevel:
        if (c.game_mode==3&&engine.check_folder("CPZ")) {
            engine.reset(self);
            return;
        }
        self.active = 2;
        self.draw_group = static_cast<std::uint8_t>(c.zone_group_262-1);
        if (self.surface_waves!=0) {
            if (c.stage_kind!=4) {
                self.ink = 3;
                self.alpha = engine.check_folder("AIZ") ? 0x60 : 0xe0;
            } else {
                self.ink = 2;
                self.alpha = 0xa0;
            }
            engine.set_animation(kEntityAnimator, w.ani_frames, 0, true, 0);
        }
        state_set(self.state, kStateWater, 0);
        state_set(self.draw, kDrawWater, 0);
        self.size_x = static_cast<std::int16_t>(self.size_x>>16);
        w.base_level = self.y;
        w.target_level = self.y;
        return;
    case kPool:
        self.active = 4;
        self.draw_fx = 1;
        switch (self.priority) {
        case 0: self.draw_group = static_cast<std::uint8_t>(c.zone_group_25e-1); break;
        case 1: self.draw_group = c.zone_group_260; break;
        case 2: self.draw_group = c.zone_group_261; break;
        case 3: self.draw_group = static_cast<std::uint8_t>(c.zone_group_262-1); break;
        default: break;
        }
        self.range_x = self.size_x>>1;
        self.range_y = self.size_y>>1;
        self.hitbox_r = static_cast<std::int16_t>(self.size_x>>17);
        self.hitbox_l = static_cast<std::int16_t>(-self.hitbox_r);
        self.hitbox_b = static_cast<std::int16_t>(self.size_y>>17);
        self.hitbox_t = static_cast<std::int16_t>(-self.hitbox_b);
        if (self.surface_waves!=0) {
            engine.set_animation(kEntityAnimator, w.ani_frames, 0, true, 0);
            self.ink = 2;
            self.alpha = 0xb8;
        }
        state_set(self.state, kStatePool, 0);
        state_set(self.draw, kDrawPool, 0);
        return;
    case kBubbler:
    case kBubbler4:
        self.draw_group = c.zone_group_260;
        if (c.field_4c34dc!=0) self.ink = 3;
        self.alpha = 0x100;
        self.active = 4;
        self.range_x = self.range_y = 0x100000;
        engine.set_animation(kEntityAnimator, w.ani_frames, 2, true, 0);
        state_set(self.state, kStateBubbler, 0);
        state_set(self.draw, kDrawSprite, 0);
        return;
    case kHeightTrigger:
        self.active = self.button_tag>0 ? 2 : 4;
        self.visible = 0;
        self.range_x = self.size_x>>1;
        self.range_y = self.size_y>>1;
        state_set(self.state, kStateHeightTrigger, 0);
        state_height_trigger(self, w, engine);
        return;
    case kType5:
        self.draw_group = c.zone_group_25e;
        self.active = 4;
        self.range_x = self.range_y = 0x100000;
        state_set(self.state, kStateType5, 0);
        state_set(self.draw, 0, 0);
        return;
    case kSplash:
        self.active = 2;
        self.draw_group = static_cast<std::uint8_t>(c.zone_group_262-2);
        engine.set_animation(kEntityAnimator, w.ani_frames, 1, true, 0);
        state_set(self.state, kStateSplash, 0);
        state_set(self.draw, kDrawSprite, 0);
        return;
    case kBubble:
        self.active = 2;
        self.draw_group = c.zone_group_261;
        if (c.field_4c34dc!=0) self.ink = 3;
        self.alpha = 0x100;
        self.range_x = self.range_y = 0x800000;
        self.draw_fx = 4;
        self.scale_x = self.scale_y = 0x200;
        engine.set_animation(kEntityAnimator, w.ani_frames, 5, true, 0);
        state_set(self.state, kStateBubble, 0);
        self.field_44 = 1;
        state_set(self.draw, kDrawSprite, 0);
        return;
    case kCountdown:
        self.active = 2;
        self.draw_group = c.zone_group_261;
        if (c.field_4c34dc!=0) self.ink = 3;
        self.alpha = 0x100;
        self.range_x = self.range_y = 0x800000;
        if (c.field_4c34dc!=0) self.draw_fx = 4;
        self.scale_x = self.scale_y = 0x200;
        engine.set_animation(kEntityAnimator, w.ani_frames, 7, true, 0);
        state_set(self.state, kStateCountdown, 0);
        state_set(self.draw, kDrawCountdown, 0);
        return;
    default:
        return;
    }
}

namespace detail {

inline bool rides(std::uint64_t state) {
    for (std::uint64_t r : kPlayerRideStates)
        if (state==r) return true;
    return false;
}

inline std::uint8_t slot_bit(std::uint16_t slot) {return static_cast<std::uint8_t>(1u<<(slot&31));}

}  // namespace detail

template <class Engine>
inline void pop_bubble(WaterEntity& b, const WaterStatic& w, const WaterContext& c, bool released, Engine& engine) {
    if (b.field_dc>0) return;
    engine.set_animation(kEntityAnimator, w.ani_frames, 6, true, 0);
    b.vx = 0;
    b.vy = 0;
    engine.play_sfx(w.sfx_dna_burst);
    engine.for_each_active_player([&](BreathPlayer& p) {
        const std::uint16_t slot = engine.slot_of(p);
        const std::uint8_t bit = detail::slot_bit(slot);
        if ((b.players&bit)==0) return;
        if (released) {
            engine.set_player_animation(p, p.ani_frames, 15, true, 0);
            state_set(p.state, kPlayerStateAir, 0);
        } else if (p.state.callback==kPlayerState15fa20&&p.animation==0x2f) {
            engine.set_player_animation(p, p.ani_frames, 7, true, 0);
            state_set(p.state, kPlayerStateAir, 0);
        }
        engine.entity_shield(static_cast<std::uint16_t>(c.shield_slot+engine.slot_of(p))).visible = 1;
        b.players = static_cast<std::uint16_t>((b.players&0xff00u)|((b.players&0xffu)&~static_cast<unsigned>(bit)));
    });
}

template <class Engine>
inline void move_bubble(WaterEntity& b, const WaterStatic& w, const WaterContext& c, Engine& engine) {
    if (b.alt_vx==0&&b.alt_vy==0) {
        b.x = add32(b.x, b.vx);
        b.y = add32(b.y, b.vy);
    } else {
        b.x = add32(b.x, b.alt_vx);
        b.y = add32(b.y, b.alt_vy);
    }
    b.x = add32(b.x, b.extra_vx);
    b.y = add32(b.y, b.extra_vy);
    bool wobble;
    if (b.animation==3) wobble = b.frame_id<12;
    else if (static_cast<std::uint16_t>(b.animation-4)<=1) wobble = true;
    else wobble = b.animation==7&&(b.players&0xff)==0;
    if (wobble) {
        b.x = add32(static_cast<std::int32_t>(static_cast<std::uint32_t>(engine.sin(b.angle))<<9), b.link_x);
        b.angle = (b.angle+4)&0x1ff;
    }
    if (b.y>=w.level) return;
    bool in_pool = false;
    engine.for_each_active_water([&](WaterEntity& e, std::uint64_t handle) {
        if (e.type==kPool&&engine.touch_water(e, handle, b)==1) in_pool = true;
    });
    if (in_pool) return;
    if (b.animation==3) {
        if (b.frame_id<=12) {
            engine.reset(b);
        } else {
            engine.set_animation(kEntityAnimator, w.ani_frames, 6, false, 0);
            b.vy = 0;
        }
        return;
    }
    if (b.animation==7) {
        pop_bubble(b, w, c, false, engine);
        return;
    }
    engine.reset(b);
}

template <class Engine>
inline void state_bubble(WaterEntity& self, const WaterStatic& w, const WaterContext& c, Engine& engine) {
    const std::uint64_t link = self.link;
    if (self.animation==6&&self.frame_id==static_cast<std::int32_t>(self.frame_count)-1) engine.reset(self);
    if (link!=0) {
        const BreathPlayer& p = engine.breath_player(link);
        if (p.state.callback==kPlayerState1ec820&&self.frame_id<3) self.link_x = add32(self.link_x, 0x40000);
    }
    const std::int32_t speed = self.speed;
    if (speed!=-1) {
        if (speed!=0) {
            self.link_x = add32(self.link_x, self.vx);
            self.vx = add32(self.vx, speed);
        }
        move_bubble(self, w, c, engine);
        if (self.tile_collisions==1) {
            if (engine.tile_collision(self, c.zone_layers, 0, 0, 0, 0x100000)) {
                while (engine.tile_collision(self, c.zone_layers, 0, 0, 0, 0x100000)) self.y = add32(self.y, -0x10000);
            } else if (engine.tile_collision(self, c.zone_layers, 2, 0, 0, -0x100000)) {
                while (engine.tile_collision(self, c.zone_layers, 2, 0, 0, -0x100000)) self.y = add32(self.y, 0x10000);
            }
        }
    }
    engine.process_animation(self);
    if (self.frame_id>=4||self.animation==7) {
        if (self.popping!=0) {
            std::int32_t t = self.pop_timer;
            if (t==16) {
                engine.set_animation(kEntityAnimator, w.big_bubble_frames, 7, true, 0);
                self.scale_x = 0x180;
                self.scale_y = 0x180;
                t = self.pop_timer;
            }
            if (t>0) {
                self.pop_timer = t-1;
            } else {
                self.players = 0;
                state_set(self.state, kStateBubbleHeld, 0);
            }
        } else {
            engine.for_each_active_player([&](BreathPlayer& p) {
                if (!(engine.can_act(p)==1||p.state.callback==kPlayerFlyToPlayer)) return;
                const std::uint8_t bit = detail::slot_bit(engine.slot_of(p));
                bool held = false;
                engine.for_each_active_water([&](WaterEntity& e, std::uint64_t) {
                    if (!held&&e.state.callback==kStateBubbleHeld&&(e.players&bit)!=0) held = true;
                });
                if (p.shield==kShieldBubble||p.underwater==0||held) return;
                if (p.x<add32(self.x, -0x100000)||p.x>add32(self.x, 0x100000)) return;
                if (p.animation==0x1e) {
                    if (p.y<add32(self.y, -0x100000)||p.y>add32(self.y, 0x100000)) return;
                } else if (p.y<=self.y||p.y>add32(self.y, 0x100000)) {
                    return;
                }
                if (p.sidekick==0) {
                    state_set(self.state, kStateBubbleBreathed, 0);
                    self.number = 0;
                    self.vy = 0;
                    self.link = engine.handle(p);
                } else {
                    if (self.flags_96&1) return;
                    self.flags_96 |= 1;
                }
                if (!detail::rides(p.state.callback)) {
                    p.vx = 0;
                    p.vy = 0;
                    p.ground_vel = 0;
                    const std::uint16_t a = p.animation;
                    bool pose = true;
                    if (p.character==2) pose = a!=0x52&&a!=0x50&&a!=0x4e&&a!=0x4d&&a!=0x4c&&a!=0x4b;
                    else if (p.character==4) pose = a!=0x4d&&a!=0x4c&&a!=0x4b&&a!=0x4a&&a!=0x47&&a!=0x46;
                    if (pose&&a!=0x1e&&a!=0x32) {
                        engine.set_player_animation(p, p.ani_frames, 0x30, false, 0);
                        if (p.sidekick==0) self.breathing = 1;
                    }
                    if (p.state.callback==kPlayerState1e69b0) {
                        state_set(p.state, kPlayerStateAir, 0);
                        engine.player2_field_2e8(0x1e);
                    } else if (p.state.callback==kPlayerState1e7c10) {
                        state_set(p.state, kPlayerStateAir, 0);
                    }
                }
                p.air_timer = 0;
                if (p.sidekick==0) engine.music(7, 0);
                engine.play_sfx(w.sfx_breathe);
            });
        }
    }
    if (self.speed!=-1&&!engine.on_screen(self)) engine.reset(self);
}

template <class Engine>
inline void state_bubble_breathed(WaterEntity& self, Engine& engine) {
    BreathPlayer& p = engine.breath_player(self.link);
    if (p.state.callback==kPlayerState1eaa20||engine.can_act(p)==0) self.breathing = 0;
    if (self.speed!=0) {
        self.x = add32(self.x, self.vx);
        self.vx = add32(self.vx, self.speed);
    }
    engine.process_animation(self);
    self.scale_x = add32(self.scale_x, -0x18);
    self.scale_y = add32(self.scale_y, -0x18);
    const std::uint8_t breathing = self.breathing;
    if (self.scale_x<=0) {
        self.scale_x = 0;
        self.scale_y = 0;
        if (breathing==1) engine.set_player_animation(p, p.ani_frames, 5, false, 0);
        engine.reset(self);
    } else if (breathing==1) {
        engine.set_player_animation(p, p.ani_frames, 0x30, false, 0);
    }
}

template <class Engine>
inline void state_countdown(WaterEntity& self, const WaterStatic& w, Engine& engine) {
    const BreathPlayer& p = engine.breath_player(self.link);
    if (p.animation==0x1e) {
        self.link_x = add32(self.link_x, p.vx);
        self.y = add32(self.y, p.vy);
    }
    engine.process_animation(self);
    bool in_water = true;
    if (self.y<w.level) {
        in_water = false;
        engine.for_each_active_water([&](WaterEntity& e, std::uint64_t handle) {
            if (e.type==kPool&&engine.touch_water(e, handle, self)==1) in_water = true;
        });
    }
    const bool ended = self.animation==7&&self.frame_id==static_cast<std::int32_t>(self.frame_count)-1;
    if (!ended&&in_water) {
        self.y = add32(self.y, self.vy);
        self.x = add32(static_cast<std::int32_t>(static_cast<std::uint32_t>(engine.sin(self.angle))<<9), self.link_x);
        self.angle = (self.angle+4)&0x1ff;
        return;
    }
    engine.set_animation(kEntityAnimator, w.ani_frames, static_cast<std::uint16_t>(self.number+8), true, 0);
    std::int32_t tx, ty;
    engine.countdown_target(self.link, tx, ty);
    self.size_y = sub32(static_cast<std::int32_t>(static_cast<std::uint32_t>(self.y)&0xffff0000u),
                        static_cast<std::int32_t>(static_cast<std::uint32_t>(ty)&0xffff0000u));
    self.size_x = sub32(static_cast<std::int32_t>(static_cast<std::uint32_t>(self.x)&0xffff0000u),
                        static_cast<std::int32_t>(static_cast<std::uint32_t>(tx)&0xffff0000u));
    state_set(self.state, kStateCountdownEnd, 0);
}

// the digit pulses (its scale from Sin256 while its angle is below 0x280, 6 a frame), then shrinks by 8
// a frame and goes; a frame with the ID 0x39 ends it at once.
template <class Engine>
inline void state_countdown_end(WaterEntity& self, Engine& engine) {
    engine.process_animation(self);
    if (engine.sprite_frame_id(self)==0x39) {
        engine.reset(self);
        return;
    }
    if (self.angle<0x280) {
        self.scale_x = add32(engine.sin256(self.angle)>>1, 0x200);
        self.scale_y = add32(engine.sin256(add32(self.angle, 0x80))>>1, 0x200);
        self.angle = add32(self.angle, 6);
        return;
    }
    self.scale_x = add32(self.scale_x, -8);
    self.scale_y = add32(self.scale_y, -8);
    if (self.scale_x<=0) engine.reset(self);
}

template <class Engine>
inline void draw_countdown(WaterEntity& self, const WaterContext& c, Engine& engine) {
    std::int32_t x, y;
    if (self.state.callback==kStateCountdown) {
        x = self.x;
        y = self.y;
    } else {
        std::int32_t tx, ty;
        engine.countdown_target(self.link, tx, ty);
        x = add32(self.size_x, tx);
        y = add32(ty, self.size_y);
    }
    if (c.field_4c3510==3) {
        const std::uint8_t direction = self.direction;
        self.draw_fx = static_cast<std::uint8_t>(self.draw_fx|1);
        self.direction = 1;
        engine.draw_sprite(self, x, y);
        self.direction = direction;
        self.draw_fx = static_cast<std::uint8_t>(self.draw_fx&0xfe);
    } else {
        engine.draw_sprite(self, x, y);
    }
}

/** The screen Draw_Water and the palette hooks draw on (ScreenInfo of SceneInfo's current screen). */
struct WaterScreen {
    std::int32_t x = 0, y = 0;
    std::int32_t width = 0, height = 0;
};

template <class Engine>
inline void draw_water(WaterEntity& self, const WaterStatic& w, Engine& engine) {
    const std::int32_t y = w.level;
    if (self.surface_waves!=0) {
        const WaterScreen screen = engine.screen();
        std::int32_t width = engine.frame_width(self);
        const std::int32_t start = screen.x-screen.x%width;
        std::int32_t x = static_cast<std::int32_t>((static_cast<std::uint32_t>(width)+static_cast<std::uint32_t>(start)*2u)<<15);
        std::int32_t count = screen.width/width+2;
        while (count>0) {
            engine.draw_sprite(self, x, y);
            --count;
            width = engine.frame_width(self);
            x = add32(x, static_cast<std::int32_t>(static_cast<std::uint32_t>(width)<<16));
        }
    }
    self.draw_fx = static_cast<std::uint8_t>(self.draw_fx|1);
    self.ink = 0;
    for (int i = 0; i<4; ++i) {
        if (w.run_x[i]>0) {
            self.direction = w.run_direction[i];
            engine.draw_wake(self, w.run_x[i], y);
        }
    }
    self.draw_fx = static_cast<std::uint8_t>(self.draw_fx&0xfe);
    self.ink = 2;
}

template <class Engine>
inline void static_update(WaterStatic& w, const WaterContext& c, Engine& engine) {
    constexpr std::int32_t kFullVolume = 30;
    if (w.base_level!=w.target_level) {
        if (engine.check_folder("HCZ")&&w.level_moving!=0)
            w.level_volume = add32(w.level_volume, 1);
        if (w.base_level<w.target_level) {
            w.base_level = add32(w.base_level, w.level_speed);
            if (w.base_level>w.target_level)
                w.base_level = w.target_level;
        } else {
            w.base_level = sub32(w.base_level, w.level_speed);
            if (w.base_level<w.target_level)
                w.base_level = w.target_level;
        }
    } else {
        w.level_moving = 0;
        if (w.level_volume>kFullVolume)
            w.level_volume = kFullVolume;
        else if (w.level_volume>0)
            --w.level_volume;
    }
    if (w.level_sounds!=0) {
        const float volume = static_cast<float>(w.level_volume>kFullVolume ? kFullVolume : w.level_volume)*
                             0.033333335f;
        engine.set_channel(static_cast<std::uint8_t>(w.channel_l), volume, -1.0f, 1.0f);
        engine.set_channel(static_cast<std::uint8_t>(w.channel_r), volume, 1.0f, 1.0f);
    }
    if (w.level_volume>0) {
        if (w.level_sounds==0) {
            w.channel_l = engine.play_sfx_loop(w.sfx_level_l, 1);
            engine.set_channel(static_cast<std::uint8_t>(w.channel_l), 0.0f, -1.0f, 1.0f);
            w.channel_r = engine.play_sfx_loop(w.sfx_level_r, 1);
            engine.set_channel(static_cast<std::uint8_t>(w.channel_r), 0.0f, 1.0f, 1.0f);
            w.level_sounds = 1;
        }
    } else if (w.level_volume==0&&w.level_sounds!=0) {
        engine.stop_sfx(w.sfx_level_l);
        engine.stop_sfx(w.sfx_level_r);
        w.level_sounds = 0;
    }
    bool running = false;
    for (int i = 0; i<4; ++i)
        if (w.run_x[i]>0)
            running = true;
    if (running) {
        if (c.scene_state!=3)
            engine.process_wake();
        if (w.skim_playing==0) {
            engine.play_sfx_loop(w.sfx_skim, 0xdf2);
            w.skim_playing = 1;
        }
    } else if (w.skim_playing==1) {
        engine.stop_sfx(w.sfx_skim);
        w.skim_playing = 0;
    }
}

template <class Engine>
inline void draw_hook_underwater(const WaterStatic& w, Engine& engine) {
    const WaterScreen screen = engine.screen();
    std::int32_t line = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int16_t>(w.level>>16))-
                                                  static_cast<std::uint32_t>(screen.y));
    if (line<0)
        line = 0;
    else if (line>screen.height)
        line = screen.height;
    engine.set_active_palette(w.palette_bank, line, screen.height);
    engine.set_water_draw_pos(line);
}

template <class Engine>
inline void draw_hook_restore(Engine& engine) {
    const WaterScreen screen = engine.screen();
    engine.set_active_palette(0, 0, screen.height);
}

constexpr std::int32_t kBubbleSizes[18] = {2, 4, 2, 2, 2, 2, 4, 2, 4, 2, 2, 4, 2, 4, 2, 2, 4, 2};

inline void static_load(WaterStatic& w) {
    w = WaterStatic{};
    for (int i = 0; i<18; ++i)
        w.bubble_sizes[i] = kBubbleSizes[i];
    w.ani_frames = w.big_bubble_frames = w.wake_frames = 0xffff;
    w.sfx_splash = w.sfx_breathe = w.sfx_warning = w.sfx_drown_alert = w.sfx_drown = 0xffff;
    w.sfx_skim = w.sfx_dna_grab = w.sfx_dna_burst = w.sfx_level_l = w.sfx_level_r = 0xffff;
}

namespace detail {
inline std::int32_t bubble_size(const WaterStatic& w, int index) {
    if (index>=0&&index<18) return w.bubble_sizes[index];
    if (index>=-4&&index<0) return w.field_34[4+index];
    if (index==-5) return w.bubble_timer[3];
    return 0;   // beyond what a bubbler can reach
}
}  // namespace detail

template <class Engine>
inline void state_bubbler(WaterEntity& self, const WaterStatic& w, const WaterContext& c, Engine& engine) {
    self.visible = self.y>w.level ? 1 : 0;
    engine.for_each_active_water([&](WaterEntity& e, std::uint64_t handle) {
        if (e.type==kPool&&engine.touch_water(e, handle, self)==1) self.visible = 1;
    });
    if (self.visible==1&&engine.on_screen(self)==1) {
        self.number = sub32(self.number, 1);
        if (self.number<0) {
            if (self.flags_96==0) {
                self.flags_96 = 1;
                const std::int32_t r = engine.rand(0, 0x10000);
                self.size_offset = static_cast<std::uint8_t>(r&0xc);
                self.duds_left = static_cast<std::int8_t>(self.duds_left-1);
                self.bubble_index = static_cast<std::int8_t>(static_cast<std::int8_t>(r)%6);
                if (self.duds_left<0) {
                    self.flags_96 = static_cast<std::uint8_t>(self.flags_96|2);
                    self.duds_left = static_cast<std::int8_t>(self.num_duds);
                }
            }
            self.number = engine.rand(0, 0x20);
            WaterEntity& e = engine.create_water(kBubble, self.x, sub32(self.y, 0x20000));
            const std::int32_t size = detail::bubble_size(w, self.bubble_index+self.size_offset);
            if (c.field_4c34dc!=0) {
                const std::uint8_t loop = static_cast<std::uint8_t>(size);
                e.loop_index = loop;
                e.frame_count = static_cast<std::uint16_t>(loop+1);
            } else {
                const std::uint8_t step = static_cast<std::uint8_t>(sub32(size, 2)/2);
                engine.set_water_animation(e, w.ani_frames, static_cast<std::uint16_t>(5u-step), true, 0);
            }
            if (self.type==kBubbler4) {
                e.popping = 1;
                e.pop_timer = 0x10;
            }
            e.x = add32(e.x, static_cast<std::int32_t>(static_cast<std::uint32_t>(engine.rand(-8, 9))<<16));
            const std::int32_t angle = engine.rand(0, 0x100);
            e.angle = add32(angle, angle);
            e.vy = -0x8800;
            e.link_x = e.x;
            e.link = 0;
            if (self.flags_96&2) {
                if (engine.rand(0, 4)==0||self.bubble_index==0) {
                    if (!(self.flags_96&4)) {
                        engine.set_water_animation(e, w.ani_frames, 3, false, 0);
                        e.field_44 = 1;
                        self.flags_96 = static_cast<std::uint8_t>(self.flags_96|4);
                    }
                }
            }
            self.bubble_index = static_cast<std::int8_t>(self.bubble_index-1);
            if (self.bubble_index<0) {
                const std::int32_t more = engine.rand(0, 0x80);
                self.flags_96 = 0;
                self.number = add32(self.number, add32(more, 0x80));
            }
        }
    }
    engine.process_animation(self);
}

// State_Pool: with surfaceWaves its waves animate.
template <class Engine>
inline void state_pool(WaterEntity& self, Engine& engine) {
    if (self.surface_waves!=0) engine.process_animation(self);
}

template <class Engine>
inline void draw_pool(WaterEntity& self, Engine& engine) {
    if (self.surface_waves!=0) {
        std::int32_t width = engine.frame_width(self);
        std::int32_t x = add32(sub32(static_cast<std::int32_t>(static_cast<std::uint32_t>(width)<<15), self.size_x>>1), self.x);
        const std::int32_t y = sub32(self.y, self.size_y>>1);
        std::int32_t count = static_cast<std::int16_t>(static_cast<std::uint32_t>(self.size_x)>>16)/width;
        while (count>0) {
            engine.draw_sprite(self, x, y);
            --count;
            width = engine.frame_width(self);
            x = add32(x, static_cast<std::int32_t>(static_cast<std::uint32_t>(width)<<16));
        }
    }
    const std::uint32_t color = (static_cast<std::uint32_t>(self.color_r)<<16)+(static_cast<std::uint32_t>(self.color_g)<<8)+
                                self.color_b;
    engine.draw_rect(sub32(self.x, self.size_x>>1), sub32(self.y, self.size_y>>1), self.size_x, self.size_y, color,
                     0x100, 4, false);
}

// StageLoad.
template <class Engine>
inline void stage_load(WaterStatic& w, const WaterContext& c, Engine& engine) {
    w.active = 1;
    const bool s3k = static_cast<std::uint32_t>(c.stage_kind-4)<=2;
    w.ani_frames = engine.load_sprite(s3k ? "3K_Global/Water.bin" : "Global/Water.bin");
    w.level = kSurfaceUnreachable;
    w.base_level = w.level;
    w.target_level = w.level;
    w.no_splash = 0;
    w.palette_flash = 0;
    const std::int16_t bubble[4] = {-2, -2, 2, 2}, player[4] = {-1, -1, 1, 1};
    for (int k = 0; k<4; ++k) {
        w.hitbox_bubble[k] = bubble[k];
        w.hitbox_player[k] = player[k];
    }
    w.sfx_splash = engine.get_sfx("Stage/Splash.wav");
    w.sfx_breathe = engine.get_sfx("Stage/Breathe.wav");
    w.sfx_warning = engine.get_sfx("Stage/Warning.wav");
    w.sfx_drown = engine.get_sfx("Stage/Drown.wav");
    w.sfx_drown_alert = engine.get_sfx("Stage/DrownAlert.wav");
    w.sfx_skim = engine.get_sfx("3K_HCZ/Skim.wav");
    if (engine.check_folder("3K_HCZ1")||engine.check_folder("3K_HCZ2")) {
        w.wake_frames = engine.load_sprite("3K_HCZ/Wake.bin");
    } else if (engine.check_folder("HCZ")==1) {
        w.wake_frames = engine.load_sprite("HCZ/Wake.bin");
        w.big_bubble_frames = engine.load_sprite("HCZ/BigBubble.bin");
        w.sfx_level_l = engine.get_sfx("HCZ/WaterLevel_L.wav");
        w.sfx_level_r = engine.get_sfx("HCZ/WaterLevel_R.wav");
        w.sfx_dna_grab = engine.get_sfx("CPZ/DNAGrab.wav");
        w.sfx_dna_burst = engine.get_sfx("CPZ/DNABurst.wav");
    } else {
        return;
    }
    engine.set_animation(kWakeAnimator, w.wake_frames, 0, true, 0);
}

}  // namespace s3k_water
