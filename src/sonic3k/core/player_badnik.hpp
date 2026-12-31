// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "object_collision.hpp"

namespace s3k_player_badnik {

using s3k_object_collision::Hitbox;
using s3k_object_collision::ObjectEntity;
namespace oc = s3k_object_collision;

constexpr std::uint64_t STATE_INSTA_SHIELD = 0x1f3ac0;   // Shield state: insta-shield attack
constexpr std::uint64_t STATE_FLICKY_ATTACK = 0x317bf0;  // super flicky state: attacking

// The entity fields the checks use, for every kind of entity.
struct Entity {
    ObjectEntity body;
    std::uint16_t class_id = 0;
    std::uint8_t field_54 = 0;
    std::uint64_t state_60 = 0;
    std::uint64_t state_68 = 0;
    std::uint16_t hit_list[32] = {};
    std::int32_t hit_count = 0;
    std::int32_t flicky_timer = 0;
    std::int32_t flicky_target = -1;
    std::int32_t flicky_c8 = 0;
};

struct Player {
    Entity e;                           // the player's own entity fields
    std::uint16_t animation = 0;
    std::uint16_t player_id = 0;
    Hitbox* hitbox_override = nullptr;
    std::int32_t character_id = 0;
    std::int32_t halve_insta = 0;
    std::int32_t hyper = 0;
    std::int32_t is_ghost = 0;
};

struct BadnikClass {
    std::uint16_t class_id = 0;
    std::int32_t by_hyper2 = 0, by_hyper3 = 0;   // destroyed at once by the super form 2 / 3
    std::int32_t trackable = 0;                  // super flickies may target it
};
struct Target {
    std::int32_t slot = -1;
    std::uint16_t class_id = 0;
    std::int32_t active = 0;
    Hitbox hitbox;
    std::int32_t x = 0, y = 0;
    std::uint16_t field_1c = 0xffff;
};

struct Context {
    std::uint16_t player_count = 0;
    std::uint16_t shield_class = 0;
    Hitbox insta_hitbox;
    Hitbox* default_hitbox = nullptr;
    bool has_hammer_class = false;
    std::uint16_t hammer_class = 0;
    bool has_flicky_class = false;
    std::uint16_t flicky_class = 0;
    Hitbox* flicky_hitbox = nullptr;
    std::int16_t class_count = 0;
    BadnikClass* classes = nullptr;
    Target* targets = nullptr;                  // 128 entries
};

namespace detail {
inline void clear(Target& t) {
    t = Target();
    t.slot = -1;
    t.field_1c = 0xffff;
}
inline void take(Target& t, std::int32_t slot, const Entity& b, const Hitbox& h, std::int32_t active) {
    t.slot = slot;
    t.class_id = b.class_id;
    t.active = active;
    t.hitbox = h;
    t.x = b.body.x;
    t.y = b.body.y;
    t.field_1c = 8;
}
}  // namespace detail

template <class Engine>
inline bool hammer_hits(const Entity& target, const Hitbox* h, Entity** out, const Context& c, Engine& engine) {
    if (!engine.on_screen(target)) return false;
    Entity* hammer = nullptr;
    const std::uint16_t cls = c.has_hammer_class ? c.hammer_class : 0;
    while (engine.next(cls, hammer)) {
        if (!oc::check_touch(&target.body, h, &hammer->body, engine.get_hitbox(*hammer, 0))) continue;
        const std::uint16_t slot = engine.entity_slot(target);
        const std::int32_t n = hammer->hit_count;
        if (static_cast<std::uint64_t>(static_cast<std::int64_t>(n))<0x20) {
            bool known = false;
            for (std::int32_t i = 0; i<n; ++i)
                if (hammer->hit_list[i]==slot) { known = true; break; }
            if (!known) {
                hammer->hit_count = n+1;
                hammer->hit_list[n] = slot;
            }
        }
        if (out) *out = hammer;
        engine.break_loop();
        return true;
    }
    return false;
}

// Amy's hammer counts first. A ghost touches nothing. The player's hitbox is the
// insta-shield one while its Shield entity (slot player count + player id) attacks, Amy's hitbox
// id 2 in her hammer animations 0x46/0x47, else the usual one. In super forms the badnik, when on
// screen and of a listed class, is touched at once for the forms its class allows; for trackable
// classes it becomes (or updates) a super flicky target, and any attacking super flicky touching
// a live target's stored hitbox counts.
template <class Engine>
inline bool check_badnik_touch(const Player& p, Entity& b, const Hitbox* h, const Context& c, Engine& engine) {
    if (p.character_id==8&&hammer_hits(b, h, nullptr, c, engine)) return true;
    if (p.is_ghost) return false;
    const Entity* shield = engine.get_entity(static_cast<std::uint16_t>(c.player_count+p.player_id));
    Hitbox insta;
    const Hitbox* ph;
    if (shield->class_id==c.shield_class&&shield->state_68==STATE_INSTA_SHIELD) {
        insta = c.insta_hitbox;
        if (p.halve_insta) {
            insta.left = static_cast<std::int16_t>(insta.left/2);
            insta.top = static_cast<std::int16_t>(insta.top/2);
            insta.right = static_cast<std::int16_t>(insta.right/2);
            insta.bottom = static_cast<std::int16_t>(insta.bottom/2);
        }
        ph = &insta;
    } else if (p.character_id==8&&p.animation>=0x46&&p.animation<=0x47) {
        ph = engine.get_hitbox(p.e, 2);
    } else {
        const Hitbox* o = p.hitbox_override ? p.hitbox_override : engine.get_hitbox(p.e, 0);
        ph = o ? o : c.default_hitbox;
    }
    if (p.hyper&&engine.on_screen(b)) {
        for (std::int32_t i = 0; i<c.class_count; ++i) {
            const BadnikClass& k = c.classes[i];
            if (k.class_id!=b.class_id) continue;
            if (p.hyper==2) {
                if (k.by_hyper2) return true;
            } else if (p.hyper==3) {
                if (k.by_hyper3) return true;
            }
            if (!k.trackable) continue;
            const std::int32_t slot = engine.entity_slot(b);
            for (int t = 0; t<128; ++t) {
                Target& g = c.targets[t];
                if (g.slot==slot) {
                    if (g.class_id==b.class_id) {
                        if (g.active) detail::take(g, slot, b, *h, g.active);
                        break;
                    }
                    detail::clear(g);
                } else if (g.slot==-1) {
                    detail::take(g, slot, b, *h, 0);
                    break;
                }
            }
            engine.entity_slot(b);   // looked up again, unused
            Entity* f = nullptr;
            const std::uint16_t fcls = c.has_flicky_class ? c.flicky_class : 0;
            while (engine.next(fcls, f)) {
                if (f->state_60!=STATE_FLICKY_ATTACK||f->flicky_timer!=0||f->flicky_target==-1) continue;
                Target& g = c.targets[f->flicky_target];
                if (!g.active) continue;
                const Entity* tracked = engine.get_entity(static_cast<std::uint16_t>(g.slot));
                if (tracked->class_id==g.class_id) {
                    if (oc::check_touch(&f->body, c.flicky_hitbox, &b.body, &g.hitbox)) return true;
                } else {
                    detail::clear(c.targets[f->flicky_target]);
                    f->flicky_target = -1;
                    f->flicky_timer = 0x78;
                    f->flicky_c8 = 0;
                }
            }
        }
    }
    return oc::check_touch(&b.body, h, &p.e.body, ph);
}

}  // namespace s3k_player_badnik
