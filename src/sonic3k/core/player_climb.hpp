// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_glide.hpp"
namespace s3k_player {

constexpr std::uint64_t kStateLedgePullup = 0x1eaba0;   // State_LedgePullup

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct ClimbPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_speed = 0;
    std::int32_t field_48 = 0;
    std::int32_t on_ground = 0;
    std::uint8_t flags = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t collision_plane = 0;
    StateSlot state;
    bool has_linked = false;
    std::int32_t camera_bc = 0;
    std::uint64_t anim_138 = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_146 = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t anim_14a = 0;
    std::uint16_t anim_14c = 0;
    std::uint16_t frame_count = 0;
    std::uint64_t anim_150 = 0;
    std::uint16_t ani_frames = 0;
    bool has_hitbox = false;
    Hitbox hitbox;
    std::int32_t climb_timer = 0;
    std::int32_t field_1b0 = 0;
    std::int32_t field_1dc = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t field_1f4 = 0;
    std::int32_t input_up = 0;
    std::int32_t input_down = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_press = 0;
    std::int32_t apply_jump_cap = 0;
    std::int32_t ability_timer = 0;
    std::int32_t field_36c = 0;
};

struct ClimbScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_4c34a8 = 0;
    std::int32_t bounds_top = 0;
    std::int32_t bounds_bottom = 0;
    std::uint16_t sfx_jump = 0;
};

inline std::int32_t climb_shl16(std::int16_t v) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(v))<<16);
}

