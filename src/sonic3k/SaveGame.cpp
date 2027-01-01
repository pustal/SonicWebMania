// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <utility>

#include "SceneGlobals.hpp"

namespace s3k {

ObjectSaveGame *SaveGame = nullptr;

namespace {

namespace sg = s3k_save;

constexpr const char *kFileName = "SaveData3K.bin";

// As the engine has them (Scene.hpp: SceneListInfo, SceneListEntry), behind SceneInfo's plain pointers.
struct ListInfo {
    uint32 hash[4];
    char name[0x20];
    uint16 sceneOffsetStart, sceneOffsetEnd;
    uint8 sceneCount;
};
struct ListEntry {
    uint32 hash[4];
    char name[0x20], folder[0x10], id[0x08];
    uint8 filter;
};

sg::SaveRam ram;
int32 status = 0;
int32 writing = 0;
void (*loadDone)(bool)  = nullptr;
void (*writeDone)(bool) = nullptr;

const ListInfo &Category() { return static_cast<const ListInfo *>(SceneInfo->listCategory)[SceneInfo->activeCategory]; }
const ListEntry &Scene(int32 index) { return static_cast<const ListEntry *>(SceneInfo->listData)[index]; }

/** The core's engine side: the scene list, and Angel Island's setup. */
struct Glue {
    int category_size() { return Category().sceneCount; }
    void category_scene(int i, const char *&folder, char &id)
    {
        const ListEntry &scene = Scene(Category().sceneOffsetStart + i);
        folder                 = scene.folder;
        id                     = scene.id[0];
    }
    bool is_folder(const char *name) { return RSDK.CheckSceneFolder(name) != 0; }
    int scene_id() { return Scene(SceneInfo->listPos).id[0]; }
    bool angel_island() { return S3K_AIZSetup != nullptr; }
    // The original asks for the next scene (the burnt jungle) here, inside the scene's own load. This engine drops a
    // request made there, and the list position would name the wrong folder until then: the StarPosts' second frame
    // does the same.
    void next_scene() {}
};

sg::Context MakeContext()
{
    const SceneGlobals &g = S3K_SceneGlobals();
    int32 *lives, *score, *nextLife;
    Player_StartStats(&lives, &score, &nextLife);
    sg::Context c;
    c.lives           = *lives;
    c.score           = *score;
    c.next_life       = *nextLife;
    c.characters      = g.players;
    c.continues       = g.continues;
    c.character_queue = g.character_queue;
    c.character_flags = g.character_flags;
    std::memcpy(c.triggers, g.triggers, sizeof(c.triggers));
    c.aiz_flag      = g.fire.aiz_flag;
    c.has_zone      = Zone != nullptr;
    c.has_act_clear = ActClear != nullptr;
    c.act           = Zone ? static_cast<std::uint8_t>(Zone->act) : 0;
    c.next_act      = ActClear ? *ActClear_NextAct() : 0;
    c.scene         = static_cast<std::uint16_t>(SceneInfo->listPos - Category().sceneOffsetStart);
    c.minutes       = SceneInfo->minutes;
    c.seconds       = SceneInfo->seconds;
    return c;
}

void OnLoaded(int32 result)
{
    // 404: no file yet; the engine has cleared the buffer.
    status = result == STATUS_OK || result == STATUS_NOTFOUND ? sg::kStatusOk : sg::kStatusFailed;
    if (status == sg::kStatusFailed)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] %s cannot be read (%d): the game is not saved", kFileName, result);
    if (auto done = std::exchange(loadDone, nullptr))
        done(status == sg::kStatusOk);
}

void OnWritten(int32 result)
{
    --writing;
    if (result != STATUS_OK)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] %s cannot be written (%d)", kFileName, result);
    if (auto done = std::exchange(writeDone, nullptr))
        done(result == STATUS_OK);
}

