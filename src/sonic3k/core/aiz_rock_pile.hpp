// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_rock_pile {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateAir = 0x1e63a0, kStateDrop10 = 0x1e7c10;

constexpr std::int32_t kTable[] = {
    -0x40000, -0x40000, 0xc0000, -0x40000, -0xc0000, 0x40000, 0xc0000, 0x40000,
    -0x10000, -0x20000, 0x10000, -0x1e000, -0x1b000, -0x1c000, 0x1c000, -0x1c000,
    -0x30000, -0x30000, -0x2c000, -0x28000, -0x2c000, -0x28000, -0x28000, -0x20000,
    0x2c000, -0x28000, 0x30000, -0x30000, 0x28000, -0x20000, 0x2c000, -0x28000,
    -0x40000, -0xc0000, 0xb0000, -0xc0000, -0x40000, -0x40000, -0xc0000, 0xc0000, 0xc0000, 0xc0000,
    -0x30000, -0x30000, 0x2c000, -0x28000, -0x2c000, -0x28000, -0x28000, -0x20000, 0x28000, -0x18000,
    -0x30000, -0x30000, -0x2c000, -0x28000, -0x2c000, -0x28000, -0x28000, -0x20000, -0x28000, -0x18000,
    -0x24000, -0x18000,
    0x2c000, -0x28000, 0x30000, -0x30000, 0x28000, -0x20000, 0x2c000, -0x28000, 0x24000, -0x18000,
    0x28000, -0x18000,
    -0x80000, -0x180000, 0xb0000, -0x1c0000, -0x40000, -0xc0000, 0xc0000, -0x40000,
    -0xc0000, 0x40000, 0x40000, 0xc0000, -0xc0000, 0x1c0000, 0xc0000, 0x1c0000,
    -0x30000, -0x30000, 0x2c000, -0x28000, -0x2c000, -0x28000, 0x28000, -0x20000,
    -0x28000, -0x18000, 0x24000, -0x18000, -0x24000, -0x10000, 0x20000, -0x10000,
    -0x30000, -0x30000, -0x2c000, -0x28000, -0x2c000, -0x28000, -0x28000, -0x20000,
    -0x28000, -0x18000, -0x24000, -0x18000, -0x24000, -0x10000, -0x20000, -0x10000,
    0x2c000, -0x28000, 0x30000, -0x30000, 0x28000, -0x20000, 0x2c000, -0x28000,
    0x24000, -0x18000, 0x28000, -0x18000, 0x20000, -0x10000, 0x24000,
    -0x10000,
};
static_assert(sizeof(kTable)/sizeof(kTable[0])==(0x234-4)/4, "the static's speeds end at +0x230");

constexpr std::int32_t table_at(std::uint32_t offset) { return kTable[(offset-4)/4]; }

struct RockPileEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int32_t smash_top = 0;
    std::int32_t pushable = 0;
    std::int32_t smash_sides = 0;
    std::int32_t size = 0;
    std::int32_t only_knux = 0;
    std::int32_t only_mighty = 0;
    std::uint64_t offsets = 0;
    std::uint64_t speeds_top = 0;
    std::uint64_t speeds_right = 0;
    std::uint64_t speeds_left = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t push_timer = 0;
};

struct RockPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    std::uint16_t animation = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t character = 0;
    std::int32_t field_1e0 = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t sidekick = 0;
};

struct RockPileContext {
    bool in_editor = false;
    std::int32_t act = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t debris_group = 0;
    std::uint16_t ani_frames = 0;
    std::uint16_t sfx_break = 0;
    std::uint16_t sfx_push = 0;
};

/** A Debris entity's fields the break sets (s3k_debris::DebrisEntity has them all). */
struct Piece {
    std::int32_t vel_x = 0, vel_y = 0;
    std::uint8_t draw_group = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t gravity = 0;
};

namespace detail {
inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t abs32(std::int32_t a) {
    return a<0 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(a)) : a;
}
}  // namespace detail

template <class Engine>
inline void create(RockPileEntity& e, const RockPileContext& c, Engine& engine) {
    engine.set_animation(c.ani_frames, 0,
                         static_cast<std::int32_t>(static_cast<std::uint32_t>(c.act+1)*3u+static_cast<std::uint32_t>(e.size)));
    if (c.in_editor) return;
    switch (e.size) {
        case 0:
            e.size = 4;
            e.offsets = 0x4, e.speeds_top = 0x24, e.speeds_right = 0x44, e.speeds_left = 0x64;
            break;
        case 1:
            e.size = 5;
            e.offsets = 0x84, e.speeds_top = 0xac, e.speeds_right = 0xd4, e.speeds_left = 0x104;
            break;
        case 2:
            e.size = 8;
            e.offsets = 0x134, e.speeds_top = 0x174, e.speeds_right = 0x1b4, e.speeds_left = 0x1f4;
            break;
        default: break;
    }
    e.active = 4;
    e.visible = 1;
    e.draw_group = c.draw_group;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.start_x = e.x;
    e.start_y = e.y;
}

/** the break into the pieces with the speeds at static offset @p speeds. Engine: create_debris(x, y)
 * (CreateEntity(Debris, 2, x, y), a Piece&), set_debris_animation(piece, frames, anim) (forced, frame 0),
 * play_sfx(sfx), reset_self() (ResetEntity). */
