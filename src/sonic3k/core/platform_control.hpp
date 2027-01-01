// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "raw_entity.hpp"
#include "soundboard.hpp"

namespace s3k_platform_control {

using namespace s3k_raw;

constexpr int kCtlNodes = 0x60, kCtlPlatforms = 0x64, kCtlSpeed = 0x68, kCtlStart = 0x6c, kCtlType = 0x70, kCtlRuns = 0x74, kCtlTag = 0x78,
              kCtlStarter = 0x80, kCtlEnd = 0x88, kCtlResets = 0x8c, kCtlHeld = 0x90, kNodeFlag = 0x60;
constexpr int kStarterTag = 0x68, kStarterOn = 0x74;
constexpr int kPlatDirection = 0x56, kPlatState = 0x60, kPlatNode = 0x8c, kPlatDrawn = 0xa8, kPlatFlag = 0xbc, kPlatChildren = 0xf0;
constexpr std::uint64_t kRests = 0x1aced0, kGoes = 0x1acc70, kWaits = 0x1acd00;
constexpr std::uint64_t kRumbleCheck = 0x1689f0, kRumbleUpdate = 0x168b10;

inline std::int32_t minus(std::int32_t a, std::int32_t b) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b)); }
inline std::int32_t size_of(std::int32_t v) { return v<0 ? minus(0, v) : v; }

/** the longer way at the full speed, the other in its proportion. */
inline void velocity(Ent e, Ent p, Ent node) {
    const std::int32_t speed = e.i32(kCtlSpeed);
    const std::int32_t dx = size_of(minus(node.i32(8), p.i32(kPlatDrawn))>>16), dy = size_of(minus(node.i32(0xc), p.i32(kPlatDrawn+4))>>16);
    const std::int32_t full = static_cast<std::int32_t>(static_cast<std::uint32_t>(speed)<<14);
    auto part = [&](std::int32_t less, std::int32_t more) {
        if (more==0) return 0;
        const std::int32_t a = static_cast<std::int32_t>(static_cast<std::uint32_t>(less)<<16)/more;
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(a>>2)*static_cast<std::uint32_t>(speed));
    };
    const bool wide = dy<dx;
    const std::int32_t vx = wide ? full : part(dx, dy), vy = wide ? part(dy, dx) : full;
    p.i32(0x18) = node.i32(8)<p.i32(kPlatDrawn) ? minus(0, vx) : vx;
    p.i32(0x1c) = node.i32(0xc)<p.i32(kPlatDrawn+4) ? minus(0, vy) : vy;
}

/** the Platform's state: on to the node, not past it. */
template <class W> inline void platform_goes(Ent p, W& w) {
    p.i32(kPlatDrawn) += static_cast<std::int32_t>(p.i32(0x18));
    p.i32(kPlatDrawn+4) += static_cast<std::int32_t>(p.i32(0x1c));
    const Ent node = w.entity(static_cast<std::uint16_t>(p.i32(kPlatNode)));
    for (const int axis : {4, 0}) {
        const std::int32_t at = p.i32(kPlatDrawn+axis), to = node.i32(8+axis);
        if (p.i32(0x18+axis)>0 ? at>to : at<to) p.i32(kPlatDrawn+axis) = to;
    }
}

/** What can start a control. */
constexpr Cls kStarters[] = {kButton, kDashWheel, kRelief, kGakin};

