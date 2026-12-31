// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_input.hpp"

namespace s3k_player_input {

constexpr std::uint64_t STATE_LEADER_CARRIED = 0x1e69b0;   // the leader hangs from the sidekick
constexpr std::uint64_t STATE_FLY = 0x1e80b0, STATE_FLY_CARRY = 0x1e8540;
constexpr std::uint64_t STATE_INPUT_P2 = 0x1e43f0;
constexpr std::uint16_t ANIM_PUSH = 0x15, ANIM_JUMP = 0x14;

struct SidekickPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t ground_vel = 0;
    std::uint16_t class_id = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t collision_mode = 0;
    std::uint64_t field_78 = 0;
    std::uint64_t state = 0;
    std::uint16_t animation = 0;
    std::int32_t field_1ac = 0;
    std::int32_t field_1b0 = 0;
    std::int32_t field_1e0 = 0;
    StateSlot input;
    std::uint8_t controller = 0;
    std::int32_t control_lock = 0;
    std::int32_t up = 0, down = 0, left = 0, right = 0;
    std::int32_t jump_press = 0, jump_hold = 0;
    std::int32_t apply_jump_cap = 0;
    std::uint8_t field_2fc = 0;
};

struct SidekickStatic {
    std::uint16_t history[6] = {};
    std::int32_t read = 0;
    std::int32_t write = 0;
    std::int32_t pos[16][2] = {};
    std::int32_t target_x = 0, target_y = 0;
    std::int32_t jump_timer = 0;
    std::int32_t no_join = 0;
};

inline bool p2_pressed(const SidekickPlayer& p, const InputContext& c, const SidekickStatic& st) {
    if (c.game_mode==1||p.controller>4||st.no_join!=0) return false;
    const std::int32_t* b = c.buttons[p.controller];
    const std::int32_t* s = c.sticks[p.controller];
    return (b[UP]|b[DOWN]|b[LEFT]|b[RIGHT]|b[A_DOWN]|b[B_DOWN]|b[C_DOWN]|b[X_DOWN]|s[UP]|s[DOWN]|s[LEFT]|s[RIGHT])!=0;
}

namespace detail {
inline void check_join(SidekickPlayer& p, const InputContext& c, const SidekickStatic& st) {
    if (p2_pressed(p, c, st)) state_set(p.input, STATE_INPUT_P2);
}
}  // namespace detail

template <class Engine>
inline void update_delayed_inputs(SidekickPlayer& p, SidekickStatic& st, const InputContext& c, Engine& engine) {
    SidekickPlayer& l = engine.leader();
    const std::int32_t in[6] = {l.up, l.down, l.left, l.right, l.jump_press, l.jump_hold};
    for (int i = 0; i<6; ++i)
        st.history[i] = static_cast<std::uint16_t>((st.history[i]<<1)|static_cast<std::uint16_t>(in[i]));
    if (l.state==STATE_LEADER_CARRIED)
        for (int i = 1; i<6; ++i) st.history[i] = static_cast<std::uint16_t>(st.history[i]<<15);
    if (p.input.callback!=STATE_AI_CATCH_UP) {
        p.up = st.history[0]>>15;
        p.down = st.history[1]>>15;
        p.left = st.history[2]>>15;
        p.right = st.history[3]>>15;
        p.jump_press = st.history[4]>>15;
        p.jump_hold = st.history[5]>>15;
    }
    if (can_act(l, c)) {
        st.pos[st.write][0] = l.x;
        st.pos[st.write][1] = l.y;
        st.write = (st.write+1)&0xf;
        st.read = (st.read+1)&0xf;
        if (l.on_ground==0&&l.field_1e0==1) {
            st.target_x = l.x;
            st.target_y = l.y;
        } else {
            st.target_x = st.pos[st.read][0];
            st.target_y = st.pos[st.read][1];
        }
    } else {
        const std::int32_t i = st.write-1<0 ? st.write-1+16 : st.write-1;
        st.target_x = st.pos[i][0];
        st.target_y = st.pos[i][1];
    }
}

