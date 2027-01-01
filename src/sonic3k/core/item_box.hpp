// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_item_box {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateIdle = 0x1d4520, kStateFalling = 0x1d4320, kStateBreak = 0x1d41c0;
constexpr std::uint64_t kStateIconFinish = 0x1d4480, kStateDone = 0x1d4260;
// The player states the item box looks at or sets.
constexpr std::uint64_t kPlayerDeath = 0x1e7ac0, kPlayerDrown = 0x1e7f80, kPlayerHold = 0x1e7bf0;
constexpr std::uint64_t kPlayerFlyIn = 0x1e89e0, kPlayerDropIn = 0x1eb890, kPlayerRespawn = 0x1e2a80;
constexpr std::uint64_t kPlayerBoxHold1 = 0x1e6c50, kPlayerBoxHold2 = 0x1eaba0;

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct ItemBoxEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t platform_x = 0, platform_y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t alpha = 0;
    std::int32_t interaction = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink_effect = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t type = 0;
    std::int32_t contents_x = 0, contents_y = 0;
    std::int32_t move_x = 0, move_y = 0;
    std::int32_t contents_speed = 0;
    std::uint64_t stored_player = 0;
    std::int32_t sparkle_timer = 0;
    std::int32_t is_falling = 0;
    std::int32_t is_contents = 0;
    std::int32_t hidden = 0;
    std::int32_t plane_filter = 0;
    std::uint64_t box_frames = 0;
    std::int32_t box_frame = 0;
    std::uint16_t box_anim = 0;
    std::uint16_t box_count = 0;
    std::uint64_t contents_frames = 0;
    std::int32_t contents_frame = 0;
    std::uint16_t contents_anim = 0;
    std::uint16_t contents_count = 0;
    std::uint64_t overlay_frames = 0;
    std::int32_t overlay_frame = 0;
    std::uint16_t overlay_anim = 0;
    std::uint64_t sparkle_frames = 0;
    std::int32_t sparkle_frame = 0;
    std::uint16_t sparkle_anim = 0;
    std::uint16_t sparkle_duration = 0;
    std::uint64_t platform = 0;
    std::int32_t respawn_time = 0;
};

enum Animator { kBox = 0, kContents = 1, kOverlay = 2, kSparkle = 3 };

struct ItemPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t field_28 = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::int32_t field_48 = 0;
    std::int32_t interaction = 0;
    std::int32_t on_ground = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t tile_collisions = 0;
    std::uint8_t collision_plane = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int32_t hyper_ring = 0;
    std::int8_t shield = 0;
    StateSlot state;
    StateSlot state_100;
    StateSlot state_110;
    std::uint16_t animation = 0;
    std::uint16_t player_id = 0;
    std::int32_t character = 0;
    std::int32_t air_timer = 0;
    std::int32_t invincibility_timer = 0;
    std::int32_t speed_shoes_timer = 0;
    std::int32_t super_state = 0;
    std::int32_t sidekick = 0;
    StateSlot state_290;
    std::uint8_t field_2a0 = 0;
    std::int32_t pound = 0;
    std::int32_t field_308 = 0;
    std::uint64_t dust = 0;
};

/** An entity the item box makes (CreateEntity), as far as it writes it. */
struct CreatedEntity {
    std::int32_t y = 0;
    std::int32_t field_44 = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::uint64_t address = 0;                  // where the engine put it
};

