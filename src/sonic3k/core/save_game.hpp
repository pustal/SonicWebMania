// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3k_save {

constexpr int kFileSize = 0x7000, kSlotSize = 0x400, kSlots = 8;
constexpr std::int32_t kStatusLoading = 100, kStatusOk = 200, kStatusFailed = 500;
enum SlotType : std::int32_t { kNew = 0, kStarted = 1, kFinished = 2 };

/** A slot, byte for byte. */
struct Slot {
    std::uint8_t pad_0[0xb8] = {};
    std::int32_t type = 0;
    std::int32_t character = 0;
    std::int32_t zone = 0;
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t next_life = 0;
    std::int32_t emeralds = 0;
    std::int32_t continues = 0;
    std::int32_t list_pos = 0;
    std::uint8_t pad_dc[4] = {};
    std::int32_t field_e0 = 0;
    std::uint8_t pad_e4[0x84] = {};
    std::uint8_t character_flags = 0;
    std::uint8_t pad_169[3] = {};
    std::int32_t character_queue = 0;
    std::int32_t characters = 0;
    std::uint8_t post_id = 0;
    std::uint8_t pad_175 = 0;
    std::uint16_t stage = 0;
    std::uint8_t aiz_flag = 0;
    std::uint8_t zone_data[0x1f] = {};
    std::uint8_t minutes = 0;
    std::uint8_t seconds = 0;
    std::uint8_t pad_19a[2] = {};
    std::int32_t rings = 0;
    std::int32_t next_ring_life = 0;
    std::uint8_t shield = 0;
    std::uint8_t direction = 0;
    std::uint8_t pad_1a6[2] = {};
    std::uint8_t triggers[32] = {};
    std::uint8_t pad_1c8[kSlotSize-0x1c8] = {};
};
static_assert(sizeof(Slot)==kSlotSize&&offsetof(Slot, stage)==0x176&&offsetof(Slot, triggers)==0x1a8
              &&offsetof(Slot, character_flags)==0x168&&offsetof(Slot, minutes)==0x198, "the slot is the file's");

/** The file and the slot of a game without saving. */
struct SaveRam {
    std::uint8_t file[kFileSize] = {};
    Slot no_save;
};

struct SceneEntry {
    const char* folder;
    std::int8_t zone;
    std::uint8_t act, saveable, any_scene;
};
constexpr SceneEntry kScenes[] = {
    {"3K_AIZ1", 0, 0, 1, 1}, {"3K_AIZ2", 0, 1, 1, 1}, {"3K_HCZ1", 1, 0, 1, 1}, {"3K_HCZ2", 1, 1, 1, 1},
    {"3K_MGZ", 2, 0, 1, 0}, {"3K_MGZ", 2, 1, 1, 0}, {"3K_MGZ", 2, 2, 0, 0},
    {"3K_CNZ", 3, 0, 1, 0}, {"3K_CNZ", 3, 1, 1, 0}, {"3K_CNZ", 3, 2, 0, 0},
    {"3K_ICZ1", 4, 0, 1, 1}, {"3K_ICZ2", 4, 1, 1, 1}, {"3K_LBZ1", 5, 0, 1, 1}, {"3K_LBZ2", 5, 1, 1, 1},
    {"3K_MHZ", 6, 0, 1, 0}, {"3K_MHZ", 6, 1, 1, 0}, {"3K_FBZ", 7, 0, 1, 0}, {"3K_FBZ", 7, 1, 1, 0},
    {"3K_SPZ1", 8, 0, 1, 1}, {"3K_SPZ2", 8, 1, 1, 1}, {"3K_LRZ1", 9, 0, 1, 1}, {"3K_LRZ2", 9, 1, 1, 1},
    {"3K_LRZB", 9, 2, 1, 1}, {"3K_HPZ", 10, 0, 1, 0}, {"3K_SSZ1", 11, 0, 1, 0}, {"3K_SSZ2", 11, 0, 1, 0},
    {"3K_DEZ1", 12, 0, 1, 1}, {"3K_DEZ2", 12, 1, 1, 1}, {"3K_DEZB", 12, 2, 1, 1}, {"3K_DDZ", 13, 0, 1, 0},
    {"3K_ALZ", 14, 0, 0, 1}, {"3K_BPZ", 15, 1, 0, 1}, {"3K_CGZ", 16, 2, 0, 1}, {"3K_DPZ", 17, 3, 0, 1},
    {"3K_EMZ", 18, 4, 0, 1},
};
constexpr int kSceneCount = static_cast<int>(sizeof(kScenes)/sizeof(kScenes[0]));

