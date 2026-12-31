// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_player_death {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateDeath = 0x1e7ac0, kStateDeathHold = 0x1e7bf0, kStateDrown = 0x1e7f80,
                        kStateRespawn = 0x1ea790, kStateRespawnInput = 0x1e2a80;
constexpr std::uint64_t kZoneStateFade = 0x1ff640, kZoneDrawFade = 0x1fcd50;
constexpr std::uint16_t kAniDeath = 0x17, kAniDrown = 0x18;
constexpr std::uint16_t kZoneSlot = 12, kGameOverSlot = 16;
constexpr float kMusicFadeSpeed = 0.035f;

inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t px(std::int32_t v) {return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16);}

/** The player's camera fields the death uses. */
struct DeathCamera {
    std::int32_t y = 0;
    std::int32_t screen = 0;
    std::int32_t offset_y = 0;
};

/** The player fields the death uses. */
struct DeathPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t draw_fx = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::uint64_t field_48 = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int32_t rings = 0;
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t ring_extra_life = 0;
    std::int32_t score_extra_life = 0;
    StateSlot state;
    StateSlot next_air_state;
    StateSlot next_ground_state;
    DeathCamera* camera = nullptr;
    std::uint16_t ani_frames = 0;
    std::uint16_t player_id = 0;
    std::int32_t character = 0;
    std::int32_t field_1c0 = 0;
    std::int32_t blink_timer = 0;
    std::int32_t camera_lock = 0;
    std::int32_t super_state = 0;
    std::int32_t sidekick = 0;
    std::int32_t gravity = 0;
    StateSlot state_input;
    std::uint8_t death_type = 0;
    std::int32_t field_308 = 0;
    std::uint64_t dust = 0;
    std::uint64_t field_390 = 0, field_398 = 0;
    std::int32_t field_3a0 = 0;
};

struct DeathSave {
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t score_extra_life = 0;
    std::int32_t continues = 0;
    std::uint8_t character_bit = 0;
    std::int32_t character_queue = 0;
    std::int32_t characters = 0;
};

/** A Dust entity's fields the sidekick's death sets. */
struct DeathDust {
    std::int32_t y = 0;
    std::int32_t field_44 = 0;
    std::uint8_t active = 0;
    std::uint8_t visible = 0;
};

/** The scene, statics and globals the death reads and writes. */
struct DeathContext {
    // the scene
    std::int32_t game_mode = 0;
    std::int32_t characters = 0;
    std::uint8_t options = 0;
    std::int32_t ring_bonus = 0;
    std::int32_t ring_bonus_next = 0;
    std::int32_t lives_of[4] = {};
    std::int32_t continues = 0;
    std::int32_t cool_bonus[4] = {};
    std::int32_t save_slot = 0;
    std::int32_t character_queue = 0;
    std::int32_t character_flags = 0;
    std::uint8_t floor_mode = 0;
    std::int32_t field_4c34dc = 0;
    std::int32_t field_4c3510 = 0;
    std::int32_t field_4c3554 = 0;
    std::int32_t field_4c355c = 0;
    std::uint16_t player_class = 0;
    std::int32_t field_1218 = 0;
    std::int32_t saved_lives = 0, saved_score = 0, saved_score_extra_life = 0;
    std::uint16_t game_over_class = 0;
    std::uint32_t game_over_mask = 0;   // +4
    // the Zone static
    std::int32_t zone_228 = 0;
    std::uint8_t zone_draw_group = 0;
    std::uint16_t dust_class = 0;       // the Dust class id
    std::uint16_t list_pos = 0;
    std::int32_t scene_info_3c = 0;
    std::int32_t screen_y = 0;
    std::int32_t screen_h = 0;
    bool vs_hook = false;
    bool bounds_markers = false;        // the BoundsMarker static exists
    std::int32_t* water_level = nullptr;      // Water static +4 (null: no Water class)
    std::int32_t water_level_init = 0;
    std::int32_t global_hold = 0;
};

namespace detail {
// the index of the highest set bit, -1 for none or a negative value.
inline std::int32_t bit_index(std::int32_t v) {
    std::int32_t r = -1;
    while (v>0) {
        v >>= 1;
        ++r;
    }
    return r;
}
inline std::uint32_t bit(std::int32_t index) {return 1u<<(static_cast<std::uint32_t>(index)&31);}

template <class Engine>
inline void stats_hold(DeathPlayer& p, DeathContext& c, Engine& engine) {
    c.field_4c3554 = -1;
    if (engine.has_stats()) engine.stats(0x99, 0, c.list_pos, 0);
    state_set(p.state, kStateDeathHold, 0);
}

template <class Engine>
inline void save_progress(const DeathPlayer& p, DeathContext& c, DeathSave& s, Engine& engine) {
    s.lives = p.lives;
    s.score = p.score;
    s.score_extra_life = p.score_extra_life;
    s.continues = c.continues;
    if (c.game_mode==1) {
        c.characters &= 0xff;
        s.characters = c.characters;
        const std::uint32_t b = bit(bit_index(c.characters));
        c.character_flags = static_cast<std::int32_t>(b);
        s.character_bit = static_cast<std::uint8_t>(b);
        s.character_queue = c.character_queue;
    }
    if (c.save_slot!=-1) engine.save_file();
}

// The common tail of a player that stays a player (and of competition's game over); returns whether the
// competition's loss hook ran.
template <class Engine>
inline bool reset_extras(DeathPlayer& p, DeathContext& c, bool vs_done, Engine& engine) {
    p.field_308 = 0;
    bool lost = false;
    if (c.field_4c34dc!=0) {
        engine.competition_reset(p);
    } else if (c.vs_hook&&!vs_done) {
        p.death_type = 1;
        engine.vs_lost(p.player_id);
        lost = true;
    }
    if (c.bounds_markers) engine.bounds_apply_all(p);
    if (c.water_level) {
        engine.for_each_water([&](std::uint8_t type, auto water) {
            if (type==3) engine.water_reset(water);
            *c.water_level = c.water_level_init;
        });
    }
    return lost;
}
}  // namespace detail

