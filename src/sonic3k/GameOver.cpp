// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "SceneGlobals.hpp"
#include "game_over.hpp"

namespace s3k {

ObjectGameOver *GameOver = nullptr;

namespace {

namespace go = s3k_game_over;
using s3k_layout::host;

constexpr std::size_t kAnimator = 0x1c0, kPlayerID = 0x74, kLetters = 0xe0;
constexpr std::size_t kSidekick = 0x20c, kDeathType = 0x2fc; // of a player

go::GameOverStatic overStatic;
std::int32_t storedScene[2] = {};

go::Context MakeContext()
{
    SceneGlobals &g = S3K_SceneGlobals();
    const RSDKControllerState &pad = ControllerInfo[CONT_P1];
    go::Context c;
    c.st              = &overStatic;
    c.in_editor       = SceneInfo->inEditor == 1;
    c.minutes         = SceneInfo->minutes;
    c.screen_id       = SceneInfo->currentScreenID;
    c.list_pos        = static_cast<std::uint16_t>(SceneInfo->listPos);
    c.width           = ScreenInfo->size.x;
    c.center_x        = ScreenInfo->center.x;
    c.center_y        = ScreenInfo->center.y;
    c.zone_draw_group = Zone ? Zone->drawGroups[6] : 0;
    c.time_over       = Zone ? Zone->timeOver : 0;
    c.press           = pad.keyA.press | pad.keyB.press | pad.keyC.press | pad.keyX.press | pad.keyStart.press;
    c.slot            = SaveGame_Slot();
    c.posts           = &StarPost_Static();
    c.kept_post       = &g.fire.starpost_id;
    c.kept_time[0]    = &g.fire.minutes;
    c.kept_time[1]    = &g.fire.seconds;
    c.kept_time[2]    = &g.fire.centi;
    c.time_capped     = &g.time_capped;
    c.field_c3354     = storedScene;
    c.aiz_flag        = &g.fire.aiz_flag;
    c.characters      = &g.players;
    c.character_queue = &g.character_queue;
    c.character_flags = &g.character_flags;
    return c;
}

void Load(go::GameOverEntity &e, const uint8 *raw)
{
    s3k_layout::load(e, raw);
    std::memcpy(e.letters, raw + kLetters, sizeof(e.letters));
}
void Store(const go::GameOverEntity &e, uint8 *raw)
{
    s3k_layout::store(e, raw);
    std::memcpy(raw + kLetters, e.letters, sizeof(e.letters));
}

struct Glue {
    uint8 *raw;
    explicit Glue(uint8 *e) : raw(e) {}
    template <class F> void on(go::GameOverEntity &e, F f)
    {
        Store(e, raw);
        f(reinterpret_cast<Animator *>(raw + kAnimator + 8 - offsetof(Animator, frameID)));
        Load(e, raw);
    }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    void set_animation(go::GameOverEntity &e, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on(e, [&](Animator *a) { RSDK.SetSpriteAnimation(frames, anim, a, force, frame); });
    }
    void draw(go::GameOverEntity &e, std::int32_t x, std::int32_t y)
    {
        on(e, [&](Animator *a) {
            Vector2 at = { x, y };
            RSDK.DrawSprite(a, &at, true);
        });
    }
    template <class F> void for_each_hud(F f)
    {
        void *entity = nullptr;
        while (HUD && RSDK.GetActiveEntities(HUD->classID, &entity)) {
            uint8 *e = static_cast<uint8 *>(entity);
            go::StateSlot state;
            std::memcpy(&state.callback, e + 0x60, 8);
            std::memcpy(&state.timer, e + 0x68, 4);
            state.priority = e[0x6f];
            f(e[host(0x54)], state);
            std::memcpy(e + 0x60, &state.callback, 8);
            std::memcpy(e + 0x68, &state.timer, 4);
            e[0x6f] = state.priority;
        }
    }
    bool check_folder(const char *folder) { return RSDK.CheckSceneFolder(folder); }
    void api_618() {}
    void clear_music_stack() { Music_ClearStack(); }
    void play_track(std::int32_t track, bool stop) { Music_PlayTrack(track, stop); }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void save_file()
    {
        if (S3K_SceneGlobals().scene_slot != -1) // without saving nothing in the file has changed
            SaveGame_Write(nullptr);
    }
    void save_cap() { save_file(); }
    void set_scene(const char *category, const char *scene) { RSDK.SetScene(category, scene); }
    void start_fade_out(std::int32_t speed, std::int32_t colour) { Zone_StartFadeOut(speed, colour); }

    // The time limit.
    void hurt_sound()
    {
        if (Player)
            RSDK.PlaySfx(Player->sfxHurt, 0, 0xff);
    }
    template <class F> void for_each_player(F f)
    {
        void *entity = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entity)) {
            uint8 *e = static_cast<uint8 *>(entity);
            std::int32_t sidekick;
            std::memcpy(&sidekick, e + kSidekick, 4);
            f(sidekick, e[kDeathType]);
        }
    }
    void run_time_over() {}
    bool has_act_clear() { return ActClear != nullptr; }
};

template <class F> void OnSelf(F f)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Glue glue(raw);
    go::GameOverEntity self;
    Load(self, raw);
    f(self, MakeContext(), glue);
    Store(self, raw);
}

void GameOver_Update(void) { OnSelf([](auto &e, const auto &c, auto &g) { go::update(e, c, g); }); }
void GameOver_Draw(void) { OnSelf([](auto &e, const auto &c, auto &g) { go::draw(e, c, g); }); }
void GameOver_Create(void *data) { OnSelf([data](auto &e, const auto &c, auto &g) { go::create(e, data != nullptr, c, g); }); }

void GameOver_StageLoad(void)
{
    Glue glue(nullptr);
    go::stage_load(MakeContext(), glue);
}

void GameOver_StaticLoad(void *) { overStatic = {}; }

} // namespace

void GameOver_SetPlayer(uint16 slot, int32 player) { std::memcpy(static_cast<uint8 *>(RSDK.GetEntity(slot)) + kPlayerID, &player, 4); }
void GameOver_SetMask(uint32 mask) { overStatic.mask |= static_cast<std::int32_t>(mask); }

void GameOver_TimeLimit()
{
    go::LimitScene s;
    s.time_enabled  = SceneInfo->timeEnabled;
    s.ms            = SceneInfo->milliseconds;
    s.seconds       = SceneInfo->seconds;
    s.minutes       = SceneInfo->minutes;
    s.time_capped   = S3K_SceneGlobals().time_capped;
    s.time_over     = Zone->timeOver;
    s.no_time_bonus = ActClear ? *ActClear_NoTimeBonus() : 0;
    Glue glue(nullptr);
    go::time_limit(s, glue);
    SceneInfo->timeEnabled  = s.time_enabled;
    SceneInfo->milliseconds = s.ms;
    SceneInfo->seconds      = s.seconds;
    SceneInfo->minutes      = s.minutes;
    Zone->timeOver          = s.time_over;
    if (ActClear)
        *ActClear_NoTimeBonus() = s.no_time_bonus;
}

void GameOver_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&GameOver), "GameOver", sizeof(EntityGameOver), sizeof(ObjectGameOver), GameOver_Update,
                        nullptr, nullptr, GameOver_Draw, GameOver_Create, GameOver_StageLoad, nullptr, nullptr, nullptr, GameOver_StaticLoad);
}

} // namespace s3k
