// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <map>

#include "EntityLayout.hpp"
#include "SceneGlobals.hpp"
#include "starpost.hpp"

namespace s3k {

ObjectStarPost *StarPost = nullptr;

namespace {

namespace sp = s3k_starpost;
using s3k_layout::load;
using s3k_layout::store;

/** The static's fields, set up again by each static load. */
sp::StarPostStatic core;
/** The slot's fields the post reads and writes. */
sp::StarPostSave saveSlot;
/** The scene's, Zone's and Player's fields the post reads and writes (the globals: they last from stage to stage). */
sp::StarPostScene scene;

sp::StarPostScene &Scene()
{
    scene.in_editor       = SceneInfo->inEditor;
    scene.entity_slot     = static_cast<std::uint16_t>(SceneInfo->entitySlot);
    scene.list_pos        = static_cast<std::uint16_t>(SceneInfo->listPos);
    scene.category        = SceneInfo->activeCategory;
    scene.minutes         = SceneInfo->minutes;
    scene.seconds         = SceneInfo->seconds;
    scene.ms              = SceneInfo->milliseconds;
    scene.game_mode       = 0;
    scene.ring_style      = 4;
    scene.bonus_kind      = 0;
    scene.player_count    = Player && Player->playerCount > 0 ? Player->playerCount : 1;
    scene.zone_draw_group = Zone ? Zone->drawGroups[2] : 0;
    scene.zone_4          = Zone ? Zone->act : 0;
    const SceneGlobals &g = S3K_SceneGlobals();
    scene.aiz_flag        = g.fire.aiz_flag;
    scene.field_c3348     = g.field_c3348;
    scene.time_capped     = g.time_capped;
    core.class_id         = StarPost->classID;
    return scene;
}

/** SceneInfo's and the globals' values back after the core changed them. */
void PutScene()
{
    SceneInfo->minutes      = scene.minutes;
    SceneInfo->seconds      = scene.seconds;
    SceneInfo->milliseconds = scene.ms;
    SceneInfo->listPos      = scene.list_pos;
    if (Zone)
        Zone->act = scene.zone_4;
    S3K_SceneGlobals().fire.aiz_flag = scene.aiz_flag;
    S3K_SceneGlobals().time_capped   = scene.time_capped;
}

Animator *AnimatorOf(uint8 *e, int which)
{
    return reinterpret_cast<Animator *>(e + 0xa0 + 0x20 * which + 8 - offsetof(Animator, frameID));
}

/** The engine side of the core: the posts and players it touches, as structs. */
struct Glue {
    std::map<uint8 *, sp::StarPostEntity> posts;
    std::map<uint8 *, sp::StarPostPlayer> players;
    std::map<const void *, uint8 *> memory;

    ~Glue()
    {
        for (auto &entry : posts)
            store(entry.second, entry.first);
        for (auto &entry : players)
            store(entry.second, entry.first);
    }
    uint8 *Memory(const void *core) { return memory.at(core); }

    sp::StarPostEntity &post_at(uint8 *e)
    {
        auto it = posts.find(e);
        if (it == posts.end()) {
            it = posts.emplace(e, sp::StarPostEntity{}).first;
            load(it->second, e);
            memory[&it->second] = e;
        }
        return it->second;
    }
    sp::StarPostPlayer &player_at(uint8 *e)
    {
        auto it = players.find(e);
        if (it == players.end()) {
            it = players.emplace(e, sp::StarPostPlayer{}).first;
            load(it->second, e);
            memory[&it->second] = e;
        }
        return it->second;
    }
    template <class F> void on_post(sp::StarPostEntity &e, F f)
    {
        uint8 *raw = Memory(&e);
        store(e, raw);
        f(raw);
        load(e, raw);
    }

    void reset_self(sp::StarPostEntity &e)
    {
        uint8 *raw = Memory(&e);
        memory.erase(&e);
        posts.erase(raw);
        RSDK.ResetEntity(raw, TYPE_BLANK, nullptr);
    }
    void set_animation(sp::StarPostEntity &e, int which, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_post(e, [&](uint8 *raw) { RSDK.SetSpriteAnimation(frames, anim, AnimatorOf(raw, which), force, frame); });
    }
    void process_animation(sp::StarPostEntity &e, int which)
    {
        on_post(e, [&](uint8 *raw) { RSDK.ProcessAnimation(AnimatorOf(raw, which)); });
    }
    void draw_sprite(sp::StarPostEntity &e, int which, std::int32_t x, std::int32_t y)
    {
        on_post(e, [&](uint8 *raw) {
            Vector2 at = { x, y };
            RSDK.DrawSprite(AnimatorOf(raw, which), &at, false);
        });
    }
    std::int32_t sin1024(std::int32_t angle) { return RSDK.Sin1024(angle); }
    std::int32_t cos1024(std::int32_t angle) { return RSDK.Cos1024(angle); }
    std::int32_t sin512(std::int32_t angle) { return RSDK.Sin512(angle); }
    std::int32_t cos512(std::int32_t angle) { return RSDK.Cos512(angle); }