void SaveGame_StageLoad(void)
{
    // before the players and StarPosts are set up: the class is the first of every scene's list.
    SceneGlobals &g = S3K_SceneGlobals();
    sg::Context c   = MakeContext();
    sg::PostScene posts;
    if (Zone)
        posts = { Zone->postScene, Zone->postSceneBefore };
    const bool fresh = sg::stage_load(*SaveGame_Slot(), c, posts, SceneInfo->activeCategory, SceneInfo->listPos, Player != nullptr, false);
    if (Zone) {
        Zone->postScene       = posts.scene;
        Zone->postSceneBefore = posts.before;
    }
    int32 *lives, *score, *nextLife;
    Player_StartStats(&lives, &score, &nextLife);
    *lives            = c.lives;
    *score            = c.score;
    *nextLife         = c.next_life;
    g.continues       = c.continues;
    g.character_flags = c.character_flags;
    g.character_queue = c.character_queue;
    if (fresh && StarPost)
        StarPost_ResetStarPosts();
}

void SaveGame_Nothing(void) {}

} // namespace

s3k_save::SaveRam &SaveGame_Ram() { return ram; }
s3k_save::Slot *SaveGame_Slot() { return &sg::slot(ram, S3K_SceneGlobals().scene_slot, 0, 0); }
bool SaveGame_Ready() { return status == sg::kStatusOk || status == sg::kStatusFailed; }

void SaveGame_ClearSession()
{
    // and the player's start values with it.
    sg::clear(ram.no_save);
    S3K_SceneGlobals().continues = 0;
    Player_NewGame();
}

void SaveGame_Load(void (*done)(bool))
{
    loadDone = done;
    if (writing > 0) { // what is written now is newer than the file
        OnLoaded(STATUS_OK);
        return;
    }
    status = sg::kStatusLoading;
    API.LoadUserFile(kFileName, ram.file, sizeof(ram.file), OnLoaded);
}

void SaveGame_Write(void (*done)(bool))
{
    if (status != sg::kStatusOk) {
        if (done)
            done(false);
        return;
    }
    writeDone = done;
    ++writing;
    API.SaveUserFile(kFileName, ram.file, sizeof(ram.file), OnWritten, false);
}

void SaveGame_StoreProgress()
{
    Glue glue;
    sg::store_progress(*SaveGame_Slot(), MakeContext(), glue);
}

void SaveGame_StoreCheckpoint(uint8 direction)
{
    const uint8 *leader = reinterpret_cast<const uint8 *>(RSDK.GetEntity(0));
    sg::CheckpointPlayer p;
    std::memcpy(&p.rings, leader + 0xd0, 4);
    std::memcpy(&p.lives, leader + 0xd4, 4);
    std::memcpy(&p.score, leader + 0xd8, 4);
    std::memcpy(&p.next_ring_life, leader + 0xdc, 4);
    p.shield = leader[0xe8];
    Glue glue;
    sg::store_checkpoint(*SaveGame_Slot(), MakeContext(), p, direction, glue);
    if (S3K_SceneGlobals().scene_slot != -1)
        SaveGame_Write(nullptr);
}

void SaveGame_LoadCheckpoint()
{
    SceneGlobals &g = S3K_SceneGlobals();
    sg::Context c   = MakeContext();
    Glue glue;
    sg::load_checkpoint(*SaveGame_Slot(), c, glue);
    std::memcpy(g.triggers, c.triggers, sizeof(g.triggers));
    g.fire.aiz_flag = c.aiz_flag;
}

int32 SaveGame_Zone()
{
    Glue glue;
    return sg::current_zone(glue);
}

bool SaveGame_Counts()
{
    Glue glue;
    return sg::saveable(glue);
}

int SaveGame_CategorySize() { return Glue().category_size(); }
void SaveGame_CategoryScene(int i, const char *&folder, char &id) { Glue().category_scene(i, folder, id); }

char SaveGame_SceneID() { return Scene(SceneInfo->listPos).id[0]; }

void SaveGame_Register()
{
    status = 0;
    RSDK.RegisterObject(reinterpret_cast<void **>(&SaveGame), "SaveGame", sizeof(EntitySaveGame), sizeof(ObjectSaveGame), SaveGame_Nothing,
                        nullptr, nullptr, nullptr, nullptr, SaveGame_StageLoad, nullptr, nullptr, nullptr, nullptr);
}

} // namespace s3k
