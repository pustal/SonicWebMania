// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

namespace s3k_music {

constexpr std::uint64_t kStatePlayOnLoad = 0x1d6ae0;
constexpr std::uint64_t kStateJingle = 0x1d67d0;
constexpr std::uint64_t kStateJingleFade = 0x1d68c0;
constexpr std::uint64_t kStatePlayOnFade = 0x1d6960;
constexpr std::uint64_t kStateFadeTrackIn = 0x1d6700;
constexpr std::uint64_t kStateStopOnFade = 0x1d6dd0;

constexpr std::uint16_t kSlotMusic = 9;
constexpr std::uint16_t kStackStart = 40, kStackEnd = 48;

enum Track : std::int32_t {
    kTrackStage = 0,
    kTrackInvincible = 1,
    kTrackSneakers = 2,
    kTrackMiniBoss = 3,
    kTrackBoss = 4,
    kTrackKnuckles = 5,
    kTrackActClear = 6,
    kTrackDrowning = 7,
    kTrackGameOver = 8,
    kTrackSuper = 9,
    kTrackSoundTest = 10,
    kTrack1Up = 11,
};

enum Priority : std::int32_t {
    kPriorityNone = 0,
    kPriorityAny = 10,
    kPriorityPowerUp = 100,
    kPrioritySuper = 1000,
    kPriorityDrown = 10000,
    kPriority1Up = 100000,
};

struct MusicEntity {
    std::uint16_t class_id = 0;
    std::uint8_t active = 0;
    std::uint64_t state = 0;
    std::int32_t state_timer = 0;
    std::uint8_t state_priority = 0;
    std::uint16_t track_file_length = 0;
    std::int32_t track_id = 0;
    std::uint32_t track_loop = 0;
    std::int32_t play_on_load = 0;
    std::int32_t restart_track = 0;
    std::int32_t timer = 0;
    std::int32_t priority = 0;
    std::uint32_t start_pos = 0;
    float volume = 0;
    float fade_speed = 0;
};

struct MusicStatic {
    std::uint16_t class_id = 0;
    char track_names[16][32] = {};
    std::uint32_t track_loops[16] = {};
    std::uint32_t start_pos = 0;
    std::int32_t channel = 0;
    std::int32_t active_track = 0;
    std::int32_t next_track = 0;
    std::int32_t prev_track = 0;
    std::int32_t restart_track = 0;
    std::uint16_t frames = 0;
    std::uint16_t override_length = 0;
    std::int32_t keep_next = 0;
    std::uint64_t state_a = 0;
    std::int32_t state_a_timer = 0;
    std::uint8_t state_a_priority = 0;
    std::uint64_t state_b = 0;
    std::int32_t state_b_timer = 0;
    std::uint8_t state_b_priority = 0;
    std::int32_t field_298 = 0;
};

/** What the music reads of the first player (GetEntity(0)). */
struct MusicPlayer {
    std::int32_t invincibility = 0;
    std::int32_t super_state = 0;
};

/** The scene's fields the music reads and writes. */
struct MusicScene {
    std::int32_t in_editor = 0;
    std::uint8_t engine_state = 0;
    std::int32_t game_mode = 4;
    std::int32_t medallions = 0;
    std::int32_t vape_mode = 0;
    std::int32_t suppress_auto = 0;
    std::int32_t restart_music = 0;
    std::uint16_t stars_class = 0;
};

namespace detail {

inline void set_state(std::uint64_t& state, std::int32_t& timer, std::uint8_t priority, std::uint64_t value) {
    if (priority != 0) return;
    state = value;
    timer = 0;
}

inline void set_state(MusicEntity& e, std::uint64_t value) {
    set_state(e.state, e.state_timer, e.state_priority, value);
}

inline void name_byte(MusicStatic& s, std::uint32_t i, char v) {
    if (i < 16*32) {
        s.track_names[i/32][i%32] = v;
    } else {
        std::uint32_t& loop = s.track_loops[(i - 16*32)/4];
        const std::uint32_t shift = ((i - 16*32)%4)*8;
        loop = (loop & ~(0xffu << shift)) | (static_cast<std::uint32_t>(static_cast<std::uint8_t>(v)) << shift);
    }
}

inline void copy_name(MusicStatic& s, std::uint32_t track, const char* path) {
    std::uint32_t n = 0;
    if (path[0] != 0) {
        for (; n < 0x20; ++n) {
            name_byte(s, track*32 + n, path[n]);
            if (path[n + 1] == 0) {
                ++n;
                break;
            }
        }
    }
    name_byte(s, track*32 + n, 0);
}

/** The music at three quarters of its speed in vape mode. */
template <class Engine>
inline void vape(const MusicScene& c, Engine& engine, std::int32_t channel) {
    if (c.vape_mode == 1) engine.set_channel(channel, 1.0f, 0.0f, 0.75f);
}

template <class Engine>
inline void play(MusicStatic& s, const MusicScene& c, Engine& engine, std::int32_t track) {
    s.channel = engine.play_stream(s.track_names[track], 0, s.track_loops[track]);
    vape(c, engine, s.channel);
}

/** The truncation of a float to an int32 (cvttss2si: out of range, the lowest int32). */
inline std::int32_t truncate(float f) {
    if (!(f >= -2147483648.0f && f < 2147483648.0f)) return INT32_MIN;
    return static_cast<std::int32_t>(f);
}

}  // namespace detail

/** the static's initialiser. */
inline void static_init(MusicStatic& s) {
    s = MusicStatic{};
    s.frames = 0xffff;
}

/** SetMusicTrack. */
inline void set_track(MusicStatic& s, std::int32_t track, const char* path, std::uint32_t loop) {
    const std::uint32_t t = static_cast<std::uint32_t>(track) & 0xf;
    detail::copy_name(s, t, path);
    s.track_loops[t] = loop;
}

/** SetMusicTrack, restarting the track at its position times scale while it plays. */
template <class Engine>
inline void set_track_restart(MusicStatic& s, std::int32_t track, const char* path, std::uint32_t loop, float scale,
                              Engine& engine) {
    const std::uint32_t t = static_cast<std::uint32_t>(track) & 0xf;
    detail::copy_name(s, t, path);
    s.track_loops[t] = loop;
    if (s.active_track != static_cast<std::int32_t>(t)) return;
    const std::uint32_t pos = engine.channel_pos(s.channel);
    const float start = static_cast<float>(pos)*scale;
    s.channel = engine.play_stream(s.track_names[t], static_cast<std::uint32_t>(detail::truncate(start)), loop);
}

template <class Engine>
inline void zone_music_speed(MusicStatic& s, const MusicScene& c, bool fast, const char* fast_stage, const char* usual_stage,
                             Engine& engine, std::uint32_t loop = 1) {
    if ((fast && s.field_298 != 0) || (!fast && s.field_298 != 1)) return;
    s.field_298 = fast ? 1 : 0;
    const bool knuckles = c.game_mode == 4 || c.game_mode == 6;
    if (knuckles) {
        const float at = fast ? 1.0f : 0.0f;
        set_track_restart(s, kTrackInvincible, fast ? "3K/F/InvincibilityK.ogg" : "3K/InvincibilityK.ogg", 0x774b, 1.0f, engine);
        set_track_restart(s, kTrackMiniBoss, fast ? "3K/F/MiniBossK.ogg" : "3K/MiniBossK.ogg", 1, at, engine);
        set_track_restart(s, kTrackKnuckles, fast ? "3K/F/KnucklesK.ogg" : "3K/KnucklesK.ogg", 1, at, engine);
    } else if (c.game_mode == 5) {
        set_track_restart(s, kTrackInvincible, fast ? "3K/F/Invincibility3.ogg" : "3K/Invincibility3.ogg", 0x9a68, 1.0f, engine);
        set_track_restart(s, kTrackMiniBoss, fast ? "3K/F/MiniBoss3.ogg" : "3K/MiniBoss3.ogg", 1, 1.0f, engine);
        set_track_restart(s, kTrackKnuckles, fast ? "3K/F/Knuckles3.ogg" : "3K/Knuckles3.ogg", 1, 1.0f, engine);
    }
    set_track_restart(s, kTrackBoss, fast ? "3K/F/Boss.ogg" : "3K/Boss.ogg", 0x226db, fast ? 0.0f : 1.0f, engine);
    set_track_restart(s, kTrackStage, fast ? fast_stage : usual_stage, loop, 1.0f, engine);
}
template <class Engine>
inline void aiz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, std::int32_t aiz_flag,
                            Engine& engine) {
    if (aiz_flag == 1 || act == 0)
        zone_music_speed(s, c, fast, "3K/F/AngelIsland1.ogg", "3K/AngelIsland1.ogg", engine);
    else
        zone_music_speed(s, c, fast, "3K/F/AngelIsland2.ogg", "3K/AngelIsland2.ogg", engine);
}
template <class Engine>
inline void hcz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, Engine& engine) {
    if (act == 0)
        zone_music_speed(s, c, fast, "3K/F/Hydrocity1.ogg", "3K/Hydrocity1.ogg", engine);
    else
        zone_music_speed(s, c, fast, "3K/F/Hydrocity2.ogg", "3K/Hydrocity2.ogg", engine);
}

