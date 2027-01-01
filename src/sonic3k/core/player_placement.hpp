// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_player_placement {

constexpr std::int32_t kSonicAndTails = 0x201;
constexpr std::int32_t kKnuckles = 4;

struct Choice {
    std::int32_t players = 0;    // scene +4
    std::int32_t debug_mode = 0;
};

inline Choice choose_players(std::int32_t players, bool msz_cutscene, std::uint32_t options)
{
    Choice c;
    c.players = players;
    if (c.players == 0)
        c.players = msz_cutscene ? kKnuckles : kSonicAndTails;
    c.debug_mode = static_cast<std::int32_t>(options & 1);
    if (options & 2)
        c.players = static_cast<std::int32_t>((static_cast<std::uint32_t>(c.players) & 0xffu) + 0x400u);
    return c;
}

/** The leader's character mask: the places of 0x10 and 0x20 are Sonic's. */
inline std::int32_t leader_mask(std::int32_t leader)
{
    return ((static_cast<std::uint32_t>(leader) - 0x10u) & 0xffffffefu) == 0 ? 1 : leader;
}

/** Whether scene +4 has a sidekick. */
inline bool has_sidekick(std::int32_t players)
{
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(players) & 0xffffff00u) > 0;
}

template <class Engine>
inline void place_players(const std::int32_t &players, std::int32_t game_mode, std::uint16_t player_class,
                          std::int32_t (&history)[16][2], Engine &engine)
{
    using Entity = typename Engine::Entity;
    Entity *spawn = nullptr;
    while (engine.next_player(spawn)) {
        const std::int32_t leader = players & 0xff;
        if (engine.character(*spawn) & leader_mask(leader)) {
            engine.character(*spawn) = leader;
            engine.load_sprites(*spawn);
            Entity &player1 = engine.entity(0);
            engine.copy_entity(player1, *spawn);
            engine.follow_camera(player1);
            engine.add_camera(player1, 0);
        }
        else {
            engine.reset_entity(*spawn);
        }
    }
    if (!has_sidekick(players))
        return;
    Entity &player1 = engine.entity(0);
    Entity &player2 = engine.entity(1);
    for (auto &p : history) {
        p[0] = engine.x(player1);
        p[1] = engine.y(player1);
    }
    engine.set_class(player2, player_class);
    engine.x(player2) = engine.x(player1);
    engine.y(player2) = engine.y(player1);
    if (game_mode != 2) {
        engine.add_camera(player2, 1);
        engine.x(player2) = static_cast<std::int32_t>(static_cast<std::uint32_t>(engine.x(player2)) + 0xfff00000u);
    }
    engine.character(player2) = players >> 8;
    engine.load_sprites(player2);
}

struct SidekickStart {
    std::int32_t player_count = 0;
    std::uint16_t history[6] = {};
    std::int32_t read = 0;
    std::int32_t write = 0;
    std::int32_t no_join = 0;
};

inline bool start_sidekick(SidekickStart &s, std::int32_t game_mode, std::int32_t player_count)
{
    const bool mode1 = game_mode == 1;
    s.player_count = mode1 ? 2 : player_count;
    s.read = 1;
    s.write = 0;
    s.no_join = 0;
    for (auto &h : s.history)
        h = 0;
    return mode1;
}

} // namespace s3k_player_placement
