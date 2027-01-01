// Sonic 3 & Knuckles Zone: the stage's collision layers, for the player, and its bounds.
// Not the original Zone object yet, apart from the players' bounds, the players'
// colours its stage load copies from the global palette and the fade out that
// reloads the act after a death. The zone's track is the scene's Music entity's.
#include "Objects.hpp"

#include <ctime>

#include "EntityLayout.hpp"
#include "SceneGlobals.hpp"
#include "player_death.hpp"
#include "sfx_position.hpp"
#include "zone_bounds.hpp"
#include "zone_palette.hpp"

namespace s3k {

ObjectZone *Zone = nullptr;

namespace {

namespace zb = s3k_zone_bounds;
namespace pd = s3k_player_death;

pd::FadeScene fadeScene;

/** The leader's state for the fade: GetEntity(0)'s state slot. */
struct FadeGlue {
    std::uint64_t leader_state()
    {
        std::uint64_t callback = 0;
        std::memcpy(&callback, static_cast<const uint8 *>(RSDK.GetEntity(0)) + 0xf0, 8);
        return callback;
    }
    void set_scene(const char *category, const char *scene) { RSDK.SetScene(category, scene); }
    void load_scene() { RSDK.LoadScene(); }
    void fill_screen(std::int32_t colour, std::int32_t r, std::int32_t g, std::int32_t b) { RSDK.FillScreen(colour, r, g, b); }
};

zb::ZoneStatic LoadBounds()
{
    zb::ZoneStatic z;
    for (int i = 0; i < 4; ++i) {
        z.player_l[i] = Zone->playerBoundsL[i];
        z.player_r[i] = Zone->playerBoundsR[i];
        z.player_t[i] = Zone->playerBoundsT[i];
        z.player_b[i] = Zone->playerBoundsB[i];
        z.death[i]    = Zone->deathBoundary[i];
        z.active_l[i] = Zone->playerBoundActiveL[i];
        z.active_r[i] = Zone->playerBoundActiveR[i];
        z.active_t[i] = Zone->playerBoundActiveT[i];
        z.active_b[i] = Zone->playerBoundActiveB[i];
    }
    z.scroll_speed = Zone->autoScrollSpeed;
    return z;
}
void StoreBounds(const zb::ZoneStatic &z)
{
    for (int i = 0; i < 4; ++i) {
        Zone->playerBoundActiveB[i] = z.active_b[i];
        Zone->playerBoundActiveT[i] = z.active_t[i];
    }
}

/** The players as the bounds see them: each active player in turn, loaded and stored around its turn. */
struct BoundsGlue {
    uint8 *current = nullptr;
    template <class F> void for_each_active_player(F f)
    {
        void *entity = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entity)) {
            current = static_cast<uint8 *>(entity);
            zb::ZonePlayer p;
            s3k_layout::load(p, current);
            f(p);
            s3k_layout::store(p, current);
        }
        current = nullptr;
    }
    std::uint16_t slot_of(zb::ZonePlayer &) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(current)); }
    zb::BoundsHitbox hitbox_of(zb::ZonePlayer &)
    {
        // Frame hitbox 0 of the body animator, or the engine's empty default.
        zb::BoundsHitbox box;
        if (const Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(current + kPlayerAnimator), 0)) {
            box.left   = h->left;
            box.top    = h->top;
            box.right  = h->right;
            box.bottom = h->bottom;
        }
        return box;
    }
};

static void RunState()
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    pd::ZoneFade fade;
    s3k_layout::load(fade, e);
    if (fade.state.timer != 0)
        --fade.state.timer;
    FadeGlue glue;
    switch (fade.state.callback) {
        case 0: break;
        case pd::kZoneStateFade: pd::state_fade(fade, fadeScene, glue); break;
        default: break;
    }
    s3k_layout::store(fade, e);
}

// the state, which the late update runs once more in the same frame.
void Zone_Update(void) { RunState(); }

// after every update, so that what an object writes into the bounds counts in the same frame, and
// before the cameras' late update writes them again: the Zone entity in slot 12 keeps the
// players inside their bounds, then any Zone entity runs its state, then the one in slot 12 the time limit
// (GameOver.cpp).
void Zone_LateUpdate(void)
{
    const bool main = SceneInfo->entitySlot == zb::kZoneSlot;
    if (main && Player && Zone) {
        zb::ZoneStatic z = LoadBounds();
        BoundsGlue glue;
        zb::handle_bounds(z, 0, glue);
        StoreBounds(z);
    }
    RunState();
    if (main)
        GameOver_TimeLimit();
}

void Zone_StaticUpdate(void)
{
    Zone->timer = (Zone->timer + 1) & 0x7fff;
    if (!(Zone->timer & 3))
        Zone->ringFrame = (Zone->ringFrame + 1) & 7;
}

void Zone_Draw(void)
{
    pd::ZoneFade fade;
    s3k_layout::load(fade, reinterpret_cast<uint8 *>(SceneInfo->entity));
    FadeGlue glue;
    if (fade.draw.callback == pd::kZoneDrawFade)
        pd::draw_fade(fade, glue);
}
void Zone_Create(void *data)
{
    (void)data;
    // Stand-in for the original create: the entity the stage load puts in slot 12 always updates.
    RSDK_THIS(Zone);
    self->active = ACTIVE_ALWAYS;
    fadeScene    = {};
}

/** The static's +4: the act the original's table of stage folders names, here from the folder's digit
 * ("3K_AIZ2": 1), or from the scene's where both acts are in one ("3K_MGZ"). */
