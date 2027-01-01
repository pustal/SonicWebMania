// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_plane_switch {

struct PlaneSwitchEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int32_t flags = 0;
    std::int32_t size = 0;
    std::uint8_t on_path = 0;
    std::int32_t neg_angle = 0;
};

/** What the switch reads and sets on a passing entity. */
struct Passer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t on_ground = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_plane = 0;
};

struct ZoneGroups {
    std::uint8_t g25e = 0, g25f = 0, g260 = 0, g261 = 0, g262 = 0;
};

namespace detail {
inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t mul32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t distance32(std::int32_t a, std::int32_t b) {
    const std::int32_t d = sub32(a, b);
    return d>=0 ? d : sub32(b, a);
}
inline std::int32_t abs_range(std::int32_t size, std::int32_t trig) {
    const std::int32_t v = static_cast<std::int32_t>(static_cast<std::uint32_t>(mul32(size, trig)) << 11);
    return v<0 ? sub32(0, v) : v;
}

/** @p px, @p py turned about @p cx, @p cy by @p angle (Sin256 and Cos256 of it, the offsets >> 8). */
template <class Engine>
inline void rotate(std::int32_t& px, std::int32_t& py, std::int32_t cx, std::int32_t cy, std::int32_t angle,
                   Engine& engine) {
    const std::int32_t dx = sub32(px, cx) >> 8, dy = sub32(py, cy) >> 8;
    px = add32(add32(mul32(engine.cos256(angle), dx), cx), mul32(dy, engine.sin256(angle)));
    py = add32(sub32(mul32(engine.cos256(angle), dy), mul32(dx, engine.sin256(angle))), cy);
}
}  // namespace detail

/** Create (out of the editor; the animation is the engine's). */
template <class Engine>
inline void create(PlaneSwitchEntity& self, const ZoneGroups& zone, Engine& engine) {
    self.active = 4;
    self.update_range_x = detail::add32(detail::abs_range(self.size, engine.sin256(self.angle)), 0x200000);
    self.update_range_y = detail::add32(detail::abs_range(self.size, engine.cos256(self.angle)), 0x200000);
    self.visible = 0;
    self.draw_group = zone.g262;
    self.neg_angle = static_cast<std::uint8_t>(-static_cast<std::uint32_t>(self.angle));
}

/** One passing entity: @p low and @p high are the draw groups it takes. */
template <class Engine>
inline void pass(const PlaneSwitchEntity& self, Passer& p, std::uint8_t low, std::uint8_t high, Engine& engine) {
    std::int32_t px = p.x, py = p.y, vx = p.vel_x, vy = p.vel_y;
    detail::rotate(px, py, self.x, self.y, self.neg_angle, engine);
    detail::rotate(vx, vy, 0, 0, self.neg_angle, engine);
    if (self.on_path==1) {
        if (p.on_ground!=1) return;
    } else if (self.on_path==2) {
        if (p.on_ground!=0) return;
    } else if (self.on_path!=0) {
        return;
    }
    if (detail::distance32(px, self.x)>=0x180000) return;
    if (detail::distance32(py, self.y)>=static_cast<std::int32_t>(static_cast<std::uint32_t>(self.size) << 19)) return;
    if (detail::add32(px, vx)<self.x) {
        p.collision_plane = (self.flags >> 1)&1;
        p.draw_group = (self.flags&1) ? high : low;
    } else {
        p.collision_plane = (self.flags >> 3)&1;
        p.draw_group = (self.flags&4) ? high : low;
    }
}

/** Update. The engine's for_each_passer(kind, f) calls f(Passer&) for each active entity of the Player
 * class (kind 0), then of the CompItem class (kind 1); a change to the Passer is written back. */
template <class Engine>
inline void update(PlaneSwitchEntity& self, const ZoneGroups& zone, bool debug_mode, Engine& engine) {
    self.visible = debug_mode ? 1 : 0;
    engine.for_each_passer(0, [&](Passer& p) { pass(self, p, zone.g260, zone.g261, engine); });
    engine.for_each_passer(1, [&](Passer& p) {
        pass(self, p, static_cast<std::uint8_t>(zone.g25e+1), zone.g25f, engine);
    });
}

}  // namespace s3k_plane_switch
