// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>
#include <set>

#include "EntityLayout.hpp"
#include "EntityViews.hpp"
#include "SceneGlobals.hpp"
#include "act_clear.hpp"

namespace s3k {

ObjectActClear *ActClear = nullptr;

namespace {

namespace ac = s3k_act_clear;
using s3k_layout::load;
using s3k_layout::store;

ac::ActClearStatic clearStatic;

Animator *AnimatorAt(uint8 *e, std::size_t at) { return reinterpret_cast<Animator *>(e + at + 8 - offsetof(Animator, frameID)); }

void Report(std::uint64_t callback)
{
    static std::set<std::uint64_t> reported;
    if (reported.insert(callback).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] ActClear: state 0x%llx is not reconstructed yet", static_cast<unsigned long long>(callback));
}

ac::Context MakeContext()
{
    SceneGlobals &g = S3K_SceneGlobals();
    static s3k_player::StateSlot noEnd;
    ac::Context c;
    c.st              = &clearStatic;
    c.in_editor       = SceneInfo->inEditor;
    c.list_pos        = &SceneInfo->listPos;
    c.centi           = &SceneInfo->milliseconds;
    c.seconds         = &SceneInfo->seconds;
    c.minutes         = &SceneInfo->minutes;
    c.debug_mode      = SceneInfo->debugMode;
    c.mode            = 0;
    c.characters      = Player_Characters();
    c.scene_c         = &g.scene_c;
    c.act_mode        = &g.transfer.mode;
    c.scene_c30b8     = &g.scene_c30b8;
    c.cool_bonus      = g.cool_bonus;
    c.cool_kept       = &g.cool_kept;
    c.options         = 8;
    c.save_slot       = g.scene_slot;
    c.draw_group      = Zone ? Zone->drawGroups[6] : 0;
    c.act             = Zone ? Zone->act : 0;
    c.zone_18         = Zone ? Zone->field18 : 0;
    c.zone_state      = Zone ? &Zone->actEnd : &noEnd;
    c.offscreen_timer = &Player->offscreenTimer;
    c.sfx_pose        = Player->sfxFlying;
    c.music_250       = Music_NextTrack();
    c.screen_x        = ScreenInfo[0].position.x;
    c.screen_y        = ScreenInfo[0].position.y;
    c.screen_width    = ScreenInfo[0].size.x;
    c.screen_center   = ScreenInfo[0].center.x;
    return c;
}

/** The engine side, on views of the entities (EntityViews.hpp), the results' own too. */
struct Glue : EntityViews {
    template <class F> void on(F f)
    {
        flush();
        f();
        reload();
    }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }

    // The results' own.
    void set_animation(ac::ActClear &e, int part, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on([&] { RSDK.SetSpriteAnimation(frames, anim, AnimatorAt(raw(&e), static_cast<std::size_t>(part)), force, frame); });
    }
    void draw(ac::ActClear &e, int part, std::int32_t x, std::int32_t y)
    {
        flush();
        Vector2 at = { x, y };
        RSDK.DrawSprite(AnimatorAt(raw(&e), static_cast<std::size_t>(part)), &at, true);
    }
    void draw_word(ac::ActClear &, std::uint16_t anim, std::int32_t frame, std::int32_t x, std::int32_t y)
    {
        Animator word;
        std::memset(&word, 0, sizeof(word));
        RSDK.SetSpriteAnimation(clearStatic.frames, anim, &word, true, frame);
        Vector2 at = { x, y };
        RSDK.DrawSprite(&word, &at, true);
    }
    void draw_icon() {}
    bool icon_visible() { return false; }
    void reset(ac::ActClear &e)
    {
        uint8 *b = raw(&e);
        flush();
        forget(b);
        RSDK.ResetEntity(b, TYPE_BLANK, nullptr);
    }

