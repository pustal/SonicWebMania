// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_collapsing_platform {

using s3k_player::StateSlot;
using s3k_player::state_run;
using s3k_player::state_set;

// The collapse states, by type (Create's table; type 0 and any above 9 the left one).
constexpr std::uint64_t kStateLeft = 0x193430, kStateRight = 0x1936b0, kStateType2 = 0x1931d0,
                        kStateGone = 0x193020, kStateType3 = 0x1935e0, kStateType4 = 0x193610, kStateType5 = 0x193660,
                        kStateType7 = 0x192d20, kStateType8 = 0x192d30, kStateType9 = 0x193870;
// BreakableWall's piece states.
constexpr std::uint64_t kPieceWait = 0x18cc50, kPieceFall = 0x18cbb0, kPieceDraw = 0x18c890;
constexpr std::uint64_t kHammerDrop = 0x1e7c10;   // Player_State_MightyHammerDrop
constexpr int kMaxTiles = 256;

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct CollapsingEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    std::int32_t size_x = 0, size_y = 0;
    std::int32_t respawn = 0;
    std::uint16_t target_layer = 0;
    std::uint8_t type = 0;
    std::int32_t delay = 0;
    std::int32_t event_only = 0;
    std::int32_t mighty_only = 0;
    std::int32_t button_tag = 0;
    std::uint8_t shift = 0;
    std::int32_t timer = 0;
    std::uint16_t tiles[kMaxTiles] = {};
    Hitbox hitbox;
    std::int32_t stood_pos = 0;
    std::int32_t origin_x = 0, origin_y = 0;
    std::int32_t wrap_flag = 0;
    std::int32_t setup_done = 0;
    float fall_factor = 0;
};

/** A BreakableWall as a falling tile piece. */
struct PieceEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vel_x = 0, vel_y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t angle = 0;
    std::int32_t rotation = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    StateSlot state;
    StateSlot draw_state;
    std::int32_t size_x = 0, size_y = 0;
    std::uint16_t tile = 0;
    std::uint16_t layer = 0;
    std::int32_t timer = 0;
    std::int32_t tile_x = 0, tile_y = 0;
    std::int32_t spin = 0;
    std::int32_t gravity = 0;
    std::int32_t start_x = 0, start_y = 0;
    std::int32_t wrap_flag = 0;
};

/** The fields of a player the platform reads. */
struct CollapsingPlayer {
    std::int32_t x = 0;
    std::int32_t on_ground = 0;
    std::uint8_t collision_mode = 0;
    std::uint64_t state = 0;
    std::int32_t character = 0;
    std::int32_t sidekick = 0;
    std::int32_t field_2c4 = 0;
};

struct CollapsingStatic {
    std::uint16_t class_id = 0;
    std::uint16_t frames = 0;
    std::uint16_t sfx = 0;
    std::int32_t table[8] = {};
};

struct PieceStatic {
    std::uint16_t class_id = 0;
    std::uint16_t far_plane = 0;
};

/** A switch (Button or TurretSwitch) a platform links to. */
struct SwitchRef {
    std::int32_t x = 0, y = 0;
    std::uint8_t tag = 0;
};

struct CollapsingContext {
    std::uint8_t zone_25e = 0, zone_25f = 0;   // the Zone's draw groups
    std::uint16_t zone_242 = 0, zone_244 = 0;  // the Zone's foreground layers
    std::int32_t in_editor = 0;
    std::int32_t scene_4c34dc = 0;
    std::int32_t scene_4c3404 = 0;
    bool has_debug = false;                    // the DebugMode static
    std::uint8_t debug_flag = 0;
    bool has_wrap = false;
    std::int32_t wrap_74 = 0, wrap_78 = 0;
    bool has_button = false, has_turret = false;   // the Button and TurretSwitch statics
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t shl(std::int32_t v, int n) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) << n);
}
inline std::int32_t w76(const CollapsingContext& c) { return static_cast<std::int16_t>(c.wrap_74 >> 16); }
inline std::int32_t w7a(const CollapsingContext& c) { return static_cast<std::int16_t>(c.wrap_78 >> 16); }
// x86's arithmetic shift by cl: the count masked to 5 bits.
inline std::int32_t sar(std::int32_t v, std::uint8_t n) { return v >> (n & 31); }
// (width or height) in tiles > 0, as the original tests it (the value's top bits, signed).
inline bool any_tiles(std::int32_t size) { return static_cast<std::int32_t>(size & 0xfff00000u)>0; }
}  // namespace detail

