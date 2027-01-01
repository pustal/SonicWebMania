// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_badnik_break.hpp"
#include "player_state_air.hpp"

namespace s3k_player_badnik {

constexpr std::uint64_t STATE_AIR_1E63A0 = 0x1e63a0, STATE_GLIDE_DROP = 0x1e8fc0, STATE_1E7C10 = 0x1e7c10,
                        STATE_1EB880 = 0x1eb880;

struct BossPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t ground_vel = 0;
    s3k_player::StateSlot state;
    std::uint16_t animation = 0;
    std::uint16_t ani_frames = 0;
    std::int32_t character_id = 0;
    std::int32_t invincible_timer = 0;
    std::int32_t blink_timer = 0;
    std::int32_t hyper = 0;
};

template <class Engine>
inline bool check_boss_hit(BossPlayer& p, Entity& b, const Context& c, Engine& engine) {
    bool attacking = p.invincible_timer!=0||p.animation==0xf;
    if (p.animation==0x14) attacking = true;
    bool flash = false;
    if (p.hyper) {
        for (std::int32_t i = 0; i<c.class_count; ++i) {
            const BadnikClass& k = c.classes[i];
            if (k.class_id!=b.class_id) continue;
            if (p.hyper==2) {
                if (k.by_hyper2) flash = true;
            } else if (p.hyper==3) {
                if (k.by_hyper3) flash = true;
            }
            engine.entity_slot(b);   // unused
            if (!k.trackable) continue;
            Entity* f = nullptr;
            const std::uint16_t fcls = c.has_flicky_class ? c.flicky_class : 0;
            while (engine.next(fcls, f)) {
                if (f->state_60!=STATE_FLICKY_ATTACK||f->flicky_timer!=0||f->flicky_target==-1) continue;
                Target& g = c.targets[f->flicky_target];
                if (!g.active) continue;
                const Entity* tracked = engine.get_entity(static_cast<std::uint16_t>(g.slot));
                if (tracked->class_id==g.class_id) {
                    if (!oc::check_touch(&f->body, c.flicky_hitbox, &b.body, &g.hitbox)) continue;
                    flash = true;
                }
                detail::clear(c.targets[f->flicky_target]);
                f->flicky_c8 = 0;
                f->flicky_timer = 0x78;
                f->flicky_target = -1;
            }
        }
    }
    if (p.character_id==8) flash = hammer_has_hit(engine.entity_slot(b), c, engine);   // replaces a super flash
    if (flash) return true;
    switch (p.character_id) {
    case 1: attacking = attacking||p.animation==0x46; break;
    case 2:
        if (!attacking) {
            attacking = p.animation>=0x4b&&p.animation<=0x4e;
            if (p.y<=b.body.y) attacking = false;   // hurt from above, flying or not
        }
        break;
    case 4: attacking = attacking||p.animation==0x4a||p.animation==0x47; break;
    case 8: attacking = attacking||p.animation==0x47||p.animation==0x46; break;
    default: break;
    }
    if (!attacking) {
        if (p.state.callback==STATE_HURT||p.state.callback==STATE_DEATH||p.state.callback==STATE_DROWN||p.invincible_timer||p.blink_timer)
            return false;
        p.vx = p.x<=b.body.x ? -0x20000 : 0x20000;
        engine.hurt(p);
        return false;
    }
    p.ground_vel = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.ground_vel));
    p.vx = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.vx));
    p.vy = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.vy));
    if (p.character_id==4&&p.animation==0x47) {
        engine.set_animation(p, p.ani_frames, 0x48, false, 0);
        s3k_player::state_set(p.state, STATE_GLIDE_DROP);
        return true;
    }
    if (p.state.callback==STATE_1E7C10||p.state.callback==STATE_1EB880) {
        s3k_player::state_set(p.state, STATE_AIR_1E63A0);
        engine.set_animation(p, p.ani_frames, 0xf, false, 0);
        if (p.vy<-0x40000) p.vy = -0x40000;
    }
    return true;
}

}  // namespace s3k_player_badnik
