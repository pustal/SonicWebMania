// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_climb.hpp"
#include "player_state_air.hpp"

namespace s3k_starpost {

using s3k_player::Hitbox;
using s3k_player::StateSlot;

constexpr std::uint64_t kStateIdle = 0x1fb370;
constexpr std::uint64_t kStateSpinning = 0x1fb3d0;

constexpr std::uint64_t kBonusRotatingSlot = 0x1fd400;
constexpr std::uint64_t kBonusGlowingSpheres = 0x1fd300;
constexpr std::uint64_t kBonusGachapon = 0x1fd2a0;

// The animators (each 0x20 bytes, the frame 8 bytes in): the pole, the ball, the stars.
constexpr int kPole = 0, kBall = 1, kStars = 2;

struct StarPostEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t angle = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t id = 0;
    std::int32_t vs_remove = 0;
    std::int32_t ball_speed = 0;
    std::int32_t turns = 0;
    std::int32_t star_timer = 0;
    std::int32_t bonus_stage = 0;
    std::int32_t star_angle_x = 0;
    std::int32_t star_angle_y = 0;
    std::int32_t star_radius = 0;
    std::int32_t ball_x = 0, ball_y = 0;
    std::int16_t ball_anim_speed = 0;
    std::int32_t star_frame = 0;
    std::int16_t bonus_left = 0, bonus_top = 0, bonus_right = 0, bonus_bottom = 0;
    std::uint8_t interactions = 0;
};

/** What the post reads and writes of a player. */
struct StarPostPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t velocity_x = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::int32_t rings = 0;
    std::int32_t sidekick = 0;
    std::int32_t stat_390 = 0, stat_394 = 0, stat_398 = 0;
    std::uint8_t stat_39c = 0, stat_39d = 0, stat_39e = 0, stat_39f = 0, stat_3a0 = 0, stat_3a1 = 0;
};

/** The static (0x70 bytes). */
struct StarPostStatic {
    std::uint16_t class_id = 0;
    std::uint8_t loaded = 0;                   // +2: set by StageLoad
    Hitbox hitbox{};
    std::int32_t spun_ten = 0;
    std::int32_t pos_x[4]{}, pos_y[4]{};
    std::uint8_t dirs[4]{};
    std::uint16_t post_ids[4]{};
    std::uint8_t stored_minutes = 0;
    std::uint8_t stored_seconds = 0;
    std::uint8_t stored_ms = 0;
    std::uint8_t interactable = 0;
    std::uint16_t frames = 0;
    std::uint16_t sfx_starpost = 0;
    std::uint16_t sfx_warp = 0;
    std::int32_t frame_count = 0;
    std::int32_t stats[9]{};
};

struct StarPostSave {
    std::int32_t lives = 0;
    std::uint8_t post_id = 0;
    std::uint8_t aiz_flag = 0;
    std::uint8_t minutes = 0;
    std::uint8_t seconds = 0;
    std::int32_t rings = 0;
    std::int32_t field_1a0 = 0;
    std::uint8_t shield = 0;
    std::uint8_t direction = 0;
};

/** SPZSetup's static where it exists. */
struct StarPostSpz {
    std::uint8_t f18d = 0, f1ba = 0, f1be = 0, f1c2 = 0;
    std::uint16_t f1b8 = 0, f1c0 = 0;
};