template <class Engine>
inline void read_tiles(CollapsingEntity& e, Engine& eng) {
    using namespace detail;
    const std::int32_t tx = (e.origin_x >> 20)-(e.size_x >> 21);
    const std::int32_t ty = (e.origin_y >> 20)-(e.size_y >> 21);
    if (any_tiles(e.size_y)) {
        for (std::int32_t j = 0; j<(e.size_y >> 20); ++j) {
            if (!any_tiles(e.size_x)) continue;
            for (std::int32_t i = 0; i<(e.size_x >> 20); ++i) {
                const std::uint16_t t = eng.get_tile(e.target_layer, add(i, tx), add(j, ty));
                e.tiles[(e.size_x >> 20)*j+i] = t;
            }
        }
    }
    const std::uint16_t hw = static_cast<std::uint16_t>(e.size_x >> 17), hh = static_cast<std::uint16_t>(e.size_y >> 17);
    e.hitbox.right = static_cast<std::int16_t>(hw);
    e.hitbox.left = static_cast<std::int16_t>(-hw);
    e.hitbox.bottom = static_cast<std::int16_t>(hh);
    e.hitbox.top = static_cast<std::int16_t>(0xfff0-hh);
}

template <class Engine>
inline void write_tiles(CollapsingEntity& e, const CollapsingContext& c, Engine& eng, bool wrapped) {
    using namespace detail;
    const std::int32_t tx = (e.origin_x >> 20)-(e.size_x >> 21);
    const std::int32_t ty = (e.origin_y >> 20)-(e.size_y >> 21);
    if (!any_tiles(e.size_y)) return;
    for (std::int32_t j = 0; j<(e.size_y >> 20); ++j) {
        if (!any_tiles(e.size_x)) continue;
        for (std::int32_t i = 0; i<(e.size_x >> 20); ++i) {
            const std::uint16_t t = e.tiles[(e.size_x >> 20)*j+i];
            const std::int32_t y = wrapped ? add(add(w76(c)/16, j), ty) : add(j, ty);
            eng.set_tile(e.target_layer, add(i, tx), y, t);
        }
    }
}

// the switches with the platform's tag linked; its update range covers them.
template <class Engine>
inline void setup(CollapsingEntity& e, const CollapsingContext& c, Engine& eng) {
    using namespace detail;
    if (e.button_tag<=0) return;
    auto link = [&](SwitchRef& b) {
        if (static_cast<std::int32_t>(b.tag)!=e.button_tag) return;
        eng.link_switch(e, b);
        std::int32_t d = sub(e.x, b.x);
        if (d<0) d = sub(b.x, e.x);
        d = add(d, 0x800000);
        if (e.update_range_x<d) e.update_range_x = d;
        d = sub(e.y, b.y);
        if (d<0) d = sub(b.y, e.y);
        d = add(d, 0x800000);
        if (e.update_range_y<d) e.update_range_y = d;
    };
    if (c.has_button) eng.for_each_switch(0, link);
    if (c.has_turret) eng.for_each_switch(1, link);
}