template <class Engine>
inline void mgz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, Engine& engine) {
    if (act == 0)
        zone_music_speed(s, c, fast, "3K/F/MarbleGarden1.ogg", "3K/MarbleGarden1.ogg", engine, 0x15e9c);
    else
        zone_music_speed(s, c, fast, "3K/F/MarbleGarden2.ogg", "3K/MarbleGarden2.ogg", engine, 0x5909);
}

template <class Engine>
inline void cnz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, Engine& engine) {
    if (act == 0)
        zone_music_speed(s, c, fast, "3K/F/CarnivalNight1.ogg", "3K/CarnivalNight1.ogg", engine);
    else
        zone_music_speed(s, c, fast, "3K/F/CarnivalNight2.ogg", "3K/CarnivalNight2.ogg", engine);
}

template <class Engine>
inline void icz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, Engine& engine) {
    if (act == 0)
        zone_music_speed(s, c, fast, "3K/F/IceCap1.ogg", "3K/IceCap1.ogg", engine, 0x260d4);
    else
        zone_music_speed(s, c, fast, "3K/F/IceCap2.ogg", "3K/IceCap2.ogg", engine, 0x27da9);
}

template <class Engine>
inline void lbz_music_speed(MusicStatic& s, const MusicScene& c, bool fast, std::int32_t act, Engine& engine) {
    if (act == 0)
        zone_music_speed(s, c, fast, "3K/F/LaunchBase1.ogg", "3K/LaunchBase1.ogg", engine, 0x49975);
    else
        zone_music_speed(s, c, fast, "3K/F/LaunchBase2.ogg", "3K/LaunchBase2.ogg", engine);
}