template <class Engine>
inline void state_climb(ClimbPlayer& p, const ClimbScene& s, Engine& e) {
    if (p.on_ground!=0) {
        state_set(p.state, kStateGround);
        if (p.has_linked) p.camera_bc = 0;
        p.ability_timer = 0;
        return;
    }
    const std::uint8_t fm = s.floor_mode;
    const std::int32_t up = fm==2 ? p.input_down : p.input_up;
    const std::int32_t down = fm==2 ? p.input_up : p.input_down;
    if (up==1) {
        p.vy = p.field_1f4==2 ? -0x20000 : -0x10000;
        const std::int32_t top = rs_add(s.bounds_top, 0x140000);
        // Note: the floor mode 2 limit also writes the top value (the original keeps it in ecx).
        if (p.y<top&&fm==0) p.y = top;
        else if (p.y>rs_sub(s.bounds_bottom, 0x140000)&&fm==2) p.y = top;
    } else if (down==1) {
        p.vy = p.field_1f4==2 ? 0x20000 : 0x10000;
    } else {
        p.vy = 0;
    }

    if (p.jump_press==1) {   // jump off the wall
        e.set_animation(p, p.ani_frames, kAnimJump, true, 0);
        p.anim_speed = 0x78;
        state_set(p.state, kStateAir);
        p.apply_jump_cap = 0;
        p.ability_timer = 1;
        e.play_sfx(s.sfx_jump);
        if (fm==0) {
            const std::int32_t v = (p.flags&1) ? 0x40000 : -0x40000;
            p.vx = p.ground_speed = v;
            p.flags ^= 1;
            p.vy = -0x38000;
        } else if (fm==2) {
            const std::int32_t v = (p.flags&1) ? -0x40000 : 0x40000;
            p.vx = p.ground_speed = v;
            p.flags ^= 1;
            p.vy = 0x38000;
        }
        if (p.field_1dc==1) {
            p.vx >>= 1;
            p.vy >>= 1;
            p.ground_speed >>= 1;
        }
        return;
    }

    const std::int32_t x0 = p.x;
    const Hitbox hb = p.has_hitbox ? p.hitbox : e.get_hitbox(p, 0);
    const bool small = p.field_1e8!=0;
    const bool left = (p.flags&1)!=0;
    std::int32_t hand, foot, coll_x, coll_y;
    std::uint8_t coll_mode;
    if (fm!=2) {
        const std::int32_t yo1 = small ? -0x40000 : -0xa0000, yo2 = small ? 0x40000 : 0xb0000;
        coll_y = small ? -0xc0000 : -0x140000;
        if (!left) {
            const std::int32_t xo = climb_shl16(hb.right);
            hand = e.tile_grip(p, p.collision_layers, 1, p.collision_plane, xo, yo1, 8);
            const std::int32_t x1 = p.x;
            p.x = x0;
            foot = e.tile_grip(p, p.collision_layers, 1, p.collision_plane, xo, yo2, 8);
            if (p.vy<0&&p.x>x1) p.vy = 0;
            coll_x = 0x40000;
        } else {
            const std::int32_t xo = climb_shl16(hb.left);
            hand = e.tile_grip(p, p.collision_layers, 3, p.collision_plane, xo, yo1, 8);
            const std::int32_t x1 = p.x;
            p.x = x0;
            foot = e.tile_grip(p, p.collision_layers, 3, p.collision_plane, rs_sub(xo, 0x10000), yo2, 8);
            if (p.vy<0&&p.x<x1) p.vy = 0;
            coll_x = -0x40000;
        }
        coll_mode = 2;
    } else {
        const std::int32_t yo1 = small ? 0x40000 : 0xa0000, yo2 = small ? -0x40000 : -0xb0000;
        coll_y = small ? 0xc0000 : 0x140000;
        if (!left) {
            const std::int32_t xo = climb_shl16(hb.left);
            hand = e.tile_grip(p, p.collision_layers, 3, p.collision_plane, xo, yo1, 8);
            const std::int32_t x1 = p.x;
            p.x = x0;
            foot = e.tile_grip(p, p.collision_layers, 3, p.collision_plane, xo, yo2, 8);
            if (p.vy>0&&p.x<x1) p.vy = 0;
            coll_x = -0x40000;
        } else {
            const std::int32_t xo = climb_shl16(hb.right);
            hand = e.tile_grip(p, p.collision_layers, 1, p.collision_plane, xo, yo1, 8);
            const std::int32_t x1 = p.x;
            p.x = x0;
            foot = e.tile_grip(p, p.collision_layers, 1, p.collision_plane, xo, yo2, 8);
            if (p.vy>0&&p.x>x1) p.vy = 0;
            coll_x = 0x40000;
        }
        coll_mode = 0;
    }
    const Hitbox inner = e.get_hitbox(p, 1);
    e.move_with_hitbox(p, hb, inner, 0, p.vy);
    if (e.tile_collision(p, p.collision_layers, coll_mode, p.collision_plane, coll_x, coll_y, true)==1) p.vy = 0;

    if (hand==0) {   // the hands are above the wall: pull up
        p.y = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.y)&0xfff00000u);
        if (!small) {
            const Hitbox in2 = e.get_hitbox(p, 1);
            e.move_with_hitbox(p, hb, in2, 0, 0xa0000);
        } else {
            p.y = rs_sub(p.y, 0x10000);
        }
        p.x = x0;
        p.vy = 0;
        state_set(p.state, kStateLedgePullup);
        p.climb_timer = 1;
    } else if (foot==0) {   // the wall ends below: let go
        e.set_animation(p, p.ani_frames, 0x48, false, 2);
        state_set(p.state, kStateGlideDrop);
    } else {
        const std::uint16_t anim = p.vy<0 ? 0x4c : (p.vy>0 ? 0x4d : 0x4b);
        e.set_animation(p, p.ani_frames, anim, false, 0);
    }
    p.vy = 0;
}

// One step of the pull-up: move by (dx, 0) and then (0, dy), or the other way round.
template <class Engine>
inline void ledge_move(ClimbPlayer& p, const Hitbox& hb, Engine& e, std::int32_t vx, std::int32_t vy) {
    const Hitbox inner = e.get_hitbox(p, 1);
    e.move_with_hitbox(p, hb, inner, vx, vy);
}

// Pull-up finished: State_Ground (the y direction of the last step follows the floor mode).
template <class Engine>
inline void ledge_stand(ClimbPlayer& p, const ClimbScene& s, const Hitbox& hb, Engine& e, std::int32_t dy) {
    p.climb_timer = p.field_1b0 = 0;
    e.set_animation(p, p.ani_frames, kAnimIdle, false, 0);
    p.on_ground = 1;
    state_set(p.state, kStateGround);
    ledge_move(p, hb, e, 0, dy);
    p.field_48 = s.scene_4c34a8;
}