template <class Engine>
inline void create(CollapsingEntity& e, const void* data, const CollapsingStatic&, const CollapsingContext& c, Engine& eng) {
    using namespace detail;
    e.visible = 1;
    e.draw_group = c.zone_25e;
    e.draw_fx |= 1;
    e.origin_x = e.x;
    e.origin_y = e.y;
    if (c.in_editor!=0) return;
    e.x = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.x) & 0xfff80000u);
    e.y = static_cast<std::int32_t>(static_cast<std::uint32_t>(e.y) & 0xfff80000u);
    e.draw_group = c.zone_25f;
    if (c.scene_4c34dc!=0) {
        if (e.target_layer==0) {
            e.target_layer = c.zone_242;
            e.draw_group = c.zone_25e;
        } else {
            e.target_layer = c.zone_244;
            e.draw_group = c.zone_25f;
        }
    } else {
        e.draw_group = eng.layer_draw_group(e.target_layer);
    }
    if (data) {
        const std::int32_t* v = static_cast<const std::int32_t*>(data);
        e.size_x = v[0];
        e.size_y = v[1];
    }
    e.wrap_flag = 0;
    e.setup_done = 0;
    e.fall_factor = 1.0f;
    if (e.button_tag>0) {
        if (eng.in_folder("3K_ICZ1")||eng.in_folder("3K_ICZ2")||eng.in_folder("3K_HPZ")||eng.in_folder("BR5_3K_ICZ2")) {
            e.fall_factor = 0.5f;
        } else if (eng.in_folder("3K_LBZ1")||eng.in_folder("3K_LBZ2")||eng.in_folder("BR6_3K_LBZ2")) {
            if (e.event_only==0) e.fall_factor = 0.5f;
        }
    } else {
        if (eng.in_folder("3K_LBZ1")||eng.in_folder("3K_LBZ2")||eng.in_folder("BR6_3K_LBZ2")) {
            e.fall_factor = 1.5f;
        } else if (eng.in_folder("3K_AIZ1")||eng.in_folder("3K_AIZ2")||eng.in_folder("BR1_3K_AIZ2")) {
            e.fall_factor = e.shift==0 ? 0.75f : 1.25f;
        }
    }
    if (c.has_wrap&&e.y<=add(c.wrap_78/2, c.wrap_78)) e.wrap_flag = 1;
    e.active = 4;
    e.update_range_x = 0x800000;
    e.update_range_y = 0x800000;
    read_tiles(e, eng);
    if (e.wrap_flag) {
        e.draw_group = eng.layer_draw_group(e.target_layer);
        write_tiles(e, c, eng, true);
    }
    std::uint64_t st = kStateLeft;
    switch (e.type) {
        case 1: st = kStateRight; break;
        case 2: st = kStateType2; break;
        case 3: st = kStateType3; break;
        case 4: st = kStateType4; break;
        case 5:
        case 6: st = kStateType5; break;
        case 7: st = kStateType7; break;
        case 8: st = kStateType8; break;
        case 9: st = kStateType9; break;
        default: break;
    }
    state_set(e.state, st);
}

