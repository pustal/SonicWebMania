// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_saruder {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kStateInit = 0x285e10, kStateWait = 0x285fa0, kStateClimbHands = 0x2860a0,
                        kStateClimbBody = 0x286010, kStateCoconut = 0x285d00, kArmSwing = 0x285bc0,
                        kArmFollow = 0x285c60, kStateDebrisFollow = 0x2850f0;

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct SaruderEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t link = 0;
    std::uint16_t class_id = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    std::int32_t timer = 0;
    std::int32_t done = 0;
    std::int32_t target = 0;
    StateSlot arm_state[4];
    std::int32_t angle[4] = {};
    std::int32_t arm_dir[4] = {};
    std::int32_t delay[4] = {};
    std::uint8_t arm = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::uint8_t start_dir = 0;
    std::int32_t hands_y = 0;
    std::int32_t moves = 0;
    std::int32_t nummoves = 0;
    std::int32_t throw_state = 0;
    std::int32_t speed = 0;
    std::int32_t body_frame = 0;
    std::int32_t field_158 = 0;
};

/** The fields of the Debris that carries the monkey's body. */
struct SaruderDebris {
    std::int32_t x = 0, y = 0;
    std::int32_t link = 0;
    std::int32_t permanent = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    StateSlot state;
};

struct SaruderStatic {
    std::uint16_t class_id = 0;
    Hitbox hitbox;
    Hitbox hitbox_coconut;
    std::uint16_t frames = 0;
    std::uint16_t sfx_drop = 0;
};

struct SaruderContext {
    std::uint8_t zone_25e = 0;
    std::uint8_t zone_25f = 0;
    std::uint16_t debris_class = 0;                        // Debris static +0
};

enum Animator : std::uint16_t { kBody = 0x118, kHand = 0x138, kStaticArm = 0x18, kStaticHands = 0x38, kStaticCoconut = 0x58 };

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t a, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << n);
}
}  // namespace detail

/** Create; a coconut with data. Engine: set_animation(e, animator, frames, anim, force, frame). */
template <class Engine>
inline void create(SaruderEntity& e, bool coconut, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    e.visible = 1;
    e.draw_group = c.zone_25e;
    e.active = 4;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    e.start_x = e.x;
    e.start_y = e.y;
    e.start_dir = e.direction;
    e.draw_fx |= 1;
    if (e.nummoves==0) e.nummoves = 3;
    if (!coconut) {
        engine.set_animation(e, kBody, s.frames, 0, true, 0);
        engine.set_animation(e, kHand, s.frames, 3, true, 0);
        state_set(e.state, kStateInit);
    } else {
        engine.set_animation(e, kBody, s.frames, 4, true, 0);
        state_set(e.state, kStateCoconut);
    }
}

template <class Engine>
inline void swing(SaruderEntity& e, Engine& engine) {
    const unsigned i = e.arm;
    e.delay[i] = static_cast<std::int32_t>(i);
    switch (e.throw_state) {
        case 0:
        case 4:
            e.speed = 4;
            e.delay[i] = detail::shl(e.delay[i], 2);
            e.arm_dir[i] ^= 1;
            if (i==0) {
                e.target = e.angle[0];
                if (e.arm_dir[0]==0) {
                    e.target = detail::add(e.target, engine.rand(0, 0x60));
                    if (e.target>0x80) e.target = 0x80;
                } else {
                    e.target = detail::sub(e.target, engine.rand(0, 0x60));
                    if (e.target<0x20) e.target = 0x20;
                }
            }
            break;
        case 1:
            e.speed = 5;
            e.delay[i] = detail::shl(e.delay[i], 1);
            e.target = 0xb0;
            e.arm_dir[i] = 0;
            if (i==3) e.throw_state = detail::add(e.throw_state, 1);
            break;
        case 2:
            e.delay[i] = detail::shl(e.delay[i], 1);
            e.target = 0x60;
            e.arm_dir[i] = 1;
            if (i==3) e.throw_state = detail::add(e.throw_state, 1);
            break;
        default: break;
    }
    if (i==3) e.done = 0;
}

/** the segment's first state: straight out to 0x80. */
template <class Engine>
inline void arm_swing(SaruderEntity& e, Engine& engine) {
    if (e.done==0xf) {
        state_set(e.arm_state[e.arm], kArmFollow);
        swing(e, engine);
    }
    const unsigned i = e.arm;
    if (e.delay[i]!=0) {
        e.delay[i] = detail::sub(e.delay[i], 1);
    } else if (e.angle[i]<0x80) {
        e.angle[i] = detail::add(e.angle[i], e.speed);
    } else {
        e.done |= static_cast<std::int32_t>(1u << (i & 31));
    }
}

