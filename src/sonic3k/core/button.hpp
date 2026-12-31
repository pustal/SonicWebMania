// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_button {

struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct ButtonEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::int32_t interaction = 0;
    std::uint8_t active = 0;
    std::uint8_t direction = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t draw_fx = 0;
    std::uint8_t visible = 0;
    std::int32_t type = 0;
    std::int32_t walk_onto = 0;
    std::uint8_t tag = 0;
    std::int32_t pressed = 0;
    std::int32_t toggle = 0;
    std::int32_t just_pressed = 0;
    std::int32_t was_pressed = 0;
    std::int32_t held = 0;
    std::int32_t offset = 0;
    Box hitbox;
    std::int32_t plate_frame = 0;
    std::int32_t silent = 0;
    std::int32_t light = 0;
};

/** The parts of a player a floor button reads and sets; the rest is the engine's (keep, put_back). */
struct ButtonPlayer {
    std::int32_t x = 0, y = 0;
    std::int32_t angle = 0;
};

struct ButtonStatic {
    Box floor{-16, 8, 16, 3};
    Box wall{-3, -16, 8, 16};
    std::int32_t travel = 0x80000;
    std::int32_t back = 0x50000;
    std::int32_t edge = 13;
};

struct ButtonContext {
    bool in_editor = false;
    std::uint8_t draw_group = 0;
};

namespace detail {
inline std::int32_t add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
inline std::int32_t sub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
inline std::int32_t whole(std::int32_t a) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)&0xffff0000u); }
inline std::int32_t pixels(std::int16_t a) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(a)<<16); }
inline std::int16_t s16(std::int32_t a) { return static_cast<std::int16_t>(a); }
}  // namespace detail

template <class Engine>
inline void create(ButtonEntity& e, const ButtonStatic& s, const ButtonContext& c, Engine& engine) {
    e.draw_fx = 1;
    if (c.in_editor) return;
    if (e.type>=0&&e.type<=3) {
        constexpr std::uint8_t direction[4] = {0, 2, 0, 1};
        const bool wall = e.type>=2;
        e.direction = direction[e.type];
        engine.set_animation(e, 0, wall ? 1 : 0, 0);
        engine.set_animation(e, 1, wall ? 1 : 0, 1);
        e.hitbox = wall ? s.wall : s.floor;
    }
    e.active = 4;
    e.update_range_x = 0x200000;
    e.update_range_y = 0x200000;
    e.visible = 1;
    e.draw_group = c.draw_group;
    e.light = 0;
}

/** A button fully down. Engine: play_sfx(). */
template <class Engine>
inline void press(ButtonEntity& e, Engine& engine) {
    if (e.held==0) {
        if (e.silent==0) engine.play_sfx();
        e.toggle ^= 1;
        e.just_pressed = 1;
        e.was_pressed = 1;
    }
    e.held = 1;
    e.pressed = 1;
}

template <class Engine>
inline void check(ButtonEntity& e, const ButtonStatic& s, Engine& engine) {
    using namespace detail;
    const int type = e.type;
    const bool vertical = type<2;
    const bool forward = type==0||type==2;    // the way counts up
    const std::int32_t full = forward ? s.travel : sub(0, s.travel);
    const std::int16_t travel_px = s16(s.travel>>16);
    const int side = type==0 ? 1 : type==1 ? 4 : type==2 ? 3 : 2;
    std::int32_t last = e.offset;
    if (type==0) {
        e.offset = sub(e.offset, s.back);
        if (e.offset<0) e.offset = 0;
    } else {
        e.offset = 0;
    }
    engine.for_each_player([&](ButtonPlayer& p) {
        const std::int32_t way = last>>16;
        Box& h = e.hitbox;
        switch (type) {
            case 0: h.top = s16(way-s.edge); h.bottom = s16(h.top+32); break;
            case 1: h.top = s16(-way-1-s.edge); h.bottom = s16(h.top+32); break;
            case 2: h.right = s16(s.edge-way+1); h.left = s16(h.right-16); break;
            default: h.right = s16(s.edge+way); h.left = s16(h.right-16); break;
        }
        bool counts = true;
        if (e.walk_onto!=1) {
            engine.keep(p);
            counts = engine.solid(p, e, h)==side;
            if (counts) engine.put_back(p);
        }
        if (counts) {
            const std::int32_t before = e.offset;
            bool down;
            if (type==0) {
                h.top = s16(h.top-way+travel_px);
                Box wider = h;
                wider.left = s16(wider.left-1);
                down = engine.lands(p, e, wider);
            } else {
                if (type==1) h.top = s16(h.top+way+travel_px);
                else if (type==2) h.right = s16(h.right+way-travel_px-1);
                else h.right = s16(h.right-way-travel_px);
                down = engine.solid(p, e, h)==side;
            }
            if (down) {
                e.offset = full;
            } else {
                std::int32_t& at = vertical ? e.y : e.x;
                const std::int32_t shift = type==0||type==3 ? sub(0, s.travel) : s.travel;
                at = add(at, shift);
                if (engine.touch(p, e, h)) {
                    const Box body = engine.player_hitbox(p);
                    std::int32_t way_to;
                    if (type==0) way_to = sub(add(add(whole(p.y), pixels(body.bottom)), s.back), e.y);
                    else if (type==1) way_to = sub(add(sub(pixels(body.top), s.back), whole(p.y)), e.y);
                    else if (type==2) way_to = add(e.x, sub(sub(s.back, pixels(body.left)), whole(p.x)));
                    else way_to = sub(sub(sub(e.x, pixels(body.right)), s.back), whole(p.x));
                    if (forward) e.offset = way_to>full ? full : way_to<0 ? 0 : way_to;
                    else e.offset = way_to<full ? full : way_to>0 ? 0 : way_to;
                    e.offset = whole(e.offset);
                }
                at = sub(at, shift);
            }
            if (e.offset==full) {
                if (type==0) {
                    engine.solid(p, e, h);
                    p.angle = 0;
                }
                press(e, engine);
            }
            if (forward ? before>e.offset : before<e.offset) e.offset = before;
        }
        if (e.offset!=0) last = e.offset;
    });
    if (type==3) {
        e.hitbox.right = s16((e.offset>>16)+s.edge);
        e.hitbox.left = s16(e.hitbox.right-16);
    }
}