    // The players.
    static uint8 *Leader() { return reinterpret_cast<uint8 *>(RSDK.GetEntity(0)); }
    static uint8 *Raw(std::uint64_t player) { return reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(player)); }
    std::uint64_t leader() { return reinterpret_cast<std::uintptr_t>(Leader()); }
    std::int32_t leader_rings() { return Field(Leader(), 0xd0); }
    std::int32_t leader_character() { return Field(Leader(), 0x1a8); }
    static std::int32_t Field(const uint8 *e, std::size_t at)
    {
        std::int32_t v = 0;
        std::memcpy(&v, e + at, sizeof(v));
        return v;
    }
    template <class T, class F> void loop(uint16 cls, bool active, F f)
    {
        flush();
        void *entity = nullptr;
        while (cls != TYPE_BLANK && (active ? RSDK.GetActiveEntities(cls, &entity) : RSDK.GetAllEntities(cls, &entity))) {
            uint8 *b = reinterpret_cast<uint8 *>(entity);
            f(view<T>(b));
            flush();
            forget(b);
        }
    }
    template <class F> void for_each_active_player(F f) { loop<ac::ClearPlayer>(Player->classID, true, f); }
    template <class F> void for_each_player(F f) { loop<ac::NextPlayer>(Player->classID, false, f); }
    template <class F> void for_each_active_animal(F f) { loop<ac::ClearAnimal>(Animals ? Animals->classID : static_cast<uint16>(TYPE_BLANK), true, f); }
    void player_animation(ac::ClearPlayer &p, std::uint16_t anim, bool force)
    {
        on([&] { RSDK.SetSpriteAnimation(p.frames, anim, reinterpret_cast<Animator *>(raw(&p) + kPlayerAnimator), force, 0); });
    }
    void player_animation(ac::VictoryPlayer &p, std::uint16_t anim, bool force)
    {
        on([&] { RSDK.SetSpriteAnimation(p.frames, anim, reinterpret_cast<Animator *>(raw(&p) + kPlayerAnimator), force, 0); });
    }
    void park_input(ac::ClearPlayer &p)
    {
        on([&] { Player_DisableInputs(raw(&p), true); });
    }
    void run_state(ac::ClearPlayer &p)
    {
        on([&] { Player_RunState(raw(&p)); });
    }
    void update_player(ac::ClearPlayer &p)
    {
        on([&] { Player_UpdateEntity(raw(&p)); });
    }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    ac::FollowPlayer *follow(int slot)
    {
        uint8 *b = reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot)));
        if (reinterpret_cast<const Entity *>(b)->classID != Player->classID)
            return nullptr;
        return &view<ac::FollowPlayer>(b);
    }
    void sidekick_offscreen(ac::FollowPlayer &p)
    {
        on([&] { Player_SidekickOffscreen(raw(&p)); });
    }
    void give_score(std::uint64_t player, std::int32_t points)
    {
        on([&] { Player_GiveScore(Raw(player), points); });
    }
    bool skip_pressed(std::uint64_t player)
    {
        const auto *buttons = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo);
        const std::int32_t *b = buttons[Raw(player)[0x2a0]];
        return b[0x34 / 4] == 1 || b[0x7c / 4] == 1;
    }
    void reset_stats(ac::NextPlayer &p)
    {
        flush();
        if (uint8 *b = raw(&p))
            std::memset(b + 0x390, 0, 0x14);
    }

    // The sounds, the scene and the save.
    void play_track(int track, bool stop) { Music_PlayTrack(track, stop); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void fade_out(int speed, int colour) { Zone_StartFadeOut(speed, colour); }
    void save_stats()
    {
        flush();
        Player_SaveStats();
    }
    void clear_kept()
    {
        s3k_aiz_fire::FireGlobals &kept = S3K_SceneGlobals().fire;
        kept.minutes = kept.seconds = kept.centi = 0;
    }
    void reset_star_posts() { StarPost_ResetStarPosts(); }
    void store_save() { SaveGame_StoreProgress(); }
    void clear_save_e0() { SaveGame_Slot()->field_e0 = 0; }
    void save_game()
    {
        SaveGame_Write([](bool) { clearStatic.saving = 0; });
    }
    std::int32_t scene_id() { return SaveGame_Zone(); }
    bool in_level_list() { return SaveGame_Counts(); }
    void mark_cleared(std::int32_t zone) { s3k_save::mark_cleared(SaveGame_Ram(), zone); }
    bool valid_scene() { return RSDK.CheckValidScene() != 0; }
    void set_scene(const char *category, const char *name) { RSDK.SetScene(category, name); }
    void run_zone_state(std::uint64_t callback)
    {
        on([&] {
            if (callback == kAIZAct2Start)
                S3K_AIZAct2Start();
            else if (callback == kAIZAct2End)
                AIZEnd_ActEnd();
            else if (callback == kHCZActEnd)
                HCZ_ActEnd();
            else if (callback == kHCZAct2End)
                HCZ_Act2End();
            else if (callback == kMGZActEnd)
                MGZ_ActEnd();
            else if (callback == kCNZActEnd)
                CNZ_ActEnd();
            else if (callback == kCNZAct2End)
                CNZ_Act2End();
            else if (callback == kICZActEnd)
                ICZ_ActEnd();
            else if (callback == kICZActGoOn)
                ICZ_ActGoOn();
            else if (callback == kICZAct2End)
                ICZ_Act2End();
            else if (callback == kLBZActEnd)
                LBZ_ActEnd();
            else if (!LBZ_Act2End(callback) && !MGZ_Act2End(callback))
                Report(callback);
        });
    }
    void run_state(ac::ActClear &e, std::uint64_t callback)
    {
        if (callback != ac::kStateRecover) {
            Report(callback);
            return;
        }
        // On the entity itself, which it may reset.
        uint8 *b = raw(&e);
        flush();
        forget(b);
        HCZ_RecoverPlayers(b);
        reload();
    }
};