// One piece per tile, row by row; waits(column, row) is its time, and done(piece) what follows.
template <class Engine, class Waits, class Done>
inline void make_pieces(CollapsingEntity& e, Engine& eng, Waits waits, Done done) {
    using namespace detail;
    const std::int32_t tx = (e.x >> 20)-(e.size_x >> 21);
    const std::int32_t ty = (e.y >> 20)-(e.size_y >> 21);
    std::int32_t px = add(sub(e.x, e.size_x >> 1), 0x80000);
    std::int32_t py = add(sub(e.y, e.size_y >> 1), 0x80000);
    int k = 0;
    if (!any_tiles(e.size_y)) return;
    for (std::int32_t j = 0; j<(e.size_y >> 20); ++j) {
        if (any_tiles(e.size_x)) {
            for (std::int32_t i = 0; i<(e.size_x >> 20); ++i) {
                PieceEntity& p = eng.create_piece(e, px, py);
                px = add(px, 0x100000);
                p.layer = e.target_layer;
                p.tile = e.tiles[k++];
                p.wrap_flag = e.wrap_flag;
                p.draw_group = e.draw_group;
                p.tile_x = add(i, tx);
                p.tile_y = add(j, ty);
                p.timer = waits(i, j);
                done(p);
            }
        }
        px = sub(px, e.size_x);
        py = add(py, 0x100000);
    }
}
template <class Engine>
inline void collapse(CollapsingEntity& e, const CollapsingContext&, Engine& eng, bool right) {
    using namespace detail;
    make_pieces(e, eng, [&](std::int32_t i, std::int32_t j) {
        const std::int32_t col = right ? sub(sar(e.size_x, e.shift) >> 20, sar(i, e.shift)) : sar(i, e.shift);
        const std::int32_t n = add(sub(add(col, col), sar(j, e.shift)), e.size_y >> 20);
        return static_cast<std::int32_t>(static_cast<float>(add(add(n, n), n))*e.fall_factor);
    }, [&](PieceEntity& p) { eng.piece_done(p); });
}
template <class Engine>
inline void collapse_middle(CollapsingEntity& e, Engine& eng) {
    using namespace detail;
    const std::int32_t columns = sar(e.size_x, e.shift) >> 20, rows = sar(e.size_y, e.shift) >> 20, middle = columns >> 1;
    make_pieces(e, eng, [&](std::int32_t i, std::int32_t j) {
        const std::int32_t column = sar(i, e.shift), away = column<middle ? middle-column : column-middle;
        const std::int32_t n = add(sub(add(away, away), sar(j, e.shift)), rows);
        std::int32_t wait = add(add(n, n), n);
        if (!(columns & 1)&&column<middle) wait -= 6;   // the two in the middle of an even number go together
        return static_cast<std::int32_t>(static_cast<float>(wait)*e.fall_factor);
    }, [&](PieceEntity& p) { eng.piece_done(p); });
}
// the tiles are gone at once.
template <class Engine>
inline void collapse_gone(CollapsingEntity& e, Engine& eng) {
    make_pieces(e, eng, [](std::int32_t, std::int32_t) { return 0; }, [&](PieceEntity& p) { eng.piece_gone(p); });
}

template <class Engine>
inline void update(CollapsingEntity& e, const CollapsingStatic& s, const CollapsingContext& c, Engine& eng) {
    e.visible = c.has_debug&&c.debug_flag!=0 ? 1 : 0;
    if (e.setup_done==0) {
        setup(e, c, eng);
        e.setup_done = 1;
    }
    if (e.active==2) {
        if (eng.check_on_screen(e)) return;
        write_tiles(e, c, eng, false);
        if (e.wrap_flag) write_tiles(e, c, eng, true);
        e.active = 4;
        return;
    }
    bool breaks = false;
    if (e.timer==0) {
        e.direction = 0;
        eng.for_each_player([&](auto& p) {
            CollapsingPlayer& q = eng.fields(p);
            if (eng.check_platform(p, e, &e.hitbox)!=1) return true;
            if (e.mighty_only!=0&&!(q.character==0x10&&q.state==kHammerDrop)) return true;
            if (q.sidekick!=0||q.on_ground!=1||q.collision_mode!=0||e.event_only!=0||e.delay>=0xffff) return true;
            e.stood_pos = q.x;
            if (q.character==0x10&&q.field_2c4>1) {
                eng.break_loop();
                breaks = true;
                return false;
            }
            return true;
        });
        if (!breaks) {
            if (e.stood_pos!=0) {
                e.timer = e.delay;
                if (e.timer==0) breaks = true;
            }
        }
    } else {
        eng.for_each_player([&](auto& p) {
            CollapsingPlayer& q = eng.fields(p);
            if (eng.check_platform(p, e, &e.hitbox)==1&&q.character==0x10&&q.field_2c4>1) {
                eng.break_loop();
                breaks = true;
                return false;
            }
            return true;
        });
        if (!breaks) {
            --e.timer;
            if (e.timer<=0) breaks = true;
        }
    }
    if (breaks&&e.type!=8) {
        state_run(e.state, e, eng);
        eng.play_sfx(s.sfx);
        if (e.respawn!=0) {
            e.timer = 0;
            e.stood_pos = 0;
            e.active = 2;
        } else {
            eng.destroy(e);   // leaves a blank entity
        }
    }
    if (e.event_only!=0) {
        const int n = eng.switch_count(e);
        if (n==0) return;
        bool any = false;
        for (int i = 0; i<n; ++i) any = any||eng.switch_value(e, i)!=0;
        if (any) {
            e.timer = e.delay;
            e.event_only = 0;
        }
    }
}

