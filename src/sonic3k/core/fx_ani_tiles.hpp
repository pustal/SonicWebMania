// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>
#include <string>

namespace s3k_fx_ani_tiles {

/** The entity's fields the object uses. */
struct AniTiles {
    std::uint8_t active = 0;
    std::uint32_t ani_id = 0;
    std::int32_t frame_id = 0;
    std::uint32_t tile_id = 0;
    std::int32_t animate = 0;
    std::int32_t disable = 0;
    std::int32_t control_flag = 0;
};

constexpr std::uint8_t kActiveNormal = 2;

template <class Engine>
inline void create(AniTiles& t, bool in_editor, std::uint16_t ani_frames, Engine& engine) {
    if (in_editor) {
        t.animate = 1;
        return;
    }
    t.active = kActiveNormal;
    engine.set_animation(ani_frames, static_cast<std::uint16_t>(t.ani_id), true, t.frame_id);
}

// The engine: process_animation() and draw_tiles(tile) on the entity's animator.
template <class Engine>
inline void update(const AniTiles& t, Engine& engine) {
    if (t.animate!=0) engine.process_animation();
    if (t.disable==0) engine.draw_tiles(static_cast<std::uint16_t>(t.tile_id));
}

// the animation file's path, from the zone table entry's folder.
inline std::string sprite_path(const std::string& zone_folder, bool per_act, std::int32_t act) {
    std::string path = zone_folder+"/AniTiles";
    if (per_act) path += static_cast<char>(static_cast<std::uint8_t>(act)+0x31);
    return path+".bin";
}

}  // namespace s3k_fx_ani_tiles