/** the track of the stack's last entry with a priority, 0 for none. */
template <class Engine>
inline std::int32_t stack_track(const MusicStatic& s, Engine& engine) {
    std::int32_t track = 0;
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        const MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && m.priority > kPriorityNone) track = m.track_id;
    }
    return track;
}

/** the stack cleared. */
template <class Engine>
inline void clear_stack(Engine& engine) {
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) engine.reset(engine.entity(slot), 0);
}

namespace detail {

/** The power ups' entries but this one's track lose their priority. */
template <class Engine>
inline void lower_power_ups(const MusicStatic& s, MusicEntity& entity, Engine& engine) {
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && &m != &entity && m.priority == kPriorityPowerUp
            && m.track_id != entity.track_id)
            m.priority = kPriorityAny;
    }
}

/** The stack's entry for the track: its old entry gone, the first free slot (or the last slot) taken; with
 * taken_slot, the first slot that already holds a music entry (as the queued super track does). */
template <class Engine>
inline MusicEntity& stack_entry(const MusicStatic& s, std::int32_t track, Engine& engine, bool taken_slot = false) {
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && m.track_id == track) engine.reset(m, 0);
    }
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if ((m.class_id == s.class_id) == taken_slot) {
            engine.reset(m, s.class_id);
            return m;
        }
    }
    return engine.entity(kStackEnd - 1);
}