template <class Engine>
inline void handle_death(DeathPlayer& p, DeathContext& c, Engine& engine) {
    if (c.field_4c355c!=0&&p.sidekick==0&&c.field_4c3510!=2) {
        detail::stats_hold(p, c, engine);
        return;
    }
    if (engine.has_stats()) engine.stats(0x80, 0, 0, 0);
    if (c.field_4c3510==4) {
        state_set(p.state, kStateDeathHold, 0);
        engine.mission_failed();
        return;
    }
    if (p.sidekick!=0) {
        c.field_1218 = 0;
        DeathDust& dust = engine.create_dust(c.dust_class, 1, p.x, p.y);
        dust.visible = 0;
        dust.active = 0;
        dust.field_44 = 1;
        if (c.floor_mode==0) dust.y = px(sub32(c.screen_y, 128));
        else if (c.floor_mode==2)
            dust.y = px(add32(add32(c.screen_h, 128), c.screen_y));
        if (c.game_mode==1) {
            const std::uint64_t leader = engine.leader_state();
            if (leader==kStateDeath||leader==kStateDrown) {
                state_set(p.state, kStateDeathHold, 0);
                p.vx = p.vy = 0;
                p.x = p.y = static_cast<std::int32_t>(0xffe00000u);
                return;
            }
        }
        p.draw_fx = 0x80;
        state_set(p.state, kStateRespawn, 0);
        p.dust = engine.dust_ref(dust);
        p.field_308 = 0;
        state_set(p.next_air_state, 0, 0);
        state_set(p.next_ground_state, 0, 0);
        state_set(p.state_input, kStateRespawnInput, 0);
        engine.leader_position(p.x, p.y);
        p.visible = 0;
        p.vx = p.vy = 0;
        p.ground_vel = 0;
        p.field_48 = 0;
        p.field_1c0 = 0;
        p.draw_group = c.zone_draw_group;
        p.active = 2;
        return;
    }

    bool vs_done = false;
    std::int32_t lives = p.lives;
    if (lives>0&&c.game_mode!=2&&!(c.options&0x40)) p.lives = --lives;
    c.saved_lives = lives;
    c.saved_score = p.score;
    c.saved_score_extra_life = p.score_extra_life;
    c.lives_of[p.player_id&3] = p.lives;
    if (c.game_mode!=1) {
        p.rings = 0;
        p.ring_extra_life = 0;
        p.field_390 = p.field_398 = 0;
        p.field_3a0 = 0;
        c.ring_bonus = 0;
        c.ring_bonus_next = 100;
    }
    c.cool_bonus[p.player_id&3] = 0;

    bool game_over;
    bool to_swap_tail = false;
    if (c.game_mode==1) {
        const std::int32_t b = detail::bit_index(p.character);
        if (b>=0) c.character_flags = static_cast<std::int32_t>(static_cast<std::uint32_t>(c.character_flags)&~detail::bit(b));
        if (c.character_flags!=0) {
            c.field_1218 = 0;
            if (c.character_queue!=0) {
                c.character_queue >>= 8;
            } else {
                c.characters &= 0xff;
                engine.remove_entity_class(1);
            }
            to_swap_tail = true;
            game_over = false;
        } else {
            game_over = true;
        }
    } else {
        game_over = p.lives==0&&!(c.options&0x40);
    }

    bool screen_off = false;
    if (to_swap_tail) {
        // L_cac9 (GetEntity(1) for player 0 in mode 1 is only looked up)
    } else if (game_over) {
        if (c.field_4c34dc!=0||c.game_mode!=3) p.class_id = 0;
        if (c.game_mode==3) {
            vs_done = detail::reset_extras(p, c, false, engine);
            goto end;
        }
        std::int32_t screen = 0;
        if (p.camera) {
            screen = p.camera->screen;
            engine.camera_follow_self(*p.camera);
        }
        if (c.field_4c3510==2) {
            if (c.field_4c355c!=0) {
                c.field_4c3554 = -1;
                if (engine.has_stats()) engine.stats(0x99, 0, c.list_pos, 0);
            }
            state_set(p.state, kStateDeathHold, 0);
            return;
        }
        engine.reset_entity(kGameOverSlot, c.game_over_class, 0);
        engine.set_game_over_player(engine.entity_slot(p));
        c.game_over_mask |= detail::bit(screen);
        screen_off = true;
    } else if (c.zone_228==1&&!(c.options&0x40)) {
        p.class_id = 0;
        DeathSave* s = engine.save_ram();
        if (c.game_mode==3||!s) goto end;
        engine.reset_entity_slot(kGameOverSlot, c.game_over_class, 1);
        detail::save_progress(p, c, *s, engine);
        engine.set_game_over_player(p.player_id);
        c.game_over_mask |= detail::bit(p.player_id);
        screen_off = true;
    } else if (c.game_mode==3) {
        if (c.field_4c34dc==0) goto end;
    } else {
        if (DeathSave* s = engine.save_ram()) detail::save_progress(p, c, *s, engine);
        engine.music_fade_out(kMusicFadeSpeed);
        engine.restart_fade();
        p.class_id = 0;
        goto end;
    }
    if (screen_off) {
        engine.api_b0(3);
        c.scene_info_3c = 0;
    }
    // L_cac9 and L_a9a both go on to the end.
end:
    if (p.class_id!=c.player_class) return;
    detail::reset_extras(p, c, vs_done, engine);
}

