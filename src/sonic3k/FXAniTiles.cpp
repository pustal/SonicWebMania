// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"

#include "EntityLayout.hpp"
#include "fx_ani_tiles.hpp"

#include <string>

namespace s3k {

ObjectFXAniTiles *FXAniTiles = nullptr;

namespace {

namespace fx = s3k_fx_ani_tiles;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kAnimator = 0x68 - offsetof(Animator, frameID);
static_assert(kAnimator + sizeof(Animator) <= 0x80, "the animator must end before aniID");

constexpr const char *kZones[] = { "AIZ", "HCZ", "MGZ", "CNZ", "FBZ", "ICZ", "LBZ", "MHZ",
                                   "SOZ", "LRZ", "HPZ", "SSZ", "DEZ", "DDZ", "ALZ", "BPZ" };

struct Glue {
    uint8 *e;
    Animator *animator() { return reinterpret_cast<Animator *>(e + kAnimator); }
    void set_animation(std::uint16_t frames, std::uint16_t animation, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, animation, animator(), force, frame);
    }
    void process_animation() { RSDK.ProcessAnimation(animator()); }
    void draw_tiles(std::uint16_t tile) { RSDK.DrawDynamicAniTiles(animator(), tile); }
};

void FXAniTiles_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    fx::AniTiles t;
    load(t, e);
    Glue glue{ e };
    fx::update(t, glue);
}

void FXAniTiles_LateUpdate(void) {}
void FXAniTiles_StaticUpdate(void) {}
void FXAniTiles_Draw(void) {}

void FXAniTiles_Create(void *data)
{
    (void)data;
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    fx::AniTiles t;
    load(t, e);
    Glue glue{ e };
    fx::create(t, SceneInfo->inEditor != 0, FXAniTiles->aniFrames, glue);
    store(t, e);
}

void FXAniTiles_StageLoad(void)
{
    for (const char *zone : kZones) {
        for (int32 act = 0; act < 2; ++act) {
            const std::string folder = std::string("3K_") + zone;
            if (!RSDK.CheckSceneFolder((folder + static_cast<char>('1' + act)).c_str()) && !RSDK.CheckSceneFolder(folder.c_str()))
                continue;
            const bool perAct      = folder == "3K_LRZ";
            FXAniTiles->aniFrames = RSDK.LoadSpriteAnimation(fx::sprite_path(folder, perAct, act).c_str(), SCOPE_STAGE);
            return;
        }
    }
}

void FXAniTiles_Serialize(void)
{
    const uint8 id = static_cast<uint8>(FXAniTiles->classID);
    RSDK.SetEditableVar(VAR_UINT32, "aniID", id, 0x80);
    RSDK.SetEditableVar(VAR_UINT32, "frameID", id, 0x84);
    RSDK.SetEditableVar(VAR_UINT32, "tileID", id, 0x88);
    RSDK.SetEditableVar(VAR_BOOL, "animate", id, 0x8c);
    RSDK.SetEditableVar(VAR_BOOL, "disable", id, 0x90);
    RSDK.SetEditableVar(VAR_INT32, "controlFlag", id, 0x94);
}

} // namespace

void FXAniTiles_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&FXAniTiles), "FXAniTiles", sizeof(EntityFXAniTiles), sizeof(ObjectFXAniTiles),
                        FXAniTiles_Update, FXAniTiles_LateUpdate, FXAniTiles_StaticUpdate, FXAniTiles_Draw, FXAniTiles_Create,
                        FXAniTiles_StageLoad, nullptr, nullptr, FXAniTiles_Serialize, nullptr);
}

void RawGlue::update_ani_tiles(s3k_raw::Ent e)
{
    fx::AniTiles t;
    load(t, e.p);
    Glue glue{ e.p };
    fx::update(t, glue);
}

} // namespace s3k