/** The static's, scene's and other objects' values; the ones marked mutable change. */
struct ItemBoxContext {
    bool in_editor = false;
    std::uint8_t current_draw_group = 0;
    std::uint16_t entity_slot = 0;
    std::uint8_t minutes = 0, seconds = 0;
    std::int32_t screen_x = 0, screen_y = 0;
    std::int32_t screen_center_y = 0;
    std::int32_t screen_w = 0, screen_h = 0;
    std::uint8_t draw_group_low = 0, draw_group_high = 0, draw_group_players = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t zone_timer = 0;
    std::int32_t game_mode = 0;                 // scene +0
    std::int32_t ring_style = 0;
    std::uint8_t floor_mode = 0;
    std::int32_t options = 0;
    std::int32_t characters = 0;
    std::int32_t swap_queue = 0;
    std::int32_t no_lives = 0;
    std::int32_t music_mode = 0;
    std::int32_t trail_mode = 0;
    std::int32_t respawn_mode = 0;
    std::int32_t respawn_flags = 0;
    std::int32_t competition_boxes = 0;
    Hitbox box_hitbox, hidden_hitbox;
    std::int32_t broken_counter = 0;
    std::uint16_t frames = 0;
    std::uint16_t sfx_destroy = 0, sfx_teleport = 0, sfx_hyper_ring = 0, sfx_power_down = 0, sfx_recovery = 0;
    std::uint16_t sfx_blue = 0, sfx_bubble = 0, sfx_fire = 0, sfx_lightning = 0;
    std::uint16_t sfx_swap_fail = 0;
    std::uint16_t player_class = 0, explosion_class = 0, dust_class = 0;
    std::uint16_t stars_class = 0, trail_class = 0;
    std::uint16_t player_count = 0;
    std::uint16_t player_field_1170 = 0;
    std::int32_t player_1218 = 0;
    std::int32_t hud_24 = 0;
    std::int32_t hud_28[4] = {};
    StateSlot music_slot;
    bool achievements = false;
};

namespace detail {
inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t neg32(std::int32_t a) { return sub32(0, a); }
inline std::int32_t shl16(std::int32_t a) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << 16); }
inline std::int32_t high(std::int32_t a) { return static_cast<std::int16_t>(static_cast<std::uint32_t>(a) >> 16); }
inline std::int32_t abs16(std::int16_t a) { return a<0 ? -static_cast<std::int32_t>(a) : a; }
inline bool bit(std::int32_t v, std::int32_t i) { return (static_cast<std::uint32_t>(v) >> (i&31))&1; }
inline std::int32_t time_of(const ItemBoxContext& c) { return c.minutes*60+c.seconds; }
/** the extra life of a character. */
inline std::int32_t life_type(std::int32_t character) {
    switch (character) {
        case 2: return 8;
        case 4: return 9;
        case 8: return 0x13;
        case 0x10: return 0xf;
        case 0x20: return 0x10;
        default: return 7;
    }
}
/** whether the hitbox at the position is on screen. */
inline bool on_screen(std::int32_t x, std::int32_t y, const Hitbox& h, const ItemBoxContext& c) {
    const std::int32_t px = high(x), py = high(y);
    if (h.right+px<c.screen_x) return false;
    if (h.left+px>c.screen_x+c.screen_w) return false;
    if (h.bottom+py<c.screen_y) return false;
    if (h.top+py>c.screen_y+c.screen_h) return false;
    return true;
}
/** The contents' position over the box. */
inline void contents_position(ItemBoxEntity& e, const ItemBoxContext& c) {
    e.contents_x = e.x;
    const bool wide = static_cast<std::uint32_t>(c.ring_style-4)<=1;
    const std::int32_t d = wide ? 0x50000 : 0x30000;
    e.contents_y = e.direction==0 ? sub32(e.y, d) : add32(e.y, d);
}
}  // namespace detail

/** Create. Engine: set_animation(e, animator, frames, anim, force, frame), get_entity(slot) (an
 * ItemPlayer&), reset_self(e) (ResetEntity to the blank type). Returns false when the box removed itself. */