/** The scene, SceneInfo, the Zone's and the Player's statics as the post reads and writes them. */
struct StarPostScene {
    bool in_editor = false;
    std::uint16_t entity_slot = 0;
    std::uint16_t list_pos = 0;
    std::uint8_t category = 0;
    std::uint8_t ms = 0, seconds = 0, minutes = 0;
    std::int32_t game_mode = 0;                // scene +0
    std::int32_t field_0c = 0;
    std::int32_t ring_style = 4;
    std::int32_t bonus_kind = 0;
    std::int32_t aiz_flag = 0;
    std::uint16_t aiz_start = 0;
    std::int32_t competition = 0;
    std::int32_t mode_3510 = 0;
    std::int32_t suppress_music = 0;
    std::int32_t bonus_taken = 0;
    std::int32_t field_c3348 = 0;
    std::int32_t time_capped = 0;
    std::int32_t restart_minutes = 0, restart_seconds = 0, restart_ms = 0;
    std::uint8_t zone_draw_group = 0;
    std::int32_t zone_4 = 0;                   // Zone static +4
    std::int32_t player_count = 0;
    std::int32_t leader_x[16]{}, leader_y[16]{};
    std::int32_t saved_rings = 0;
    std::int32_t saved_1228 = 0;
    std::int32_t saved_flags = 0;
    std::int32_t saved_lives = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t v, int s) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<s);
}
inline std::uint8_t bit8(std::uint32_t n) {
    const std::uint32_t c = n&31;
    return c<8 ? static_cast<std::uint8_t>(1u<<c) : 0;
}

inline void save_stats(StarPostStatic& s, const StarPostPlayer& p) {
    s.stats[0] = p.stat_390, s.stats[1] = p.stat_394, s.stats[2] = p.stat_398;
    s.stats[3] = p.stat_39c, s.stats[4] = p.stat_39d, s.stats[5] = p.stat_39e;
    s.stats[6] = p.stat_39f, s.stats[7] = p.stat_3a0, s.stats[8] = p.stat_3a1;
}
inline void restore_stats(const StarPostStatic& s, StarPostPlayer& p) {
    p.stat_390 = s.stats[0], p.stat_394 = s.stats[1], p.stat_398 = s.stats[2];
    p.stat_39c = s.stats[3]!=0, p.stat_39d = s.stats[4]!=0, p.stat_39e = s.stats[5]!=0;
    p.stat_39f = s.stats[6]!=0, p.stat_3a0 = s.stats[7]!=0, p.stat_3a1 = s.stats[8]!=0;
}

/** The sidekick beside the leader (unless in mode 3), the trail on the leader. */
template <class Engine>
inline void place_sidekick(StarPostScene& c, const StarPostPlayer& leader, Engine& engine) {
    StarPostPlayer* p2 = engine.player(1);
    if (c.game_mode==3) return;
    p2->x = leader.x;
    p2->y = leader.y;
    p2->direction = leader.direction;
    p2->x = add(p2->x, p2->direction==0 ? -0x100000 : 0x100000);
    for (int i = 0; i<16; ++i) c.leader_x[i] = leader.x, c.leader_y[i] = leader.y;
}
}  // namespace detail

/** the static's initialiser. */
inline void static_init(StarPostStatic& s) {
    s = StarPostStatic{};
    s.frames = 0xffff;
    s.sfx_starpost = 0xffff;
    s.sfx_warp = 0xffff;
}

/** ResetStarPosts: the players' posts, the stored time and counters cleared. */
inline void reset_star_posts(StarPostStatic& s, const StarPostScene& c) {
    for (std::int32_t i = 0; i<c.player_count; ++i) s.post_ids[i] = 0;
    s.stored_ms = s.stored_seconds = s.stored_minutes = 0;
    for (std::int32_t& v : s.stats) v = 0;
}

template <class Engine>
inline void create(StarPostEntity& e, const StarPostStatic& s, const StarPostScene& c, Engine& engine) {
    if (c.game_mode==2||(c.game_mode==3&&e.vs_remove!=0)) {
        engine.reset_self(e);
        return;
    }
    if (!c.in_editor) {
        e.visible = 1;
        e.draw_group = c.zone_draw_group;
        e.active = 4;
        e.range_x = 0x400000;
        e.range_y = 0x400000;
        s3k_player::state_set(e.state, kStateIdle);
        e.angle = 0x100;
    }
    engine.set_animation(e, kPole, s.frames, 0, true, 0);
    if (e.interactions==0) {
        engine.set_animation(e, kBall, s.frames, 1, true, 0);
    } else {
        engine.set_animation(e, kBall, s.frames, 2, true, 0);
        e.ball_anim_speed = 0x40;
    }
    e.ball_x = e.x;
    e.ball_y = detail::add(e.y, -0x180000);
}

