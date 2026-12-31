// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_super {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t ABILITY_SONIC = 0x1dbdc0, ABILITY_TAILS = 0x1dc370, ABILITY_KNUCKLES = 0x1dbb80,
                        ABILITY_AMY = 0x1db9d0;
constexpr float MUSIC_FADE_SPEED = 0.0175f;

struct SuperPlayer {
    std::int32_t rings = 0;
    std::uint8_t shield = 0;
    std::int32_t frame = 0;
    std::uint16_t animation = 0;
    std::uint16_t sprite_set = 0;
    std::int32_t character_id = 0;
    std::int32_t invincibility = 0;
    std::int32_t field_1e8 = 0;
    std::int32_t super_state = 0;
    std::int32_t ring_timer = 0;
    std::int32_t palette_timer = 0;
    std::int8_t palette_pos = 0;
    StateSlot ability;
    std::int32_t field_3a4 = 0;
    std::int32_t hyper = 0;
};

// The palette data in the Player static: colour tables and the palette indices they go to.
struct SuperPalettes {
    const std::int32_t* sonic[2] = {};
    const std::int32_t* sonic_hyper[2] = {};
    const std::int32_t* tails[2] = {};
    const std::int32_t* knuckles[2] = {};
    const std::int32_t* amy[2] = {};
    std::uint8_t sonic_index[3] = {};
    std::uint8_t tails_index[4] = {};
    std::uint8_t knuckles_index[3] = {};
    std::uint8_t amy_index[5] = {};
};

struct SuperContext {
    std::uint16_t player_class = 0;       // Player static +0
    std::uint16_t sprite_sonic = 0;
    std::int32_t settings_3c = 0;
    std::uint64_t qword_9120 = 0;
    std::uint64_t qword_9178 = 0;
    std::int32_t music_258 = 0;
    bool second_bank = false;
    bool tails_extra = false;
    SuperPalettes palettes;
};

namespace detail {
inline std::int8_t add8(std::int8_t a, int b) {
    return static_cast<std::int8_t>(static_cast<std::uint8_t>(static_cast<std::uint8_t>(a)+static_cast<std::uint8_t>(b)));
}
inline void end_cycle(SuperPlayer& p) {
    p.palette_pos = 0;
    p.super_state = 0;
    p.hyper = 0;
}
template <class E>
void write3(E& e, int bank, const std::uint8_t* index, const std::int32_t* colours, int pos) {
    for (int k = 0; k<3; ++k) e.set_palette(bank, index[k], colours[pos+k]);
}
}  // namespace detail

template <class E>
void palette_sonic(SuperPlayer& p, const SuperContext& c, E& e, bool apply) {
    using namespace detail;
    if (!apply) {
        if (p.super_state==2) {
            const int limit = p.palette_pos<0x12 ? 2 : p.hyper!=0 ? 5 : 7;
            if (++p.palette_timer<limit) return;
            p.palette_timer = 0;
            p.palette_pos = add8(p.palette_pos, 3);
            if (p.palette_pos<(p.hyper!=0 ? 0x36 : 0x1e)) return;
            p.palette_pos = 0x12;
        } else if (p.super_state==4) {
            if (++p.palette_timer<4) return;
            p.palette_pos = add8(p.palette_pos, -3);
            p.palette_timer = 0;
            if (p.palette_pos>0) {
                if (p.hyper!=0 && p.palette_pos>=0x12) p.palette_pos = 0x12;
                return;
            }
            end_cycle(p);
        }
        return;
    }
    const SuperPalettes& t = c.palettes;
    const std::int32_t* const* colours = p.hyper!=0 ? t.sonic_hyper : t.sonic;
    write3(e, 0, t.sonic_index, colours[0], p.palette_pos);
    if (c.second_bank) write3(e, 1, t.sonic_index, colours[1], p.palette_pos);
}

template <class E>
void palette_tails(SuperPlayer& p, const SuperContext& c, E& e, bool apply) {
    using namespace detail;
    const int d = c.tails_extra ? 1 : 0;
    if (!apply) {
        ++p.palette_timer;
        if (p.super_state==2) {
            if (p.palette_timer<(d^1)*4+8) return;
            p.palette_timer = 0;
            p.palette_pos = add8(p.palette_pos, d+3);
            if (p.palette_pos<(d ? 0x18 : 0x12)) return;
            p.palette_pos = 0;
            if (d) p.palette_timer = -16;
        } else {
            if (p.palette_timer<8) return;
            p.palette_timer = 0;
            p.palette_pos = add8(p.palette_pos, -3-d);
            if (p.palette_pos>0) return;
            end_cycle(p);
        }
        return;
    }
    const SuperPalettes& t = c.palettes;
    write3(e, 0, t.tails_index, t.tails[0], p.palette_pos);
    if (c.second_bank) write3(e, 1, t.tails_index, t.tails[1], p.palette_pos);
    if (c.tails_extra) e.set_palette(0, t.tails_index[3], t.tails[0][p.palette_pos+3]);
}