/** The jingle's priority, restart and timer by its track. */
template <class Engine>
inline void jingle_priority(const MusicStatic& s, MusicEntity& entity, std::int32_t track, Engine& engine) {
    switch (track) {
        case kTrackInvincible:
        case kTrackSneakers:
            lower_power_ups(s, entity, engine);
            entity.priority = kPriorityPowerUp;
            entity.restart_track = 1;
            break;
        case kTrackDrowning:
            entity.timer = 960;
            entity.priority = kPriorityDrown;
            entity.restart_track = 1;
            break;
        case kTrackSuper:
            entity.priority = kPrioritySuper;
            entity.restart_track = 1;
            break;
        case kTrack1Up:
            entity.timer = 224;
            entity.priority = kPriority1Up;
            break;
        default:
            break;
    }
}

}  // namespace detail

/** PlayJingle. */
template <class Engine>
inline void play_jingle(MusicStatic& s, const MusicScene& c, std::int32_t track, Engine& engine) {
    const std::int32_t t = track & 0xf;
    MusicEntity& entity = detail::stack_entry(s, t, engine);
    detail::set_state(entity, kStateJingle);
    entity.track_id = t;
    entity.priority = kPriorityNone;
    entity.fade_speed = 0.08f;
    detail::jingle_priority(s, entity, t, engine);
    // The track's position, kept by the entry playing it or by the static for the queue.
    std::int32_t count = 0;
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && &m != &entity) {
            if (m.track_id == s.active_track) {
                entity.start_pos = engine.channel_pos(s.channel);
                entity.volume = 0.0f;
            }
            ++count;
        }
    }
    if (count == 0 && s.active_track > -1) {
        if (s.next_track == -1) s.next_track = s.active_track;
        s.start_pos = engine.channel_pos(s.channel);
    }
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        const MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && &m != &entity && m.priority > entity.priority) {
            entity.volume = 0.0f;
            return;
        }
    }
    engine.stop_channel(s.channel);
    s.active_track = t;
    s.channel = engine.play_stream(s.track_names[t], 0, s.track_loops[t]);
    detail::vape(c, engine, s.channel);
    entity.volume = 1.0f;
}

/** PlayTrack (stop: the playing channel stopped first). */
template <class Engine>
inline void play_track(MusicStatic& s, const MusicScene& c, std::int32_t track, bool stop, Engine& engine) {
    const std::int32_t t = track & 0xf;
    if (t == kTrackActClear) {
        clear_stack(engine);
    } else if (stack_track(s, engine) == kTrackInvincible) {
        s.next_track = t;
        return;
    }
    if (t >= kTrackMiniBoss && t <= kTrackKnuckles) s.restart_track = t;
    engine.reset_slot(kSlotMusic);
    if (stop) engine.stop_channel(s.channel);
    s.prev_track = s.active_track;
    s.active_track = t;
    s.start_pos = 0;
    detail::play(s, c, engine, t);
}

/** PlayTrackPtr: the entity's file and loop as track 0. */
template <class Engine>
inline void play_track_ptr(MusicStatic& s, const MusicScene& c, const MusicEntity& entity, Engine& engine) {
    engine.get_cstring(s.track_names[0], entity);
    s.track_loops[0] = entity.track_loop;
    engine.reset_slot(kSlotMusic);
    engine.stop_channel(s.channel);
    s.active_track = 0;
    s.start_pos = 0;
    detail::play(s, c, engine, 0);
}

/** TransitionTrack. */
template <class Engine>
inline void transition_track(MusicStatic& s, std::int32_t track, float fade_speed, Engine& engine) {
    const std::int32_t t = track & 0xf;
    if (s.active_track == kTrackSuper) clear_stack(engine);
    if (t >= kTrackMiniBoss && t <= kTrackKnuckles) {
        s.restart_track = t;
    } else if (t == kTrackActClear) {
        clear_stack(engine);
    } else if (stack_track(s, engine) == kTrackInvincible) {
        s.next_track = t;
        return;
    }
    MusicEntity& music = engine.entity(kSlotMusic);
    s.next_track = t;
    if (music.class_id == s.class_id && music.state == kStatePlayOnFade) return;
    engine.reset(music, s.class_id);
    detail::set_state(music, kStatePlayOnFade);
    music.fade_speed = fade_speed;
    music.volume = 1.0f;
}