uint8 *SelfRaw() { return reinterpret_cast<uint8 *>(SceneInfo->entity); }

void ActClear_Update(void)
{
    Glue glue;
    ac::update(glue.view<ac::ActClear>(SelfRaw()), MakeContext(), glue);
    glue.drop();
}

void ActClear_StaticUpdate(void) { ac::static_update(clearStatic); }

void ActClear_Draw(void)
{
    Glue glue;
    ac::draw(glue.view<ac::ActClear>(SelfRaw()), MakeContext(), glue);
    glue.drop();
}

void ActClear_Create(void *)
{
    Glue glue;
    ac::create(glue.view<ac::ActClear>(SelfRaw()), MakeContext(), glue);
    glue.drop();
}

void ActClear_StageLoad(void)
{
    Glue glue;
    clearStatic = {};
    ac::stage_load(clearStatic, 4, glue);
}

/** a placed one with a type is only the save icon. */
void ActClear_Serialize(void)
{
    RSDK.SetEditableVar(VAR_UINT8, "type", static_cast<uint8>(ActClear->classID), 0x190);
}

} // namespace

void ActClear_Victory()
{
    Glue glue;
    ac::victory(MakeContext(), glue);
    glue.drop();
}

void ActClear_StateVictory(uint8 *player)
{
    Glue glue;
    ac::state_victory(glue.view<ac::VictoryPlayer>(player), MakeContext(), glue);
    glue.drop();
}

int32 *ActClear_NextAct() { return &clearStatic.next_act; }
uint8 *ActClear_NoTimeBonus() { return &clearStatic.no_time_bonus; }
uint8 *ActClear_Running() { return &clearStatic.running; }
int32 *ActClear_NoVictory() { return &clearStatic.no_victory; }
uint8 *ActClear_LongWait() { return &clearStatic.long_wait; }
int32 *ActClear_NoMusic() { return &clearStatic.no_music; }

void ActClear_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&ActClear), "ActClear", sizeof(EntityActClear), sizeof(ObjectActClear),
                        ActClear_Update, nullptr, ActClear_StaticUpdate, ActClear_Draw, ActClear_Create, ActClear_StageLoad,
                        nullptr, nullptr, ActClear_Serialize, nullptr);
}

} // namespace s3k