template <class Engine>
inline void draw(StarPostEntity& e, Engine& engine) {
    using detail::add;
    using detail::mul;
    engine.draw_sprite(e, kPole, e.x, e.y);
    e.ball_x = add(e.x, -mul(engine.cos1024(e.angle), 0x280));
    e.ball_y = add(add(e.y, -mul(engine.sin1024(e.angle), 0x280)), -0xe0000);
    engine.draw_sprite(e, kBall, e.ball_x, e.ball_y);
    if (e.bonus_stage<=0) return;
    const std::int32_t tilt = mul(engine.sin512(e.star_angle_y), 3);
    std::int32_t angle = e.star_angle_x;
    for (int i = 0; i<4; ++i) {
        const std::int32_t x = add(mul(detail::shl(engine.sin512(angle), 12), e.star_radius)>>7, e.x);
        const std::int32_t cos = engine.cos512(angle);
        const std::int32_t y = add(mul(add(mul(engine.sin512(angle), tilt), detail::shl(cos, 10)), e.star_radius)>>7,
                                   add(e.y, -0x320000));
        engine.draw_sprite(e, kStars, x, y);
        angle = add(angle, 0x80);
    }
}

template <class Engine>
inline void check_bonus_stage_entry(StarPostEntity& e, const StarPostStatic& s, const StarPostScene& c,
                                    Engine& engine) {
    using detail::add;
    std::int32_t t = e.star_timer;
    e.star_angle_x = add(e.star_angle_x, 0x12)&0x1ff;
    e.star_angle_y = add(e.star_angle_y, 4)&0x1ff;
    if (t<0x80) {
        e.star_radius = add(e.star_radius, 1);
    } else if (t>0x1d8) {
        e.star_radius = add(e.star_radius, -1);
    }
    t = add(t, 1);
    e.star_timer = t;
    if (t==0x258) {   // the stars are gone: no warp this frame
        t = 0;
        e.active = 4;
        e.star_timer = 0;
        e.bonus_stage = 0;
    }
    e.star_frame = (e.star_angle_y>>3)&3;
    const std::int16_t r = static_cast<std::int16_t>(e.star_radius>>2);
    e.bonus_right = r;
    e.bonus_left = static_cast<std::int16_t>(-r);
    e.bonus_top = -0x30;
    e.bonus_bottom = -0x28;
    if (t<=0x3c) return;
    StarPostPlayer* p = engine.player(0);
    if (c.bonus_taken==1) return;
    const Hitbox box{e.bonus_left, e.bonus_top, e.bonus_right, e.bonus_bottom};
    if (engine.touch(p, e, box)!=1) return;
    engine.store_for_bonus();
    engine.play_sfx(s.sfx_warp, 0, 0xfe);
    engine.api_b0(3);
    switch (e.bonus_stage) {
    case 1: engine.bonus_stage(kBonusRotatingSlot); break;
    case 2: engine.bonus_stage(kBonusGlowingSpheres); break;
    case 3: engine.bonus_stage(kBonusGachapon); break;
    default: break;
    }
}

