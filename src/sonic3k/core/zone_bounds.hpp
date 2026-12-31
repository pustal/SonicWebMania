// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_zone_bounds {

constexpr std::uint64_t kStateDeath = 0x1e7ac0;
constexpr std::uint64_t kStateDeathHold = 0x1e7bf0;
constexpr std::uint64_t kStateTubing = 0x210ae0;
constexpr std::uint16_t kZoneSlot = 12;

inline std::int32_t add32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub32(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t abs32(std::int32_t v) {return v<0 ? sub32(0, v) : v;}
inline std::int32_t px(std::int32_t v) {return static_cast<std::int32_t>(static_cast<std::uint32_t>(v)<<16);}

/** A hitbox as the engine gives it. */
struct BoundsHitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

/** The player fields the bounds use. */
struct ZonePlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint64_t state = 0;
    std::int32_t push = 0;
    std::int32_t sidekick = 0;
    std::int32_t crushable = 0;
    std::uint8_t death_type = 0;
};

/** The Zone static's part the bounds use. */
struct ZoneStatic {
    std::int32_t player_l[4] = {}, player_r[4] = {}, player_t[4] = {}, player_b[4] = {};
    std::int32_t death[4] = {};
    std::int32_t active_l[4] = {}, active_r[4] = {}, active_t[4] = {}, active_b[4] = {};
    std::int32_t scroll_speed = 0;
};

// The bounds of one player. i: its entity slot, 0 for a sidekick (0 to 3).
inline void handle_player(ZonePlayer& p, int i, const BoundsHitbox& box, ZoneStatic& z, std::uint8_t floor_mode) {
    if (z.active_l[i]==1) {
        const std::int32_t off = sub32(0, px(box.left));
        if (p.sidekick==0||sub32(p.x, off)>sub32(sub32(sub32(z.player_l[i], z.scroll_speed), abs32(p.vx)), 0x10000)) {
            if (sub32(p.x, off)<=z.player_l[i]) {
                p.x = add32(z.player_l[i], off);
                if (p.on_ground==1) {
                    if (p.ground_vel<z.scroll_speed) {
                        p.vx = z.scroll_speed;
                        p.ground_vel = z.scroll_speed;
                        p.push = 0;
                        if (p.crushable!=0) p.death_type = 1;
                    }
                } else if (p.vx<z.scroll_speed) {
                    p.vx = z.scroll_speed;
                    p.ground_vel = 0;
                }
            }
        }
    }
    if (z.active_r[i]==1) {
        const std::int32_t off = px(box.right);
        if (p.sidekick==0||add32(p.x, off)<add32(add32(sub32(z.player_r[i], z.scroll_speed), 0x10000), abs32(p.vx))) {
            if (add32(p.x, off)>=z.player_r[i]) {
                p.x = sub32(z.player_r[i], off);
                if (p.on_ground==1) {
                    if (p.ground_vel>z.scroll_speed) {
                        p.vx = z.scroll_speed;
                        p.ground_vel = z.scroll_speed;
                        p.push = 0;
                    }
                } else if (p.vx>z.scroll_speed) {
                    p.vx = z.scroll_speed;
                    p.ground_vel = 0;
                }
            }
        }
    }
    if (z.active_t[i]==1&&sub32(p.y, 0x140000)<z.player_t[i]) {
        p.y = add32(z.player_t[i], 0x140000);
        p.vy = 0;
    }
    if (p.state!=kStateDeathHold&&p.state!=kStateDeath&&p.death_type==0&&p.state!=kStateTubing) {
        if (floor_mode==0) {
            const std::int32_t limit = z.player_b[i]>z.death[i] ? z.player_b[i] : z.death[i];
            if (p.y>limit) {
                p.death_type = 1;
                z.active_b[i] = 0;
            }
        } else if (floor_mode==2) {
            const std::int32_t limit = z.player_t[i]<z.death[i] ? z.player_t[i] : z.death[i];
            if (p.y<limit) {
                p.death_type = 1;
                z.active_t[i] = 0;
            }
        }
    }
    if (z.active_b[i]==1&&add32(p.y, 0x140000)>z.player_b[i]) {
        p.y = sub32(z.player_b[i], 0x140000);
        p.vy = 0;
        p.on_ground = 1;
    }
}

// every active player (the engine's loop), with its slot and hitbox from the engine.
//   Engine: for_each_active_player(f(ZonePlayer&)), slot_of(ZonePlayer&) -> uint16,
//           hitbox_of(ZonePlayer&) -> BoundsHitbox (frame hitbox 0, or the empty default)
template <class Engine>
inline void handle_bounds(ZoneStatic& z, std::uint8_t floor_mode, Engine& e) {
    e.for_each_active_player([&](ZonePlayer& p) {
        const int i = p.sidekick==0 ? e.slot_of(p) : 0;
        const BoundsHitbox box = e.hitbox_of(p);
        handle_player(p, i, box, z, floor_mode);
    });
}

}  // namespace s3k_zone_bounds
