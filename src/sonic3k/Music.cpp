// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <algorithm>
#include <map>
#include <string>

#include "EntityLayout.hpp"
#include "SceneGlobals.hpp"
#include "music.hpp"

namespace s3k {

ObjectMusic *Music = nullptr;

namespace {

namespace mu = s3k_music;
using s3k_layout::load;
using s3k_layout::store;

/** The static's fields, set up again by each stage's static load. */
mu::MusicStatic core;
/** The scene's fields the music reads and writes (the globals: they last from one stage to the next). */
mu::MusicScene scene;
/** Whether the track that plays is a fast one, and how much faster it is. */
bool fastTrack            = false;
constexpr float kFastSpeed = 1.2f;
/** S3K_AIZSetup's functions in the static's state slots. */
constexpr std::uint64_t kSpeedUp  = 0x2762c0;
constexpr std::uint64_t kSlowDown = 0x276170;
constexpr std::uint64_t kHCZSpeedUp = 0x14b3a0, kHCZSlowDown = 0x14b260; // S3K_HCZSetup's
constexpr std::uint64_t kMGZSpeedUp = 0x172530, kMGZSlowDown = 0x1723e0; // S3K_MGZSetup's
constexpr std::uint64_t kCNZSpeedUp = 0x113d80, kCNZSlowDown = 0x113c50; // S3K_CNZSetup's
constexpr std::uint64_t kICZSpeedUp = 0x228800, kICZSlowDown = 0x2286b0; // S3K_ICZSetup's
constexpr std::uint64_t kLBZSpeedUp = 0x22e9f0, kLBZSlowDown = 0x22e8a0; // S3K_LBZSetup's

mu::MusicScene &Scene()
{
    scene.in_editor    = SceneInfo->inEditor;
    scene.engine_state = SceneInfo->state;
    scene.game_mode    = 4;
    scene.stars_class  = InvincibleStars ? InvincibleStars->classID : 0;
    core.class_id      = Music->classID;
    return scene;
}

/** The engine side of the core: the music slots it touches, as structs. */
struct Glue {
    std::map<std::uint16_t, mu::MusicEntity> cache;
    std::map<const mu::MusicEntity *, std::uint16_t> slots;

    ~Glue()
    {
        for (auto &entry : cache)
            store(entry.second, Memory(entry.first));
    }
    static uint8 *Memory(std::uint16_t slot) { return static_cast<uint8 *>(RSDK.GetEntity(slot)); }
    static void Load(mu::MusicEntity &e, const uint8 *memory)
    {
        load(e, memory);
        e.track_file_length = reinterpret_cast<const String *>(memory + 0x70)->length;
    }

    mu::MusicEntity &entity(std::uint16_t slot)
    {
        auto it = cache.find(slot);
        if (it == cache.end()) {
            it = cache.emplace(slot, mu::MusicEntity{}).first;
            Load(it->second, Memory(slot));
            slots[&it->second] = slot;
        }
        return it->second;
    }
    void reset(mu::MusicEntity &e, std::uint16_t classID)
    {
        const std::uint16_t slot = slots.at(&e);
        RSDK.ResetEntity(Memory(slot), classID, nullptr);
        Load(e, Memory(slot));
    }
    void reset_slot(std::uint16_t slot)
    {
        RSDK.ResetEntitySlot(slot, TYPE_BLANK, nullptr);
        auto it = cache.find(slot);
        if (it != cache.end())
            Load(it->second, Memory(slot));
    }
    mu::MusicPlayer player()
    {
        mu::MusicPlayer p;
        load(p, Memory(0));
        return p;
    }
    bool stars_active(std::uint16_t classID)
    {
        // As the original: the iterator runs to its end.
        bool any       = false;
        void *entity = nullptr;
        while (classID && RSDK.GetActiveEntities(classID, &entity))
            any = true;
        return any;
    }
    void stop_channel(std::int32_t channel) { RSDK.StopChannel(static_cast<uint32>(channel)); }
    std::int32_t play_stream(const char *asked, std::uint32_t start, std::uint32_t loop)
    {
        std::string slashed(asked);
        std::replace(slashed.begin(), slashed.end(), '\\', '/');
        const char *name = slashed.c_str();
        // The fast tracks ("3K/F/<name>") are the usual cues at 1.2 times the speed in Sonic Origins' own table.
        fastTrack = std::strncmp(name, "3K/F/", 5) == 0;
        if (!fastTrack)
            return RSDK.PlayStream(name, 0, start, loop, true);
        char usual[36];
        std::snprintf(usual, sizeof(usual), "3K/%.31s", name + 5);
        const std::int32_t channel = RSDK.PlayStream(usual, 0, start, loop, true);
        set_channel(channel, 1.0f, 0.0f, 1.0f);
        return channel;
    }
    void set_channel(std::int32_t channel, float volume, float pan, float speed)
    {
        if (channel >= 0)
            RSDK.SetChannelAttributes(static_cast<uint8>(channel), volume, pan, fastTrack ? speed * kFastSpeed : speed);
    }
    std::uint32_t channel_pos(std::int32_t channel) { return RSDK.GetChannelPos(static_cast<uint32>(channel)); }
    void get_cstring(char *destination, const mu::MusicEntity &e)
    {
        RSDK.GetCString(destination, reinterpret_cast<String *>(Memory(slots.at(&e)) + 0x70));
    }
    void take_override(mu::MusicEntity &) {}
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
};

/** Whether the stage has the Music class (its entities and slots are only the music's then). */
bool Loaded() { return Music && Music->classID != TYPE_BLANK; }

void Music_Update(void)
{
    Glue glue;
    mu::MusicEntity &self = glue.entity(static_cast<std::uint16_t>(RSDK.GetEntitySlot(SceneInfo->entity)));
    mu::update(core, Scene(), self, glue);
}

void Music_LateUpdate(void) {}

void Music_StaticUpdate(void) {}

void Music_Draw(void) {}

void Music_Create(void *)
{
    Glue glue;
    mu::MusicEntity &self = glue.entity(static_cast<std::uint16_t>(RSDK.GetEntitySlot(SceneInfo->entity)));
    mu::create(core, Scene(), self, glue);
}

void Music_StageLoad(void)
{
    Glue glue;
    mu::stage_load(core, Scene(), glue);
}

void Music_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Music->classID);
    RSDK.SetEditableVar(VAR_STRING, "trackFile", id, 0x70);
    RSDK.SetEditableVar(VAR_STRING, "soundTestTitle", id, 0x80);
    RSDK.SetEditableVar(VAR_ENUM, "trackID", id, 0x90);
    RSDK.SetEditableVar(VAR_UINT32, "trackLoop", id, 0x94);
    RSDK.SetEditableVar(VAR_BOOL, "playOnLoad", id, 0x98);
}

