// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_platform {

using s3k_player::StateSlot;
using s3k_player::state_set;
using s3k_player::state_run;

// The states Create sets, by type.
constexpr std::uint64_t kStateFixed = 0x1ab8b0, kStateFall = 0x1ab630, kStateLinear = 0x1acb50,
                        kStateCircular = 0x1aac50, kStateSwing = 0x1aded0, kStateSwingReact = 0x1adfe0,
                        kStateType5 = 0x1aced0, kStateType11 = 0x1acd00, kStateType6 = 0x1ad630,
                        kStateType7Chain = 0x1ae370, kStateType7 = 0x1ae590, kStateType8 = 0x1ad800,
                        kStateType9 = 0x1aca70, kStateType10 = 0x1ab220, kStateType14 = 0x1aad40,
                        kStateType15 = 0x1aac00, kStateType16 = 0x1ab100, kStateType17 = 0x1aaae0,
                        kStateType18 = 0x1ae250, kStateType19 = 0x1ab910, kStateType20 = 0x1ae750,
                        kStateType21 = 0x1aaf50, kStateType24 = 0x1adc50, kStateType23 = 0x1ab950,
                        kStateType23First = 0x1ac050, kStateType23Rests = 0x1ac780,
                        kStateFalling2 = 0x1ab6d0, kStateHold = 0x1ac9c0, kStateRise = 0x1aab10,
                        kStateType18End = 0x1ae6e0;
// The collision slot's states, by collision.
constexpr std::uint64_t kCollisionPlatform = 0x1a7760, kCollisionSolid = 0x1a78a0, kCollisionNone = 0x098b20,
                        kCollisionAnimated = 0x1a8050, kCollisionHurtSides = 0x1a9150, kCollisionHurtBottom = 0x1a8eb0,
                        kCollisionTurn = 0x1a8680;
constexpr std::uint64_t kCollisions[22] = {
    0x1a7760, 0x1a78a0, 0x1aa210, 0x1a7670, 0x098b20, 0x1a9150, 0x1a8eb0, 0x1a9420, 0x1a8680, 0x1a9850, 0x1a9850,
    0x1a9850, 0x1a9850, 0x1a9850, 0x1a7de0, 0x1a9660, 0x1a8960, 0x1a8c40, 0x1a8050, 0x1a8050, 0x1a7b20, 0x1a9c30};
constexpr std::uint64_t kDraw = 0x1a60a0;
constexpr std::uint64_t kHammerDrop = 0x1e7c10;   // Player_State_MightyHammerDrop
constexpr std::uint64_t kPlayerTurn = 0x15fa20, kPlayerAir = 0x1e63a0, kGravityNone = 0x1e31d0;
constexpr std::uint16_t kAnimTurn = 0x29, kAnimFall = 7;
/** A player's slots: the state, the next ones on the ground and in the air, the gravity. */
enum PlayerSlot { kSlotState = 0xf0, kSlotNextGround = 0x100, kSlotNextAir = 0x110, kSlotGravity = 0x120 };

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct PlatformEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_vel = 0;
    std::int32_t field_38 = 0;
    std::uint16_t class_id = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::uint8_t on_screen = 0;
    StateSlot state;
    StateSlot collide;
    std::int32_t type = 0;
    std::int32_t amplitude_x = 0, amplitude_y = 0;
    std::int32_t speed = 0;
    std::int32_t has_tension = 0;
    std::uint8_t frame_id = 0;
    std::uint8_t collision = 0;
    std::int32_t tile_origin_x = 0, tile_origin_y = 0;
    std::int32_t center_x = 0, center_y = 0;
    std::int32_t draw_x = 0, draw_y = 0;
    std::int32_t offset_x = 0, offset_y = 0;
    std::int32_t stood = 0;
    std::int32_t timer = 0;
    std::int32_t stood_angle = 0;
    std::uint8_t stood_players = 0;
    std::uint8_t push_l = 0, push_r = 0;
    Hitbox hitbox;
    std::int32_t anim_frame = 0;
    std::int16_t anim_speed = 0;
    std::uint16_t anim_duration = 0;
    std::uint16_t anim_count = 0;
    std::uint8_t anim_loop = 0;
    std::int32_t child_count = 0;
    std::uint8_t chain_dir = 0;
};

/** The fields of the entity in a child's slot that the platform reads and writes. */
struct ChildEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint16_t class_id = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t field_78 = 0, field_7c = 0;
    std::int32_t field_8c = 0;
    std::int32_t center_x = 0, center_y = 0;
};

