// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "cnz_bumpers.hpp"
#include "drill_mobile.hpp"
#include "flame_mobile.hpp"
#include "lbz_setup.hpp"

namespace s3k_lbz {

using s3k_cnz::wrap;

constexpr float kTrackSpeed = 0.0175f;
constexpr std::uint64_t kLBZActEnd = 0x22e780, kLedgeMiddle = 0x1931d0;   // the Zone's state; the CollapsingPlatform's second type
constexpr int kDebrisSprite = 0x70, kDebrisFall = 0xf4, kDebrisBlink = 0xf8;

// --- TwinHammer ---
constexpr std::uint64_t kHamStart = 0x253cf0, kHamRises = 0x253c20, kHamFight = 0x253e30, kHamEnd = 0x253830, kHamFalls = 0x253920;
constexpr int kHamState = 0x60, kHamBody = 0x70, kHamArmour = 0x90, kHamMace = 0xb0, kHamFlash = 0xd0, kHamHealth = 0xd1, kHamTimer = 0xd4,
              kHamOffset = 0xd8, kHamFrom = 0xdc, kHamLinks = 0xe4, kHamSpeed = 0x1d4, kHamTurn = 0x1d8, kHamStatic = 0x14;
constexpr int kHamSprites = 4, kHamSound = 6, kHamLedges = 0xc, kHamColours = 0x10;
// A link: its place, how long it goes on, its speed, how near it is to the one before, its angle, what it does, whether it has started.
constexpr int kLinkSize = 0x14, kLinkTimer = 8, kLinkSpeed = 0xa, kLinkShift = 0xc, kLinkAngle = 0xe, kLinkMode = 0xf, kLinkOn = 0x10;
constexpr int kLinksInArm = 6, kLastLink = 5;
enum LinkMode { kLinkRests, kLinkSwings, kLinkFollows, kLinkTurns, kMaceWaits };
constexpr std::uint8_t kAngleFrom[2][6] = {{0x55, 0, 0xd5, 0xaa, 0x80, 0x68}, {0xd5, 0x80, 0x55, 0x2a, 0, 0xf4}};
constexpr std::uint8_t kAngleTo[2][6] = {{0x2a, 0x7a, 0xb0, 0xda, 0, 0x18}, {0xaa, 0, 0x2a, 0x55, 0x80, 0x8c}};
constexpr std::uint8_t kSwingStart[6] = {0, 0x14, 9, 9, 9, 5}, kSwingBack[6] = {0x34, 0x14, 9, 9, 9, 3};
constexpr int kLinkPiece[6] = {1, 2, 1, 2, 1, 0};
constexpr std::int32_t kPieceWays[6][2] = {{0x10000, -0x10000}, {-0x20000, -0x20000}, {0x30000, -0x20000}, {0x20000, -0x10000}, {-0x10000, -0x20000}, {-0x8000, -0x10000}};

constexpr int link_at(int arm, int link) { return kHamLinks+kLinkSize*(kLinksInArm*arm+link); }

inline void ham_static_load(Static st) {
    std::memset(st.p, 0, kHamStatic);
    st.i32(kHamSprites) = -1;
    st.u16(8) = 0xffff;
}
template <class W> inline void ham_colours(bool on, W& w) { w.palette_copy(6, on ? 0x10 : 0, 0, 0x90, 0x10); }
template <class W> inline void ham_stage_load(W& w) {
    const Static st = w.st(kTwinHammer);
    st.u16(kHamSprites) = w.sprites("TwinHammer.bin");
    st.u16(kHamSound) = w.sfx("Stage/BossHit.wav");
    st.i32(kHamLedges) = 0;
    w.badnik_class(kTwinHammer, 0, 0, 1);
    ham_colours(false, w);
    st.i32(kHamColours) = 0;
}
/** each link from the one before it, the first from the body. */
template <class W> inline void ham_links(Ent e, W& w) {
    for (int arm = 0; arm<2; ++arm) {
        int from = 8;
        for (int i = 0; i<kLinksInArm; ++i) {
            const int at = link_at(arm, i), angle = e.i8(at+kLinkAngle), shift = e.u8(at+kLinkShift) & 31;
            const auto part = [&](std::int32_t wave) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(wave) << 16) >> shift; };
            e.i32(at) = wrap(std::int64_t{e.i32(from)}+part(w.sin256(angle)));
            e.i32(at+4) = wrap(std::int64_t{e.i32(from+4)}+part(w.cos256(angle)));
            from = at;
        }
    }
}
template <class W> inline void ham_create(Ent e, W& w) {
    const int sprites = w.st(kTwinHammer).u16(kHamSprites);
    e.u8(0x54) = 4;
    e.i32(0x20) = 0x800000;
    e.i32(0x24) = 0x800000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    if (w.in_editor()) {
        e.u8(0x5d) = 1;
        w.anim(e, kHamBody, sprites, 0, false, 0);
        return;
    }
    for (int i = 0; i<kLinksInArm; ++i) {
        for (int arm = 0; arm<2; ++arm) {
            const int at = link_at(arm, i);
            e.u8(at+kLinkAngle) = kAngleFrom[arm][i];
            e.u16(at+kLinkSpeed) = 4;
            e.u16(at+kLinkShift) = static_cast<std::uint16_t>(i==kLastLink ? 4 : 5);
        }
        ham_links(e, w);
    }
    e.i32(link_at(0, kLastLink)+kLinkOn) = 1;
    e.i32(link_at(1, kLastLink)+kLinkOn) = 1;
    e.u8(0x5d) = 0;
    e.i32(kHamFrom) = e.i32(8);
    e.i32(kHamFrom+4) = e.i32(0xc);
    set_state(e, kHamState, 0);
}
template <class W> inline void ham_draw(Ent e, W& w) {
    const bool flash = (e.u8(kHamFlash) & 1)!=0;
    const auto colours = [&](int from) {
        for (int i = 0; i<16; ++i) w.palette(0, 0x90+i, w.palette_entry(3, from+i));
    };
    if (flash) colours(0x10);
    const int health = e.i8(kHamHealth);
    for (int arm = 0; arm<2; ++arm) {
        if (health<=(arm==0 ? 0 : 3)) break;
        for (int i : {1, 3, 0, 2, 4, 5}) {
            e.i32(kHamMace+8) = i==kLastLink ? 0 : i%2!=0 ? 2 : 1;
            w.draw_at(e, kHamMace, e.i32(link_at(arm, i)), e.i32(link_at(arm, i)+4));
        }
    }
    w.draw(e, kHamBody);
    if (health>=0) w.draw(e, kHamArmour);
    if (flash) colours(0);
}
template <class W> inline void ham_static_update(W& w) {
    const Static st = w.st(kTwinHammer);
    if (st.i32(kHamColours)==0) return;
    bool seen = false;
    w.each(kTwinHammer, false, [&](Ent e) { seen |= e.u8(0x5d)==1; });
    if (seen) return;
    ham_colours(false, w);
    st.i32(kHamColours) = 0;
}