inline Slot& slot(SaveRam& ram, std::int32_t index, std::int32_t medallions, std::int32_t second) {
    if (index==-1) return ram.no_save;
    std::int32_t at = (index%kSlots)*kSlotSize;
    if (medallions==0) at += 0x5000;
    else if (second!=0) at += 0x3000;
    return *reinterpret_cast<Slot*>(ram.file+at);
}

inline void clear(Slot& s) { std::memset(static_cast<void*>(&s), 0, sizeof(s)); }

/** whether all seven (even modes: eight) emeralds have the mode's bits: 1, 2 the lower one only; 3, 4 one of
 * the two; 7, 8 both; 9, 10 the upper one; 11, 12 at least one; mode 0: no emerald has any. */
inline bool emeralds(std::uint8_t mode, const Slot& s) {
    const int count = mode<=12&&((0x1514>>mode)&1)!=0 ? 8 : 7;
    const std::uint32_t bits = static_cast<std::uint32_t>(s.emeralds);
    int hits = 0;
    for (int i = 0; i<count; ++i) {
        const bool low = ((bits>>i)&1)!=0, high = ((bits>>(i+8))&1)!=0;
        switch (mode) {
        case 1: case 2: hits += low&&!high; break;
        case 3: case 4: hits += low!=high; break;
        case 7: case 8: hits += low&&high; break;
        case 9: case 10: hits += high; break;
        case 11: case 12: hits += low||high; break;
        default: break;
        }
    }
    if (mode==0) return bits==0;
    if (mode==5||mode==6||mode>12) return false;
    return hits==count;
}

/** the scene of a zone's act, counted from the category's first; 0 when there is none. Engine:
 * category_size(), category_scene(i, folder, id): the i-th scene's folder and the first character of its id. */
template <class Engine>
inline std::int32_t list_pos(std::uint8_t zone, std::int8_t act, Engine& eng) {
    for (const SceneEntry& e : kScenes) {
        if (e.zone!=static_cast<std::int32_t>(zone)||static_cast<std::int8_t>(e.act)!=act) continue;
        const int count = eng.category_size();
        for (int i = 0; i<count; ++i) {
            const char* folder = "";
            char id = 0;
            eng.category_scene(i, folder, id);
            if (std::strncmp(folder, e.folder, 16)!=0) continue;
            if (e.any_scene!=0||id-'1'==e.act) return i;
        }
        return 0;
    }
    return 0;
}

template <class Engine>
inline std::int32_t current_zone(Engine& eng) {
    for (const SceneEntry& e : kScenes)
        if (eng.is_folder(e.folder)) return e.zone;
    return -1;
}

/** whether the running scene counts for the save. Engine: is_folder(name), scene_id(): the first character
 * of the running scene's id. */
template <class Engine>
inline bool saveable(Engine& eng) {
    int i = 0;
    while (i<kSceneCount&&!eng.is_folder(kScenes[i].folder)) ++i;
    if (i==kSceneCount) return false;
    if (kScenes[i].any_scene!=0) return kScenes[i].saveable!=0;
    const int act = eng.scene_id()-'1';
    for (; i<kSceneCount; ++i)
        if (kScenes[i].act==act) return kScenes[i].saveable!=0;
    return false;
}

/** The statics and scene globals the slot is written from and read into. */
struct Context {
    std::int32_t lives = 0, score = 0, next_life = 0;
    std::int32_t characters = 0;           // the scene's +4
    std::int32_t continues = 0;
    std::int32_t character_queue = 0;
    std::int32_t character_flags = 0;
    std::uint8_t triggers[32] = {};
    std::int32_t aiz_flag = 0;
    bool has_zone = false, has_act_clear = false;
    std::uint8_t act = 0;                  // the Zone static's +4
    std::int32_t next_act = 0;
    std::uint16_t scene = 0;
    std::uint8_t minutes = 0, seconds = 0;
};

/** an act done. A finished game (type 2) keeps its zone and is played on by zone select. Engine as
 * list_pos(), current_zone() and saveable(). */