/** FadeOut (not over the drowning). */
template <class Engine>
inline void fade_out(const MusicStatic& s, float fade_speed, Engine& engine) {
    if (s.active_track == kTrackDrowning) return;
    MusicEntity& music = engine.entity(kSlotMusic);
    engine.reset(music, s.class_id);
    detail::set_state(music, kStateStopOnFade);
    music.fade_speed = fade_speed;
    music.volume = 1.0f;
}

/** the music after a power up, faded in: the invincibility again while the stars are out, the super
 * track, the restart track after the super one, or the zone's. */
template <class Engine>
inline void restore_fade(MusicStatic& s, const MusicScene& c, float fade_speed, Engine& engine) {
    const MusicPlayer p = engine.player();
    if (p.invincibility != 0 && engine.stars_active(c.stars_class)) {
        play_jingle(s, c, kTrackInvincible, engine);
        return;
    }
    if (p.super_state == 2) {
        clear_stack(engine);
        transition_track(s, kTrackSuper, fade_speed, engine);
        return;
    }
    std::int32_t t = 0;
    if (s.active_track == kTrackSuper && s.next_track != 0 && s.restart_track > -1) t = s.restart_track;
    transition_track(s, t, fade_speed, engine);
}

/** the same at once. */
template <class Engine>
inline void restore_now(MusicStatic& s, const MusicScene& c, Engine& engine) {
    const MusicPlayer p = engine.player();
    if (p.invincibility != 0 && engine.stars_active(c.stars_class)) {
        play_jingle(s, c, kTrackInvincible, engine);
        s.next_track = 0;
    } else {
        play_track(s, c, p.super_state == 2 ? kTrackSuper : kTrackStage, true, engine);
    }
    s.restart_track = -1;
}

/** FinishJingle. */
template <class Engine>
inline void finish_jingle(MusicStatic& s, const MusicScene& c, MusicEntity* entity, Engine& engine) {
    if (entity == nullptr) return;
    MusicEntity& music = engine.entity(kSlotMusic);
    if (music.class_id == s.class_id && music.state == kStatePlayOnFade) {
        engine.reset(*entity, 0);
        return;
    }
    engine.reset(music, 0);
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        const MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && &m != entity && m.priority > entity->priority) {
            engine.reset(*entity, 0);
            return;
        }
    }
    const std::int32_t restart = entity->restart_track;
    engine.reset(*entity, 0);
    std::int32_t priority = kPriorityNone;
    MusicEntity* next = nullptr;
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && m.priority > priority) {
            next = &m;
            priority = m.priority;
        }
    }
    if (next != nullptr) {
        engine.stop_channel(s.channel);
        if (next->track_id == s.active_track) {
            next->start_pos = 0;
            return;
        }
        s.active_track = next->track_id;
        if (restart != 0) next->start_pos = 0;
        s.channel = engine.play_stream(s.track_names[s.active_track], next->start_pos, s.track_loops[s.active_track]);
        if (next->start_pos != 0)
            engine.set_channel(s.channel, 0.0f, 0.0f, c.vape_mode == 1 ? 0.75f : 1.0f);
        else
            detail::vape(c, engine, s.channel);
        return;
    }
    if (s.next_track <= -1) return;
    engine.stop_channel(s.channel);
    s.active_track = s.next_track;
    s.next_track = -1;
    if (restart != 0) s.start_pos = 0;
    s.channel = engine.play_stream(s.track_names[s.active_track], s.start_pos, s.track_loops[s.active_track]);
    if (s.start_pos != 0) {
        engine.set_channel(s.channel, 0.0f, 0.0f, c.vape_mode == 1 ? 0.75f : 1.0f);
        MusicEntity& fade = engine.entity(kSlotMusic);
        engine.reset(fade, s.class_id);
        detail::set_state(fade, kStateFadeTrackIn);
        fade.volume = 0.0f;
        fade.fade_speed = 0.08f;
    } else {
        detail::vape(c, engine, s.channel);
    }
}

/** JingleFadeOut: the track's stack entry fades out (transition) or ends next frame. */
template <class Engine>
inline void jingle_fade_out(const MusicStatic& s, std::int32_t track, std::int32_t transition, Engine& engine) {
    const std::int32_t t = track & 0xf;
    for (std::uint16_t slot = kStackStart; slot < kStackEnd; ++slot) {
        MusicEntity& m = engine.entity(slot);
        if (m.class_id == s.class_id && m.track_id == t) {
            if (transition == 1) {
                detail::set_state(m, kStateJingleFade);
                m.fade_speed = 0.05f;
            } else {
                m.timer = 1;
            }
            return;
        }
    }
}