/** a piece of the body. */
template <class W> inline void ham_piece(Ent e, int frame, int way, W& w) {
    const Ent d = w.create(kDebris, 2, e.i32(8), e.i32(0xc));
    w.anim(d, kDebrisSprite, w.st(kTwinHammer).u16(kHamSprites), 3, true, frame);
    d.i32(kDebrisFall) = 0x3800;
    d.i32(kDebrisBlink) = 1;
    d.u8(0x56) = static_cast<std::uint8_t>(e.u8(0x56));
    d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
    s3k_drill::throw_piece(d, way, w);
    d.i32(0x18) += e.i32(0x18);
    d.i32(0x1c) += e.i32(0x1c);
}
/** An arm falls off. */
template <class W> inline void ham_lose_arm(Ent e, int arm, W& w) {
    for (int i = 0; i<kLinksInArm; ++i) {
        const Ent d = w.create(kDebris, 2, e.i32(link_at(arm, i)), e.i32(link_at(arm, i)+4));
        w.anim(d, kDebrisSprite, w.st(kTwinHammer).u16(kHamSprites), 2, true, kLinkPiece[i]);
        d.i32(0x18) = kPieceWays[i][0];
        d.i32(0x1c) = kPieceWays[i][1];
        d.i32(kDebrisFall) = 0x3800;
        d.i32(kDebrisBlink) = 1;
        d.u8(0x57) = static_cast<std::uint8_t>(e.u8(0x57));
    }
}

