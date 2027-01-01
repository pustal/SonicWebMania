// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
namespace s3k_player {

constexpr int kControlLockFrames = 30;   // slip lock set by ground movement
constexpr int kSkidTurnFrames = 0x18;    // turn timer set when braking hard

// Fields of the 960-byte Player entity used here (offsets of the x64 Windows build).
struct GroundPlayer {
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t rotation = 0;
    std::int32_t ground_speed = 0;
    std::int32_t on_ground = 1;
    std::uint8_t flags = 0;
    std::uint8_t collision_mode = 0;
    std::uint8_t draw_mode = 0;
    std::int32_t turn_timer = 0;
    std::int32_t swap_inputs = 0;
    std::int32_t top_speed = 0;
    std::int32_t acceleration = 0;
    std::int32_t friction = 0;
    std::int32_t deceleration = 0;
    std::int32_t control_lock = 0;
    std::int32_t input_left = 0;
    std::int32_t input_right = 0;
};

// Values the original reads from engine statics.
struct GroundContext {
    std::uint8_t floor_mode = 0;
    std::int32_t zone_skid_block = 0;
};

struct Trig {
    int (*sin256)(int) = nullptr;
    int (*cos256)(int) = nullptr;
};

inline std::int32_t wrap32(std::int64_t v) {return static_cast<std::int32_t>(static_cast<std::uint32_t>(v));}
inline std::int32_t slope_force(const Trig& t, std::uint8_t angle) {
    return (wrap32(static_cast<std::int64_t>(t.sin256(angle))*8192))>>8;   // sin<<13>>8
}

// leave the ground, keeping the speed along the current slope.
inline void leave_ground(GroundPlayer& p, const GroundContext& c, const Trig& t) {
    const std::int32_t gs = p.ground_speed;
    p.vx = wrap32(static_cast<std::int64_t>(t.cos256(p.angle))*gs)>>8;
    p.vy = wrap32(static_cast<std::int64_t>(t.sin256(p.angle))*gs)>>8;
    p.on_ground = 0;
    p.angle = static_cast<std::int32_t>(c.floor_mode)<<6;
    p.collision_mode = c.floor_mode;
}

// acceleration, braking, friction, slope force, slip lock and wall/ceiling release.
inline void ground_movement(GroundPlayer& p, const GroundContext& c, const Trig& t) {
    const std::uint8_t G = c.floor_mode;
    const std::uint8_t ang = static_cast<std::uint8_t>((G<<6)+static_cast<std::uint8_t>(p.angle));
    auto add = [&](std::int32_t a, std::int32_t b) {return wrap32(static_cast<std::int64_t>(a)+b);};
    auto check_wall = [&] {
        if (ang<0x40||ang>0xc0) return;
        if (static_cast<std::uint32_t>(add(p.ground_speed,0x1ffff))>0x3fffeu) return;
        leave_ground(p,c,t);
    };
    if (p.control_lock>0) {
        --p.control_lock;
        if (p.swap_inputs==1) return;
        p.ground_speed = add(p.ground_speed,slope_force(t,ang));
        check_wall();
        return;
    }
    std::int32_t L,R;   // left/right roles after the input swap
    if (p.swap_inputs==1||G==2) {L=p.input_right;R=p.input_left;}
    else {L=p.input_left;R=p.input_right;}
    if (L==1) {
        std::int32_t gs = p.ground_speed;
        if (gs>-p.top_speed) {
            if (gs>0) {
                if (p.collision_mode==G&&gs>0x40000&&c.zone_skid_block==0) {
                    p.flags &= 0xfe;p.turn_timer = kSkidTurnFrames;
                }
                gs = gs<p.deceleration ? -p.deceleration : gs-p.deceleration;
            } else gs = add(gs,-p.acceleration);
            p.ground_speed = gs;
        }
        if (gs<=0&&p.turn_timer<1) p.flags |= 1;
    }
    if (R==1) {
        std::int32_t gs = p.ground_speed;
        if (gs<p.top_speed) {
            if (gs<0) {
                if (p.collision_mode==G&&gs<-0x40000&&c.zone_skid_block==0) {
                    p.flags |= 1;p.turn_timer = kSkidTurnFrames;
                }
                gs = gs>-p.deceleration ? p.deceleration : gs+p.deceleration;
            } else gs = add(gs,p.acceleration);
            p.ground_speed = gs;
        }
        if (gs>=0&&p.turn_timer<1) p.flags &= 0xfe;
    }
    if ((L|R)==0) {
        std::int32_t gs = p.ground_speed;
        if (gs>0) {
            gs = add(gs,-p.friction);p.ground_speed = gs;
            if (gs<0) p.ground_speed = gs = 0;
        } else if (gs<0) {
            gs = add(gs,p.friction);p.ground_speed = gs;
            if (gs>0) p.ground_speed = gs = 0;
        }
        if (p.swap_inputs!=0) return;
        if (gs>0x2000||gs<-0x2000) {
            p.ground_speed = gs = add(gs,slope_force(t,ang));
        }
        const bool low = static_cast<std::uint32_t>(add(gs,0xffff))<=0x1fffeu;
        if (static_cast<std::uint8_t>(ang+0x3f)<=0x22) {
            if (low) p.control_lock = kControlLockFrames;
        } else if (ang>0x1c) {
            if (ang<0x40&&low) p.control_lock = kControlLockFrames;
            if (ang>=0x40) {check_wall();return;}
        }
        check_wall();
        return;
    }
    if (p.swap_inputs==1) return;
    const std::int32_t gs = add(p.ground_speed,slope_force(t,ang));
    p.ground_speed = gs;
    if (R==1) {
        if (L==0&&static_cast<std::uint8_t>(ang+0x3f)<=0x22&&gs>-0x20000&&gs<0x28000)
            p.control_lock = kControlLockFrames;
    } else if (L==1) {
        if (ang>0x1c) {
            if (ang>=0x40) {check_wall();return;}
            if (static_cast<std::uint32_t>(add(gs,0x27fff))<=0x47ffeu) p.control_lock = kControlLockFrames;
        }
    }
    check_wall();
}

// ease the drawn rotation toward the slope angle (wrap-aware, half or quarter steps).
inline void smooth_rotation(GroundPlayer& p, const GroundContext& c) {
    const std::int32_t a = p.angle;
    if (p.draw_mode==5) {p.rotation = wrap32(static_cast<std::int64_t>(a)*2);return;}
    if (static_cast<std::uint32_t>(a-5)<=0xf6u) {
        const std::int32_t gs = p.ground_speed<0 ? wrap32(-static_cast<std::int64_t>(p.ground_speed)) : p.ground_speed;
        const int shift = gs<=0x60000 ? 2 : 1;
        const std::int32_t rot = p.rotation;
        const std::int32_t target = static_cast<std::uint32_t>(a-0x11)>0xd6u ? 0 : a*2;
        const std::int32_t da = rot-target, db = target-rot;
        const std::int32_t ebx = db>=0 ? db : da;
        const std::int32_t r11 = db+0x200>=0 ? db+0x200 : da-0x200;
        const std::int32_t e2 = db-0x200>=0 ? db-0x200 : da+0x200;
        std::int32_t d;
        if (ebx<e2) d = (ebx>=r11 ? db+0x200 : db)>>shift;
        else d = (e2<r11 ? db-0x200 : db+0x200)>>shift;
        p.rotation = (rot+d)&0x1ff;
    } else if (static_cast<std::uint32_t>(a-0x11)<=0xd6u) {
        p.rotation = a*2;
    } else {
        p.rotation = static_cast<std::int32_t>(c.floor_mode)<<7;
    }
}

}  // namespace s3k_player