template <class Engine>
inline void check_collisions(StarPostEntity& e, StarPostStatic& s, StarPostScene& c, Engine& engine) {
    using detail::add;
    engine.for_each_player([&](StarPostPlayer& player) {
        if (player.sidekick==1) return;
        const std::uint16_t id = engine.slot_of(player);
        const std::uint8_t bit = detail::bit8(id);
        if (e.interactions&bit) return;
        if (engine.touch(&player, e, s.hitbox)!=1) return;
        s3k_player::state_set(e.state, kStateSpinning);
        engine.for_each_post([&](StarPostEntity& post) {
            if (post.id<e.id&&post.interactions==0) {
                post.interactions = bit;
                engine.set_animation(post, kBall, s.frames, 2, true, 0);
            }
        });
        s.post_ids[id] = c.entity_slot;
        s.pos_x[id] = e.x;
        s.pos_y[id] = e.y;
        s.dirs[id] = e.direction;
        if (c.game_mode<2) {
            s.stored_ms = c.ms;
            s.stored_seconds = c.seconds;
            s.stored_minutes = c.minutes;
            if (StarPostPlayer* p0 = engine.player(0)) detail::save_stats(s, *p0);
            engine.stat(0x95);
        }
        if (StarPostSpz* spz = engine.spz()) {
            spz->f1be = static_cast<std::uint8_t>(spz->f18d+1);
            spz->f1c2 = spz->f1ba;
            spz->f1c0 = spz->f1b8;
        }
        StarPostSave& save = engine.save();
        save.post_id = static_cast<std::uint8_t>(e.id);
        engine.save_progress();
        if (engine.save_check()) engine.store_globals();
        const std::int32_t vel = player.on_ground==1 ? player.ground_vel : player.velocity_x;
        if (c.competition!=0) {
            const std::int32_t push = detail::mul(vel>>17, -12);
            const std::int32_t speed = push<0 ? add(push, -0x20) : add(push, 0x20);
            const std::int32_t b = e.ball_speed;
            if (b==0) {
                e.ball_speed = speed;
            } else if (b>0) {
                if (speed>b) e.ball_speed = speed;
                else if (speed<0) e.ball_speed = add(b, speed);
            } else {
                if (speed<b) e.ball_speed = speed;
                else if (speed>0) e.ball_speed = add(b, speed);
            }
        } else {
            e.ball_speed = vel<0 ? 0x40 : -0x40;
        }
        e.turns = 0;
        if (c.game_mode<2) {
            // The stars: a bonus stage by the rings (3: 1..3 by each 15 rings over 20, 6: 1..2), their animation 3..5.
            bool given = false;
            std::int32_t anim = 0;
            const std::int32_t rings = player.rings;
            switch (c.bonus_kind) {
            case 2:
                if (rings>=50) given = true, e.bonus_stage = 4, anim = 3;
                break;
            case 3:
                if (rings>=(c.game_mode==1 ? 50 : 25)) given = true, e.bonus_stage = (rings-20)/15%3+1;
                break;
            case 4:
                if (rings>=20) given = true, e.bonus_stage = (rings-20)/15%3+1;
                break;
            case 5:
                if (rings>=50) given = true, e.bonus_stage = 3, anim = 5;
                break;
            case 6:
                if (rings>=20) given = true, e.bonus_stage = (rings-20)/15%2+1;
                break;
            default: break;
            }
            if (given) {
                if (anim==0) anim = e.bonus_stage+2;
                engine.set_animation(e, kStars, s.frames, static_cast<std::uint16_t>(anim), true, 0);
                e.star_timer = 0;
                e.star_angle_x = e.star_angle_y = 0;
                e.star_radius = 0;
            }
        }
        if (e.interactions==0) {
            engine.set_animation(e, kBall, s.frames, 2, true, 0);
            e.ball_anim_speed = 0;
        }
        e.interactions |= bit;
        e.active = 2;
        engine.play_sfx(s.sfx_starpost, 0, 0xff);
    });
}

template <class Engine>
inline void state_idle(StarPostEntity& e, StarPostStatic& s, StarPostScene& c, Engine& engine) {
    if (e.interactions<s.interactable) check_collisions(e, s, c, engine);
    if (e.bonus_stage>0) check_bonus_stage_entry(e, s, c, engine);
    engine.process_animation(e, kBall);
}