/** The fields of a player the platform reads and writes. */
struct PlatformPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t ground_vel = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::int8_t field_e8 = 0;
    std::uint64_t state = 0;
    std::int16_t anim_speed = 0;
    std::int32_t character = 0;
    std::int32_t field_1cc = 0;
    std::int32_t sidekick = 0;
    std::int32_t pushed_x = 0, pushed_y = 0;
    std::int32_t push_speed = 0;
    std::int32_t left = 0, right = 0;
    std::int32_t jump_press = 0;
};

struct PlatformStatic {
    std::uint16_t class_id = 0;
    std::uint16_t frames = 0;
    std::int32_t stood_x[4] = {}, stood_y[4] = {};
    std::uint16_t sfx_arrive = 0;
    std::uint16_t sfx_pulley = 0;
    std::uint64_t field_48 = 0;
    std::uint8_t chain_start = 0;
    std::int32_t offset_x = 0, offset_y = 0;
};

struct PlatformContext {
    std::uint8_t zone_25e = 0, zone_25f = 0, zone_260 = 0; // the Zone static's draw groups
    std::int32_t zone_timer = 0;
    std::int32_t zone_88c = 0;
    std::int32_t scene_4c34a8 = 0;
    std::uint8_t floor_mode = 0;
    std::int32_t in_editor = 0;
    std::uint16_t entity_slot = 0;
    std::uint8_t scene_state = 0;
    std::uint16_t item_box_class = 0;                      // ItemBox static +0
    std::uint16_t spikes_class = 0;                        // Spikes static +0
    bool has_tall = false;
    std::uint16_t tall_class = 0;                          // and its class
    std::uint8_t wrap_81 = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t a, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << n);
}
inline std::int32_t neg(std::int32_t a) { return sub(0, a); }
inline std::int32_t abs32(std::int32_t a) { return a<0 ? neg(a) : a; }
inline std::int32_t whole(std::int32_t a) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) & 0xffff0000u);
}
/** |a| << n plus 128 px: the update ranges Create gives. */
inline std::int32_t range(std::int32_t a, int n) { return add(shl(abs32(a), n), 0x800000); }
}  // namespace detail

/** The swings' set-up (types 4, 12 and 14): the angle from the timer, the drawn position on the chain. */
template <class Engine>
inline void swing_setup(PlatformEntity& e, const PlatformStatic& s, Engine& eng) {
    using namespace detail;
    e.update_range_x = range(e.amplitude_y, 14);
    e.update_range_y = range(e.amplitude_y, 14);
    eng.set_animation(e, s.frames, 1, true, 0);
    e.amplitude_y = shl(e.amplitude_y, 4);
    const std::int32_t base = shl(e.angle, 2);
    e.ground_vel = base;
    e.angle = add(add(base, 0x100), mul(eng.sin1024(mul(e.timer, e.speed)), e.amplitude_x) >> 14);
    e.draw_x = add(mul(eng.cos1024(e.angle), e.amplitude_y), e.center_x);
    e.draw_y = add(mul(eng.sin1024(e.angle), e.amplitude_y), e.center_y);
}