/** the segment's second state: towards the target. */
template <class Engine>
inline void arm_follow(SaruderEntity& e, Engine& engine) {
    if (e.done==0xf) swing(e, engine);
    const unsigned i = e.arm;
    if (e.delay[i]!=0) {
        e.delay[i] = detail::sub(e.delay[i], 1);
        return;
    }
    if (e.arm_dir[i]==0) {
        if (e.angle[i]<e.target) {
            e.angle[i] = detail::add(e.angle[i], e.speed);
            return;
        }
    } else if (e.angle[i]>e.target) {
        e.angle[i] = detail::sub(e.angle[i], e.speed);
        return;
    }
    e.done |= static_cast<std::int32_t>(1u << (i & 31));
}

template <class Engine, class Each>
inline void hand(const SaruderEntity& e, std::int32_t& x, std::int32_t& y, Engine& engine, Each each) {
    for (unsigned i = 0; i<4; ++i) {
        const std::int32_t sx = detail::shl(engine.sin256(e.angle[i]), 11);
        x = e.direction==0 ? detail::sub(x, sx) : detail::add(x, sx);
        y = detail::add(y, detail::shl(engine.cos256(e.angle[i]), 11));
        each(i);
    }
}

template <class Engine>
inline void finish(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    engine.for_each_player([&](auto& p) {
        if (engine.badnik_touch(p, e, s.hitbox)==1&&engine.badnik_break(p, e, 1)!=0&&e.link!=0) engine.reset_slot(e.link);
    });
    if (e.class_id==0) return;
    if (e.throw_state==0) {
        const auto p = engine.nearest_player(e);
        bool ahead = false;
        if (e.direction==0) ahead = p.x<e.x;
        else if (e.direction==1) ahead = p.x>e.x;
        if (ahead) {
            std::int32_t dx = detail::sub(e.x, p.x);
            if (dx<0) dx = detail::sub(p.x, e.x);
            if (dx<=0x800000&&p.y>detail::sub(e.y, 0x200000)&&detail::sub(p.y, e.y)<=0x800000&&e.on_screen==1) {
                e.throw_state = 1;
                e.target = e.angle[0];
            }
        }
    } else if (e.throw_state==3&&e.angle[3]<=0xa4) {
        std::int32_t x = e.direction!=0 ? detail::add(e.x, 0xd0000) : detail::sub(e.x, 0xd0000), y = e.y;
        hand(e, x, y, engine, [](unsigned) {});
        SaruderEntity& n = engine.create_coconut(s.class_id, x, y);
        n.vel_x = e.direction!=0 ? 0x20000 : -0x20000;
        n.vel_y = -0x40000;
        n.direction = e.direction;
        engine.play_sfx(s.sfx_drop);
        e.throw_state = detail::add(e.throw_state, 1);
    }
    for (e.arm = 0; e.arm<4; ++e.arm) {
        StateSlot& slot = e.arm_state[e.arm];
        if (slot.timer!=0) --slot.timer;
        if (slot.callback==kArmSwing) arm_swing(e, engine);
        else if (slot.callback==kArmFollow) arm_follow(e, engine);
        else if (slot.callback!=0) engine.run_state(e, slot.callback);
    }
    if (engine.on_screen(e)!=0||engine.pos_on_screen(e)!=0) return;
    if (e.link!=0) engine.reset_slot(e.link);
    e.x = e.start_x;
    e.y = e.start_y;
    e.direction = e.start_dir;
    create(e, false, s, c, engine);
}

template <class Engine>
inline void state_wait(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    engine.process_animation(e);
    e.timer = detail::sub(e.timer, 1);
    if (e.timer<=0) {
        e.field_158 = 0;
        e.timer = 8;
        state_set(e.state, kStateClimbHands);
    }
    finish(e, s, c, engine);
}

/** State_ClimbHands. */
template <class Engine>
inline void state_climb_hands(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    e.hands_y = detail::add(e.hands_y, e.vel_y);
    e.timer = detail::sub(e.timer, 1);
    e.body_frame = 0;
    if (e.timer<=0) {
        e.timer = 8;
        state_set(e.state, kStateClimbBody);
    }
    finish(e, s, c, engine);
}

/** State_ClimbBody. */
template <class Engine>
inline void state_climb_body(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    const std::int32_t vy = e.vel_y;
    e.y = detail::add(e.y, vy);
    e.timer = detail::sub(e.timer, 1);
    if (e.timer<=0) {
        e.moves = detail::sub(e.moves, 1);
        if (e.moves>0) {
            e.timer = 8;
            state_set(e.state, kStateClimbHands);
        } else {
            e.timer = 0x3c;
            e.vel_y = detail::sub(0, vy);
            e.moves = e.nummoves;
            state_set(e.state, kStateWait);
        }
    }
    finish(e, s, c, engine);
}

