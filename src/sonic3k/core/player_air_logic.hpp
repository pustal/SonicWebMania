// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
namespace s3k_player {

struct AirPlayer {
    std::int32_t vx = 0, vy = 0;
    std::int32_t rotation = 0;
    std::uint8_t flags = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t draw_mode = 0;
    std::uint16_t animation = 0;
    std::int32_t look_timer = 0;
    std::int32_t top_speed = 0;
    std::int32_t air_acceleration = 0;
    std::int32_t gravity = 0;
    std::int32_t jump_cap = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
    std::int32_t jump_hold = 0;
    std::int32_t apply_jump_cap = 0;
    bool has_linked = false;
    std::int32_t linked_b8 = 0, linked_bc = 0;
};

inline std::int32_t air_wrap(std::int64_t v) {return static_cast<std::int32_t>(static_cast<std::uint32_t>(v));}

// horizontal air control. floor_mode is the scene byte (2 = ceiling, mirrors facing).
inline void air_control(AirPlayer& p, std::uint8_t floor_mode) {
    std::int32_t vx = p.vx;
    if (static_cast<std::uint32_t>(air_wrap(static_cast<std::int64_t>(p.vy)+0x3ffff))<=0x3fffeu) {
        vx = air_wrap(static_cast<std::int64_t>(vx)-(vx>>5));   // air drag near the jump apex
        p.vx = vx;
    }
    const std::int32_t top = p.top_speed;
    if (vx>-top) {
        if (p.input_left==1) {
            vx = air_wrap(static_cast<std::int64_t>(vx)-p.air_acceleration);
            p.vx = vx;
            p.flags = floor_mode==2 ? (p.flags&0xfe) : (p.flags|1);
        }
    } else if (p.input_left==1) {
        p.flags = floor_mode==2 ? (p.flags&0xfe) : (p.flags|1);
    }
    if (p.input_right==1) {
        if (vx<top) p.vx = air_wrap(static_cast<std::int64_t>(vx)+p.air_acceleration);
        p.flags = floor_mode==2 ? (p.flags|1) : (p.flags&0xfe);
    }
}

// airborne update before movement and tile collision.
inline void air_update(AirPlayer& p, std::uint8_t floor_mode) {
    if (p.has_linked) {p.linked_bc = 1;p.linked_b8 = 0x200000;}
    p.vy = air_wrap(static_cast<std::int64_t>(p.vy)+p.gravity);
    // Variable jump height: releasing jump while rising faster than the cap clamps vy.
    const bool beyond = floor_mode==0 ? p.vy<p.jump_cap
                      : floor_mode==2 ? p.vy>-p.jump_cap : false;
    if (beyond&&p.animation==0xf&&p.jump_hold==0&&p.apply_jump_cap==1) {
        p.vy = floor_mode==0 ? p.jump_cap : -p.jump_cap;
        p.vx = air_wrap(static_cast<std::int64_t>(p.vx)-(p.vx>>5));
    }
    const std::int32_t rot = p.rotation;
    const std::int32_t g7 = static_cast<std::int32_t>(floor_mode)<<7;
    auto toward_zero = [](std::int32_t v) {   // eases a 0..511 value to 0 by 4 per update
        if (v<0x100) return v<=0 ? 0 : v-4;
        if (v<0x200) return v+4;
        return 0;
    };
    if (p.draw_mode!=5) {
        p.rotation = toward_zero(rot+g7)-g7;
    } else if (floor_mode==0) {
        p.rotation = toward_zero(rot);
    } else {
        std::int32_t v = rot>=0 ? rot : rot+0x200;
        v %= 0x200;
        if (v<0x100) {v += 4;if (v>0x100) v = 0x100;}
        else {v -= 4;if (v<=0x100) v = 0x100;}
        p.rotation = v;
    }
    p.collision_mode = floor_mode;
    p.look_timer = 0;
}

}  // namespace s3k_player