template <class W> inline void ham_start(Ent e, W& w) {
    const Static st = w.st(kTwinHammer);
    const int sprites = st.u16(kHamSprites);
    e.u8(0x54) = 2;
    e.u8(0x5d) = 1;
    if (st.i32(kHamColours)==0) {
        ham_colours(true, w);
        st.i32(kHamColours) = 1;
    }
    w.anim(e, kHamBody, sprites, 0, false, 0);
    e.i32(kHamTurn) = e.u16(kHamBody+0x10);
    e.i32(kHamSpeed) = static_cast<std::int32_t>(e.i32(kHamTurn));
    e.u16(kHamBody+0x10) = 1;
    w.anim(e, kHamArmour, sprites, 1, false, 0);
    w.anim(e, kHamMace, sprites, 2, false, 0);
    e.u8(kHamHealth) = 6;
    e.i32(kHamTimer) = 0x110;
    w.music_transition(3, kTrackSpeed);
    set_state(e, kHamState, kHamRises);
}
template <class W> inline void ham_rises(Ent e, W& w) {
    e.i32(kHamTimer) -= 1;
    if (e.i32(kHamTimer)>0) return;
    set_state(e, kHamState, kHamFight);
    w.each(kCollapsingPlatform, false, [&](Ent ledge) {
        if (ledge.i32(0x84)!=0) w.st(kTwinHammer).i32(kHamLedges) = 1;
    });
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
}
/** Slowly after the first player; away from him after a hit. */
template <class W> inline void ham_follow(Ent e, W& w) {
    const Ent p = w.entity(0);
    if (e.i8(kHamFlash)>0) {
        e.u8(kHamFlash) -= 1;
        e.i16(0xe) += -2;
        return;
    }
    const auto step = [&](int off, int to) {
        const int way = to-e.i16(off);
        if (way>4) e.i16(off) += 1;
        else if (way<-4) e.i16(off) += -1;
    };
    step(0xa, p.i16(0xa)+e.i16(kHamOffset));
    step(0xe, p.i16(0xe)-0x38);
}
/** The mace sets off, and link by link the arm after it; then the first link turns, and each turns as the one before has. */
inline void ham_swing(Ent e) {
    for (int arm = 0; arm<2; ++arm) {
        for (int i = 0; i<kLinksInArm; ++i) {
            const int at = link_at(arm, i), before = at-kLinkSize;
            const auto timer = e.i16(at+kLinkTimer), speed = e.i16(at+kLinkSpeed);
            const auto angle = e.u8(at+kLinkAngle), mode = e.u8(at+kLinkMode);
            const auto on = e.i32(at+kLinkOn), on_before = e.i32(before+kLinkOn);
            switch (mode) {
                case kLinkRests:
                case kMaceWaits:
                    timer -= 1;
                    if (timer>=0) break;
                    mode = kLinkSwings;
                    timer = kSwingStart[i];
                    break;
                case kLinkSwings:
                    if (on==0) break;
                    angle += speed;
                    timer -= 1;
                    if (timer>=0) break;
                    timer = kSwingBack[i];
                    if (i==0) {
                        mode = kLinkTurns;
                    } else {
                        mode = kLinkFollows;
                        on_before = 1;
                        angle = static_cast<std::uint8_t>(e.u8(before+kLinkAngle));
                    }
                    break;
                case kLinkFollows:
                    angle = static_cast<std::uint8_t>(e.u8(before+kLinkAngle));
                    if (on_before==0) mode = kLinkTurns;
                    break;
                case kLinkTurns:
                    angle += speed;
                    timer -= 1;
                    if (timer>=0) break;
                    on = 0;
                    speed = static_cast<std::int16_t>(-speed);
                    mode = kLinkSwings;
                    timer = kSwingStart[i];
                    if (i==kLastLink) {
                        mode = kMaceWaits;
                        timer = 0x3c;
                        on = 1;
                    }
                    angle = (speed<0 ? kAngleTo : kAngleFrom)[arm][i];
                    break;
                default: break;
            }
        }
    }
}
template <class W> inline void ham_beaten(Ent e, W& w) {
    const auto put = [](std::int32_t v) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) << 16); };
    e.u8(kHamFlash) = 0;
    s3k_flame_mobile::explosion_spawner(e, put(e.i16(0xa)), put(e.i16(0xe)+8), w.zone().u8(0x25f), 0x14, 0x14, 0x78, 3, 2, w);
    w.give_score(w.entity(0), 1000);
    ham_lose_arm(e, 0, w);
    if (e.i16(kHamOffset)!=0) {   // the other one goes on alone
        w.each(kTwinHammer, false, [&](Ent other) {
            if (!(other==e)) other.i16(kHamOffset) = 0;
        });
        set_state(e, kHamState, kHamEnd);
    } else {
        w.stop_clock();
        set_state(e, kHamState, w.st(kTwinHammer).i32(kHamLedges)!=0 ? kHamFalls : kHamEnd);
    }
}
template <class W> inline void ham_fight(Ent e, W& w) {
    ham_follow(e, w);
    ham_swing(e);
    ham_links(e, w);
    w.process(e, kHamArmour);
    const std::int32_t x = e.i32(8), y = e.i32(0xc);
    w.each(kPlayer, false, [&](Ent p) {
        if (e.u8(kHamFlash)!=0) return true;
        bool hit = false;   // one of them has just been
        w.each(kTwinHammer, false, [&](Ent other) { hit |= other.i8(kHamFlash)>=0x20; });
        if (!hit&&w.check(kBadnikTouch, p, e, {-16, -16, 16, 16})!=0) {
            if (!w.boss_hit(p, e)) return true;
            e.u8(kHamHealth) -= 1;
            if (w.scene(kSceneOneHit)!=0) e.u8(kHamHealth) = 0;
            if (e.i8(kHamHealth)<=0) {
                ham_beaten(e, w);
                return false;
            }
            e.u8(kHamFlash) = 0x20;
            w.play(w.st(kTwinHammer).u16(kHamSound));
            if (e.u8(kHamHealth)==3) ham_lose_arm(e, 1, w);
            return true;
        }
        const auto mace = [&](int arm) {
            e.i32(8) = static_cast<std::int32_t>(e.i32(link_at(arm, kLastLink)));
            e.i32(0xc) = static_cast<std::int32_t>(e.i32(link_at(arm, kLastLink)+4));
            return w.check(kTouch, p, e, {-9, -9, 9, 9})!=0;
        };
        if (mace(0)||(e.i8(kHamHealth)>3&&mace(1))) w.check_hit(p, e);
        return true;
    });
    e.i32(0xc) = y;
    e.i32(8) = x;
}