/** State_PlayOnLoad. */
template <class Engine>
inline void state_play_on_load(MusicStatic& s, MusicScene& c, MusicEntity& self, Engine& engine) {
    if (c.suppress_auto != 0) {
        c.suppress_auto = 0;
        const std::int32_t a = s.active_track;
        if (a > 0) {
            if (a <= kTrackSneakers || a == kTrack1Up) {
                transition_track(s, self.track_id, 0.025f, engine);
            } else if (a == kTrackSuper) {
                // The queued super track: its stack entry, without playing it, in the first slot that holds one.
                s.next_track = 0;
                const std::int32_t t = a & 0xf;
                MusicEntity& entity = detail::stack_entry(s, t, engine, true);
                detail::set_state(entity, kStateJingle);
                entity.track_id = t;
                entity.priority = kPriorityNone;
                entity.volume = 1.0f;
                entity.fade_speed = 0.08f;
                detail::jingle_priority(s, entity, t, engine);
            }
        }
    } else {
        play_track(s, c, self.track_id, true, engine);
    }
    engine.reset(self, 0);
}

/** State_Jingle. */
template <class Engine>
inline void state_jingle(MusicStatic& s, const MusicScene& c, MusicEntity& self, Engine& engine) {
    if (s.active_track == self.track_id && engine.channel_pos(s.channel) > self.start_pos) {
        self.start_pos = 0;
        if (!(self.volume >= 1.0f)) {
            self.volume += self.fade_speed;
            engine.set_channel(s.channel, self.volume, 0.0f, 1.0f);
            if (!(1.0f > self.volume)) self.volume = 1.0f;
        }
    }
    if (self.timer > 0) {
        if (--self.timer == 0) finish_jingle(s, c, &self, engine);
    }
}

/** State_JingleFade. */
template <class Engine>
inline void state_jingle_fade(MusicStatic& s, const MusicScene& c, MusicEntity& self, Engine& engine) {
    if (!(self.volume > -0.5f)) return;
    self.volume -= self.fade_speed;
    if (s.active_track == self.track_id) engine.set_channel(s.channel, self.volume, 0.0f, 1.0f);
    if (!(self.volume > -0.5f)) finish_jingle(s, c, &self, engine);
}

/** State_PlayOnFade: the music fades out, then the queued track starts. */
template <class Engine>
inline void state_play_on_fade(MusicStatic& s, const MusicScene& c, MusicEntity& self, Engine& engine) {
    if (s.next_track < 0) {
        engine.reset(self, 0);
        return;
    }
    self.volume -= self.fade_speed;
    engine.set_channel(s.channel, self.volume, 0.0f, 1.0f);
    if (!(-0.5f > self.volume)) return;
    engine.stop_channel(s.channel);
    s.prev_track = s.active_track;
    s.active_track = s.next_track;
    s.start_pos = 0;
    detail::play(s, c, engine, s.active_track);
    s.next_track = -1;
    engine.reset(self, 0);
}

/** State_FadeTrackIn. */
template <class Engine>
inline void state_fade_track_in(MusicStatic& s, MusicEntity& self, Engine& engine) {
    if (!(engine.channel_pos(s.channel) > s.start_pos)) return;
    s.start_pos = 0;
    self.volume = self.fade_speed + self.volume;
    engine.set_channel(s.channel, self.volume, 0.0f, 1.0f);
    if (1.0f > self.volume) return;
    self.volume = 1.0f;
    engine.reset(self, 0);
}

/** State_StopOnFade. */
template <class Engine>
inline void state_stop_on_fade(MusicStatic& s, MusicEntity& self, Engine& engine) {
    self.volume -= self.fade_speed;
    engine.set_channel(s.channel, self.volume, 0.0f, 1.0f);
    if (!(-0.5f > self.volume)) return;
    engine.stop_channel(s.channel);
    engine.reset(self, 0);
}