template <class W> inline void create(Ent e, W& w) {
    if (!w.in_game()) {
        e.u8(0x5d) = 1;
        e.u8(0x57) = w.zone().u8(0x262);
        return;
    }
    e.u8(0x54) = 4;
    e.u8(0x5d) = 0;
    const int slot = w.slot(e);
    auto reaches = [](Ent a, Ent b, std::int32_t more) {
        for (const int axis : {0, 4}) {
            const std::int32_t way = size_of(minus(a.i32(8+axis), b.i32(8+axis)));
            const std::int32_t range = minus(way, -more);
            if (a.i32(0x20+axis)<range) a.i32(0x20+axis) = range;
        }
    };
    for (int i = 0; i<e.i32(kCtlNodes); ++i) reaches(e, w.entity(static_cast<std::uint16_t>(slot+1+i)), 0);
    if (e.i32(kCtlSpeed)==0) e.i32(kCtlSpeed) = 4;
    e.i32(kCtlHeld) = 0;
    e.i32(0x20) += 0x1000000;
    e.i32(0x24) += 0x1000000;
    Ent starter = w.entity(static_cast<std::uint16_t>(slot-1));   // without a tag the object before it
    if (e.i32(kCtlTag)>0) {
        bool found = false;
        for (const Cls c : kStarters) {
            if (found||!w.has(c)) continue;
            w.each(c, true, [&](Ent o) {
                if (o.u8(kStarterTag)!=e.i32(kCtlTag)) return true;
                starter = o;
                found = true;
                return false;
            });
        }
    }
    bool starts = false;
    for (const Cls c : kStarters) starts = starts||(w.has(c)&&w.is(starter, c));
    if (starts) {
        e.u64(kCtlStarter) = starter.address();
        reaches(e, starter, 0x800000);
        reaches(starter, e, 0x800000);
    } else {
        e.u64(kCtlStarter) = 0;
    }
    e.i32(kCtlEnd) = 0;
    e.u8(0x57) = w.zone().u8(0x262);
}

/** The platforms that go, from the first one's slot on. */
template <class W, class F> inline bool each_platform(Ent e, int slot, W& w, F f) {
    for (int i = 0; i<e.i32(kCtlPlatforms); ++i) {
        const Ent p = w.entity(static_cast<std::uint16_t>(slot));
        if (!f(p)) return false;
        slot += 1+p.i32(kPlatChildren);
    }
    return true;
}

/** A platform at its node: which is next. @p first is the first node's slot. */
template <class W> inline void next_node(Ent e, Ent p, int first, W& w) {
    const int nodes = e.i32(kCtlNodes), type = e.u8(kCtlType);
    auto jump = [&](int slot) {
        const Ent node = w.entity(static_cast<std::uint16_t>(slot));
        p.i32(kPlatDrawn) = static_cast<std::int32_t>(node.i32(8));
        p.i32(kPlatDrawn+4) = static_cast<std::int32_t>(node.i32(0xc));
    };
    if (p.u8(kPlatDirection)<4) {
        p.i32(kPlatNode) += 1;
        if (p.i32(kPlatNode)-first<=nodes-1) return;
        if (type==0) {
            p.i32(kPlatNode) = first;
        } else if (type==1) {
            p.i32(kPlatNode) -= 1;
            p.u8(kPlatDirection) = p.u8(kPlatDirection)^4;
        } else if (type==2) {
            jump(first);
            p.i32(kPlatNode) = first+1;
        } else if (type==3) {
            e.i32(kCtlEnd) = 1;
            const int pulley = w.st(kPlatformClass).u16(0x34);
            if (w.sfx_playing(pulley)) {
                e.i32(kCtlHeld) = 0;
                w.stop(pulley);
            }
        }
    } else {
        p.i32(kPlatNode) -= 1;
        if (p.i32(kPlatNode)-first>=0) return;
        if (type==0) {
            p.i32(kPlatNode) = first+nodes-1;
        } else if (type==1) {
            p.i32(kPlatNode) += 1;
            p.u8(kPlatDirection) = p.u8(kPlatDirection)^4;
        } else if (type==2) {
            jump(first+nodes-1);
            p.i32(kPlatNode) = first+nodes-2;
        }
    }
}