template <class W> inline void ham_burst(Ent e, W& w) {
    e.u8(kHamHealth) -= 1;
    constexpr int ways[4] = {2, 3, 0x1a, 0x1b};
    for (int i = 0; i<4; ++i) ham_piece(e, i, ways[i], w);
}
template <class W> inline void ham_act_end(Ent e, W& w) {
    w.signpost_drop(e.i32(8));
    if (w.first_act()) set_state(w.zone(), 8, kLBZActEnd);
    w.reset(e);
}
template <class W> inline void ham_end(Ent e, W& w) {
    e.i32(kHamTimer) += 1;
    switch (e.i32(kHamTimer)) {
        case 0x20: ham_burst(e, w); break;
        case 0x40: e.u8(0x5d) = 0; break;
        case 0x78:
            if (e.i16(kHamOffset)==0) w.music_transition(0, kTrackSpeed);
            else w.reset(e);
            break;
        case 0xf0: ham_act_end(e, w); break;
        default: break;
    }
}
template <class W> inline void ham_falls(Ent e, W& w) {
    e.i32(kHamTimer) += 1;
    const int timer = e.i32(kHamTimer);
    if (timer==0x20) {
        ham_burst(e, w);
    } else if (timer==0x40) {
        const auto zone = w.zone();
        e.u8(0x5d) = 0;
        w.each(kBoundsMarker, true, [&](Ent m) {
            if (m.i32(kMarkerOff)==1) m.i32(kMarkerOff) = 0;
            else w.reset(m);
        });
        w.each(kCollapsingPlatform, false, [&](Ent ledge) {
            ledge.u8(0x7e) = 2;
            set_state(ledge, 0x60, kLedgeMiddle);
            ledge.i32(0x98) = 0x1e;
            for (int i = 0; i<2; ++i)
                s3k_flame_mobile::explosion_spawner(Ent{}, ledge.i32(8), ledge.i32(0xc), zone.u8(0x25f), ledge.i16(0x72)/2, ledge.i16(0x76)/2, 0x96, 3, 2, w);
        });
        zone.i32(0x1c0) = 0x7fff0000;
        zone.i32(0x1d0) = 0x7fff0000;
        zone.i32(0x180) = 0x7fff;
    } else if (timer==0x78) {
        if (e.i16(kHamOffset)==0) w.music_transition(0, kTrackSpeed);
    } else if (timer>=0x12c) {
        if (w.entity(0).i32(0x50)==0) e.i32(kHamTimer) -= 1;   // until he has landed
        else ham_act_end(e, w);
    }
}
template <class W> inline void ham_run(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kHamStart: ham_start(e, w); break;
        case kHamRises: ham_rises(e, w); break;
        case kHamFight: ham_fight(e, w); break;
        case kHamEnd: ham_end(e, w); break;
        case kHamFalls: ham_falls(e, w); break;
        default: break;
    }
}
template <class W> inline void ham_update(Ent e, W& w) {
    const std::uint64_t state = e.u64(kHamState);
    if (state!=0&&state!=kHamEnd&&state!=kHamFalls) {   // it turns up slower and slower
        e.u16(kHamBody+0x14) = static_cast<std::uint16_t>(e.i32(kHamTurn));
        w.process(e, kHamBody);
        if (e.i32(kHamBody+8)==w.frame_count(e, kHamBody)-1) {
            w.set_frame(e, kHamBody, w.loop_index(e, kHamBody));
            const std::int32_t turn = e.i32(kHamTurn);
            if (turn>1) e.i32(kHamTurn) = turn-1<3 ? 3 : turn-1;
        }
    }
    ham_run(e, next_state(e, kHamState), w);
}