/** State_Spinning: the ball turns round its arm until it slows (competition) or turned twice. */
template <class Engine>
inline void state_spinning(StarPostEntity& e, StarPostStatic& s, StarPostScene& c, Engine& engine) {
    using detail::add;
    if (e.interactions<s.interactable) check_collisions(e, s, c, engine);
    e.angle = add(e.angle, e.ball_speed);
    if (s.spun_ten==0&&e.turns==10) s.spun_ten = 1;
    bool done = false;
    if (c.competition!=0) {
        if (e.ball_speed>0) {
            if (e.angle>=0x500) {
                ++e.turns;
                e.angle = add(e.angle, -0x400);
                e.ball_speed = add(e.ball_speed, -8);
                done = e.ball_speed<=0x20;
            }
        } else if (e.angle<=-0x300) {
            ++e.turns;
            e.angle = add(e.angle, 0x400);
            e.ball_speed = add(e.ball_speed, 8);
            done = e.ball_speed>=-0x20;
        }
    } else {
        bool turned = false;
        if (e.ball_speed>0) {
            if (e.angle>=0x500) e.angle = add(e.angle, -0x400), turned = true;
        } else if (e.angle<=-0x300) {
            e.angle = add(e.angle, 0x400), turned = true;
        }
        if (turned) done = ++e.turns==2;
    }
    if (done) {
        e.angle = 0x100;
        e.ball_anim_speed = 0x40;
        e.ball_speed = 0;
        s3k_player::state_set(e.state, kStateIdle);
        if (e.bonus_stage==0) e.active = 4;
    }
    if (e.bonus_stage>0) check_bonus_stage_entry(e, s, c, engine);
    engine.process_animation(e, kBall);
}

/** Update, the state runner. */
template <class Engine>
inline void update(StarPostEntity& e, StarPostStatic& s, StarPostScene& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    if (e.state.callback==kStateIdle) state_idle(e, s, c, engine);
    else if (e.state.callback==kStateSpinning) state_spinning(e, s, c, engine);
}

template <class Engine>
inline void static_update(StarPostStatic& s, StarPostScene& c, Engine& engine) {
    if (s.frame_count>=2) return;
    if (engine.aiz_setup()) {
        const StarPostSave& save = engine.save();
        if (s.frame_count==0&&c.aiz_flag==0&&save.aiz_flag!=0) c.aiz_start = 0x22b8;
        if (s.frame_count==1&&c.field_c3348!=4) {
            c.aiz_flag = save.aiz_flag;
            if (c.aiz_flag!=0) {
                if (c.zone_4==0) {
                    c.zone_4 = 1;
                    engine.set_scene("Regular Stages", "Angel Island Zone 1");
                    ++c.list_pos;
                    engine.load_scene();
                    c.aiz_start = 0x22b8;
                    c.suppress_music = 1;
                    return;
                }
                engine.set_scene("Regular Stages", "Angel Island Zone 1");
            }
        }
    }
    ++s.frame_count;
}