template <class Engine>
inline bool create(ItemBoxEntity& e, std::uint64_t data, const ItemBoxContext& c, Engine& engine) {
    using namespace detail;
    if (data!=0) e.type = static_cast<std::int32_t>(data);
    if (e.state.callback!=kStateDone) {
        engine.set_animation(e, kBox, c.frames, 0, true, 0);
        engine.set_animation(e, kContents, c.frames, 2, true, 0);
        engine.set_animation(e, kOverlay, c.frames, 3, true, 0);
        engine.set_animation(e, kSparkle, c.frames, 4, true, 0);
        ItemPlayer& leader = engine.get_entity(0);
        std::int32_t t = e.type;
        switch (t) {
            case 7: case 8: case 9: case 15: case 16: case 19:
                if (c.game_mode==2) t = 0;
                else if (c.game_mode==1) t = 0x12;
                else if (c.no_lives!=0) t = 0x11;
                else t = life_type(leader.character);
                e.type = t;
                break;
            case 13:
                if (c.options&0x80) break;
                [[fallthrough]];
            case 12:
                if (c.game_mode==1||c.game_mode==3) break;
                engine.reset_self(e);
                return false;
            default: break;
        }
        e.contents_frame = t;
    }
    e.draw_fx = 1;
    if (c.in_editor) return true;
    e.direction = static_cast<std::uint8_t>(e.direction << 1);
    e.active = 4;
    e.update_range_x = 0x400000;
    e.update_range_y = 0x400000;
    e.visible = 1;
    e.draw_group = (e.plane_filter>0&&((e.plane_filter-1)&2)) ? c.draw_group_high : c.draw_group_low;
    e.alpha = 0xff;
    if (e.state.callback==kStateDone) {
        engine.set_animation(e, kBox, c.frames, 1, true, e.box_frame);
    } else if (e.hidden==1) {
        state_set(e.state, 0, 0);
    } else if (e.is_falling==1) {
        e.active = 2;
        state_set(e.state, kStateFalling, 0);
    } else {
        state_set(e.state, kStateIdle, 0);
    }
    return true;
}

/** StageLoad (the static's sprites and hitboxes, the forced types, the sounds). Engine:
 * load_frames(path) (LoadSpriteAnimation, scope stage), for_all_boxes(f) (GetAllEntities, f(ItemBoxEntity&)),
 * reset_box(ItemBoxEntity&) (ResetEntity to the blank type), get_sfx(name). */
template <class Engine>
inline void stage_load(ItemBoxContext& c, Engine& engine) {
    const char* path = nullptr;
    bool wide = false;
    switch (c.ring_style) {
        case 0: case 1: path = "S1_Global/ItemBox.bin"; break;
        case 2: path = "S2_Global/ItemBox.bin"; break;
        case 3: path = "Global/ItemBox.bin"; break;
        case 4: case 5: case 6: path = "3K_Global/ItemBox.bin", wide = true; break;
        default: break;
    }
    if (path) {
        c.frames = engine.load_frames(path);
        const std::int16_t w = wide ? 12 : 15;
        c.box_hitbox = {static_cast<std::int16_t>(-w), -16, w, 16};
        c.hidden_hitbox = {static_cast<std::int16_t>(-w), -24, w, 16};
    }
    if (c.game_mode==3) {
        if (c.competition_boxes==1) engine.for_all_boxes([&](ItemBoxEntity& b) { b.type = 0xd; });
        else if (c.competition_boxes==2) engine.for_all_boxes([&](ItemBoxEntity& b) { b.type = 0xc; });
    } else if (c.options&0x80) {
        engine.for_all_boxes([&](ItemBoxEntity& b) { b.type = 0xd; });
    } else if (c.options&0x100) {
        engine.for_all_boxes([&](ItemBoxEntity& b) {
            if (static_cast<std::uint32_t>(b.type-2)<=2) b.type = 1;
        });
    }
    if (c.options&0x800) engine.for_all_boxes([&](ItemBoxEntity& b) { engine.reset_box(b); });
    c.sfx_destroy = engine.get_sfx("Global/Destroy.wav");
    c.sfx_teleport = engine.get_sfx("Global/Teleport.wav");
    c.sfx_hyper_ring = engine.get_sfx("Global/HyperRing.wav");
    c.sfx_power_down = engine.get_sfx("Stage/PowerDown.wav");
    c.sfx_recovery = engine.get_sfx("Global/Recovery.wav");
}

/** StaticUpdate (ring style 3: the palette's colours 60..63 cycle every 4 frames in banks 0 and 1).
 * Engine: rotate_palette(bank, start, end, right). */
template <class Engine>
inline void static_update(const ItemBoxContext& c, Engine& engine) {
    if (c.ring_style!=3||(c.zone_timer&3)) return;
    engine.rotate_palette(0, 0x3c, 0x3f, true);
    engine.rotate_palette(1, 0x3c, 0x3f, true);
}

/** Draw. Engine: draw(e, animator, at_contents) (DrawSprite, the contents' position or the entity's),
 * add_draw_list_ref(group, slot). */