template <class Engine>
inline void state_init(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    e.active = 2;
    e.vel_y = 0x10000;
    e.hands_y = e.y;
    e.moves = 1;
    e.timer = 1;
    e.done = 0;
    e.speed = 4;
    e.throw_state = 0;
    state_set(e.state, kStateWait);
    state_wait(e, s, c, engine);
    for (int i = 0; i<4; ++i) {
        e.angle[i] = 0;
        e.delay[i] = 8*i;
        state_set(e.arm_state[i], kArmSwing);
    }
    SaruderDebris& d = engine.create_debris(c.debris_class, e.x, e.y);
    d.permanent = 1;
    engine.set_debris_animation(d, s.frames, 1);
    d.draw_group = c.zone_25f;
    d.link = engine.slot_of(e);
    state_set(d.state, kStateDebrisFollow);
    e.link = engine.slot_of_debris(d);
}

template <class Engine>
inline void state_coconut(SaruderEntity& e, const SaruderStatic& s, Engine& engine) {
    e.x = detail::add(e.x, e.vel_x);
    e.y = detail::add(e.y, e.vel_y);
    e.vel_y = detail::add(e.vel_y, 0x3800);
    if (engine.on_screen(e)!=1) {
        engine.reset(e);
        return;
    }
    engine.process_animation(e);
    engine.for_each_player([&](auto& p) {
        if (engine.player_touch(p, e, s.hitbox_coconut)==1) engine.projectile_hurt(p, e);
    });
}

template <class Parent>
inline void debris_follow(SaruderDebris& d, const Parent& parent) {
    d.direction = parent.direction;
    d.x = parent.x;
    d.y = parent.hands_y;
}

/** Update. */
template <class Engine>
inline void update(SaruderEntity& e, const SaruderStatic& s, const SaruderContext& c, Engine& engine) {
    if (e.state.timer!=0) --e.state.timer;
    switch (e.state.callback) {
        case 0: break;
        case kStateInit: state_init(e, s, c, engine); break;
        case kStateWait: state_wait(e, s, c, engine); break;
        case kStateClimbHands: state_climb_hands(e, s, c, engine); break;
        case kStateClimbBody: state_climb_body(e, s, c, engine); break;
        case kStateCoconut: state_coconut(e, s, engine); break;
        default: engine.run_state(e, e.state.callback); break;
    }
}

template <class Engine>
inline void draw(SaruderEntity& e, Engine& engine) {
    if (e.state.callback==kStateCoconut) {
        engine.draw(kBody, false, 0, 0);
        return;
    }
    std::int32_t x = detail::add(e.x, e.direction==0 ? -0xd0000 : 0xd0000);
    std::int32_t y = detail::add(e.y, e.body_frame==0 ? -0x20000 : -0x40000);
    engine.draw(kStaticArm, true, x, y);
    hand(e, x, y, engine, [&](unsigned i) {
        e.arm = static_cast<std::uint8_t>(i);
        Animator a = kStaticArm;
        if (i==3) a = e.throw_state<4 ? kStaticCoconut : kHand;
        engine.draw(a, true, x, y);
    });
    e.arm = 4;
    engine.draw(kBody, false, 0, 0);
    engine.draw(kStaticHands, true, e.x, e.hands_y);
}

/** the static's initial values (its animators cleared by the engine). */
inline void static_init(SaruderStatic& s) {
    s = SaruderStatic{};
    s.frames = 0xffff;
    s.sfx_drop = 0xffff;
}

/** StageLoad. Engine: load_zone_frames(name), set_static_animation(animator, frames, anim) (forced,
 * frame 0), get_sfx(path), debug_add(cls), badnik_class(cls, a, b, c). */
template <class Engine>
inline void stage_load(SaruderStatic& s, Engine& engine) {
    s.frames = engine.load_zone_frames("Saruder");
    s.hitbox = Hitbox{-10, -21, 7, 4};
    s.hitbox_coconut = Hitbox{-4, -4, 4, 4};
    engine.set_static_animation(kStaticArm, s.frames, 2);
    engine.set_static_animation(kStaticHands, s.frames, 1);
    engine.set_static_animation(kStaticCoconut, s.frames, 4);
    s.sfx_drop = engine.get_sfx("Stage/Drop.wav");
    engine.debug_add(s.class_id);
    engine.badnik_class(s.class_id, 1, 1, 1);
}

}  // namespace s3k_saruder