template <class Engine>
inline void create(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    e.active = 4;
    e.amplitude_x >>= 10;
    e.amplitude_y >>= 10;
    e.visible = 1;
    e.draw_group = static_cast<std::uint8_t>(c.zone_25e+1);
    e.center_x = e.x;
    e.center_y = e.y;
    e.draw_x = e.x;
    e.draw_y = e.y;
    const std::uint8_t frame = e.frame_id;
    eng.set_animation(e, s.frames, 0, true, 0);
    e.anim_frame = e.frame_id;
    if (c.in_editor==0) {
        switch (eng.frame_char(e)) {
            case '1': e.draw_group = c.zone_25e; break;
            case '2': e.draw_group = c.zone_25f; break;
            case '3': e.draw_group = static_cast<std::uint8_t>(c.zone_25e-1); break;
            case '4': e.draw_group = static_cast<std::uint8_t>(c.zone_260+1); break;
            default: break;
        }
    }
    std::uint64_t state = kStateFixed;
    bool fixed_range = false;
    switch (e.type) {
        case 1:
            e.update_range_x = 0x800000;
            e.update_range_y = range(e.amplitude_y, 10);
            e.amplitude_x = 0x3800;
            state = kStateFall;
            break;
        case 2:
            e.update_range_x = range(e.amplitude_x, 10);
            e.update_range_y = range(e.amplitude_y, 10);
            e.rotation = e.angle;
            e.angle = 0;
            state = kStateLinear;
            break;
        case 3:
            e.update_range_x = range(e.amplitude_x, 10);
            e.update_range_y = range(e.amplitude_y, 10);
            state = kStateCircular;
            break;
        case 12:
            e.draw_group = static_cast<std::uint8_t>(e.draw_group+static_cast<std::uint8_t>(e.tile_origin_y >> 16));
            e.timer = 0;
            [[fallthrough]];
        case 4:
            swing_setup(e, s, eng);
            if (e.type==4) {
                state = kStateSwing;
            } else if (e.ground_vel<0) {
                e.draw_x = add(e.draw_x, add(s.offset_x, 0x200000));
                e.draw_y = add(e.draw_y, s.offset_y);
                state = kStateSwingReact;
            } else {
                e.draw_x = add(e.draw_x, sub(static_cast<std::int32_t>(0xffe00000u), s.offset_x));
                e.draw_y = sub(e.draw_y, s.offset_y);
                state = kStateSwingReact;
            }
            break;
        case 14:
            swing_setup(e, s, eng);
            state = kStateType14;
            break;
        case 5:
        case 11:
            e.update_range_x = 0x800000;
            e.update_range_y = 0x800000;
            e.active = 4;
            state = e.type==5 ? kStateType5 : kStateType11;
            break;
        case 6:
            e.update_range_x = 0x800000;
            e.update_range_y = 0x800000;
            if (c.in_editor==0) {
                e.speed = shl(e.speed, 11);
                e.x = add(e.x, 0x8000);
            }
            state = kStateType6;
            break;
        case 13:
            if (e.direction==0) {
                e.draw_x = sub(e.center_x, shl(e.amplitude_x, 9));
                e.draw_y = sub(e.center_y, shl(e.amplitude_y, 9));
            } else {
                e.draw_x = add(e.center_x, shl(e.amplitude_x, 9));
                e.draw_y = add(shl(e.amplitude_y, 9), e.center_y);
            }
            [[fallthrough]];
        case 7:
            e.update_range_x = range(e.amplitude_x, 9);
            e.update_range_y = range(e.amplitude_y, 9);
            if (e.speed<0) e.direction = 1;
            if (e.type==7) {
                if (e.chain_dir!=0) e.field_38 = 0x3e7;
                state = kStateType7Chain;
            } else {
                state = kStateType7;
            }
            break;
        case 8:
        case 9:
        case 10:
            e.amplitude_x = shl(e.amplitude_x, 10);
            e.update_range_x = add(abs32(e.amplitude_x), 0x800000);
            e.update_range_y = add(abs32(e.amplitude_x), 0x800000);
            if (e.type==10) {
                if (e.speed<0) {
                    e.direction = 1;
                    e.speed = neg(e.speed);
                }
                state = kStateType10;
            } else {
                if (e.speed<0) e.direction = 1;
                state = e.type==8 ? kStateType8 : kStateType9;
            }
            break;
        case 15: state = kStateType15; fixed_range = true; break;
        case 16:
            e.update_range_x = 0x800000;
            e.update_range_y = range(e.amplitude_y, 10);
            if (e.speed==0) e.speed = 1;
            e.amplitude_y = shl(e.amplitude_y, 10);
            e.vel_y = shl(e.speed, 16);
            state = kStateType16;
            break;
        case 17: state = kStateType17; fixed_range = true; break;
        case 18:
            e.update_range_x = range(e.amplitude_x, 9);
            e.update_range_y = range(e.amplitude_y, 9);
            e.active = 5;
            state = kStateType18;
            break;
        case 19: state = kStateType19; fixed_range = true; break;
        case 20:
            e.update_range_x = 0x2000000;
            e.update_range_y = 0x2000000;
            e.timer = 8;
            state = kStateType20;
            break;
        case 21:
        case 22:
            e.update_range_x = 0x800000;
            e.update_range_y = range(e.amplitude_y, 9);
            e.active = 5;
            state = kStateType21;
            break;
        case 23:   // the rest of it: three more in the next places (icz_swing.hpp)
            swing_setup(e, s, eng);
            state = e.has_tension!=0 ? kStateType23First : kStateType23Rests;
            eng.swing_parts(e, frame);
            break;
        case 24: state = kStateType24; fixed_range = true; break;
        case 25: state = 0; break;
        default:   // 0 and the types out of range
            fixed_range = true;
            break;
    }
    if (fixed_range) {
        e.update_range_x = 0x800000;
        e.update_range_y = 0x800000;
    }
    state_set(e.state, state, 0);

    std::uint32_t f = frame;
    std::uint16_t anim = 0;
    while (e.anim_count!=0 && f>=e.anim_count) {
        f -= e.anim_count;
        ++anim;
        eng.set_animation(e, s.frames, anim, true, 0);
    }
    e.frame_id = static_cast<std::uint8_t>(f);
    e.anim_frame = static_cast<std::uint8_t>(f);
    if (c.in_editor==1) return;

    if (e.collision!=4) {
        Hitbox h;
        if (s.frames!=0xffff && eng.get_hitbox(e, e.collision!=0 ? 1 : 0, h)) {
            e.hitbox = h;
        } else {
            e.hitbox = Hitbox{-32, -16, 32, -8};
        }
    }
    std::uint64_t collide = e.collision<22 ? kCollisions[e.collision] : kCollisionSolid;
    if (e.collision==0) e.hitbox.bottom = static_cast<std::int16_t>(e.hitbox.top+8);
    if (e.collision==18||e.collision==19) e.anim_loop = static_cast<std::uint8_t>(e.anim_frame);
    state_set(e.collide, collide, 0);

    for (std::int32_t i = 0; i<e.child_count; ++i) {
        const std::uint16_t slot = static_cast<std::uint16_t>(eng.slot_of(e)+i+1);
        ChildEntity& ch = eng.child(slot);
        ch.tile_collisions = 0;
        std::int32_t d;
        if (c.has_tall&&ch.class_id==c.tall_class) {
            d = sub(sub(e.y, shl(ch.field_8c, 16)), ch.y);
            if (d<0) d = add(sub(shl(ch.field_8c, 16), e.y), ch.y);
        } else {
            d = sub(e.y, ch.y);
            if (d<0) d = sub(ch.y, e.y);
        }
        d = add(d, 0x800000);
        if (e.update_range_y<d) e.update_range_y = d;
        eng.child_done(ch);
    }
    s.field_48 = 0;
    if (eng.screen_wrap()) e.active = 2;
}