template <class Engine>
inline void draw(ItemBoxEntity& e, const ItemBoxContext& c, Engine& engine) {
    if (e.hidden==1) return;
    if (e.is_contents==1) {
        if (c.draw_group_players==c.current_draw_group) {
            e.draw_fx = 0;
            engine.draw(e, kContents, true);
        } else {
            e.draw_fx = 1;
            e.ink_effect = 0;
            engine.draw(e, kBox, false);
            engine.add_draw_list_ref(c.draw_group_players, c.entity_slot);
        }
        return;
    }
    e.ink_effect = 0;
    engine.draw(e, kBox, false);
    engine.draw(e, kContents, true);
    if (c.ring_style==3) {
        e.ink_effect = 3;
        engine.draw(e, kOverlay, false);
        e.ink_effect = 0;
    }
    engine.draw(e, kSparkle, false);
}

template <class Engine>
inline bool fall(ItemBoxEntity& e, const ItemBoxContext& c, Engine& engine) {
    using namespace detail;
    if (e.direction!=0) return false;
    e.move_x = neg32(e.x);
    e.move_y = neg32(e.y);
    if (e.vel_y!=0) e.platform = 0;
    e.x = add32(e.x, e.vel_x);
    e.y = add32(e.y, e.vel_y);
    if (e.is_falling!=0) {
        if (c.floor_mode==0) e.vel_y = add32(e.vel_y, 0x3800);
        else if (c.floor_mode==2) e.vel_y = add32(e.vel_y, -0x3800);
    }
    bool landed = false, probe = false;
    std::uint8_t mode = 0;
    std::int32_t offset = 0;
    if (e.vel_y>=0&&c.floor_mode==0) {
        probe = true;
        mode = 0;
        offset = (e.direction==2&&e.box_anim==1) ? 0 : 0x100000;
    } else if (e.vel_y<=0&&c.floor_mode==2) {
        probe = true;
        mode = 2;
        offset = (e.direction==0&&e.box_anim==1) ? 0 : -0x100000;
    }
    if (probe&&engine.tile_collision(e, c.collision_layers, mode, 0, 0, offset)==1) {
        e.vel_y = 0;
        if (e.state.callback!=kStateIconFinish&&e.state.callback!=kStateBreak) e.active = 4;
        landed = true;
    }
    e.move_x = add32(e.move_x, e.x);
    e.move_y = add32(e.move_y, e.y);
    return landed;
}

/** The per-frame part of Idle and Falling after the players: the animators (and ring style 3's
 * sparkle timer: RSDK.Rand, engine rand(min, max)). */
template <class Engine>
inline void animate(ItemBoxEntity& e, const ItemBoxContext& c, Engine& engine) {
    engine.process_animation(e, kOverlay);
    if (e.type==0x12) engine.process_animation(e, kContents);
    if (c.ring_style!=3) {
        engine.process_animation(e, kSparkle);
        return;
    }
    if (e.sparkle_timer!=0) {
        --e.sparkle_timer;
        return;
    }
    engine.process_animation(e, kSparkle);
    if (e.sparkle_frame==0) {
        e.sparkle_timer = engine.rand(1, 0xf);
        e.sparkle_duration = static_cast<std::uint16_t>(engine.rand(1, 0x20));
    }
}

template <class Engine> inline void check_players(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine);
template <class Engine> inline void give_contents(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine);

/** the break by @p p (bouncing it when @p bounce). Engine: create_entity(class, data, x, y) (a
 * CreatedEntity&), play_sfx, rand(min, max), address(p). */