    template <class F> void for_each_player(F f)
    {
        // As the original: the iterator runs to its end.
        void *entity = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entity))
            f(player_at(static_cast<uint8 *>(entity)));
    }
    template <class F> void for_each_post(F f)
    {
        void *entity = nullptr;
        while (RSDK.GetAllEntities(StarPost->classID, &entity))
            f(post_at(static_cast<uint8 *>(entity)));
    }
    std::uint16_t slot_of(const sp::StarPostPlayer &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(Memory(&p))); }
    std::uint16_t post_slot(const sp::StarPostEntity &e) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(Memory(&e))); }
    sp::StarPostPlayer *player(std::uint16_t slot) { return &player_at(static_cast<uint8 *>(RSDK.GetEntity(slot))); }
    sp::StarPostEntity &post(std::uint16_t slot) { return post_at(static_cast<uint8 *>(RSDK.GetEntity(slot))); }

    int touch(sp::StarPostPlayer *p, sp::StarPostEntity &e, const sp::Hitbox &box)
    {
        if (!p)
            return 0;
        uint8 *raw = Memory(p);
        store(*p, raw);
        store(e, Memory(&e));
        Hitbox hitbox = { box.left, box.top, box.right, box.bottom };
        const bool32 hit = Player_CheckCollisionTouch(raw, Memory(&e), &hitbox);
        load(*p, raw);
        return hit ? 1 : 0;
    }
    void play_sfx(std::uint16_t sfx, int loop, int priority) { RSDK.PlaySfx(sfx, loop, priority); }
    void api_b0(int) {}
    void bonus_stage(std::uint64_t) {}   // Stand-in: no bonus stages.
    void store_for_bonus() {}            // Stand-in: no bonus stages.
    void stat(int) {}
    sp::StarPostSpz *spz() { return nullptr; }
    sp::StarPostSave &save()
    {
        const s3k_save::Slot &s = *SaveGame_Slot();
        saveSlot = { s.score, s.post_id, s.aiz_flag, s.minutes, s.seconds, s.rings, s.next_ring_life, s.shield, s.direction };
        return saveSlot;
    }
    void save_progress()
    {
        SaveGame_Slot()->post_id = saveSlot.post_id;
        SaveGame_StoreCheckpoint(SceneInfo->entity->direction);
    }
    bool save_check() { return false; }
    void store_globals() {}
    void load_progress()
    {
        int32 *lives, *score, *nextLife;
        Player_StartStats(&lives, &score, &nextLife);
        *score = scene.saved_lives;
        Player_StartWith(scene.saved_rings, scene.saved_1228, scene.saved_flags);
        SaveGame_LoadCheckpoint();
        scene.aiz_flag = S3K_SceneGlobals().fire.aiz_flag;
    }
    bool aiz_setup() { return S3K_AIZSetup != nullptr; }
    void set_scene(const char *category, const char *name)
    {
        RSDK.SetScene(category, name);
        scene.list_pos = SceneInfo->listPos;
    }
    void load_scene() { RSDK.LoadScene(); }
    std::uint16_t load_frames(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    void debug_add(std::uint16_t) {}     // Stand-in: no DebugMode class.
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
};

sp::StarPostEntity &Self(Glue &glue) { return glue.post_at(reinterpret_cast<uint8 *>(SceneInfo->entity)); }

void StarPost_Update(void)
{
    {
        Glue glue;
        sp::update(Self(glue), core, Scene(), glue);
    }
    PutScene();
}

void StarPost_LateUpdate(void) {}

void StarPost_StaticUpdate(void)
{
    {
        Glue glue;
        sp::static_update(core, Scene(), glue);
    }
    PutScene();
}

void StarPost_Draw(void)
{
    Glue glue;
    sp::draw(Self(glue), glue);
}

void StarPost_Create(void *)
{
    {
        Glue glue;
        sp::create(Self(glue), core, Scene(), glue);
    }
}

void StarPost_StageLoad(void)
{
    {
        Glue glue;
        sp::stage_load(core, Scene(), glue);
    }
    PutScene();
}

void StarPost_Serialize(void)
{
    const uint8 id = static_cast<uint8>(StarPost->classID);
    RSDK.SetEditableVar(VAR_ENUM, "id", id, 0x70);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, static_cast<int32>(s3k_layout::host(0x56)));
    RSDK.SetEditableVar(VAR_BOOL, "vsRemove", id, 0x74);
}

void StarPost_StaticLoad(void *)
{
    sp::static_init(core);
}

} // namespace

void StarPost_ResetStarPosts()
{
    sp::reset_star_posts(core, Scene());
}

void StarPost_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&StarPost), "StarPost", sizeof(EntityStarPost), sizeof(ObjectStarPost),
                        StarPost_Update, StarPost_LateUpdate, StarPost_StaticUpdate, StarPost_Draw, StarPost_Create,
                        StarPost_StageLoad, nullptr, nullptr, StarPost_Serialize, StarPost_StaticLoad);
}

uint8 *StarPost_StoredTime() { return &core.stored_minutes; }
uint16 *StarPost_PostIDs() { return core.post_ids; }
int32 *StarPost_Stats() { return core.stats; }
s3k_starpost::StarPostStatic &StarPost_Static() { return core; }

void StarPost_Checkpoint(int32 *x, int32 *y, uint8 *dir, uint16 *id)
{
    *x   = core.pos_x[0];
    *y   = core.pos_y[0];
    *dir = core.dirs[0];
    *id  = core.post_ids[0];
}

} // namespace s3k