template <class Engine>
inline void state_fixed(PlatformEntity& e, Engine& eng) {
    e.draw_x = e.center_x;
    e.draw_y = e.center_y;
    e.draw_y = detail::add(e.draw_y, detail::shl(eng.sin256(e.stood_angle), 10));
    e.vel_x = 0;
    e.vel_y = 0;
}

// a PlatformControl moves it.
inline void state_controlled(PlatformEntity& e) { e.vel_x = e.vel_y = 0; }

template <class Engine>
inline void state_circular(PlatformEntity& e, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const std::int32_t old_x = e.draw_x, old_y = e.draw_y;
    const std::int32_t angle = add(mul(c.zone_timer, e.speed), shl(e.angle, 2));
    e.draw_x = add(mul(eng.cos1024(angle), e.amplitude_x), e.center_x);
    e.draw_y = add(mul(eng.sin1024(angle), e.amplitude_y), e.center_y);
    e.vel_x = sub(e.draw_x, old_x);
    e.vel_y = sub(e.draw_y, old_y);
}

template <class Engine>
inline void state_linear(PlatformEntity& e, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const std::int32_t old_x = e.draw_x, old_y = e.draw_y;
    e.draw_x = add(mul(eng.sin1024(add(mul(c.zone_timer, e.speed), e.rotation)), e.amplitude_x), e.center_x);
    e.draw_y = add(mul(eng.sin1024(add(mul(c.zone_timer, e.speed), e.rotation)), e.amplitude_y), e.center_y);
    e.draw_y = add(e.draw_y, shl(eng.sin256(e.stood_angle), 10));
    e.vel_x = sub(e.draw_x, old_x);
    e.vel_y = sub(e.draw_y, old_y);
}

inline void state_across(PlatformEntity& e) {
    using namespace detail;
    const std::int32_t old_x = e.draw_x, old_y = e.draw_y;
    std::int32_t way = mul(shl(e.speed, 7), e.angle);
    e.angle = add(e.angle, 1);
    if (e.has_tension==1) {
        if (way>=0x10000) {
            e.timer = 120;
            state_set(e.state, kStateType18End, 0);
            way = 0x10000;
        } else if (way<0) {
            way = 0;
        }
    }
    const bool there = (way >> 16 & 1)==e.direction;
    const auto along = [&](std::int32_t amplitude) {
        const std::int32_t d = sub(mul(way & 0xffff, amplitude) >> 6, shl(amplitude, 9));
        return there ? d : neg(d);
    };
    e.draw_x = add(e.center_x, along(e.amplitude_x));
    e.draw_y = add(e.center_y, along(e.amplitude_y));
    e.vel_x = sub(e.draw_x, old_x);
    e.vel_y = sub(e.draw_y, old_y);
}