template <class E>
void palette_knuckles(SuperPlayer& p, const SuperContext& c, E& e, bool apply) {
    using namespace detail;
    if (!apply) {
        ++p.palette_timer;
        if (p.super_state==2) {
            if (p.palette_timer<3) return;
            p.palette_pos = add8(p.palette_pos, 3);
            p.palette_timer = 0;
            if (p.palette_pos<0x21) return;
            p.palette_pos = 3;
            p.palette_timer = -9;
        } else {
            if (p.palette_timer<8) return;
            p.palette_pos = add8(p.palette_pos, -6);
            p.palette_timer = 0;
            if (p.palette_pos>0) return;
            end_cycle(p);
        }
        return;
    }
    const SuperPalettes& t = c.palettes;
    write3(e, 0, t.knuckles_index, t.knuckles[0], p.palette_pos);
    if (c.second_bank) write3(e, 1, t.knuckles_index, t.knuckles[1], p.palette_pos);
}

template <class E>
void palette_amy(SuperPlayer& p, const SuperContext& c, E& e, bool apply) {
    using namespace detail;
    if (!apply) {
        ++p.palette_timer;
        if (p.super_state==2) {
            if (p.palette_timer<7) return;
            p.palette_pos = add8(p.palette_pos, 5);
            p.palette_timer = 0;
            if (p.palette_pos<0x37) return;
            p.palette_pos = 5;
            p.palette_timer = -5;
        } else {
            if (p.palette_timer<8) return;
            p.palette_pos = add8(p.palette_pos, -10);
            p.palette_timer = 0;
            if (p.palette_pos>0) return;
            end_cycle(p);
        }
        return;
    }
    const SuperPalettes& t = c.palettes;
    for (int k = 0; k<5; ++k) {   // both banks per entry
        e.set_palette(0, t.amy_index[k], t.amy[0][p.palette_pos+k]);
        if (c.second_bank) e.set_palette(1, t.amy_index[k], t.amy[1][p.palette_pos+k]);
    }
}

template <class E>
void handle_super_form(SuperPlayer& p, SuperContext& c, E& e) {
    if (p.super_state!=0) {
        switch (p.character_id) {
        case 1: palette_sonic(p, c, e, false); break;
        case 2: palette_tails(p, c, e, false); break;
        case 4: palette_knuckles(p, c, e, false); break;
        case 8: palette_amy(p, c, e, false); break;
        default: break;
        }
    }
    if (p.super_state==2) {
        if (c.settings_3c!=0) {   // super: a ring a second, invincible meanwhile
            --p.ring_timer;
            p.invincibility = 60;
            if (p.ring_timer>0) return;
            --p.rings;
            p.ring_timer = 60;
            if (p.rings>0) return;
            p.rings = 0;
            p.super_state = 3;
        } else if (c.qword_9120==0) {
            p.super_state = 3;
        }
    }
    if (p.super_state!=3) return;

    // turning back
    p.field_3a4 = 0;
    switch (p.character_id) {
    case 1: state_set(p.ability, ABILITY_SONIC); break;
    case 2: state_set(p.ability, ABILITY_TAILS); break;
    case 4: state_set(p.ability, ABILITY_KNUCKLES); break;
    case 8: state_set(p.ability, ABILITY_AMY); break;
    default: break;
    }
    bool nobody_super = true;
    e.for_each_player(c.player_class, [&](const SuperPlayer& o) { nobody_super = o.super_state!=2 ? nobody_super : false; });
    if (c.qword_9120==0 && c.qword_9178==0 && nobody_super && c.settings_3c!=0 && c.music_258<0) {
        e.reset_music_slots();
        e.music_fade(MUSIC_FADE_SPEED);
    }
    if (p.character_id==1 && p.field_1e8==0) {
        p.sprite_set = c.sprite_sonic;
        if (p.animation==0) p.frame = 0;
        e.set_animation(p.sprite_set, p.animation, p, true, p.frame);
    }
    p.invincibility = 0;
    if (p.shield!=0) e.restore_shield(p);
    p.super_state = 4;
    e.update_physics(p);
}

}  // namespace s3k_player_super