// --- LatchCrate ---
constexpr std::uint64_t kCrateStarts = 0x252200, kCrateWaits = 0x252190, kCrateOpens = 0x252300, kCrateBack = 0x252130;
constexpr int kCrateType = 0x60, kCrateOpen = 0x64, kCrateSolid = 0x68, kCrateState = 0x70, kCrateSprites = 0x80, kCrateOffsets = 0x1e0,
              kCrateFrom = 0x238, kCrateOther = 0x240, kCrateOpened = 0x244, kCrateFromSide = 0x248;
constexpr int kCrateParts = 10;

template <class W> inline void crate_stage_load(W& w) {
    const Static st = w.st(kLatchCrate);
    st.u16(4) = w.sprites("LatchCrate.bin");
    st.u16(6) = w.sfx("Stage/MachineActivate.wav");
}
/** each part's animation says which way it goes. */
template <class W> inline void crate_opens(Ent e, W& w) {
    for (int i = 0; i<kCrateParts; ++i) {
        const int sprite = kCrateSprites+0x20*i, height = kCrateOffsets+8*i+4;
        w.process(e, sprite);
        switch (w.frame_char(e, sprite, e.i32(sprite+8))) {
            case 0x31: e.i32(height) += -0x4000; break;
            case 0x32: e.i32(height) += 0x4000; break;
            case 0x33:
                if (e.i32(kCrateOpened)!=0) break;
                e.u8(0x57) -= 1;
                e.i32(kCrateOpened) = 1;
                set_state(e, kCrateState, 0);
                break;
            default: break;
        }
    }
}
template <class W> inline void crate_back(Ent e, W& w) { w.anim(e, kCrateSprites, w.st(kLatchCrate).u16(4), kCrateParts, true, e.i32(kCrateSolid)); }
template <class W> inline void crate_create(Ent e, std::uint64_t data, W& w) {
    if (w.in_editor()) return;
    if (data!=0) e.u8(kCrateType) = static_cast<std::uint8_t>(data);
    e.u8(0x54) = 4;
    e.u8(0x5d) = 1;
    e.i32(0x20) = 0x1000000;
    e.i32(0x24) = 0x1000000;
    e.u8(0x57) = static_cast<std::uint8_t>(w.zone().u8(0x25e)+1);
    e.i32(kCrateFrom) = e.i32(8);
    e.i32(kCrateFrom+4) = e.i32(0xc);
    e.i32(kCrateFromSide) = 0;
    if (e.i32(kCrateSolid)!=0) {
        e.u8(0x57) -= 1;
        e.u8(kCrateType) = 1;
    }
    if (e.u8(kCrateType)!=0) {
        e.i32(0x44) = 1;
        crate_back(e, w);
        set_state(e, kCrateState, kCrateBack);
        return;
    }
    const int sprites = w.st(kLatchCrate).u16(4);
    for (int i = 0; i<=kCrateParts; ++i) {
        e.u64(kCrateOffsets+8*i) = 0;
        w.anim(e, kCrateSprites+0x20*i, sprites, i, true, 0);
    }
    if (e.i32(kCrateOpen)==0) {
        set_state(e, kCrateState, kCrateStarts);
        return;
    }
    for (int i = 0, n = w.frame_duration(sprites, kCrateParts); i<n; ++i) crate_opens(e, w);
    set_state(e, kCrateState, 0);
    e.u8(0x5d) = 1;
}
/** its back is a crate of its own; the hammers in it start. */
template <class W> inline void crate_latch(Ent e, W& w) {
    const Ent back = w.create(kLatchCrate, 1, e.i32(8), e.i32(0xc));
    back.i32(kCrateOther) = w.slot(e);
    e.i32(kCrateOther) = w.slot(back);
    w.each(kTwinHammer, false, [&](Ent hammer) {
        if (w.touch_boxes(e, {-16, -16, 16, 16}, hammer, {-16, -16, 16, 16})) set_state(hammer, kHamState, kHamStart);
    });
    set_state(e, kCrateState, kCrateOpens);
    w.play(w.st(kLatchCrate).u16(6));
}
template <class W> inline void crate_run(Ent e, std::uint64_t state, W& w) {
    switch (state) {
        case kCrateStarts:
            e.u8(0x5d) = 1;
            e.u8(0x54) = 2;
            set_state(e, kCrateState, kCrateWaits);
            w.each(kEggMobile, true, [&](Ent boss) {   // a boss stands there: it does not open by itself
                if (w.touch_boxes(e, {-32, -32, 32, 32}, boss, {-32, -32, 32, 32})) set_state(e, kCrateState, 0);
            });
            break;
        case kCrateWaits: {
            const Ent p = w.entity(0);
            if (e.i32(kCrateFromSide)==0 ? p.i32(0xc)>e.i32(0xc)&&p.i32(0x50)!=0 : p.i16(0xa)>=e.i16(0xa)-0x30) crate_latch(e, w);
            break;
        }
        case kCrateOpens: crate_opens(e, w); break;
        case kCrateBack:
            if (e.i32(kCrateOther)!=0) {
                const Ent front = w.entity(e.i32(kCrateOther));
                e.i32(8) = static_cast<std::int32_t>(front.i32(8));
                e.i32(0xc) = static_cast<std::int32_t>(front.i32(0xc));
                e.u8(0x57) = static_cast<std::uint8_t>(front.u8(0x57)-(front.i32(kCrateOpened)==0));
            }
            break;
        default: break;
    }
}
template <class W> inline void crate_update(Ent e, W& w) {
    crate_run(e, next_state(e, kCrateState), w);
    e.i32(8) += e.i32(0x18);
    e.i32(0xc) += e.i32(0x1c);
    if (e.i32(kCrateSolid)==0) return;
    w.each(kPlayer, false, [&](Ent p) { w.check(kSolid, p, e, w.hitbox(e, kCrateSprites)); });
}
template <class W> inline void crate_draw(Ent e, W& w) {
    if (e.u8(kCrateType)!=0) {
        crate_back(e, w);
        w.draw(e, kCrateSprites);
        return;
    }
    e.u8(0x5b) = 1;
    for (int i = 0; i<kCrateParts; ++i) {
        if (i==1||i==2) e.u8(0x56) = 3;
        const int offset = kCrateOffsets+8*i;
        w.draw_at(e, kCrateSprites+0x20*i, wrap(std::int64_t{e.i32(8)}+e.i32(offset)), wrap(std::int64_t{e.i32(0xc)}+e.i32(offset+4)));
        e.u8(0x56) = 0;
    }
}

}  // namespace s3k_lbz