template <class Engine>
inline void smash(ItemBoxEntity& e, ItemPlayer& p, bool bounce, ItemBoxContext& c, Engine& engine) {
    using namespace detail;
    engine.create_entity(0, 0, e.x, e.y);
    if (bounce) {
        const bool pound = p.character==0x10&&p.animation==0x46;
        if (c.floor_mode==0) p.vel_y = pound ? add32(p.vel_y, -0x10000) : neg32(p.vel_y);
        else if (c.floor_mode==2) p.vel_y = pound ? add32(p.vel_y, 0x10000) : neg32(p.vel_y);
    }
    e.stored_player = engine.address(p);
    e.alpha = 0x100;
    e.contents_speed = -0x30000;
    e.active = 2;
    if (c.ring_style==3) {
        if (c.floor_mode==0) e.vel_y = -0x20000;
        else if (c.floor_mode==2) e.vel_y = 0x20000;
    }
    e.is_contents = 1;
    state_set(e.state, kStateBreak, 0);
    engine.set_animation(e, kBox, c.frames, 1, true, 0);
    e.box_frame = c.broken_counter;
    c.broken_counter = (c.broken_counter+1)%3;
    engine.set_animation(e, kOverlay, 0xffff, 0, true, 0);
    engine.set_animation(e, kSparkle, 0xffff, 0, true, 0);
    CreatedEntity& x = engine.create_entity(c.explosion_class, 0, e.x, add32(e.y, c.ring_style==3 ? -0x100000 : 0));
    x.draw_group = c.draw_group_high;
    engine.play_sfx(c.sfx_destroy);
    e.active = 2;
    if (e.type!=0xd||c.game_mode==1) return;
    std::int32_t t;
    for (;;) {
        t = engine.rand(0, 0xd);
        e.type = t;
        if (t==7) {
            if (c.game_mode==2) continue;
            t = life_type(p.character);
            e.type = t;
            break;
        }
        if (t==8||t==9||t==15||t==16) continue;
        if (t==12) {
            if (c.game_mode!=3) continue;
            break;
        }
        if (t>=2&&t<=4) {
            if (c.options&0x100) {
                e.type = 1;
                t = 1;
            }
        }
        break;
    }
    e.contents_frame = t;
}

template <class Engine>
inline void check_players(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    using namespace detail;
    static const Hitbox kAmy{-13, -16, 13, 16};
    engine.for_each_player([&](ItemPlayer& p) -> bool {
        if (e.plane_filter>0&&p.collision_plane!=((e.plane_filter-1)&1)) return true;
        if (e.interaction==0) return true;
        if (p.character==0x10&&p.pound>1&&e.platform==0&&engine.touch_circle(p, 0x1000000, e, 0x100000)) {
            if (c.floor_mode==0) {
                if (sub32(e.y, 0x800000)<p.y&&e.state.callback!=kStateFalling) {
                    e.active = 2;
                    state_set(e.state, kStateFalling, 0);
                    e.vel_y = -0x20000;
                    e.is_falling = 1;
                }
            } else if (c.floor_mode==2) {
                if (add32(e.y, 0x800000)>p.y&&e.state.callback!=kStateFalling) {
                    e.active = 2;
                    state_set(e.state, kStateFalling, 0);
                    e.vel_y = 0x20000;
                    e.is_falling = 1;
                }
            }
        }
        bool attack = false;
        if (p.sidekick==0) {
            const std::uint16_t a = p.animation;
            if (a==0xf) {
                if ((p.vel_y>=0&&c.floor_mode==0)||(p.vel_y<=0&&c.floor_mode==2)) attack = true;
                else if (static_cast<std::uint32_t>(c.ring_style-4)<=1) attack = true;
                else if (p.on_ground==1) attack = true;
                else attack = e.direction!=0;
            }
            switch (p.character) {
                case 1:
                    if (a==0x46) attack = true;
                    break;
                case 4:
                    if (a==0x47) attack = true;
                    attack = attack||a==0x4a;
                    break;
                case 8:
                    if (a==0x46) attack = true;
                    attack = attack||a==0x47;
                    if (engine.hammer_hits(e, kAmy)) {
                        smash(e, p, false, c, engine);
                        return false;
                    }
                    break;
                case 0x10:
                    if (a==0x46) attack = true;
                    attack = attack||p.pound>1;
                    break;
                default: break;
            }
        }
        if (attack) {
            if (c.ring_style==4) {
                if ((e.x>p.x&&p.vel_x>0)||(e.x<p.x&&p.vel_x<0)) {
                    c.box_hitbox = kAmy;
                    c.hidden_hitbox = {-13, -24, 13, 16};
                }
            }
            if (engine.badnik_touch(p, e, c.box_hitbox)==1) {
                const Hitbox ph = engine.player_hitbox(p);
                const std::int32_t foot = abs16(ph.bottom)+high(p.vel_y)+high(p.y);
                const std::int32_t lid = high(e.y)-abs16(c.box_hitbox.top);
                if (foot>lid) {
                    smash(e, p, true, c, engine);
                } else if (!((p.vel_y<=0&&c.floor_mode==0)||(p.vel_y>=0&&c.floor_mode==2))) {
                    smash(e, p, true, c, engine);
                }
                return false;
            }
            if (c.ring_style==4) {
                c.box_hitbox = {-12, -16, 12, 16};
                c.hidden_hitbox = {-12, -24, 12, 16};
            }
            return true;
        }
        e.x = sub32(e.x, e.move_x);
        e.y = sub32(e.y, e.move_y);
        const std::int32_t px = p.x, py = p.y;
        const int side = engine.check_box(p, e, c.box_hitbox);
        p.y = py;
        p.x = px;
        e.x = add32(e.x, e.move_x);
        e.y = add32(e.y, e.move_y);
        const auto ride = [&] {
            p.x = add32(p.x, e.move_x);
            p.y = add32(p.y, e.move_y);
        };
        if (side==1) {
            if (c.floor_mode==0) {
                ride();
            } else if (c.floor_mode==2) {
                e.active = 2;
                state_set(e.state, kStateFalling, 0);
                e.vel_y = 0x20000;
                e.is_falling = 1;
                if (p.on_ground==0) p.vel_y = -0x20000;
            }
        } else if (side==4) {
            if (c.floor_mode==0) {
                if (p.state.callback!=kPlayerBoxHold1&&p.state.callback!=kPlayerBoxHold2) {
                    e.active = 2;
                    state_set(e.state, kStateFalling, 0);
                    e.vel_y = -0x20000;
                    e.is_falling = 1;
                    if (p.on_ground==0) p.vel_y = 0x20000;
                }
            } else if (c.floor_mode==2) {
                ride();
            }
        }
        if (engine.check_box(p, e, c.box_hitbox)==4&&p.on_ground==1) {
            p.x = px;
            p.y = py;
        }
        return true;
    });
}