/** Whether a leader is where a type 10 platform comes out for them. */
template <class Engine>
inline bool leader_before(const PlatformEntity& e, Engine& eng) {
    using namespace detail;
    bool near = false;
    eng.for_each_player([&](auto& p) {
        const PlatformPlayer& q = eng.fields(p);
        if (q.sidekick==1) return;
        const int angle = (e.angle-0x80) & 0xff;
        const std::int32_t dx = sub(q.x, e.center_x), dy = sub(q.y, e.center_y);
        const std::int32_t y = add(sub(mul(dy >> 8, eng.cos256(angle)), mul(dx >> 8, eng.sin256(angle))), e.center_y);
        if (abs32(dx)>0x4000000||abs32(dy)>0x4000000) return;
        if (y<e.center_y&&sub(e.center_y, y)<0x1000000) near = true;
    });
    return near;
}

template <class Engine>
inline void state_come_out(PlatformEntity& e, const PlatformStatic& s, Engine& eng) {
    using namespace detail;
    const std::int32_t old_x = e.draw_x, old_y = e.draw_y;
    bool arrived = false;
    if (leader_before(e, eng)||e.timer!=0) {
        if (e.amplitude_y<e.amplitude_x) {
            e.amplitude_y = add(e.amplitude_y, shl(e.speed, 16));
            if (e.amplitude_y>=e.amplitude_x) {
                e.amplitude_y = e.amplitude_x;
                arrived = true;
            }
        }
    } else if (e.amplitude_y>0) {
        e.amplitude_y = sub(e.amplitude_y, shl(e.speed, 16));
        if (e.amplitude_y<=0) {
            e.amplitude_y = 0;
            arrived = true;
        }
    }
    if (arrived&&e.on_screen!=0) eng.play_sfx(s.sfx_arrive);
    const std::int32_t way = (e.direction==0 ? e.amplitude_y : neg(e.amplitude_y)) >> 8;
    e.draw_x = add(mul(way, eng.cos256(e.angle)), e.center_x);
    e.draw_y = add(mul(way, eng.sin256(e.angle)), e.center_y);
    e.vel_x = sub(e.draw_x, old_x);
    e.vel_y = sub(e.draw_y, old_y);
}

inline void state_wait_stood(PlatformEntity& e) {
    if (e.stood==1) state_set(e.state, kStateRise, 0);
}

template <class Engine>
inline void state_rise(PlatformEntity& e, Engine& eng) {
    using namespace detail;
    e.draw_y = add(e.draw_y, e.vel_y);
    e.vel_y = sub(e.vel_y, 0x800);
    const std::int32_t x = e.x, y = e.y;
    e.x = e.draw_x;
    e.y = e.draw_y;
    const Hitbox* h = eng.animation_hitbox(e, 0);
    if (eng.ceiling(e, sub(shl(h->top, 16), 0x10000))) state_set(e.state, 0, 0);
    e.draw_x = e.x;
    e.draw_y = e.y;
    e.x = x;
    e.y = y;
}

template <class Engine, class Player>
inline void handle_stood(PlatformEntity& e, Player& p, std::uint32_t slot, std::uint8_t old, PlatformStatic& s,
                         Engine& eng) {
    PlatformPlayer& q = eng.fields(p);
    e.stood = 1;
    if (q.on_ground==0) return;
    if (!(old >> (slot & 31) & 1) && q.sidekick==0 && e.state.callback==kStateFall && e.timer==0)
        e.timer = q.character==0x10 && q.state==kHammerDrop ? 1 : 30;
    e.stood_players = static_cast<std::uint8_t>(e.stood_players | (1u << (slot & 31)));
    if (s.stood_x[slot]!=0) {
        q.x = s.stood_x[slot];
        q.y = s.stood_y[slot];
    } else {
        s.stood_x[slot] = q.x;
        s.stood_y[slot] = q.y;
    }
    eng.move_player(p, detail::whole(e.offset_x), detail::whole(e.offset_y));
}

template <class Engine>
inline void collision_platform(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    const std::uint8_t old = e.stood_players;
    e.stood_players = 0;
    const Hitbox* h = eng.animation_hitbox(e, 0);
    eng.for_each_player([&](auto& p) {
        PlatformPlayer& q = eng.fields(p);
        if (q.field_e8>=5) return;
        const std::uint32_t slot = eng.player_slot(p);
        const std::int32_t vy = q.vel_y;
        if (c.floor_mode==0 ? e.offset_y<0 : e.offset_y>0) q.vel_y = detail::sub(vy, e.offset_y);
        if (eng.check_platform(p, e, h)==1)
            handle_stood(e, p, slot, old, s, eng);
        else
            eng.fields(p).vel_y = vy;
    });
}