namespace detail {
// The common body of State_Death and State_Drown: the animation and the distance below the camera differ.
template <class Engine>
inline void fall(DeathPlayer& p, DeathContext& c, Engine& engine, std::uint16_t animation, std::int32_t reach) {
    if (p.super_state==2) p.super_state = 3;
    if (p.blink_timer!=0) {
        p.blink_timer = 0;
        p.visible = 1;
    }
    p.vx = 0;
    p.vy = add32(p.vy, p.gravity);
    engine.set_animation(p, p.ani_frames, animation, false, 0);
    if (p.sidekick==0&&p.camera) {
        const std::int32_t top = sub32(p.camera->y, p.camera->offset_y);
        if (c.floor_mode==0) {
            const std::int32_t lim = add32(top, reach);
            if (p.y>lim) p.y = lim;
        } else if (c.floor_mode==2) {
            const std::int32_t lim = sub32(top, reach);
            if (p.y<lim) p.y = lim;
        }
        p.camera_lock = 2;
    }
    if (c.floor_mode==0) {
        if (p.vy>0x100000) handle_death(p, c, engine);
    } else if (c.floor_mode==2) {
        if (p.vy<-0x100000) handle_death(p, c, engine);
    }
}
}  // namespace detail

template <class Engine>
inline void state_death(DeathPlayer& p, DeathContext& c, Engine& engine) {
    detail::fall(p, c, engine, kAniDeath, 0x1800000);
}

template <class Engine>
inline void state_drown(DeathPlayer& p, DeathContext& c, Engine& engine) {
    detail::fall(p, c, engine, kAniDrown, 0x1000000);
}

inline void state_death_hold(DeathContext& c) {c.global_hold = 1;}

/** The Zone entity's fade fields (slot 12). */
struct ZoneFade {
    StateSlot state;
    StateSlot draw;
    std::int32_t timer = 0;
    std::int32_t fade = 0;
    std::int32_t speed = 0;
    std::int32_t colour = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
};

/** The scene fields the fade touches. */
struct FadeScene {
    std::int32_t field_18 = 0;
    std::int32_t field_4c3410 = 0;
    std::int32_t field_4c34f8 = 0;
    std::uint8_t field_4c34fd = 0, field_4c34fe = 0, field_4c34ff = 0;
    std::int32_t field_4c3500 = 0;
    std::uint8_t field_4c3504 = 0, field_4c3505 = 0;
    std::int32_t field_4c3508 = 0;
};

// on the Zone entity in slot 12.
inline void start_fade_out(ZoneFade& z, FadeScene& s, std::int32_t speed, std::int32_t colour) {
    z.timer = 4;
    z.fade = 0;
    z.speed = speed;
    z.colour = colour;
    state_set(z.state, kZoneStateFade, 0);
    state_set(z.draw, kZoneDrawFade, 0);
    z.visible = 1;
    z.draw_group = 15;
    s.field_4c3410 = 0;
    s.field_18 = 0;
}

template <class Engine>
inline void state_fade(ZoneFade& z, FadeScene& s, Engine& engine) {
    z.fade = add32(z.fade, z.speed);
    if (z.fade<=0x400) return;
    if (s.field_4c34f8!=0) {
        const std::uint64_t leader = engine.leader_state();
        if (leader==kStateDeath||leader==kStateDrown) {
            engine.set_scene("Boss Attack", "");
            s.field_4c34fd = s.field_4c34fe = s.field_4c34ff = 0;
            s.field_4c3500 = 0;
            s.field_4c3504 = s.field_4c3505 = 0;
            s.field_4c3508 = 0;
        }
    }
    engine.load_scene();
}

template <class Engine>
inline void draw_fade(const ZoneFade& z, Engine& engine) {
    engine.fill_screen(z.colour, z.fade, add32(z.fade, -0x80), add32(z.fade, -0x100));
}

}  // namespace s3k_player_death
