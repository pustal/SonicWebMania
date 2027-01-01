// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_player_projectile {

constexpr std::uint64_t kStateHurt = 0x1eaa20, kStateDeath = 0x1e7ac0, kStateDrown = 0x1e7f80,
                        kInstaShield = 0x1f3ac0;

struct ProjPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0;
    std::uint8_t shield = 0;
    std::uint64_t state = 0;
    std::uint16_t animation = 0;
    std::uint16_t player_id = 0;
    std::int32_t character = 0;
    std::int32_t invincible_timer = 0;
    std::int32_t blink_timer = 0;
};

struct Projectile {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t interaction = 0;
};

struct ProjContext {
    std::uint16_t player_count = 0;
    std::uint8_t gravity = 0;
};

namespace detail {
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t away(std::int32_t v) {
    return static_cast<std::int32_t>((0u-static_cast<std::uint32_t>(v))<<11);
}
}  // namespace detail

template <class Engine>
inline bool projectile_hurt(ProjPlayer& p, Projectile& b, const ProjContext& c, Engine& engine) {
    const std::uint64_t* shield_state = engine.entity_state(static_cast<std::uint16_t>(c.player_count+p.player_id));
    const std::uint16_t a = p.animation;
    const bool curled = p.character==4&&(static_cast<std::uint16_t>(a-0x47)==0||static_cast<std::uint16_t>(a-0x47)==2||a==0x4a);
    bool tails = p.character==2&&(a==0x4b||a==0x4c||a==0x4d||a==0x4e);
    if (c.gravity==0) {
        if (p.y<=b.y) tails = false;
    } else if (c.gravity==2) {
        if (p.y>=b.y) tails = false;
    }
    const bool bounce = static_cast<std::uint8_t>(p.shield-2)<=2||curled||tails||
                        (shield_state!=nullptr&&*shield_state==kInstaShield);
    if (bounce) {
        const std::int32_t angle = engine.atan2(detail::sub(p.x, b.x), detail::sub(p.y, b.y));
        b.vel_x = detail::away(engine.cos256(angle));
        b.vel_y = detail::away(engine.sin256(angle));
        b.interaction = 0;
        return true;
    }
    if (p.state!=kStateHurt&&p.state!=kStateDeath&&p.state!=kStateDrown&&p.invincible_timer==0&&p.blink_timer==0) {
        p.vel_x = p.x<=b.x ? -0x20000 : 0x20000;
        engine.hurt(p);
    }
    return false;
}

}  // namespace s3k_player_projectile
