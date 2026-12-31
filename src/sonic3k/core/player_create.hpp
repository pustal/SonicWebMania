// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>
#include "player_state_air.hpp"

namespace s3k_player_create {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t STATE_GROUND = 0x1ea160;
constexpr std::uint64_t STATE_INPUT_P1 = 0x1e42a0, STATE_AI_CATCH_UP = 0x1e4110;
constexpr std::uint64_t STATE_1EBEC0 = 0x1ebec0;
constexpr std::uint64_t ABILITY_SONIC = 0x1dbdc0, ABILITY_TAILS = 0x1dc370, ABILITY_KNUCKLES = 0x1dbb80,
                        ABILITY_AMY = 0x1db9d0;
constexpr std::uint64_t STATE_2D8_SONIC = 0x1dddb0;

struct CreatePlayer {
    std::int32_t y = 0;
    std::int32_t scale_x = 0, scale_y = 0;
    std::int32_t scene_value = 0;
    std::uint8_t field_54 = 0;
    std::uint8_t draw_group = 0;
    std::uint8_t collision_layers = 0;
    std::uint8_t field_5b = 0;
    std::uint8_t visible = 0;
    std::int32_t field_cc = 0;
    std::int32_t rings = 0;
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t field_dc = 0;
    std::int32_t next_life_score = 0;
    std::int32_t field_e4 = 0;
    std::uint8_t shield = 0;
    StateSlot state;
    std::int32_t field_178 = 0, field_17c = 0, field_180 = 0;
    std::uint16_t sprite_set = 0;
    std::uint16_t tail_sprite_set = 0;
    std::uint16_t slot = 0;
    std::int32_t character_id = 0;
    std::int32_t sidekick = 0;
    std::int32_t field_214 = 0;
    std::int32_t field_254 = 0, field_258 = 0, field_25c = 0, field_260 = 0, field_264 = 0;
    std::int32_t field_268 = 0;
    StateSlot input;
    std::uint8_t controller = 0;
    StateSlot ability;
    StateSlot slot_2d8;
    std::int32_t field_36c = 0;
    StateSlot saved_input;
};

struct CreateContext {
    std::int32_t settings_2c = 0;
    std::uint16_t settings_26 = 0;
    std::int32_t game_mode = 0;           // scene +0
    std::uint8_t scene_flags = 0;
    std::uint8_t scene_c2cb4 = 0;
    std::int32_t scene_4c34a8 = 0;
    std::int32_t scene_4c3410 = 0;
    std::uint8_t byte_8c92 = 0;
    std::uint64_t qword_9178 = 0;
    std::uint8_t zone_240 = 0, zone_260 = 0;
    std::uint16_t sprite_sonic = 0, sprite_tails = 0, sprite_tails_tail = 0, sprite_knuckles = 0,
                  sprite_amy = 0;
    std::int32_t saved_rings = 0;
    std::int32_t saved_1228 = 0;
    std::int32_t saved_flags = 0;
    std::int32_t saved_lives = 0, saved_score = 0, saved_next_life = 0;
    std::int32_t (*sticks)[18] = nullptr;
};

template <class E>
void create(CreatePlayer& p, CreateContext& c, E& e) {
    if (c.settings_2c==1) {
        e.set_animation(c.sprite_sonic, 0, p, true, 0);
        p.character_id = 1;
        return;
    }
    p.field_cc = c.byte_8c92;
    p.slot = e.entity_slot(p);
    const bool ability = !(c.game_mode==3 && (c.scene_flags&8)==0);
    auto add_y = [&](int px) {
        p.y = static_cast<std::int32_t>(static_cast<std::uint32_t>(p.y)+(static_cast<std::uint32_t>(px)<<16));
    };
    if (p.character_id==2) {
        p.sprite_set = c.sprite_tails;
        p.tail_sprite_set = c.sprite_tails_tail;
        p.field_214 = 0x10000;
        state_set(p.ability, ABILITY_TAILS);   // always, also in competition
        add_y(4);
        p.field_268 = 0x100000;
    } else if (p.character_id==4) {
        p.tail_sprite_set = 0xffff;
        p.sprite_set = c.sprite_knuckles;
        p.field_214 = 0x50000;
        if (ability) state_set(p.ability, ABILITY_KNUCKLES);
        p.field_268 = 0x140000;
    } else if (p.character_id==8) {
        p.tail_sprite_set = 0xffff;
        p.sprite_set = c.sprite_amy;
        p.field_214 = 0x20000;
        if (ability) state_set(p.ability, ABILITY_AMY);
        p.field_268 = 0x110000;
        if (c.qword_9178!=0) add_y(3);
    } else {
        p.tail_sprite_set = 0xffff;
        p.sprite_set = c.sprite_sonic;
        p.field_214 = 0x50000;
        if (ability) state_set(p.ability, ABILITY_SONIC);
        p.field_268 = 0x140000;
        if (c.scene_c2cb4&4) {
            state_set(p.slot_2d8, STATE_2D8_SONIC);
            for (int i = 0; i<4; ++i) e.copy_frame(p.sprite_set, 0xd, i+1, 0x4b, i);
            for (int i = 0; i<4; ++i) e.copy_frame(p.sprite_set, 0xe, i+1, 0x4c, i);
        }
    }
    p.field_258 = 0x50000;
    p.field_25c = 0;
    p.field_254 = 0xa0000;
    p.field_260 = -0x50000;
    p.field_264 = -0xa0000;
    p.field_54 = 2;
    p.scene_value = c.scene_4c34a8;
    p.visible = 1;
    p.draw_group = c.zone_260;
    p.scale_x = 0x200;
    p.scale_y = 0x200;
    if (c.scene_4c3410!=2) state_set(p.state, STATE_GROUND);
    p.sidekick = 0;
    p.controller = static_cast<std::uint8_t>(p.slot+1);
    const std::uint16_t second = c.settings_26;
    if (second!=0 && c.game_mode!=3) {
        if (!(second==1 && c.game_mode==2)) {
            e.assign_input(p.controller, -1);
            state_set(p.input, STATE_AI_CATCH_UP);
            p.sidekick = 1;
        }
    } else {
        state_set(p.input, STATE_INPUT_P1);
    }
    c.sticks[p.controller][15] = 0x3e99999a;
    p.rings = c.saved_rings;
    p.field_dc = c.saved_1228;
    c.saved_rings = 0;
    c.saved_1228 = 100;
    p.field_e4 = static_cast<std::int32_t>((static_cast<std::uint32_t>(c.saved_flags)>>6)&1);
    c.saved_flags &= 0xbf;
    if (c.saved_flags>=0x80) {
        state_set(p.state, STATE_1EBEC0);
        c.saved_flags &= 0x7f;
    }
    if (c.saved_flags>=5) c.saved_flags %= 5;
    if (c.saved_flags!=0) {
        p.shield = static_cast<std::uint8_t>(c.saved_flags);
        e.restore_shield(p);
    }
    c.saved_flags = 0;
    std::int32_t next;
    if (c.game_mode==3) {
        p.score = 0;
        next = 50000;
    } else if (c.game_mode==2) {
        p.lives = 1;
        p.score = 0;
        next = 50000;
    } else {
        p.lives = c.saved_lives;
        p.score = c.saved_score;
        next = c.saved_next_life;
    }
    p.next_life_score = next;
    if (next<=p.score) {
        do next = static_cast<std::int32_t>(static_cast<std::uint32_t>(next)+50000u);
        while (next<=p.score);
        p.next_life_score = next;
    }
    p.collision_layers = c.zone_240;
    p.field_5b = 3;
    e.set_animation(p.sprite_set, 0, p, true, 0);
    e.update_physics(p);
    if (p.field_36c==0) {
        p.field_178 = 0x60000;
        p.field_17c = 0xa0000;
    } else {
        p.field_178 = 0x40000;
        p.field_17c = 0x60000;
    }
    p.field_180 = 0xc0000;
    p.saved_input = p.input;
}

}  // namespace s3k_player_create