template <class Engine>
inline void stage_load(StarPostStatic& s, StarPostScene& c, Engine& engine) {
    using detail::add;
    switch (c.ring_style) {
    case 0: case 1: s.frames = engine.load_frames("S1_Global/StarPost.bin"); break;
    case 2: s.frames = engine.load_frames("S2_Global/StarPost.bin"); break;
    case 3: s.frames = engine.load_frames("Global/StarPost.bin"); break;
    case 4: case 5: s.frames = engine.load_frames("3K_Global/StarPost.bin"); break;
    default: break;
    }
    s.hitbox = Hitbox{-8, -44, 8, 20};
    s.interactable = static_cast<std::uint8_t>(detail::bit8(static_cast<std::uint32_t>(c.player_count))-1);
    engine.debug_add(s.class_id);
    StarPostSave& save = engine.save();
    if (c.mode_3510==2) save.post_id = 0;
    bool restored = false;
    for (std::int32_t i = 0; i<c.player_count; i = static_cast<std::uint16_t>(i+1)) {
        if (s.post_ids[i]!=0) {
            StarPostPlayer* player = engine.player(static_cast<std::uint16_t>(i));
            StarPostEntity& post = engine.post(s.post_ids[i]);
            engine.for_each_post([&](StarPostEntity& other) {
                if (other.id<post.id&&other.interactions==0) {
                    other.interactions = s.interactable;
                    engine.set_animation(other, kBall, s.frames, 2, true, 0);
                }
            });
            if (c.field_0c==0) {
                if (c.game_mode<2) {
                    if ((c.ms|c.seconds|c.minutes)==0||c.ms!=c.restart_ms||c.seconds!=c.restart_seconds
                        ||c.minutes!=c.restart_minutes) {
                        c.ms = s.stored_ms;
                        c.seconds = s.stored_seconds;
                        c.minutes = s.stored_minutes;
                        if (StarPostPlayer* p0 = engine.player(0)) detail::restore_stats(s, *p0);
                    }
                }
                player->x = s.pos_x[i];
                player->y = s.pos_y[i];
                player->y = add(player->y, 0x100000);
                player->direction = s.dirs[i];
                if (i==0) detail::place_sidekick(c, *player, engine);
            }
            post.interactions = s.interactable;
        } else if (save.post_id>0&&i==0) {
            StarPostPlayer* p0 = engine.player(0);
            StarPostEntity* found = nullptr;
            engine.for_each_post([&](StarPostEntity& other) {
                if (other.id==save.post_id) {
                    found = &other;
                    other.interactions = s.interactable;
                } else if (other.id<save.post_id&&other.interactions==0) {
                    other.interactions = s.interactable;
                    engine.set_animation(other, kBall, s.frames, 2, true, 0);
                }
            });
            if (found!=nullptr) {
                s.post_ids[i] = engine.post_slot(*found);
                s.pos_x[i] = found->x;
                s.pos_y[i] = found->y;
                s.dirs[i] = found->direction;
                if (c.mode_3510==0&&save.minutes>=10) {
                    s.stored_seconds = 59;
                    s.stored_minutes = 9;
                    s.stored_ms = 99;
                    c.time_capped = 1;
                } else {
                    s.stored_seconds = save.seconds;
                    s.stored_minutes = save.minutes;
                    s.stored_ms = 0;
                    c.time_capped = 0;
                }
                restored = true;
                if (c.field_0c==0) {
                    if (c.game_mode<2) {
                        c.ms = s.stored_ms;
                        c.seconds = s.stored_seconds;
                        c.minutes = s.stored_minutes;
                    }
                    p0->x = found->x;
                    p0->y = found->y;
                    p0->y = add(p0->y, 0x100000);
                    p0->direction = save.direction;
                    c.saved_lives = save.lives;
                    c.saved_rings = save.rings;
                    c.saved_1228 = save.field_1a0;
                    c.saved_flags = save.shield;
                    detail::place_sidekick(c, *p0, engine);
                }
                engine.load_progress();
            }
        }
        if (c.game_mode==1||c.game_mode==3) {
            const StarPostPlayer* p = engine.player(static_cast<std::uint16_t>(i));
            s.pos_x[i] = p->x;
            s.pos_y[i] = p->y;
            s.pos_y[i] = add(s.pos_y[i], -0x100000);
            s.dirs[i] = p->direction;
        }
    }
    if (!restored) {
        const bool cat = c.category==1||c.category==4||c.category==5;
        c.time_capped = (c.mode_3510==0&&cat&&save.minutes>=10) ? 1 : 0;
    }
    s.sfx_starpost = engine.get_sfx("Global/StarPost.wav");
    s.sfx_warp = engine.get_sfx("Global/SpecialWarp.wav");
    s.frame_count = 0;
    s.loaded = 1;
}

}  // namespace s3k_starpost