int32 StageAct()
{
    static const char *const zones[] = { "AIZ", "HCZ", "MGZ", "CNZ", "ICZ", "LBZ", "MHZ", "FBZ", "SOZ", "LRZ", "DEZ" };
    for (const char *zone : zones) {
        char folder[] = "3K_XXX2";
        std::memcpy(folder + 3, zone, 3);
        if (RSDK.CheckSceneFolder(folder))
            return 1;
        folder[6] = 0;
        if (RSDK.CheckSceneFolder(folder))
            return SaveGame_SceneID() - '1';
    }
    return RSDK.CheckSceneFolder("3K_Ending") ? SaveGame_SceneID() - '1' : 0; // the ending, the credits, the splash, Continue
}

void Zone_StageLoad(void)
{
    // Not always active, as in the original: the timer stands while the title card has the engine paused.
    Zone->act = StageAct();
    s3k_player::state_set(Zone->actEnd, 0);
    Zone->field18 = Zone->field224 = Zone->timeOver = 0;
    // The cool bonus, once an act (ActClear takes it), and no act started behind another's results.
    SceneGlobals &globals = S3K_SceneGlobals();
    globals.act_reset     = 0;
    if (!globals.cool_kept) {
        globals.cool_kept = 1;
        for (std::int32_t &bonus : globals.cool_bonus)
            bonus = 10000;
    }
    // As the original's stage load: the players' colours, the global palette's block for the stage
    // kind, into bank 0 from index 0 (an S3K stage, kind 4: bank 7's rows 8..13, Sonic's first).
    s3k_zone_palette::PaletteCopy colours;
    if (s3k_zone_palette::player_palette(4, colours))
        RSDK.CopyPalette(colours.source_bank, colours.source_index, 0, 0, colours.count);
    Zone->randSeed = static_cast<int32>(std::time(nullptr)); // the seed of the explosions' offsets
    const uint16 low  = RSDK.GetTileLayerID("FG Low");
    const uint16 high = RSDK.GetTileLayerID("FG High");
    Zone->fgLayers    = 0;
    if (low < LAYER_COUNT)
        Zone->fgLayers |= 1 << low;
    if (high < LAYER_COUNT)
        Zone->fgLayers |= 1 << high;
    const uint16 platform = RSDK.GetTileLayerID("Platform");
    if (platform < LAYER_COUNT)
        Zone->fgLayers |= 1 << platform;

    const uint16 move = RSDK.GetTileLayerID("Move");
    Zone->highLayer   = high;
    Zone->moveLayer   = move;
    Zone->highLayers  = high && high < LAYER_COUNT ? 1 << high : 0;
    Zone->moveLayers  = move && move < LAYER_COUNT ? 1 << move : 0;

    TileLayer *layer   = low < LAYER_COUNT ? RSDK.GetTileLayer(low) : nullptr;
    const int32 width  = layer ? layer->width << 4 : 0x7fff;
    const int32 height = layer ? layer->height << 4 : 0x7fff;
    Zone->timer        = 0;
    Zone->ringFrame    = 0;
    for (int32 i = 0; i < 4; ++i) {
        Zone->cameraBoundsL[i] = 0;
        Zone->cameraBoundsR[i] = width;
        Zone->cameraBoundsT[i] = 0;
        Zone->cameraBoundsB[i] = height;
        Zone->playerBoundsL[i] = 0;
        Zone->playerBoundsR[i] = width << 16;
        Zone->playerBoundsT[i] = 0;
        Zone->playerBoundsB[i] = height << 16;
        Zone->deathBoundary[i] = height << 16;
        Zone->playerBoundActiveL[i] = 1;
        Zone->playerBoundActiveR[i] = 1;
        Zone->playerBoundActiveT[i] = 0;
        Zone->playerBoundActiveB[i] = 0;
    }
    Zone->autoScrollSpeed = 0;
    Zone->fgLayer   = low < LAYER_COUNT ? low : 0;
    static const uint8 kDrawGroups[7] = { 0, 6, 2, 8, 4, 12, 14 };
    std::memcpy(Zone->drawGroups, kDrawGroups, sizeof(kDrawGroups));
    // As the original's slot 12: the Zone entity, after the players.
    RSDK.ResetEntitySlot(zb::kZoneSlot, Zone->classID, nullptr);
}

void Zone_Serialize(void) {}

} // namespace

void PlaySfxAt(uint16 sfx, int32 x, int32 y)
{
    const s3k_sfx_position::Heard heard =
        s3k_sfx_position::place(x, y, ScreenInfo->position.x, ScreenInfo->position.y, ScreenInfo->center.x, ScreenInfo->center.y);
    const int32 channel = RSDK.PlaySfx(sfx, false, 0xff);
    if (channel >= 0)
        RSDK.SetChannelAttributes(static_cast<uint8>(channel), heard.volume, heard.pan, 1.0f);
}

void Zone_StartFadeOut(int32 speed, int32 colour)
{
    uint8 *e = static_cast<uint8 *>(RSDK.GetEntity(zb::kZoneSlot));
    pd::ZoneFade fade;
    s3k_layout::load(fade, e);
    pd::start_fade_out(fade, fadeScene, speed, colour);
    s3k_layout::store(fade, e);
}

void Zone_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Zone), "Zone", sizeof(EntityZone), sizeof(ObjectZone), Zone_Update, Zone_LateUpdate,
                        Zone_StaticUpdate, Zone_Draw, Zone_Create, Zone_StageLoad, nullptr, nullptr, Zone_Serialize, nullptr);
}

} // namespace s3k