template <class Engine>
inline void store_progress(Slot& s, const Context& c, Engine& eng) {
    s.lives = c.lives;
    s.score = c.score;
    s.next_life = c.next_life;
    s.continues = c.continues;
    s.character_flags = static_cast<std::uint8_t>(c.character_flags);
    s.character_queue = c.character_queue;
    s.characters = c.characters;
    s.post_id = 0;
    s.aiz_flag = 0;
    std::memset(s.zone_data, 0, sizeof(s.zone_data));
    s.rings = 0;
    s.next_ring_life = 0;
    if (!saveable(eng)||!c.has_zone||!c.has_act_clear) return;
    const std::int32_t type = s.type;
    std::int32_t zone = current_zone(eng);
    const std::uint8_t act = c.next_act>0 ? static_cast<std::uint8_t>(c.next_act) : c.act;
    const bool one_act = zone>=10&&zone<=13&&zone!=12;   // Hidden Palace, Sky Sanctuary, the Doomsday
    if (!one_act&&act==0) {
        if (type!=kFinished) {
            if (s.zone>zone) return;
            s.zone = zone;
        }
        s.stage = static_cast<std::uint16_t>(list_pos(static_cast<std::uint8_t>(zone), 1, eng));
        return;
    }
    if (zone==12&&act<2) {                               // the Death Egg's third act
        if (type!=kFinished) {
            if (s.zone>12) return;
            s.zone = 12;
        }
        s.stage = static_cast<std::uint16_t>(list_pos(12, 2, eng));
        return;
    }
    if (c.next_act==0) {
        ++zone;
        if (type!=kFinished) s.zone = zone;
    }
    const std::uint8_t leader = static_cast<std::uint8_t>(c.characters);
    std::int32_t last = -1;                              // the game is finished at this zone
    if (leader==4) {
        if (zone>11) last = 11;
    } else if (zone>12) {
        if (emeralds(11, s)&&leader==1) {
            if (zone<=13) s.type = kStarted;
            else last = 13;
        } else {
            last = 12;
        }
    }
    if (last>=0) {
        // Knuckles keeps the zone he is in for the scene below.
        if (leader!=4) zone = last;
        s.zone = last;
        s.type = kFinished;
        s.field_e0 = 0;
    }
    std::uint16_t stage = static_cast<std::uint16_t>(list_pos(static_cast<std::uint8_t>(zone), 0, eng));
    if (c.next_act!=0) ++stage;
    if (zone==11&&leader==4) ++stage;                    // his Sky Sanctuary
    s.stage = stage;
}

/** What a StarPost's touch reads of player 1. */
struct CheckpointPlayer {
    std::int32_t rings = 0;
    std::int32_t lives = 0;
    std::int32_t score = 0;
    std::int32_t next_ring_life = 0;
    std::uint8_t shield = 0;
};

template <class Engine>
inline void store_checkpoint(Slot& s, const Context& c, const CheckpointPlayer& p, std::uint8_t direction, Engine& eng) {
    if (s.type!=kFinished) s.zone = current_zone(eng);
    s.minutes = c.minutes;
    s.seconds = c.seconds;
    s.stage = c.scene;
    s.rings = p.rings;
    s.next_ring_life = p.next_ring_life;
    s.shield = p.shield;
    s.direction = direction;
    s.score = p.score;
    s.lives = p.lives;
    s.continues = c.continues;
    std::memcpy(s.triggers, c.triggers, sizeof(s.triggers));
    if (eng.angel_island()) s.aiz_flag = static_cast<std::uint8_t>(c.aiz_flag);
}

/** Engine: angel_island(), next_scene(): the list's next scene is loaded. */
template <class Engine>
inline void load_checkpoint(const Slot& s, Context& c, Engine& eng) {
    std::memcpy(c.triggers, s.triggers, sizeof(s.triggers));
    if (!eng.angel_island()) return;
    c.aiz_flag = s.aiz_flag;
    if (c.aiz_flag!=0) eng.next_scene();
}

struct PostScene {
    std::int32_t scene = 0, before = 0;
};

/** for a scene that does not come back from a special stage. @p carried: the players come over from the act
 * before with their own values. Returns whether the StarPosts start afresh. Engine: none. */
inline bool stage_load(Slot& s, Context& c, PostScene& posts, std::uint8_t category, std::uint16_t scene, bool has_player,
                       bool carried) {
    if (s.lives==0) s.lives = 3;
    while (s.next_life<=s.score)
        s.next_life = static_cast<std::int32_t>(static_cast<std::uint32_t>(s.next_life)+50000u);
    if (has_player&&!carried) {
        c.lives = s.lives;
        c.score = s.score;
        c.next_life = s.next_life;
        c.continues = s.continues;
        c.character_flags = s.character_flags;
        c.character_queue = s.character_queue;
    }
    if (c.has_zone&&category<2) {
        posts.before = posts.scene;
        posts.scene = scene;
    }
    return !c.has_zone||posts.scene!=posts.before;
}

inline void mark_cleared(SaveRam& ram, std::int32_t zone) {
    for (std::int32_t i = 0; i<=zone; ++i) {
        std::int32_t done = 0;
        std::memcpy(&done, ram.file+0x24e0+4*i, sizeof(done));
        if (done!=0) continue;
        done = 1;
        std::memcpy(ram.file+0x24e0+4*i, &done, sizeof(done));
    }
}

}  // namespace s3k_save