namespace detail {
/** The sides of a box a player touched (check_box). */
enum Side { kTop = 1, kLeft = 2, kRight = 3, kBottom = 4 };

template <class Player>
inline void grip(PlatformEntity& e, Player& q, std::uint32_t slot, bool left) {
    if (q.on_ground==0 || (left ? q.right : q.left)==0) return;
    std::uint8_t& mask = left ? e.push_l : e.push_r;
    mask = static_cast<std::uint8_t>(mask | (1u << (slot & 31)));
}

template <class Player>
inline void shove(const PlatformEntity& e, Player& q, bool left) {
    q.ground_vel = e.vel_x;
    q.vel_x = left ? sub(e.vel_x, q.push_speed) : add(e.vel_x, q.push_speed);
}

template <class Engine, class Player>
inline void solid_top(PlatformEntity& e, Player& p, std::uint32_t slot, std::uint8_t old, PlatformStatic& s,
                      const PlatformContext& c, Engine& eng) {
    if (c.floor_mode==0) handle_stood(e, p, slot, old, s, eng);
    if (e.vel_y<=0) eng.fields(p).pushed_y |= 1;
}

template <class Engine, class Player>
inline void solid_bottom(PlatformEntity& e, Player& p, std::uint32_t slot, std::uint8_t old, PlatformStatic& s,
                         const PlatformContext& c, Engine& eng) {
    if (c.floor_mode==2) handle_stood(e, p, slot, old, s, eng);
    if (e.vel_y>=0) eng.fields(p).pushed_y |= 2;
}

/** A plain solid side: it notes who pushes, and shoves whoever walks into its move. */
template <class Player>
inline void solid_side(PlatformEntity& e, Player& q, std::uint32_t slot, bool left) {
    grip(e, q, slot, left);
    if (left ? e.vel_x>0 : e.vel_x<0) return;
    if ((left ? q.left : q.right)!=0) shove(e, q, left);
    q.pushed_x |= left ? 1 : 2;
}
}  // namespace detail

// solid from every side.
template <class Engine>
inline void collision_solid(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const Hitbox* box = eng.animation_hitbox(e, 1);
    const Hitbox* top = eng.animation_hitbox(e, 0);
    const std::uint8_t old = e.stood_players;
    if (!eng.screen_wrap()||c.wrap_81==0) e.stood_players = e.push_l = e.push_r = 0;
    eng.for_each_player([&](auto& p) {
        PlatformPlayer& q = eng.fields(p);
        const std::uint32_t slot = eng.player_slot(p);
        if (!eng.same_section(p, e)) return;
        eng.check_platform(p, e, top);
        switch (eng.check_box(p, e, box)) {
            case kTop:
                solid_top(e, p, slot, old, s, c, eng);
                e.stood_players = static_cast<std::uint8_t>(e.stood_players | (1u << (slot & 31)));
                break;
            case kLeft: solid_side(e, q, slot, true); break;
            case kRight: solid_side(e, q, slot, false); break;
            case kBottom: solid_bottom(e, p, slot, old, s, c, eng); break;
            default: break;
        }
    });
    eng.draw_hook(kCollisionSolid);
}

/** a player on a turning column. */
template <class Engine, class Player>
inline void turn_player(PlatformEntity& e, Player& p, std::uint32_t slot, std::uint8_t old, PlatformStatic& s,
                        const PlatformContext& c, Engine& eng) {
    using namespace detail;
    PlatformPlayer& q = eng.fields(p);
    if (!(old >> (slot & 31) & 1)) {
        eng.set_player_state(p, kSlotState, kPlayerTurn);
        eng.set_player_state(p, kSlotNextAir, 0);
        eng.set_player_state(p, kSlotNextGround, 0);
        eng.set_player_state(p, kSlotGravity, kGravityNone);
        q.vel_x = q.vel_y = q.ground_vel = 0;
        if (e.class_id==s.class_id) {
            const std::int32_t foot = eng.player_foot(p);
            eng.set_player_animation(p, kAnimTurn, (q.direction & 1)!=0 ? 6 : 0);
            q.y = add(q.y, shl(foot-eng.player_foot(p), 16));
        }
        q.direction = 0;
        q.anim_speed = 0x40;
    }
    if (c.floor_mode==0) handle_stood(e, p, slot, old, s, eng);
    if (whole(q.x)!=whole(e.x)) q.x = add(q.x, q.x<e.x ? 0x10000 : -0x10000);
    if (q.jump_press!=0) eng.jump(p);
}