template <class Engine>
inline void input_ai(SidekickPlayer& p, SidekickStatic& st, const InputContext& c, Engine& engine) {
    SidekickPlayer& l = engine.leader();
    update_delayed_inputs(p, st, c, engine);
    if ((p.state==STATE_FLY||p.state==STATE_FLY_CARRY)&&l.state==STATE_LEADER_CARRIED) {
        p.up = l.up;
        p.down = l.down;
        p.left = l.left;
        p.right = l.right;
        p.jump_hold = l.jump_hold;
        p.jump_press = l.jump_press;
    } else if (l.class_id==c.player_class) {
        // On flat ground for the floor mode: no running past the leader by more than 8 px.
        const std::uint8_t floor_rot = static_cast<std::uint8_t>(((0u-c.floor_mode)&3u)<<6);
        if (static_cast<std::uint8_t>((p.angle+0x10)&0xe0)==static_cast<std::uint8_t>(p.angle-floor_rot)) {
            if (p.left==1&&p.x<static_cast<std::int32_t>(static_cast<std::uint32_t>(l.x)-0x80000u)&&p.vx<=0) p.left = 0;
            if (p.right==1&&p.x>static_cast<std::int32_t>(static_cast<std::uint32_t>(l.x)+0x80000u)&&p.vx>=0)
                p.right = 0;
        }
        if (l.state!=STATE_LEADER_CARRIED) {
            std::uint32_t tx = static_cast<std::uint32_t>(st.target_x);
            if ((l.field_1e0|l.on_ground)==1&&static_cast<std::uint32_t>(l.ground_vel)+0x1ffffu<=0x3fffeu) {
                // a slow leader on the ground: aim 32 px behind it
                const bool behind_left = (l.direction&1)==0;
                if (c.floor_mode==0) tx += behind_left ? 0u-0x200000u : 0x200000u;
                else if (c.floor_mode==2) tx += behind_left ? 0x200000u : 0u-0x200000u;
            }
            const std::int32_t d = static_cast<std::int32_t>(tx-static_cast<std::uint32_t>(p.x));
            if (d!=0) {
                bool nudge = false;
                std::int32_t dx = 0;
                if (d<0) {
                    if (d<=-0x300000) {
                        p.left = 1;
                        p.right = 0;
                    }
                    nudge = p.ground_vel!=0&&(p.direction&1);
                } else {
                    if (d>=0x300000) {
                        p.left = 0;
                        p.right = 1;
                    }
                    nudge = p.ground_vel!=0&&!(p.direction&1);
                }
                if (nudge) {
                    const std::int32_t vx = p.vx, vy = p.vy, on_ground = p.on_ground;
                    const std::uint64_t f78 = p.field_78;
                    const std::int32_t s1 = engine.sin256(p.angle);
                    const std::int32_t s2 = engine.sin256(p.angle);
                    dx = d<0 ? s2*-0xc0 : s2*0xc0;
                    engine.move(p, dx, s1*0xc0, on_ground!=0);
                    p.on_ground = on_ground;
                    p.field_78 = f78;
                    p.vy = vy;
                    p.vx = vx;
                }
            }
            bool jump = false;
            if (p.animation==ANIM_PUSH) {
                ++st.jump_timer;
                if (l.direction==p.direction&&l.animation==ANIM_PUSH) st.jump_timer = 0;
                jump = st.jump_timer>=30;
                if (!jump) p.jump_hold = 1;
            } else if (static_cast<std::int32_t>(static_cast<std::uint32_t>(p.y)-static_cast<std::uint32_t>(st.target_y))>
                       0x200000) {   // the target is more than 32 px above
                jump = ++st.jump_timer>=0x40;
                if (!jump) p.jump_hold = 1;
            } else {
                st.jump_timer = 0;
            }
            if (jump) {
                if (p.on_ground==1) {
                    if (p.jump_hold==0) p.jump_press = 1;
                    p.jump_hold = 1;
                }
                p.apply_jump_cap = 0;
                st.jump_timer = 0;
            }
            if (p.control_lock>0&&static_cast<std::uint32_t>(p.ground_vel)+0x7fffu<=0xfffeu&&p.collision_mode==0)
                state_set(p.input, STATE_AI_3F30);
        }
    }
    detail::check_join(p, c, st);
}

template <class Engine>
inline void input_ai_spindash1(SidekickPlayer& p, SidekickStatic& st, const InputContext& c, Engine&) {
    p.up = p.down = p.left = p.right = 0;
    p.jump_press = p.jump_hold = 0;
    if (p.collision_mode&0xfd) {   // not on the floor or the roof
        state_set(p.input, STATE_AI);
        return;
    }
    const std::int32_t gv = p.ground_vel<0 ? static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.ground_vel)) : p.ground_vel;
    if (p.control_lock==0&&p.on_ground==1&&gv<0x4000) {
        p.ground_vel = 0;
        state_set(p.input, STATE_AI_4030);
        st.jump_timer = 1;
        if (p.animation!=ANIM_JUMP) {
            p.down = 1;
            p.direction = p.x>=st.target_x ? (p.direction|1) : (p.direction&0xfe);
        }
    }
    detail::check_join(p, c, st);
}

template <class Engine>
inline void input_ai_spindash2(SidekickPlayer& p, SidekickStatic& st, const InputContext& c, Engine&) {
    if (p.collision_mode!=0) {
        state_set(p.input, STATE_AI);
        return;
    }
    if (st.jump_timer<0x40) {
        p.down = 1;
        p.jump_press = (st.jump_timer&0xf)==0;   // rev every 16 frames
        ++st.jump_timer;
    } else {
        st.jump_timer = 0;
        p.down = 0;
        p.jump_press = 0;
        state_set(p.input, STATE_AI);
    }
    detail::check_join(p, c, st);
}

template <class Engine>
inline void input_ai_catch_up(SidekickPlayer& p, SidekickStatic& st, const InputContext& c, Engine& engine) {
    update_delayed_inputs(p, st, c, engine);
    SidekickPlayer& l = engine.leader();
    std::int32_t dist = static_cast<std::int16_t>((static_cast<std::uint32_t>(l.x)-static_cast<std::uint32_t>(p.x))>>16);
    if (dist<0) dist = -dist;
    if (dist>=0x30) {
        p.field_1ac = p.field_1b0 = 0;
        state_set(p.input, STATE_AI);
        return;
    }
    if (l.up||l.down||l.left||l.right||l.jump_press||l.jump_hold) {
        if (p.field_1ac<=0) {
            std::int32_t t = static_cast<std::int32_t>(0u-static_cast<std::uint32_t>(p.field_1ac));
            if (t<=0) t = 15;
            p.field_1ac = t;
        }
    }
    bool resume = false;
    if (p.field_1ac>0) {
        resume = --p.field_1ac==0;
    }
    if (resume||p.state==STATE_FLY_CARRY) state_set(p.input, STATE_AI);
    detail::check_join(p, c, st);
}

}  // namespace s3k_player_input