void Music_StaticLoad(void *)
{
    mu::static_init(core);
}

} // namespace

void Music_PlayJingle(int32 track)
{
    if (!Loaded())
        return;
    Glue glue;
    mu::play_jingle(core, Scene(), track, glue);
}

void Music_PlayTrack(int32 track, bool stop)
{
    if (!Loaded())
        return;
    Glue glue;
    mu::play_track(core, Scene(), track, stop, glue);
}

void Music_TransitionTrack(int32 track, float fadeSpeed)
{
    if (!Loaded())
        return;
    Glue glue;
    Scene();
    mu::transition_track(core, track, fadeSpeed, glue);
}

void Music_SetTrack(int32 track, const char *path, uint32 loop)
{
    if (!Loaded())
        return;
    mu::set_track(core, track, path, loop);
}

void Music_RestoreNow()
{
    if (!Loaded())
        return;
    Glue glue;
    mu::restore_now(core, Scene(), glue);
}

void Music_Stop()
{
    RSDK.StopChannel(static_cast<uint32>(core.channel));
}

void Music_FadeOut(float fadeSpeed)
{
    if (!Loaded())
        return;
    Glue glue;
    Scene();
    mu::fade_out(core, fadeSpeed, glue);
}

void Music_JingleFadeOut(int32 track, int32 transition)
{
    if (!Loaded())
        return;
    Glue glue;
    Scene();
    mu::jingle_fade_out(core, track, transition, glue);
}

void Music_ClearStack()
{
    if (!Loaded())
        return;
    Glue glue;
    mu::clear_stack(glue);
}

void Music_RestoreFade(float fadeSpeed)
{
    if (!Loaded())
        return;
    Glue glue;
    mu::restore_fade(core, Scene(), fadeSpeed, glue);
}

int32 Music_ActiveTrack() { return core.active_track; }
int32 *Music_NextTrack() { return &core.next_track; }
int32 *Music_RestartTrack() { return &core.restart_track; }
int32 *Music_SuppressAuto() { return &scene.suppress_auto; }

void Music_UseAIZSpeed()
{
    core.state_a = kSpeedUp;
    core.state_b = kSlowDown;
}

void Music_UseHCZSpeed()
{
    core.state_a = kHCZSpeedUp;
    core.state_b = kHCZSlowDown;
}

void Music_UseSpeedStates(std::uint64_t faster, std::uint64_t slower)
{
    core.state_a = faster;
    core.state_b = slower;
}

std::uint64_t Music_SpeedState(bool fast) { return fast ? core.state_a : core.state_b; }

void Music_RunSpeedState(std::uint64_t callback)
{
    if (!Loaded())
        return;
    Glue glue;
    if (callback == kHCZSpeedUp || callback == kHCZSlowDown)
        mu::hcz_music_speed(core, Scene(), callback == kHCZSpeedUp, Zone ? Zone->act : 0, glue);
    if (callback == kMGZSpeedUp || callback == kMGZSlowDown)
        mu::mgz_music_speed(core, Scene(), callback == kMGZSpeedUp, Zone ? Zone->act : 0, glue);
    if (callback == kCNZSpeedUp || callback == kCNZSlowDown)
        mu::cnz_music_speed(core, Scene(), callback == kCNZSpeedUp, Zone ? Zone->act : 0, glue);
    if (callback == kICZSpeedUp || callback == kICZSlowDown)
        mu::icz_music_speed(core, Scene(), callback == kICZSpeedUp, Zone ? Zone->act : 0, glue);
    if (callback == kLBZSpeedUp || callback == kLBZSlowDown)
        mu::lbz_music_speed(core, Scene(), callback == kLBZSpeedUp, Zone ? Zone->act : 0, glue);
    if (callback != kSpeedUp && callback != kSlowDown)
        return;
    mu::aiz_music_speed(core, Scene(), callback == kSpeedUp, Zone ? Zone->act : 0, S3K_SceneGlobals().fire.aiz_flag, glue);
}

void Music_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Music), "Music", sizeof(EntityMusic), sizeof(ObjectMusic), Music_Update,
                        Music_LateUpdate, Music_StaticUpdate, Music_Draw, Music_Create, Music_StageLoad, nullptr, nullptr,
                        Music_Serialize, Music_StaticLoad);
}

} // namespace s3k