// the outline and the TicMarks at its corners.
template <class Engine>
inline void draw(CollapsingEntity& e, const CollapsingStatic& s, Engine& eng) {
    using namespace detail;
    const std::int32_t x0 = sub(e.x, e.size_x >> 1), y0 = sub(e.y, e.size_y >> 1);
    const std::int32_t xl = sub(x0, 0x10000), yt = sub(y0, 0x10000);
    const std::int32_t xr = add(x0, e.size_x), yb = add(y0, e.size_y);
    eng.draw_line(xl, yt, sub(xr, 0x10000), yt, 0xe0e0e0, 0, 0, false);
    eng.draw_line(xl, yb, xr, yb, 0xe0e0e0, 0, 0, false);
    eng.draw_line(xl, yt, xl, yb, 0xe0e0e0, 0, 0, false);
    eng.draw_line(xr, yt, xr, yb, 0xe0e0e0, 0, 0, false);
    std::int32_t x = x0, y = y0;
    e.direction = 0;
    eng.draw_tic(s, e, x, y);
    x = add(x, e.size_x);
    e.direction = 1;
    eng.draw_tic(s, e, x, y);
    y = add(y, e.size_y);
    e.direction = 3;
    eng.draw_tic(s, e, x, y);
    x = sub(x, e.size_x);
    e.direction = 2;
    eng.draw_tic(s, e, x, y);
}

inline void static_load(CollapsingStatic& s) {
    s = CollapsingStatic{};
    s.frames = 0xffff;
    s.sfx = 0xffff;
    const std::int32_t t[8] = {0x1c, 8, 0x10, 0, 4, 0x14, 0x18, 0xc};
    for (int i = 0; i<8; ++i) s.table[i] = t[i];
}

template <class Engine>
inline void stage_load(CollapsingStatic& s, const CollapsingContext& c, Engine& eng) {
    s.frames = eng.load_frames("Global/TicMark.bin");
    eng.set_tic_animation(s.frames);
    s.sfx = eng.get_sfx(c.scene_4c3404>=4 ? "Stage/LedgeBreak3.wav" : "Stage/LedgeBreak.wav");
}

// ---- BreakableWall as a piece ----

template <class Engine>
inline void piece_create(PieceEntity& p, std::int64_t data, const CollapsingContext& c, Engine& eng) {
    p.start_x = p.x;
    p.start_y = p.y;
    p.gravity = 0x3800;
    if (c.in_editor==1) {
        p.visible = 1;
        p.draw_fx |= 1;
        p.draw_group = c.zone_25f;
        return;
    }
    if (data==0) return;
    p.visible = 1;
    p.update_range_x = 0x100000;
    p.update_range_y = 0x100000;
    p.draw_fx = p.vel_x==0 ? 1 : 3;
    p.active = 2;
    p.spin = eng.rand(-8, 8);
    if (data==1) {
        state_set(p.state, kPieceFall);
        state_set(p.draw_state, kPieceDraw);
    } else {
        p.update_range_x = detail::shl(p.update_range_x, 2);
        p.update_range_y = detail::shl(p.update_range_y, 2);
        state_set(p.state, kPieceWait);
        state_set(p.draw_state, 0);
    }
}

