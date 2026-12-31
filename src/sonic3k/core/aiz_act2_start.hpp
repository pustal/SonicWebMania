// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

#include "player_state_air.hpp"

namespace s3k_aiz_act2 {

using s3k_player::StateSlot;
using s3k_player::state_set;

constexpr std::uint64_t kPlayerGround = 0x1ea160;

/** The BoundsMarker's part. */
struct StartMarker {
    std::uint8_t type = 0;
    std::int32_t deactivated = 0;
    std::int32_t parameter = 0;
};

struct StartPlayer {
    std::uint8_t direction = 0;
    StateSlot state;
    std::uint64_t camera = 0;
    std::uint16_t player_id = 0;
};

/** The TitleCard's part. */
struct StartCard {
    std::uint8_t act_id = 0;
};

struct Context {
    std::int32_t* next_act = nullptr;
    std::uint8_t* results = nullptr;
    std::uint16_t* checkpoint = nullptr;
    std::int32_t* camera_t = nullptr;
    std::int32_t* camera_b = nullptr;
    std::int32_t* player_b = nullptr;
    std::int32_t* set_bounds = nullptr;
    std::int32_t* card_mode = nullptr;
    std::int32_t* act_reset = nullptr;
    std::int32_t* act_transfer = nullptr;
    std::int32_t* music_258 = nullptr;
};

template <class Engine>
inline void act2_start(const Context& c, Engine& eng) {
    *c.next_act = 0;
    eng.for_each_active_marker([&](StartMarker& m) {
        if (m.parameter==1) {
            int i = 0;
            eng.for_each_player([&] { c.camera_t[i++] = 0; });
        }
        if (m.type==3) m.deactivated = 1;
    });
    c.checkpoint[0] = 0;
    *c.results = 0;
    eng.for_each_active_player([&](StartPlayer& p) {
        p.direction = 0;
        state_set(p.state, kPlayerGround);
        eng.restore_input(p);
        if (p.camera!=0) state_set(eng.camera_state(p.camera), 0);
        c.checkpoint[p.player_id] = 0;
        c.camera_b[p.player_id] = eng.layer_height()<<4;
        c.player_b[p.player_id] =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(c.camera_b[p.player_id])<<16);
    });
    *c.set_bounds = 1;
    *c.card_mode = 1;
    *c.act_reset = 0;
    *c.next_act = 0;
    StartCard& card = eng.create_card();
    eng.name_card(card, "ANGEL ISLAND");
    card.act_id = 1;
    eng.card_create(card);
    eng.card_state(card);
    *c.card_mode = 0;
    *c.act_reset = 1;
    *c.act_transfer = 0;
    *c.music_258 = -1;
    eng.set_track(0, "3K/AngelIsland2.ogg", 1);
    eng.play_track(0, true);
}

}  // namespace s3k_aiz_act2