// State_LedgePullup. Animation 0x46: frame 0 waits 7 frames, then frames 1 and 2 wait
// 6 frames each, each step moving Knuckles up and onto the ledge. The super variant follows the
// animation itself, which runs through ProcessAnimation and is then put back.
template <class Engine>
inline void state_ledge_pullup(ClimbPlayer& p, const ClimbScene& s, Engine& e) {
    p.input_left = p.input_right = 0;
    const Hitbox hb = p.has_hitbox ? p.hitbox : e.get_hitbox(p, 0);
    const std::uint8_t fm = s.floor_mode;
    const bool left = (p.flags&1)!=0;
    if (p.field_36c!=0) {
        e.set_animation(p, p.ani_frames, 0x46, false, 1);
        const std::uint64_t a138 = p.anim_138, a150 = p.anim_150;
        const std::int32_t f0 = p.frame_id;
        const std::uint16_t an = p.animation, a146 = p.anim_146, sp = p.anim_speed, a14a = p.anim_14a,
                            a14c = p.anim_14c, fc = p.frame_count;
        e.process_animation(p);
        const std::int32_t f = p.frame_id;
        if (p.climb_timer!=f&&f<6) {
            p.climb_timer = f;
            if (fm==0||fm==2) {
                const bool neg = (fm==2)!=left;
                const bool small = p.field_1e8!=0;
                const std::int32_t step = small ? 0x40000 : 0x50000;
                ledge_move(p, hb, e, neg ? -step : step, 0);
                ledge_move(p, hb, e, 0, small ? 0x40000 : 0x80000);
            }
        }
        const std::int32_t f2 = p.frame_id;
        if (f2==6) {
            p.on_ground = 1;
            p.field_48 = s.scene_4c34a8;
        }
        if (f2==static_cast<std::int32_t>(p.frame_count)-1) {
            p.climb_timer = p.field_1b0 = 0;
            state_set(p.state, kStateGround);
        }
        p.anim_138 = a138;
        p.frame_id = f0;
        p.animation = an;
        p.anim_146 = a146;
        p.anim_speed = sp;
        p.anim_14a = a14a;
        p.anim_14c = a14c;
        p.frame_count = fc;
        p.anim_150 = a150;
        return;
    }

    e.set_animation(p, p.ani_frames, 0x46, false, 0);
    if (fm!=0&&fm!=2) return;
    const std::int32_t sy = fm==0 ? -1 : 1;   // up the wall: -y in floor mode 0
    const std::int32_t sx = (fm==0)!=left ? 1 : -1;
    switch (p.frame_id) {
    case 0:
        if (p.climb_timer<6) {
            p.climb_timer = rs_add(p.climb_timer, 1);
            return;
        }
        p.climb_timer = p.field_1b0 = 0;
        p.frame_id = 1;
        if (fm==0) {
            ledge_move(p, hb, e, 0, -0xa0000);
            ledge_move(p, hb, e, sx*0x90000, 0);
        } else {
            ledge_move(p, hb, e, sx*0x90000, 0);
            ledge_move(p, hb, e, 0, 0xa0000);
        }
        return;
    case 1:
        if (p.climb_timer<5) {
            p.climb_timer = rs_add(p.climb_timer, 1);
            return;
        }
        p.climb_timer = p.field_1b0 = 0;
        p.frame_id = 2;
        if (fm==0) {
            ledge_move(p, hb, e, 0, -0x20000);
            ledge_move(p, hb, e, sx*0x50000, 0);
        } else {
            ledge_move(p, hb, e, sx*0x50000, 0);
            ledge_move(p, hb, e, 0, 0x20000);
        }
        return;
    case 2:
        if (p.climb_timer<5) {
            p.climb_timer = rs_add(p.climb_timer, 1);
            return;
        }
        ledge_stand(p, s, hb, e, sy*0xa0000);
        return;
    default:
        return;
    }
}

}  // namespace s3k_player
