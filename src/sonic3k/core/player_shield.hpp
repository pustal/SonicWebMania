// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_climb.hpp"

namespace s3k_player {

constexpr std::uint64_t kShieldDefault = 0x1f3990;          // State_Default
constexpr std::uint64_t kShieldBubbleBounceState = 0x1f36f0;   // State_BubbleBounce
constexpr std::uint64_t kShieldBubbleDropState = 0x1f3820;  // State_BubbleDrop
constexpr std::uint64_t kShieldFireDashState = 0x1f3a10;    // State_FireDash
constexpr std::uint64_t kShieldInstaState = 0x1f3ac0;       // State_Insta
constexpr std::uint64_t kShieldLightningFlash = 0x1f3b50;   // State_LightningFlash (set by another object)
constexpr std::uint64_t kShieldLightningSparks = 0x1f3c40;  // State_LightningSparks

struct ShieldAnimator {
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
    std::uint16_t anim_speed = 0;
    std::uint16_t frame_count = 0;
};

struct ShieldParent {                  // the player
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::uint16_t class_id = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int8_t shield = 0;
    std::int32_t invincibility = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t super_state = 0;
};

struct ShieldObject {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t alpha = 0;
    std::int32_t field_38 = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t ink = 0;
    std::uint8_t visible = 0;
    ShieldParent* parent = nullptr;
    StateSlot state;
    std::int32_t type = 0;
    std::int32_t timer = 0;
    std::int32_t frame_flags = 0;
    std::uint8_t shown = 0;
    ShieldAnimator anim;
    ShieldAnimator anim2;
};

struct ShieldSpark {                   // a Debris entity
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t vx = 0, vy = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::int32_t lifetime = 0;
};

struct WaterPalette {
    std::uint8_t bank = 0;
    std::uint32_t colors[256] = {};
    std::uint8_t flashing = 0;
};

struct ShieldScene {
    std::uint8_t floor_mode = 0;
    std::int32_t scene_4c34dc = 0;
    std::uint16_t player_class = 0;    // Player static +0
    std::uint16_t ani_frames = 0;      // Shield static +4
    std::uint16_t debris_class = 0;    // Debris static +0
    std::uint8_t zone_261 = 0;
    WaterPalette* water = nullptr;     // read without a null check in State_LightningFlash
};

template <class Engine>
inline void shield_frame_flags(ShieldObject& s, Engine& e, bool direction) {
    s.frame_flags = e.frame_id(s.anim)&7;
    if (direction) s.direction = static_cast<std::uint8_t>(s.frame_flags&3);
}

inline bool shield_anim_done(const ShieldAnimator& a) {
    return a.frame_id==static_cast<std::int32_t>(a.frame_count)-1;
}

// four sparks flying off diagonally at 2px (Debris, lifetime 0x16).
template <class Engine>
inline void shield_spawn_sparks(const ShieldObject& s, const ShieldScene& sc, std::uint16_t frames,
                                std::uint16_t animation, Engine& e) {
    static const std::int32_t v[4][2] = {{-0x20000, -0x20000}, {0x20000, -0x20000}, {-0x20000, 0x20000}, {0x20000, 0x20000}};
    for (const auto& d : v) {
        ShieldSpark& spark = e.spawn_spark(sc.debris_class, s.x, s.y);
        spark.lifetime = 0x16;
        spark.vx = d[0];
        spark.vy = d[1];
        spark.draw_group = sc.zone_261;
        e.set_spark_animation(spark, frames, animation, true, 0);
        if (s.draw_fx&4) {
            spark.draw_fx |= 4;
            spark.scale_x = s.scale_x;
            spark.scale_y = s.scale_y;
        }
    }
}

// Create (data: the player).
template <class Engine>
inline void shield_create(ShieldObject& s, ShieldParent* data, const ShieldScene& sc, Engine& e) {
    s.active = 2;
    s.visible = 1;
    if (data) {
        if (data->class_id==sc.player_class) s.type = data->shield;
        s.parent = data;
    }
    s.draw_fx = 1;
    state_set(s.state, kShieldDefault);
    switch (s.type) {
    case 1: case 6:   // blue: translucent
        e.set_animation(s.anim, sc.ani_frames, 0, true, 0);
        if (sc.scene_4c34dc!=0) s.ink = 3;
        s.alpha = 0x80;
        break;
    case 2: case 7:   // bubble
        if (sc.scene_4c34dc!=0) e.set_animation(s.anim2, sc.ani_frames, 5, true, 0);
        e.set_animation(s.anim, sc.ani_frames, 6, true, 0);
        s.alpha = 0x100;
        break;
    case 3: case 8:   // fire
        e.set_animation(s.anim, sc.ani_frames, 1, true, 0);
        break;
    case 4: case 9:   // lightning
        e.set_animation(s.anim, sc.ani_frames, 3, true, 0);
        break;
    default:
        break;
    }
}

template <class Engine>
inline void shield_state_default(ShieldObject& s, Engine& e) {
    e.process_animation(s.anim);
    e.process_animation(s.anim2);
    shield_frame_flags(s, e, true);
}

template <class Engine>
inline void shield_state_bubble_bounce(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    e.process_animation(s.anim);
    e.process_animation(s.anim2);
    shield_frame_flags(s, e, true);
    if (sc.scene_4c34dc!=0) {
        if (!shield_anim_done(s.anim2)) return;
        e.set_animation(s.anim2, sc.ani_frames, 5, true, 0);
    } else if (!shield_anim_done(s.anim)) {
        return;
    }
    e.set_animation(s.anim, sc.ani_frames, 6, true, 0);
    state_set(s.state, kShieldDefault);
}

template <class Engine>
inline void shield_state_bubble_drop(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    e.process_animation(s.anim);
    if (sc.scene_4c34dc!=0) e.process_animation(s.anim2);
    shield_frame_flags(s, e, true);
    if (sc.scene_4c34dc!=0) {
        if (!shield_anim_done(s.anim2)) return;
        e.set_animation(s.anim2, sc.ani_frames, 10, true, 0);
        e.set_animation(s.anim, 0xffff, 0, true, 0);
        state_set(s.state, kShieldBubbleBounceState);
    } else {
        if (!shield_anim_done(s.anim)) return;
        e.set_animation(s.anim, sc.ani_frames, 6, true, 0);
        state_set(s.state, kShieldDefault);
    }
}

template <class Engine>
inline void shield_state_fire_dash(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    e.process_animation(s.anim);
    shield_frame_flags(s, e, false);
    if (++s.timer>24) {
        s.timer = 0;
        e.set_animation(s.anim, sc.ani_frames, 1, true, 0);
        state_set(s.state, kShieldDefault);
    }
}

template <class Engine>
inline void shield_state_insta(ShieldObject& s, Engine& e) {
    e.process_animation(s.anim);
    if (s.parent) s.parent->invincibility = 1;
    shield_frame_flags(s, e, false);
    if (shield_anim_done(s.anim)) e.reset_entity(s);
}

// Flashes the water palette white(ish) for 4 updates, then restores it and destroys the entity.
template <class Engine>
inline void shield_state_lightning_flash(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    if (++s.timer>=4) {
        for (int i = 0; i < 256; ++i)
            e.set_palette_entry(sc.water->bank, static_cast<std::uint8_t>(i), sc.water->colors[i]);
        sc.water->flashing = 0;
        e.reset_entity(s);
        return;
    }
    const std::uint32_t c = e.get_palette_entry(0, 0x10);
    for (int i = 0; i < 256; ++i) e.set_palette_entry(sc.water->bank, static_cast<std::uint8_t>(i), c);
}

template <class Engine>
inline void shield_state_lightning_sparks(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    e.process_animation(s.anim);
    shield_frame_flags(s, e, true);
    if (s.parent) {
        s.x = s.parent->x;
        s.y = s.parent->y;
    }
    shield_spawn_sparks(s, sc, sc.ani_frames, 4, e);
    state_set(s.state, kShieldDefault);
}

// Update. A set state slot runs first (timer counted down, then the callback).
template <class Engine>
inline void shield_update(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    if (s.state.callback!=0&&s.state.timer!=0) --s.state.timer;
    switch (s.state.callback) {
    case kShieldDefault: shield_state_default(s, e); break;
    case kShieldBubbleBounceState: shield_state_bubble_bounce(s, sc, e); break;
    case kShieldBubbleDropState: shield_state_bubble_drop(s, sc, e); break;
    case kShieldFireDashState: shield_state_fire_dash(s, sc, e); break;
    case kShieldInstaState: shield_state_insta(s, e); break;
    case kShieldLightningFlash: shield_state_lightning_flash(s, sc, e); break;
    case kShieldLightningSparks: shield_state_lightning_sparks(s, sc, e); break;
    default: break;
    }
    if (!s.parent) return;
    const std::uint8_t g = s.parent->draw_group;
    s.draw_group = (s.frame_flags&~3)<=0 ? static_cast<std::uint8_t>(g-1) : g;
    const std::uint8_t vis = static_cast<std::uint8_t>(s.parent->visible&s.shown);
    s.shown = 1;
    s.visible = s.field_38!=0 ? 0 : vis;
}

// Draw. Follows the player (offset to his hitbox centre), mirrored in floor mode 2.
template <class Engine>
inline void shield_draw(ShieldObject& s, const ShieldScene& sc, Engine& e) {
    if (s.type==5) return;
    ShieldParent* p = s.parent;
    if (p&&p->class_id==sc.player_class&&static_cast<std::uint32_t>(p->super_state-1)<=1) return;   // super
    const std::uint8_t dir = s.direction;
    if (sc.floor_mode==2) s.direction = static_cast<std::uint8_t>(dir^3);
    if (p) {
        if (p->field_1e8==0) {
            if (p->draw_fx&4) s.draw_fx |= 4;
            else s.draw_fx &= 0xfb;
            s.scale_x = p->scale_x;
            s.scale_y = p->scale_y;
        } else {
            s.draw_fx |= 4;
            s.scale_x = s.scale_y = 0x100;
        }
        s.x = p->x;
        s.y = p->y;
        if (const Hitbox* hb = e.hitbox(*p)) {
            const std::uint32_t l = static_cast<std::uint32_t>(hb->left), t = static_cast<std::uint32_t>(hb->top);
            const std::uint32_t r = static_cast<std::uint32_t>(hb->right), b = static_cast<std::uint32_t>(hb->bottom);
            if ((p->direction&1)==0) s.x = rs_add(s.x, static_cast<std::int32_t>(((r+l*2)<<15)-(l<<15)));
            else s.x = rs_add(s.x, static_cast<std::int32_t>((0u-(r+l))<<15));
            if ((p->direction&2)==0&&p->swap_inputs==0) s.y = rs_add(s.y, static_cast<std::int32_t>(((b+t*2)<<15)-(t<<15)));
            else s.y = rs_add(s.y, static_cast<std::int32_t>((0u-(b+t))<<15));
        }
    }
    if (sc.scene_4c34dc!=0&&s.type==2) {
        s.ink = 3;
        e.draw_sprite(s, s.anim2);
        s.ink = 1;
    }
    e.draw_sprite(s, s.anim);
    s.direction = dir;
    e.draw_hook();
}

struct RestoreShield {
    std::uint16_t class_id = 0;
    std::uint64_t state = 0;
    std::int32_t type = 0;
    std::int32_t frame_id = 0;
    std::uint16_t animation = 0;
};

template <class P, class Engine>
inline void shield_restore(P& player, std::uint16_t player_count, std::uint16_t shield_class,
                           std::uint16_t ani_frames, Engine& e) {
    P* p = &player;
    if (p->sidekick==1) p = e.leader();
    if (p->shield==0) {
        RestoreShield& s = e.entity_at(static_cast<std::uint16_t>(e.slot_of(*p)+player_count));
        if (s.class_id!=shield_class||s.state==kShieldInstaState) return;
        e.reset_shield(s, 0, static_cast<P*>(nullptr));
        return;
    }
    if (p->super_state==2||p->invincibility>0) return;
    RestoreShield& s = e.entity_at(static_cast<std::uint16_t>(e.slot_of(*p)+player_count));
    const std::int32_t old_type = s.type, old_frame = s.frame_id;
    const std::uint16_t old_animation = s.animation;
    e.reset_shield(s, shield_class, p);
    if (old_type==static_cast<std::int8_t>(p->shield)) e.set_shield_animation(s, ani_frames, old_animation, true, old_frame);
}

}  // namespace s3k_player