template <class Engine>
inline void smash(RockPileEntity& e, std::uint64_t speeds, const RockPileContext& c, Engine& engine) {
    using namespace detail;
    for (std::int32_t i = 0; i<e.size; ++i) {
        const std::uint32_t o = static_cast<std::uint32_t>(e.offsets)+8u*static_cast<std::uint32_t>(i);
        auto& piece = engine.create_debris(add32(table_at(o), e.x), add32(table_at(o+4), e.y));
        engine.set_debris_animation(piece, c.ani_frames, static_cast<std::uint16_t>(c.act+1));
        const std::uint32_t v = static_cast<std::uint32_t>(speeds)+8u*static_cast<std::uint32_t>(i);
        piece.vel_x = table_at(v);
        piece.vel_y = table_at(v+4);
        piece.draw_group = c.debris_group;
        piece.update_range_x = 0x800000;
        piece.update_range_y = 0x800000;
        piece.gravity = 0x1800;
    }
    engine.play_sfx(c.sfx_break);
    engine.reset_self();
}

template <class Engine>
inline void update(RockPileEntity& e, const RockPileContext& c, Engine& engine) {
    using namespace detail;
    engine.for_each_player([&](RockPlayer& p) -> bool {
        bool allowed;
        if (e.only_mighty==1&&p.character!=0x10) allowed = e.only_knux==1&&p.character==4;
        else allowed = e.only_knux!=1||p.character==4||e.only_mighty==1;
        if (!allowed) {
            engine.check_box(p);
            return true;
        }
        const std::uint16_t anim = p.animation;
        const std::int32_t saved_x = p.x, saved_y = p.y, saved_vx = p.vel_x, saved_vy = p.vel_y;
        const std::int32_t saved_ground_vel = p.ground_vel;
        const std::uint8_t saved_mode = p.collision_mode;
        const int side = engine.check_box(p);
        if (side==1) {
            if (e.smash_top!=0) {
                if (e.only_mighty==1&&!(p.character==0x10&&p.animation==0x46)) return true;
                const std::int32_t ch = p.character;
                std::int32_t hit;
                if (e.only_knux==1&&ch==4) hit = 1;
                else if (ch==1&&p.animation==0x46) hit = 1;
                else hit = anim==0xf ? 1 : 0;
                if (ch==0x10&&p.state.callback==kStateDrop10) {
                    hit = 1;
                } else if (ch==4&&e.only_knux!=0) {
                    const std::uint16_t a = p.animation;
                    if (static_cast<std::uint16_t>(a-0x47)<=2||a==0x4a) hit = 1;
                }
                if (ch==8&&p.animation==0x46) hit = 1;
                const bool landing = p.field_1e0==0||saved_mode==1||saved_mode==3;
                if ((p.sidekick==0 ? (landing ? 1 : 0) : 0)&hit) {
                    p.on_ground = 0;
                    if (ch==0x10&&p.state.callback==kStateDrop10) {
                        p.vel_y = add32(saved_vy, -0x10000);
                    } else {
                        if (ch==4&&e.only_knux!=0) {
                            state_set(p.state, kStateAir, 0);
                            engine.set_player_animation(p, p.ani_frames, 0xf);
                        }
                        p.vel_y = -0x30000;
                    }
                    smash(e, e.speeds_top, c, engine);
                    return false;
                }
            }
        } else if (side==2||side==3) {
            if (p.sidekick==0) {
                const std::int32_t range = e.pushable;
                if (range==0||static_cast<std::uint16_t>(p.animation-0x14)>1) {
                    e.push_timer = 0;
                } else {
                    const std::int32_t step = p.direction!=0 ? -0x10000 : 0x10000;
                    const std::int32_t timer = e.push_timer;
                    const std::int32_t old_x = e.x;
                    std::int32_t x = old_x;
                    if (timer%17==0) {
                        x = add32(old_x, step);
                        e.x = x;
                    }
                    const std::int32_t limit = add32(e.start_x, static_cast<std::int32_t>(static_cast<std::uint32_t>(range) << 16));
                    bool clamped = false, at_start = false;
                    if (range<0) {
                        if (x>e.start_x) {
                            e.x = x = e.start_x;
                            clamped = true;
                        } else if (x<limit) {
                            e.x = x = limit;
                            clamped = true;
                        }
                    } else {
                        if (x<e.start_x) {
                            e.x = x = e.start_x;
                            at_start = true;
                        } else if (x>limit) {
                            e.x = x = limit;
                            clamped = true;
                        }
                    }
                    if (!clamped&&!at_start&&timer%34==0) engine.play_sfx(c.sfx_push);
                    if (x!=old_x) p.x = add32(p.x, step);
                    p.x = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.x)&0xffff0000u);
                    ++e.push_timer;
                }
            }
            if (e.smash_sides!=0) {
                std::int32_t hit = 0;
                if (anim==0xf) hit = (abs32(saved_ground_vel)>=0x48000&&p.on_ground==1) ? 1 : 0;
                if (p.shield==3) hit |= engine.shield_animation(p)==2 ? 1 : 0;
                const std::int32_t ch = p.character;
                std::int32_t s = (ch==1&&p.field_1f4==2) ? 1 : 0;
                if (ch==4) s = 1;
                s |= hit;
                if (ch==8) {
                    if (p.animation==0x46) s = 1;
                    s |= p.animation==0x47 ? 1 : 0;
                }
                if ((p.sidekick==0 ? s : 0)==1) {
                    p.y = saved_y;
                    p.x = saved_x;
                    p.vel_y = saved_vy;
                    p.vel_x = saved_vx;
                    p.ground_vel = saved_ground_vel;
                    smash(e, saved_x>=e.x ? e.speeds_right : e.speeds_left, c, engine);
                    return false;
                }
            }
        }
        std::int32_t hvx = 0, hvy = 0;
        if (engine.super_hammer(hvx, hvy)) {
            std::uint64_t speeds;
            if (abs32(hvx)<=abs32(hvy)) speeds = e.speeds_top;
            else speeds = hvx>0 ? e.speeds_left : e.speeds_right;
            smash(e, speeds, c, engine);
            return false;
        }
        return true;
    });
}

}  // namespace s3k_rock_pile