// solid, and who stands on it turns with it.
template <class Engine>
inline void collision_turn(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const Hitbox* box = eng.animation_hitbox(e, 1);
    const Hitbox* top = eng.animation_hitbox(e, 0);
    const std::uint8_t old = e.stood_players;
    e.stood_players = e.push_l = e.push_r = 0;
    eng.for_each_player([&](auto& p) {
        PlatformPlayer& q = eng.fields(p);
        const std::uint32_t slot = eng.player_slot(p);
        eng.check_platform(p, e, top);
        const int side = eng.check_box(p, e, box);
        const bool drops = q.character==0x10&&q.state==kHammerDrop;
        switch (side) {
            case 0:
                if (!(old >> (slot & 31) & 1)||q.state!=kPlayerTurn) break;
                eng.set_player_state(p, kSlotState, kPlayerAir);
                eng.set_player_animation(p, kAnimFall, 0);
                break;
            case kTop:
                if (drops) break;
                if (c.floor_mode==0) turn_player(e, p, slot, old, s, c, eng);
                if (e.vel_y<=0) eng.fields(p).pushed_y |= 1;
                break;
            case kLeft: solid_side(e, q, slot, true); break;
            case kRight: solid_side(e, q, slot, false); break;
            case kBottom:
                if (drops) break;
                if (c.floor_mode==2) turn_player(e, p, slot, old, s, c, eng);
                if (e.vel_y>=0) eng.fields(p).pushed_y |= 2;
                break;
            default: break;
        }
    });
}

// solid, and its bottom hurts.
template <class Engine>
inline void collision_hurt_bottom(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const Hitbox* box = eng.animation_hitbox(e, 1);
    const Hitbox* top = eng.animation_hitbox(e, 0);
    const std::uint8_t old = e.stood_players;
    e.stood_players = e.push_l = e.push_r = 0;
    eng.for_each_player([&](auto& p) {
        PlatformPlayer& q = eng.fields(p);
        const std::uint32_t slot = eng.player_slot(p);
        eng.check_platform(p, e, top);
        switch (eng.check_box(p, e, box)) {
            case kTop: solid_top(e, p, slot, old, s, c, eng); break;
            case kLeft: solid_side(e, q, slot, true); break;
            case kRight: solid_side(e, q, slot, false); break;
            case kBottom:
                // Launch Base act 1's (types 21 and 22) do not, nor do they press.
                if ((e.type==21||e.type==22)&&e.state.callback==kStateType21&&eng.launch_base_1()) break;
                solid_bottom(e, p, slot, old, s, c, eng);
                eng.hit(p, e);
                break;
            default: break;
        }
    });
}

// solid, and its sides hurt.
template <class Engine>
inline void collision_hurt_sides(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    const Hitbox* box = eng.animation_hitbox(e, 1);
    const std::uint8_t old = e.stood_players;
    e.stood_players = e.push_l = e.push_r = 0;
    eng.for_each_player([&](auto& p) {
        PlatformPlayer& q = eng.fields(p);
        const std::uint32_t slot = eng.player_slot(p);
        const int side = eng.check_box(p, e, box);
        if (side==kTop) {
            solid_top(e, p, slot, old, s, c, eng);
        } else if (side==kBottom) {
            solid_bottom(e, p, slot, old, s, c, eng);
        } else if (side==kLeft||side==kRight) {
            const bool left = side==kLeft;
            if (eng.hit(p, e)&&e.type==0) q.vel_x = add(q.vel_x, e.vel_x);
            // Thrown off it already?
            if (q.field_1cc==0||(left ? q.vel_x>=e.vel_x : q.vel_x<=e.vel_x)) {
                grip(e, q, slot, left);
                if (left ? e.vel_x<0&&q.vel_x>=e.vel_x&&q.left!=0 : e.vel_x>0&&q.vel_x<=e.vel_x&&q.right!=0)
                    shove(e, q, left);
            }
            if (left ? e.vel_x<=0 : e.vel_x>=0) q.pushed_x |= left ? 1 : 2;
        }
    });
}