template <class W> inline void update(Ent e, W& w) {
    e.u8(0x5d) = w.debug();
    e.u8(0x54) = 2;
    const int first = w.slot(e)+1, platforms = first+e.i32(kCtlNodes);
    auto node_of = [&](Ent p) { return w.entity(static_cast<std::uint16_t>(p.i32(kPlatNode))); };
    if (e.i32(kCtlRuns)==0) {
        const std::uint64_t starter = e.u64(kCtlStarter);
        if (starter!=0&&entity_at(starter).i32(kStarterOn)==1) e.i32(kCtlStart) = 1;
        if (e.i32(kCtlStart)==1) {
            const bool all = each_platform(e, platforms, w, [&](Ent p) {
                if (p.u64(kPlatState)==kRests) set_state(p, kPlatState, kGoes);
                if (p.u64(kPlatState)==kWaits) {
                    e.i32(kCtlStart) = 0;
                    return false;
                }
                p.i32(kPlatNode) += first;
                p.u8(0x54) = 2;
                velocity(e, p, node_of(p));
                return true;
            });
            if (!all) return;
            e.i32(kCtlRuns) = 1;
        }
    } else {
        each_platform(e, platforms, w, [&](Ent p) {
            const Ent node = node_of(p);
            for (const int axis : {0, 4}) {
                const std::int32_t at = p.i32(kPlatDrawn+axis), to = node.i32(8+axis);
                if (p.i32(0x18+axis)>0 ? at<to : at>to) return true;
            }
            p.i32(kPlatFlag) = static_cast<std::int32_t>(node.i32(kNodeFlag));
            next_node(e, p, first, w);
            velocity(e, p, node_of(p));
            return true;
        });
    }
    const bool resets = e.i32(kCtlResets)!=0;
    if (resets&&e.u64(kCtlStarter)==0) return;
    if (w.on_screen_now(e)||e.i32(kCtlHeld)!=0) return;
    // Out of sight: everything rests where it is, or goes back to the start.
    e.u8(0x54) = 4;
    each_platform(e, platforms, w, [&](Ent p) {
        if (p.u64(kPlatState)==kGoes) {
            set_state(p, kPlatState, kRests);
            p.i32(kPlatNode) -= first;
            p.u8(0x54) = 4;
        }
        if (resets) {
            const Ent node = w.entity(static_cast<std::uint16_t>(first));
            p.i32(kPlatDrawn) = static_cast<std::int32_t>(node.i32(8));
            p.i32(kPlatDrawn+4) = static_cast<std::int32_t>(node.i32(0xc));
            p.i32(kPlatNode) = 0;
            e.i32(kCtlStart) = 0;
            e.i32(kCtlEnd) = 0;
        }
        return true;
    });
    e.i32(kCtlRuns) = 0;
}

template <class W> inline s3k_soundboard::Sound rumble_check(W& w) {
    s3k_soundboard::Sound s;
    if (w.has(kMGZSetup)&&w.st(kMGZSetup).u16(0x10)!=0) return s;
    const Static wheel = w.st(kDashWheel);
    s.plays_out = true;
    s.sfx = wheel.u16(0xe);
    if (!w.has(kPlatformControl)) return s;
    w.each(kPlatformControl, false, [&](Ent e) {
        if (e.u64(kCtlStarter)==0||e.i32(kCtlRuns)==0||e.i32(kCtlEnd)!=0) return;
        s.on = true;
        s.loop = static_cast<std::uint32_t>(static_cast<std::int32_t>(wheel.i32(0x14)));
        if (w.has(kGakin)) w.stop(w.st(kGakin).u16(8));
        if (wheel.i16(0x18)<3) wheel.i16(0x18) = 3;
    });
    return s;
}
template <class W> inline void rumble_update(int i, W& w) {
    if (w.has(kMGZSetup)&&w.st(kMGZSetup).u16(0x10)!=0) return;
    if (w.st(kSoundboard).i32(s3k_soundboard::kBoardFrames+4*i)%6==0) w.shake(0, 0, 2, 1, 1);
}

/** The Soundboard's StaticUpdate; @p others knows the sounds of other objects. */
template <class W, class F> inline void soundboard_static_update(W& w, F others) {
    s3k_soundboard::static_update(
        w.st(kSoundboard), w, [&](std::uint64_t f) { return f==kRumbleCheck ? rumble_check(w) : others(f); },
        [&](std::uint64_t f, int i) {
            if (f==kRumbleUpdate) rumble_update(i, w);
        });
}

}  // namespace s3k_platform_control