namespace detail {
// The piece's tile row at the ScreenWrap's offset.
inline std::int32_t wrapped_row(const PieceEntity& p, const CollapsingContext& c) {
    const std::int16_t ty = static_cast<std::int16_t>(p.tile_y);
    if (p.y<=w7a(c)) return static_cast<std::int16_t>(ty+w76(c)/16);
    if (p.y<w76(c)) return ty;
    return static_cast<std::int16_t>(ty-w76(c)/16);
}
template <class Engine>
inline void clear_tile(PieceEntity& p, const CollapsingContext& c, Engine& eng) {
    const std::int32_t tx = static_cast<std::int16_t>(p.tile_x), ty = static_cast<std::int16_t>(p.tile_y);
    eng.set_tile(p.layer, tx, ty, 0xffff);
    if (p.wrap_flag!=0) eng.set_tile(p.layer, tx, wrapped_row(p, c), 0xffff);
}
}  // namespace detail

template <class Engine>
inline void piece_wait(PieceEntity& p, const PieceStatic& s, const CollapsingContext& c, Engine& eng) {
    --p.timer;
    if (p.timer>0) {
        if (eng.piece_on_screen(p)) return;
        detail::clear_tile(p, c, eng);
        eng.piece_destroy(p);
        return;
    }
    detail::clear_tile(p, c, eng);
    if (p.draw_group<c.zone_25e&&s.far_plane!=0xffff) eng.set_tile(s.far_plane, p.tile_x, p.tile_y, 0xffff);
    state_set(p.state, kPieceFall);
    state_set(p.draw_state, kPieceDraw);
}

template <class Engine>
inline void piece_fall(PieceEntity& p, const CollapsingContext& c, Engine& eng) {
    using namespace detail;
    p.x = add(p.x, p.vel_x);
    p.y = add(p.y, p.vel_y);
    p.vel_y = add(p.vel_y, p.gravity);
    if (p.vel_x!=0) p.rotation = add(p.rotation, p.spin);
    if (p.draw_group<c.zone_25e) {
        ++p.timer;
        if (p.timer!=0x78) return;
    } else if (eng.piece_on_screen(p)) {
        return;
    }
    eng.piece_destroy(p);
}

template <class Engine>
inline void piece_draw_tile(PieceEntity& p, Engine& eng) {
    p.angle = p.rotation;
    eng.draw_tile(p, p.tile, nullptr);
}

template <class Engine>
inline void piece_update(PieceEntity& p, Engine& eng) {
    state_run(p.state, p, eng);
}

template <class P, class Engine>
inline void piece_draw(P& p, const CollapsingContext& c, Engine& eng) {
    using namespace detail;
    state_run(p.draw_state, p, eng);
    if (p.wrap_flag==0) return;
    const std::int32_t sx = p.start_x, sy = p.start_y;
    std::int32_t y = sy;
    if (c.has_wrap) {
        p.start_y = add(p.start_y, c.wrap_74);
        y = p.start_y;
    }
    const std::int32_t px = add(sub(sx, shl(p.size_x, 19)), 0x80000);
    std::int32_t py = add(sub(y, shl(p.size_y, 19)), 0x80000);
    for (std::int32_t j = 0; j<p.size_y; ++j) {
        std::int32_t x = px;
        for (std::int32_t i = 0; i<p.size_x; ++i) {
            const std::int32_t ty = c.has_wrap ? sub(py, c.wrap_74) >> 20 : py >> 20;
            eng.draw_wall_tic(p, x, py);
            const std::uint16_t t = eng.get_tile(p.layer, x >> 20, ty);
            const std::int32_t pos[2] = {x, py};
            eng.draw_tile(p, t, pos);
            x = add(x, 0x100000);
        }
        py = add(py, 0x100000);
    }
    p.start_x = sx;
    p.start_y = sy;
}

}  // namespace s3k_collapsing_platform