/** The explosion and the power-down sound at a player (the swaps). */
template <class Engine>
inline void power_down(std::int32_t x, std::int32_t y, ItemBoxContext& c, Engine& engine) {
    CreatedEntity& x1 = engine.create_entity(c.explosion_class, 1, x, y);
    x1.draw_group = c.draw_group_high;
    engine.play_sfx(c.sfx_power_down);
}

template <class Engine>
inline void give_contents(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    using namespace detail;
    ItemPlayer& p = engine.player_at(e.stored_player);
    for (;;) {
        switch (e.type) {
            case 0: engine.give_rings(p, 10, true); return;
            case 1:
                p.shield = 1;
                engine.apply_shield(p);
                engine.play_sfx(c.sfx_blue);
                return;
            case 2:
                p.shield = 2;
                engine.apply_shield(p);
                engine.play_sfx(c.sfx_bubble);
                p.air_timer = 0;
                engine.music(7, 0);
                if (c.achievements) engine.achievement(0x91, 0, 0, 1);
                return;
            case 3:
                p.shield = 3;
                engine.apply_shield(p);
                engine.play_sfx(c.sfx_fire);
                if (c.achievements) engine.achievement(0x91, 1, 0, 0);
                return;
            case 4:
                p.shield = 4;
                engine.apply_shield(p);
                engine.play_sfx(c.sfx_lightning);
                if (c.achievements) engine.achievement(0x91, 0, 1, 0);
                return;
            case 5:
                if (p.super_state!=0) return;
                engine.reset_entity(static_cast<std::uint16_t>(c.player_count+engine.entity_slot(p)), c.stars_class,
                                    engine.address(p));
                p.invincibility_timer = 0x4ec;
                engine.jingle(1);
                return;
            case 6:
                p.speed_shoes_timer = 0x4b0;
                engine.update_physics(p);
                if (p.super_state!=0) return;
                if (c.music_mode==3) {
                    engine.jingle(2);
                } else {
                    if (c.music_slot.timer!=0) --c.music_slot.timer;
                    if (c.music_slot.callback!=0) engine.run_music_state(c.music_slot.callback);
                }
                if (c.trail_mode==3)
                    engine.reset_entity(static_cast<std::uint16_t>(c.player_field_1170*2+engine.entity_slot(p)),
                                        c.trail_class, engine.address(p));
                return;
            case 7: case 8: case 9: case 15: case 16: case 17: case 19:
                engine.give_life(p);
                return;
            case 10: engine.check_hit(p, e); return;
            case 11:
                engine.play_sfx(c.sfx_hyper_ring);
                p.hyper_ring = 1;
                return;
            case 12:
                if (c.game_mode==1) {
                    if (c.swap_queue!=0&&p.animation!=0x37) {
                        std::int32_t ch = p.character;
                        c.swap_queue >>= 8;
                        if (c.swap_queue!=0) {
                            ch = static_cast<std::int32_t>(static_cast<std::uint32_t>(ch) << 8);
                            if (c.swap_queue&0xff00) ch = static_cast<std::int32_t>(static_cast<std::uint32_t>(ch) << 8);
                        }
                        c.swap_queue |= ch;
                        power_down(p.x, p.y, c, engine);
                        return;
                    }
                } else if (c.game_mode==3) {
                    engine.play_sfx(c.sfx_teleport);
                    return;
                }
                engine.play_sfx(c.sfx_swap_fail);
                return;
            case 13: {
                if (p.animation==0x37) {
                    engine.play_sfx(c.sfx_swap_fail);
                    return;
                }
                c.swap_queue = 0;
                const ItemPlayer& p0 = engine.get_entity(0);
                CreatedEntity& x0 = engine.create_entity(c.explosion_class, 1, p0.x, p0.y);
                x0.draw_group = c.draw_group_high;
                const ItemPlayer& p1 = engine.get_entity(1);
                power_down(p1.x, p1.y, c, engine);
                return;
            }
            case 14:
                engine.give_rings(p, 50, false);
                engine.transform(p);
                return;
            case 18: {
                if (e.contents_anim!=7) {
                    static const std::int32_t kSwap[7] = {1, 2, 3, 4, 0xb, 0xc, 0xd};
                    const std::int32_t f = e.contents_frame;
                    e.type = static_cast<std::uint32_t>(f-1)<=6 ? kSwap[f-1] : 0;
                    continue;
                }
                if (c.game_mode!=1) {
                    power_down(p.x, p.y, c, engine);
                    return;
                }
                const std::int32_t f = e.contents_frame;
                if (bit(c.characters, f)||c.characters==0x1f||(c.swap_queue&0xff0000)) {
                    engine.play_sfx(c.sfx_recovery);
                    return;
                }
                c.characters |= static_cast<std::int32_t>(1u << (f&31));
                ItemPlayer& s = engine.get_entity(1);
                if (s.class_id!=0) {
                    std::int32_t shift = 0;
                    if (c.swap_queue!=0) {
                        do shift += 8;
                        while ((c.swap_queue >> shift)!=0);
                    }
                    c.swap_queue |= static_cast<std::int32_t>((1u << (f&31)) << (shift&31));
                    c.hud_28[shift >> 3] = 0x78;
                    engine.play_sfx(c.sfx_recovery);
                    return;
                }
                s.class_id = c.player_class;
                c.player_1218 = 0;
                CreatedEntity& d = engine.create_entity(c.dust_class, 1, s.x, s.y);
                d.visible = 0;
                d.active = 0;
                d.field_44 = 1;
                d.y = shl16(c.screen_y-0x80);
                s.player_id = 1;
                const ItemPlayer& leader = engine.get_entity(0);
                if (leader.state.callback==kPlayerDeath||leader.state.callback==kPlayerDrown) {
                    state_set(s.state, kPlayerHold, 0);
                    s.vel_x = s.vel_y = 0;
                    s.x = s.y = static_cast<std::int32_t>(0xffe00000);
                    return;
                }
                ItemPlayer& b = engine.player_at(e.stored_player);
                s.vel_x = s.vel_y = 0;
                s.ground_vel = 0;
                s.x = s.y = static_cast<std::int32_t>(0xffc00000);
                s.field_28 = 0x80;
                if (s.character==2) {
                    state_set(s.state, kPlayerFlyIn, 0);
                } else {
                    state_set(s.state, kPlayerDropIn, 0);
                    s.field_308 = sub32(shl16(c.screen_center_y+0x10+c.screen_y), b.y);
                    s.draw_fx |= 4;
                    s.scale_x = s.scale_y = 0x400;
                    const std::int64_t m = static_cast<std::int64_t>(s.field_308)*static_cast<std::int32_t>(0xd5555555);
                    std::int32_t v = static_cast<std::int32_t>(m >> 32) >> 1;
                    v += static_cast<std::int32_t>(static_cast<std::uint32_t>(v) >> 31);
                    if (v>=-0x68000) v = -0x68000;
                    else if (v<=-0xe0000) v = -0xe0000;
                    s.vel_y = v;
                }
                s.dust = d.address;
                s.field_308 = 0;
                state_set(s.state_100, 0, 0);
                state_set(s.state_110, 0, 0);
                state_set(s.state_290, kPlayerRespawn, 0);
                s.field_48 = 0;
                s.interaction = 0;
                s.draw_group = c.draw_group_players;
                s.air_timer = 0;
                s.active = 2;
                s.collision_plane = 0;
                s.collision_mode = 0;
                s.tile_collisions = c.collision_layers;
                s.field_2a0 = 2;
                s.sidekick = 1;
                s.draw_fx = 3;
                s.visible = 1;
                c.hud_24 = 0x78;
                engine.play_sfx(c.sfx_recovery);
                return;
            }
            default: return;
        }
    }
}