/** Update. */
template <class Engine>
inline void update(ButtonEntity& e, const ButtonStatic& s, Engine& engine) {
    e.pressed = 0;
    e.just_pressed = 0;
    if (e.interaction!=0&&e.type>=0&&e.type<=3) check(e, s, engine);
    if (e.pressed==0) e.held = 0;
    e.plate_frame = e.pressed+1;
}

/** Draw. Engine: draw(part, x, y). */
template <class Engine>
inline void draw(const ButtonEntity& e, Engine& engine) {
    const bool wall = e.type>=2;
    engine.draw(0, wall ? detail::sub(e.x, e.offset) : e.x, wall ? e.y : detail::add(e.y, e.offset));
    engine.draw(1, e.x, e.y);
}

struct ModifierEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t update_range_x = 0, update_range_y = 0;
    std::uint8_t active = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t visible = 0;
    std::int32_t origin_x = 0, origin_y = 0;
    std::int32_t range_x = 0, range_y = 0;
    std::int32_t activated = 0;
    std::int32_t time = 0;
    std::int32_t count = 0;
    std::int32_t step_x = 0, step_y = 0;
    std::int32_t timer = 0;
    std::int32_t parameter = 0;
};

/** Create, outside the editor. */
inline void modifier_create(ModifierEntity& e, bool in_editor, std::uint8_t draw_group) {
    if (in_editor) {
        e.update_range_x = 0x80000;
        e.update_range_y = 0x80000;
        return;
    }
    e.draw_group = draw_group;
    e.x &= ~0x7ffff;
    e.y &= ~0x7ffff;
    e.active = e.update_range_x<0||e.update_range_y<0 ? 2 : 4;
}

template <class Engine>
inline bool modifier_update(ModifierEntity& e, bool debug_mode, Engine& engine) {
    using detail::s16;
    e.x &= ~0xfffff;
    e.y &= ~0xfffff;
    e.visible = debug_mode ? 1 : 0;
    if (e.activated==0) return true;
    e.active = 2;
    e.timer = detail::sub(e.timer, 1);
    if (e.timer>0) return true;
    const int x = s16(e.x>>16)/16, y = s16(e.y>>16)/16;
    for (int pair = 0; pair<2; ++pair) {
        if (!engine.has_layer(e, pair, false)) continue;
        if (engine.has_layer(e, pair, true)) {
            const int src = engine.layer(e, pair, true), dst = engine.layer(e, pair, false);
            const int src_x = e.origin_x<0 ? x : s16(e.origin_x>>16), src_y = e.origin_y<0 ? y : s16(e.origin_y>>16);
            const int w = e.range_x>0 ? s16(e.range_x>>16) : s16(engine.layer_width(src));
            const int h = e.range_y>0 ? s16(e.range_y>>16) : s16(engine.layer_height(src));
            engine.copy(dst, x, y, src, src_x, src_y, w, h);
        } else {
            const int dst = engine.layer(e, pair, false);
            for (int row = 0; row<s16(e.range_y>>16); ++row)
                for (int column = 0; column<s16(e.range_x>>16); ++column) engine.clear(dst, x+column, y+row);
        }
    }
    auto step = [](std::int32_t& v, std::int32_t by) {    // the whole part alone
        v = static_cast<std::int32_t>(static_cast<std::uint32_t>(v)+(static_cast<std::uint32_t>(by)&0xffff0000u));
    };
    step(e.origin_x, e.step_x);
    step(e.origin_y, e.step_y);
    e.count = detail::sub(e.count, 1);
    e.timer = e.time;
    if (e.count>0) return true;
    engine.destroy(e);
    return false;
}

template <class Engine>
inline void setup_buttons(std::int32_t& done, Engine& engine) {
    if (done!=0) return;
    engine.for_each_button([&](std::int32_t just_pressed) {
        if (just_pressed!=1) return;
        done = 1;
        engine.shake();
        engine.play_wall();
        engine.activate(1);
        engine.move_water(1560<<16, 0x10000);
    });
}

/** Its first frame: the parameter of the modifiers (all) Knuckles starts with, 0 for the others. */
inline std::int32_t setup_start_parameter(int character, int act) { return character==4 ? act==0 ? 1 : 3 : 0; }

}  // namespace s3k_button