template <class Engine>
inline void update(PlatformEntity& e, PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    if (c.zone_88c==1) {
        e.push_l = 0;
        e.push_r = 0;
    }
    e.x = whole(e.draw_x);
    e.y = whole(e.draw_y);
    if (e.has_tension==1) {
        if (e.stood==1) {
            if (e.stood_angle<0x40) e.stood_angle += 4;
        } else if (e.stood_angle>0) {
            e.stood_angle -= 4;
        }
    }
    e.offset_x = neg(e.x);
    e.offset_y = neg(e.y);
    state_run(e.state, e, eng);
    if (e.class_id==0) return;
    e.stood = 0;
    e.offset_x = add(e.offset_x, whole(e.draw_x));
    e.offset_y = add(e.offset_y, whole(e.draw_y));
    if (e.state.callback!=kStateFalling2&&e.state.callback!=kStateHold&&e.collide.callback!=0)
        state_run(e.collide, e, eng);
    e.x = e.center_x;
    e.y = e.center_y;
    std::uint16_t slot = c.entity_slot;
    for (std::int32_t i = 0; i<e.child_count; ++i) {
        ++slot;
        ChildEntity& ch = eng.child(slot);
        if (ch.class_id==c.item_box_class) {
            if (ch.scale_y==0) {
                eng.hold_item_box(ch, e);
                ch.scale_x = sub(ch.x, e.center_x);
                ch.scale_y = sub(ch.y, e.center_y);
                ch.x = add(ch.scale_x, e.draw_x);
                ch.y = add(e.draw_y, ch.scale_y);
                ch.update_range_x = e.update_range_x;
                ch.update_range_y = e.update_range_y;
            }
        } else {
            ch.x = add(ch.x, e.offset_x);
            ch.y = add(ch.y, e.offset_y);
            if (ch.class_id==c.spikes_class) {
                ch.field_78 = e.offset_x;
                ch.field_7c = e.offset_y;
            } else if (ch.class_id==s.class_id) {
                ch.center_x = add(ch.center_x, e.offset_x);
                ch.center_y = add(ch.center_y, e.offset_y);
            }
        }
        eng.child_done(ch);
    }
    const std::uint16_t duration = e.anim_duration;
    if (duration==0) return;
    if (e.collide.callback==kCollisionAnimated) {
        bool forward;
        if (e.state.callback==kStateType20) {
            forward = e.vel_x>0;
        } else {
            forward = e.amplitude_x>0;
            if (c.scene_4c34a8==2) forward = e.amplitude_x<=0;
        }
        if ((e.amplitude_y >> 16)==0) return;
        if (!forward) {
            const std::int32_t step = mul(c.zone_timer % static_cast<std::int32_t>(duration),
                                          static_cast<std::uint16_t>(e.anim_speed));
            if (step==0) {
                e.anim_frame = sub(e.anim_frame, 1);
                if (e.anim_frame<0) e.anim_frame = static_cast<std::int32_t>(e.anim_count)-1;
            }
            return;
        }
    }
    eng.process_animation(e);
}

template <class Engine>
inline void draw(PlatformEntity& e, const PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    using namespace detail;
    std::int32_t ang = e.angle;
    bool chain;
    if (e.state.callback==kStateCircular&&e.has_tension==1) {
        ang = add(mul(c.zone_timer, e.speed), shl(e.angle, 2));
        chain = true;
    } else if (e.type==0x17&&e.state.callback!=kStateType23) {
        chain = true;
    } else {
        chain = e.state.callback==kStateSwing||e.state.callback==kStateType14||e.type==12;
    }
    if (chain) {
        const std::uint8_t fx = e.draw_fx;
        e.draw_fx = static_cast<std::uint8_t>(fx | 3);
        std::int32_t n = (e.amplitude_y >> 10)-1;
        std::int32_t dist = static_cast<std::int32_t>(s.chain_start) << 4;
        e.direction = 0;
        e.anim_frame = e.frame_id+1;
        while (n>0) {
            const std::int32_t px = add(mul(eng.cos1024(ang), dist), e.center_x);
            const std::int32_t py = add(mul(eng.sin1024(ang), dist), e.center_y);
            eng.draw_sprite(e, px, py);
            dist = add(dist, 0x400);
            e.rotation = ang >> 1;
            --n;
            if (e.chain_dir==0) e.direction ^= 1;
        }
        e.draw_fx = fx;
        e.anim_frame = e.frame_id+2;
        eng.draw_sprite(e, e.center_x, e.center_y);
        e.anim_frame = e.frame_id;
    }
    if (s.frames==0xffff)
        eng.draw_rect(sub(e.draw_x, 0x200000), sub(e.draw_y, 0x100000), 0x400000, 0x200000, 0x8080a0, 0xff, 0, 0);
    else
        eng.draw_sprite(e, e.draw_x, e.draw_y);
    eng.draw_hook(kDraw);
}

template <class Engine>
inline void static_update(PlatformStatic& s, const PlatformContext& c, Engine& eng) {
    if (c.scene_state==3) {
        if (s.sfx_pulley!=0&&eng.sfx_playing(s.sfx_pulley)) eng.stop_sfx(s.sfx_pulley);
        return;
    }
    for (int i = 0; i<4; ++i) {
        s.stood_x[i] = 0;
        s.stood_y[i] = 0;
    }
}

}  // namespace s3k_platform