template <class Engine>
inline void state_idle(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    detail::contents_position(e, c);
    check_players(e, c, engine);
    animate(e, c, engine);
}
template <class Engine>
inline void state_falling(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    if (fall(e, c, engine)) state_set(e.state, kStateIdle, 0);
    detail::contents_position(e, c);
    check_players(e, c, engine);
    animate(e, c, engine);
}

template <class Engine>
inline void state_break(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    fall(e, c, engine);
    if (e.contents_speed<0) {
        e.contents_y = detail::add32(e.contents_y, e.contents_speed);
        e.contents_speed = detail::add32(e.contents_speed, 0x1800);
        if (e.contents_speed<0) return;
    }
    e.contents_speed = 0;
    give_contents(e, c, engine);
    engine.set_animation(e, kContents, c.frames, 5, true, 0);
    state_set(e.state, kStateIconFinish, 0);
}

template <class Engine>
inline void state_icon_finish(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    fall(e, c, engine);
    engine.process_animation(e, kContents);
    if (e.contents_frame!=static_cast<std::int32_t>(e.contents_count)-1) return;
    engine.set_animation(e, kContents, 0xffff, 0, true, 0);
    e.respawn_time = detail::time_of(c);
    state_set(e.state, kStateDone, 0);
}

template <class Engine>
inline void state_done(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    fall(e, c, engine);
    if (c.respawn_mode!=4||!(c.respawn_flags&1)) return;
    const std::int32_t t = detail::time_of(c);
    if (static_cast<std::uint32_t>(t-e.respawn_time)<0x14) {
        if (detail::on_screen(e.x, e.y, c.box_hitbox, c)) e.respawn_time = t;
        return;
    }
    e.is_contents = 0;
    state_set(e.state, 0, 0);
    create(e, 0, c, engine);
}

/** Update. */
template <class Engine>
inline void update(ItemBoxEntity& e, ItemBoxContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case kStateIdle: state_idle(e, c, engine); break;
        case kStateFalling: state_falling(e, c, engine); break;
        case kStateBreak: state_break(e, c, engine); break;
        case kStateIconFinish: state_icon_finish(e, c, engine); break;
        case kStateDone: state_done(e, c, engine); break;
        default: break;
    }
    if (e.type!=0x12) return;
    const std::uint16_t a = e.contents_anim;
    if (a!=2&&(a<=6||a>8)) return;
    if (c.characters==0x1f&&c.game_mode==1) {
        engine.set_animation(e, kContents, c.frames, 8, false, 0);
        return;
    }
    engine.set_animation(e, kContents, c.frames, 7, false, 0);
    if (c.game_mode!=1) return;
    std::int32_t f = e.contents_frame;
    int tries = 0;
    while (detail::bit(c.characters, f)) {
        ++f;
        e.contents_frame = f;
        if (f>4) {
            e.contents_frame = 0;
            f = 0;
        }
        ++tries;
        if (tries>5) {
            engine.set_animation(e, kContents, c.frames, 8, false, 0);
            f = e.contents_frame;
        }
    }
}

}  // namespace s3k_item_box