/** Update: the state slot's callback (its timer counted down first). */
template <class Engine>
inline void update(MusicStatic& s, MusicScene& c, MusicEntity& self, Engine& engine) {
    if (self.state_timer != 0) --self.state_timer;
    switch (self.state) {
        case kStatePlayOnLoad: state_play_on_load(s, c, self, engine); break;
        case kStateJingle: state_jingle(s, c, self, engine); break;
        case kStateJingleFade: state_jingle_fade(s, c, self, engine); break;
        case kStatePlayOnFade: state_play_on_fade(s, c, self, engine); break;
        case kStateFadeTrackIn: state_fade_track_in(s, self, engine); break;
        case kStateStopOnFade: state_stop_on_fade(s, self, engine); break;
        default: break;
    }
}

/** Create: the scene's track (or the static's string instead) set with its loop, except the sound test's;
 * played on load, or the entity is gone. */
template <class Engine>
inline void create(MusicStatic& s, const MusicScene& c, MusicEntity& e, Engine& engine) {
    if (c.in_editor != 0) return;
    e.active = static_cast<std::uint8_t>(((c.engine_state & 3) != 3) + 1);
    if (s.override_length > 0) engine.take_override(e);
    if (e.track_file_length == 0 || e.track_id == kTrackSoundTest) return;
    engine.get_cstring(s.track_names[e.track_id], e);
    s.track_loops[e.track_id] = e.track_loop;
    if (e.play_on_load == 1)
        detail::set_state(e, kStatePlayOnLoad);
    else
        engine.reset(e, 0);
}

/** StageLoad. */
template <class Engine>
inline void stage_load(MusicStatic& s, MusicScene& c, Engine& engine) {
    if (c.game_mode == 4 || c.game_mode == 6) {
        set_track(s, kTrackInvincible, "3K/InvincibilityK.ogg", 0x774b);
        set_track(s, kTrackSneakers, "3K/Sneakers.ogg", 0x1d880);
        set_track(s, kTrackMiniBoss, "3K/MiniBossK.ogg", 0x113e1);
        set_track(s, kTrackBoss, "3K/Boss.ogg", 0x226db);
        set_track(s, kTrackKnuckles, "3K/KnucklesK.ogg", 0x124d7);
        set_track(s, kTrackActClear, "3K/ActClear.ogg", 0);
        set_track(s, kTrackDrowning, "3K/Drowning.ogg", 0);
        set_track(s, kTrackGameOver, "3K/GameOver.ogg", 0);
        set_track(s, kTrackSuper, "3K/Super.ogg", 0x228be);
        set_track(s, kTrack1Up, c.medallions != 0 ? "3K/Medallion.ogg" : "3K/1Up3.ogg", 0);
    } else if (c.game_mode == 5) {
        set_track(s, kTrackInvincible, "3K/Invincibility3.ogg", 0x9a68);
        set_track(s, kTrackSneakers, "3K/Sneakers.ogg", 0x1d880);
        set_track(s, kTrackMiniBoss, "3K/MiniBoss3.ogg", 1);
        set_track(s, kTrackBoss, "3K/Boss.ogg", 0x226db);
        set_track(s, kTrackKnuckles, "3K/Knuckles3.ogg", 1);
        set_track(s, kTrackActClear, "3K/ActClear.ogg", 0);
        set_track(s, kTrackDrowning, "3K/Drowning.ogg", 0);
        set_track(s, kTrackGameOver, "3K/GameOver.ogg", 0);
        set_track(s, kTrackSuper, "3K/Super.ogg", 0x228be);
        set_track(s, kTrack1Up, c.medallions != 0 ? "3K/Medallion.ogg" : "3K/1up3.ogg", 0);
    }
    if (c.suppress_auto == 0) {
        s.active_track = 0;
        s.prev_track = 0;
    } else if (c.restart_music > 0) {
        s.active_track = c.restart_music;
    }
    c.restart_music = 0;
    if (s.keep_next == 0) s.next_track = -1;
    s.restart_track = -1;
    s.frames = engine.load_frames("Editor/EditorIcons.bin");
    detail::set_state(s.state_a, s.state_a_timer, s.state_a_priority, 0);
    detail::set_state(s.state_b, s.state_b_timer, s.state_b_priority, 0);
    s.field_298 = 0;
}

}  // namespace s3k_music
