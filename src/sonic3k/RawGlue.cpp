// Sonic 3 & Knuckles: the engine side of the cores that work on raw entities (RawGlue.hpp).
#include "RawGlue.hpp"

#include <deque>
#include <string>
#include <vector>

#include "SceneGlobals.hpp"
#include "aiz_bombing.hpp"
#include "debris_fragments.hpp"
#include "fire_breath.hpp"
#include "EntityLayout.hpp"
#include "generic_trigger.hpp"
#include "gusher.hpp"
#include "cnz_act2.hpp"
#include "cnz_setup.hpp"
#include "icz_setup.hpp"
#include "lbz_act_end.hpp"
#include "lbz_setup.hpp"
#include "lbz_space.hpp"
#include "hcz_flood.hpp"
#include "mgz_act2.hpp"
#include "mgz_setup.hpp"
#include "player_input.hpp"
#include "screw_mobile.hpp"
#include "water.hpp"

namespace s3k {

ObjectRaw *RawStatics[s3k_raw::kClassCount] = {};

namespace {

using namespace s3k_raw;

/** What a core reads or writes that the engine side does not have: noted once, and a place to write to. */
uint8 *Unknown(const char *what, int off)
{
    static uint8 nowhere[8];
    static bool reported = false;
    if (!reported)
        RSDK.PrintLog(PRINT_ERROR, "[Sonic 3 & Knuckles] RawGlue: %s +0x%x is not known", what, off);
    reported = true;
    std::memset(nowhere, 0, sizeof(nowhere));
    return nowhere;
}

std::deque<std::vector<std::uint64_t>> &Links()
{
    static std::deque<std::vector<std::uint64_t>> links;
    return links;
}

} // namespace

uint16 ZoneSprites(const char *file)
{
    const char *folder = "3K_AIZ/";
    if (RSDK.CheckSceneFolder("3K_HCZ1") || RSDK.CheckSceneFolder("3K_HCZ2"))
        folder = "3K_HCZ/";
    if (RSDK.CheckSceneFolder("3K_MGZ"))
        folder = "3K_MGZ/";
    if (RSDK.CheckSceneFolder("3K_CNZ"))
        folder = "3K_CNZ/";
    if (RSDK.CheckSceneFolder("3K_ICZ1") || RSDK.CheckSceneFolder("3K_ICZ2"))
        folder = "3K_ICZ/";
    if (RSDK.CheckSceneFolder("3K_LBZ1") || RSDK.CheckSceneFolder("3K_LBZ2"))
        folder = "3K_LBZ/";
    return RSDK.LoadSpriteAnimation((std::string(folder) + file).c_str(), SCOPE_STAGE);
}

uint8 *RawGlue::ZoneFields::at(int off)
{
    // From the ring frame to the scroll speed the static's fields lie as the original's.
    static_assert(offsetof(ObjectZone, autoScrollSpeed) - offsetof(ObjectZone, ringFrame) == 0x220 - 0x148);
    if (off >= 0x148 && off < 0x224)
        return reinterpret_cast<uint8 *>(&Zone->ringFrame) + (off - 0x148);
    if (off >= 0x25c && off < 0x263)
        return &Zone->drawGroups[off - 0x25c];
    switch (off) {
        case 0x4: return reinterpret_cast<uint8 *>(&Zone->act);
        case 0x898: { // the zone's acts have their own files: neither AIZ nor HCZ nor MGZ
            static std::int32_t ownFiles;
            return reinterpret_cast<uint8 *>(&(ownFiles = 0));
        }
        case 0x8: return reinterpret_cast<uint8 *>(&Zone->actEnd.callback);
        case 0x10: return reinterpret_cast<uint8 *>(&Zone->actEnd.timer);
        case 0x17: return reinterpret_cast<uint8 *>(&Zone->actEnd.priority);
        case 0x18: return reinterpret_cast<uint8 *>(&Zone->field18);
        case 0x224: return reinterpret_cast<uint8 *>(&Zone->field224);
        case 0x240: return &Zone->fgLayers;
        case 0x242: return reinterpret_cast<uint8 *>(&Zone->fgLayer);
        case 0x244: return reinterpret_cast<uint8 *>(&Zone->highLayer);
        case 0x246: return reinterpret_cast<uint8 *>(&Zone->moveLayer);
        case 0x250: return reinterpret_cast<uint8 *>(&Zone->highLayers);
        case 0x254: return reinterpret_cast<uint8 *>(&Zone->moveLayers);
        default: return Unknown("the Zone's static", off);
    }
}

Static RawGlue::music()
{
    static std::int32_t fields[0x250 / 4];
    fields[0x24c / 4] = Music_ActiveTrack();
    return { reinterpret_cast<uint8 *>(fields) };
}

Static RawGlue::st(Cls c)
{
    if (c == kAnimals)
        return { Animals_StaticFields() };
    if (c == kDebris) { // the fragments, the speeds and the zone folder's sprites
        namespace fr = s3k_fragments;
        static std::int32_t fields[fr::kStaticSize / 4];
        const Static debris{ reinterpret_cast<uint8 *>(fields) };
        if (debris.i32(fr::kSpritesFile) == 0)
            fr::static_load(debris);
        debris.u16(fr::kSpritesFile) = debris.u16(fr::kSpritesUsed) = ZoneSprites("Debris.bin");
        return debris;
    }
    if (c == kExplosion) { // to read: the sprites and the sound of something destroyed
        static std::int32_t fields[0x14 / 4];
        const Static explosions{ reinterpret_cast<uint8 *>(fields) };
        explosions.u16(4)    = Explosion ? Explosion->aniFrames : static_cast<uint16>(-1);
        explosions.u16(0x10) = Explosion ? Explosion->sfxDestroy : static_cast<uint16>(-1);
        return explosions;
    }
    if (c == kShield) { // to read: the sound of the fire
        static std::int32_t fields[0x18 / 4];
        const Static shields{ reinterpret_cast<uint8 *>(fields) };
        shields.u16(0x12) = Shield ? Shield->sfxFireDash : static_cast<uint16>(-1);
        return shields;
    }
    if (c == kItemBox) { // to read: the sprites, the box and the sound
        static std::int32_t fields[0x1c / 4];
        const Static boxes{ reinterpret_cast<uint8 *>(fields) };
        if (ItemBox)
            std::memcpy(boxes.at(4), &ItemBox->hitboxItemBox, sizeof(Hitbox));
        boxes.u16(0x18) = ItemBox ? ItemBox->aniFrames : static_cast<uint16>(-1);
        boxes.u16(0x1a) = ItemBox ? ItemBox->sfxDestroy : static_cast<uint16>(-1);
        return boxes;
    }
    if (c == kSpring) { // to read: the sound
        static std::int32_t fields[0x18 / 4];
        const Static springs{ reinterpret_cast<uint8 *>(fields) };
        springs.u16(6) = Spring ? Spring->sfxSpring : static_cast<uint16>(-1);
        return springs;
    }
    if (c == kFXAniTiles) { // to read: the sprites
        static std::int32_t fields[8 / 4];
        const Static tiles{ reinterpret_cast<uint8 *>(fields) };
        tiles.u16(4) = FXAniTiles ? FXAniTiles->aniFrames : static_cast<uint16>(-1);
        return tiles;
    }
    if (c == kPlatformClass) { // to read: the class, the sprites and the sounds
        static std::int32_t fields[0x40 / 4];
        const Static platforms{ reinterpret_cast<uint8 *>(fields) };
        platforms.u16(0)    = Platform ? Platform->classID : 0;
        platforms.u16(4)    = Platform_Frames();
        platforms.u16(0x34) = Platform_PulleySfx();
        platforms.u16(0x38) = Platform_SlideSfx();
        platforms.u16(0x3c) = Platform_BreakSfx();
        return platforms;
    }
    if (c == kWater) {
        using Body = s3k_water::WaterStatic;
        static_assert(offsetof(Body, level) == 4 && offsetof(Body, target_level) == 0xc && offsetof(Body, level_speed) == 0x10
                      && offsetof(Body, ani_frames) == 0x8c && offsetof(Body, sfx_splash) == 0xa2 && offsetof(Body, channel_r) == 0xbc);
        static Body none;
        return { reinterpret_cast<uint8 *>(Water ? &Water->body : &none) };
    }
    return { reinterpret_cast<uint8 *>(RawStatics[c]) };
}

uint16 RawGlue::id(Cls c)
{
    auto of = [](const auto *object) { return object ? object->classID : static_cast<uint16>(TYPE_BLANK); };
    switch (c) {
        case kPlayer: return of(Player);
        case kBoundsMarker: return of(BoundsMarker);
        case kDebris: return of(Debris);
        case kExplosion: return of(Explosion);
        case kButton: return of(Button);
        case kAnimals: return of(Animals);
        case kRing: return of(Ring);
        case kActClear: return of(ActClear);
        case kMusic: return of(Music);
        case kSignPost: return of(SignPost);
        case kDust: return of(Dust);
        case kFXAniTiles: return of(FXAniTiles);
        case kHUD: return of(HUD);
        case kBreakableWall: return of(BreakableWall);
        case kWater: return of(Water);
        case kCollapsingPlatform: return of(CollapsingPlatform);
        case kShield: return of(Shield);
        case kItemBox: return of(ItemBox);
        case kPlatformClass: return of(Platform);
        case kCamera: return of(Camera);
        case kStarPost: return of(StarPost);
        case kSpikes: return of(Spikes);
        case kSpring: return of(Spring);
        case kFXTileModifier: return of(FXTileModifier);
        case kFXFade: return of(FXFade);
        default: return of(RawStatics[c]);
    }
}

Ref<std::int32_t> RawGlue::screen(int off)
{
    switch (off) {
        case 0x0: return { reinterpret_cast<uint8 *>(&ScreenInfo->position.x) };
        case 0x4: return { reinterpret_cast<uint8 *>(&ScreenInfo->position.y) };
        case 0x8: return { reinterpret_cast<uint8 *>(&ScreenInfo->size.x) };
        case 0xc: return { reinterpret_cast<uint8 *>(&ScreenInfo->size.y) };
        case 0x10: return { reinterpret_cast<uint8 *>(&ScreenInfo->center.x) };
        case 0x14: return { reinterpret_cast<uint8 *>(&ScreenInfo->center.y) };
        default: return { Unknown("the screen", off) };
    }
}

Ref<std::int32_t> RawGlue::layer(int i, int off)
{
    TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
    if (!layer)
        return { Unknown("a missing tile layer", off) };
    if (off == 0xc)
        return { reinterpret_cast<uint8 *>(&layer->position.x) };
    if (off == 0x10)
        return { reinterpret_cast<uint8 *>(&layer->position.y) };
    if (off == 0x14)
        return { reinterpret_cast<uint8 *>(&layer->parallaxFactor) };
    if (off == 0x18)
        return { reinterpret_cast<uint8 *>(&layer->scrollSpeed) };
    if (off == 0x1c)
        return { reinterpret_cast<uint8 *>(&layer->scrollPos) };
    if (off == 0x20)
        return { reinterpret_cast<uint8 *>(&layer->deformationOffset) };
    if (off >= 0x28 && off < 0x1028)
        return { reinterpret_cast<uint8 *>(&layer->deformationData[(off - 0x28) / 4]) };
    if (off >= 0x2040 && (off - 0x2040) % 0x14 == 0)
        return { reinterpret_cast<uint8 *>(&layer->scrollInfo[(off - 0x2040) / 0x14].scrollPos) };
    return { Unknown("a tile layer", off) };
}
int RawGlue::ground_layer() { return Zone->fgLayer; }
std::uint64_t RawGlue::layer_address(int i)
{
    static std::int32_t nowhere;
    TileLayer *layer    = RSDK.GetTileLayer(static_cast<uint16>(i));
    std::int32_t *place = layer ? &layer->scrollInfo[0].scrollPos : &nowhere;
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(place)) - 0x2040;
}
int RawGlue::layer_lines(int i)
{
    const TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
    return layer ? layer->scrollInfoCount : 0;
}
Ref<std::int32_t> RawGlue::layer_parallax(int i, int line)
{
    return { reinterpret_cast<uint8 *>(&RSDK.GetTileLayer(static_cast<uint16>(i))->scrollInfo[line].parallaxFactor) };
}
int RawGlue::layer_height(int i)
{
    const TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
    return layer ? layer->height : 0;
}
int RawGlue::layer_width(int i)
{
    const TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
    return layer ? layer->width : 0;
}
void RawGlue::layer_group(int i, int group)
{
    if (TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i)))
        layer->drawGroup[0] = static_cast<uint8>(group);
}

Ref<std::int32_t> RawGlue::scene(SceneField f)
{
    static std::int32_t rightBound;
    if (f == kSceneRightBound)
        return { reinterpret_cast<uint8 *>(&rightBound) };
    if (f == kSceneCard)
        return { reinterpret_cast<uint8 *>(&S3K_SceneGlobals().transfer.mode) };
    if (f == kSceneStored)
        return { reinterpret_cast<uint8 *>(&S3K_SceneGlobals().transfer.stored) };
    if (f == kSceneOutside)
        return { reinterpret_cast<uint8 *>(&S3K_SceneGlobals().act_reset) };
    static std::int32_t fromAct[4]; // Icecap's timer and the clock, from its first act into the second
    if (f == kSceneTimer)
        return { reinterpret_cast<uint8 *>(&fromAct[3]) };
    if (f >= kSceneClock && f < kSceneClock + 3)
        return { reinterpret_cast<uint8 *>(&fromAct[f - kSceneClock]) };
    if (f == kSceneMusicKept)
        return { reinterpret_cast<uint8 *>(Music_SuppressAuto()) };
    if (f >= kSceneKept && f < kSceneKeptEnd)
        return { &S3K_SceneGlobals().triggers[4 * (f - kSceneKept)] };
    static std::int32_t value;
    value = f == kScenePlayers ? S3K_SceneGlobals().players : f == kSceneGame ? 4 : f == kSceneSuperMusic || f == kSceneTileMode ? 1 : 0;
    return { reinterpret_cast<uint8 *>(&value) };
}

std::uint16_t RawGlue::sprites(const char *file)
{
    return ZoneSprites(file);
}

int RawGlue::check(Check c, Ent player, Ent e, Box b)
{
    Hitbox box{ b.left, b.top, b.right, b.bottom };
    switch (c) {
        case kSolid: return Player_CheckCollisionBox(player.p, e.p, &box);
        case kPlatform: return Player_CheckCollisionPlatform(player.p, e.p, &box);
        case kTouch: return Player_CheckCollisionTouch(player.p, e.p, &box);
        default: return Player_CheckBadnikTouch(player.p, e.p, &box);
    }
}

void RawGlue::setup_tiles(int animation, int frame)
{
    if (!S3K_AIZSetup || !FXAniTiles)
        return;
    RSDK.SetSpriteAnimation(FXAniTiles->aniFrames, static_cast<uint16>(animation), &S3K_AIZSetup->aniTiles, true, frame);
    RSDK.DrawDynamicAniTiles(&S3K_AIZSetup->aniTiles, 0x2ec);
}

bool RawGlue::can_act(Ent p)
{
    s3k_player_input::InputPlayer input;
    s3k_layout::load(input, p.p);
    s3k_player_input::InputContext context;
    context.player_class = Player->classID;
    return s3k_player_input::can_act(input, context);
}
bool RawGlue::in_bubble(Ent p)
{
    bool found = false;
    each(kWater, false, [&](Ent e) { found |= e.u64(0x60) == s3k_water::kStateBubbleHeld && (e.u8(0xe0) & 1 << (slot(p) & 7)) != 0; });
    return found;
}
int RawGlue::touch_default(Ent p, Ent e, Box b)
{
    // with the player's centre.
    if (p.i32(0x304) != 0)
        return 0;
    Hitbox box{ b.left, b.top, b.right, b.bottom }, centre = {};
    return Object_CheckTouch(e.p, &box, p.p, &centre);
}
void RawGlue::grow(Ent e, int off, std::uint64_t address)
{
    std::vector<std::uint64_t> all;
    if (e.u64(off) != 0) {
        const std::uint64_t *from = reinterpret_cast<const std::uint64_t *>(static_cast<std::uintptr_t>(e.u64(off)));
        all.assign(from, from + (e.u64(off + 8) - e.u64(off)) / 8);
    }
    all.push_back(address);
    Links().push_back(std::move(all));
    const std::vector<std::uint64_t> &kept = Links().back();
    e.u64(off)        = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(kept.data()));
    e.u64(off + 8)    = e.u64(off) + 8 * kept.size();
    e.u64(off + 0x10) = static_cast<std::uint64_t>(e.u64(off + 8));
}
int RawGlue::frame_side(Ent e, int off, int frame, bool height)
{
    const SpriteFrame *f = RSDK.GetFrame(st(kGusher).u16(s3k_gusher::kSprites), animator(e, off)->animationID, frame);
    return !f ? 0 : height ? f->height : f->width;
}
void RawGlue::ring_sound()
{
    const int channel = RSDK.PlaySfx(Ring->sfxRing, false, 0xff);
    set_channel(channel, 1.0f, Ring->panLeft ? -1.0f : 1.0f, 1.0f);
    Ring->panLeft = !Ring->panLeft;
}
Box RawGlue::own_box(Ent p)
{
    const Hitbox *over;
    std::memcpy(&over, p.p + 0x198, sizeof(over));
    return over ? Box{ over->left, over->top, over->right, over->bottom } : hitbox(p, 0x138);
}
Box RawGlue::water_centre()
{
    Box b;
    if (Water)
        std::memcpy(&b, Water->body.hitbox_player, sizeof(b));
    return b;
}
void RawGlue::drop_links() { Links().clear(); }

void RawGlue::run_zone_state(Ent)
{
    // Run by the bosses in a row, not here, and by the results of Hydrocity Act 1.
    if (Zone->actEnd.callback == kHCZActEnd)
        HCZ_ActEnd();
    else if (Zone->actEnd.callback == kHCZAct2End)
        HCZ_Act2End();
    else if (Zone->actEnd.callback == kMGZActEnd)
        MGZ_ActEnd();
    else if (Zone->actEnd.callback == kCNZActEnd)
        CNZ_ActEnd();
    else if (Zone->actEnd.callback == kCNZAct2End)
        CNZ_Act2End();
    else if (Zone->actEnd.callback == kICZActEnd)
        ICZ_ActEnd();
    else if (Zone->actEnd.callback == kICZActGoOn)
        ICZ_ActGoOn();
    else if (Zone->actEnd.callback == kICZAct2End)
        ICZ_Act2End();
    else if (Zone->actEnd.callback == kLBZActEnd)
        LBZ_ActEnd();
    else
        MGZ_Act2End(Zone->actEnd.callback);
}

void RawGlue::store_act(std::int32_t x, std::int32_t y) { ActTransfer_Store(x, y); }
void RawGlue::restore_act(std::int32_t x, std::int32_t y, int mode) { ActTransfer_Restore(x, y, mode); }
bool RawGlue::act_stored() { return ActTransfer_Stored(); }

uint16 RawGlue::player_sfx(int off)
{
    switch (off) {
        case 0x123e: return Player->superSonicFrames; // no sound, his sprites
        case 0x124c: return Player->sfxJump;
        case 0x124e: return Player->sfxRoll;
        case 0x1252: return Player->sfxRelease;
        case 0x125e: return Player->sfxPimPom;
        case 0x1262: return Player->sfxGrab;
        case 0x1264: return Player->sfxFlying;
        case 0x1274: return Player->sfxLand;
        case 0x127a: return Player->sfxTransform;
        default: return static_cast<uint16>(-1);
    }
}
Ref<std::int32_t> RawGlue::music_ref(int off)
{
    if (off == 0x250)
        return { reinterpret_cast<uint8 *>(Music_NextTrack()) };
    if (off == 0x258)
        return { reinterpret_cast<uint8 *>(Music_RestartTrack()) };
    return music().i32(off);
}
void RawGlue::camera_free()
{
    Camera->defaultX = Camera->maxX;
    Camera->defaultY = Camera->maxY;
    Camera->maxX     = (Camera->maxX & 0xffff) | 0x160000;
}
void RawGlue::camera_bound()
{
    Camera->maxX = Camera->defaultX;
    Camera->maxY = Camera->defaultY;
}
void RawGlue::camera_close()
{
    Camera->defaultX = Camera->maxX;
    Camera->defaultY = Camera->maxY;
    Camera->maxX = Camera->maxY = 0x200000;
}
void RawGlue::camera_ahead()
{
    if (Camera->maxX >> 16 == 0x16)
        return;
    camera_free();
    Camera->maxY = (Camera->maxY & 0xffff) | 0x1c0000;
}
void RawGlue::run_wrap(std::uint64_t callback)
{
    if (callback == s3k_icz::kRoundUp || callback == s3k_icz::kRoundDown)
        s3k_icz::round_done(callback == s3k_icz::kRoundUp, *this);
}
void RawGlue::pass_post(int at, Ent p)
{
    s3k_starpost::StarPostStatic &posts = StarPost_Static();
    const Ent post                      = entity(at);
    const int id                        = p.u16(0x196) & 3;
    posts.post_ids[id]                  = static_cast<std::uint16_t>(at);
    posts.pos_x[id]                     = post.i32(8);
    posts.pos_y[id]                     = post.i32(0xc);
    posts.dirs[id]                      = post.u8(0x56);
    posts.stored_minutes                = SceneInfo->minutes;
    posts.stored_seconds                = SceneInfo->seconds;
    posts.stored_ms                     = SceneInfo->milliseconds;
    for (int i = 0; i < 3; ++i) posts.stats[i] = p.i32(0x390 + 4 * i);
    for (int i = 0; i < 6; ++i) posts.stats[3 + i] = p.u8(0x39c + i);
}
void RawGlue::ani_tiles(int animation, int frame, int tile)
{
    if (!FXAniTiles)
        return;
    Animator animator = {};
    RSDK.SetSpriteAnimation(FXAniTiles->aniFrames, static_cast<uint16>(animation), &animator, true, frame);
    RSDK.DrawDynamicAniTiles(&animator, static_cast<uint16>(tile));
}
Ref<std::uint8_t> RawGlue::pause_allowed()
{
    static uint8 pause; // the PauseMenu's +8: the menu is the engine's here
    return { &pause };
}

void RawGlue::move_on(Ent p, std::int32_t vx, std::int32_t vy)
{
    // Who is held has no tile mode of his own, but the original's move collides all the same.
    const std::int32_t mode = p.i32(0x48);
    p.i32(0x48)             = 1;
    Player_MoveBy(p.p, vx, vy);
    p.i32(0x48) = mode;
}
void RawGlue::palette_blend(int bank, int index, std::uint32_t a, std::uint32_t b, int part)
{
    color from = a, to = b;
    RSDK.BlendColors(static_cast<uint8>(bank), &from, &to, part, index, 1);
}
s3k_raw::Box RawGlue::inner_box(Ent p)
{
    const Hitbox *over;
    std::memcpy(&over, p.p + 0x1a0, sizeof(over));
    return over ? Box{ over->left, over->top, over->right, over->bottom } : hitbox(p, 0x138);
}
void RawGlue::history_from(Ent p)
{
    s3k_player_input::SidekickStatic &sidekick = Player->sidekick;
    sidekick.target_x = p.i32(8);
    sidekick.target_y = p.i32(0xc);
    for (auto &place : sidekick.pos) {
        place[0] = p.i32(8);
        place[1] = p.i32(0xc);
    }
}

void RawGlue::run_trigger(std::uint64_t callback, Ent e)
{
    namespace gt = s3k_generic_trigger;
    switch (callback) {
        case gt::kBGOffset:
            if (RawStatics[kBombing])
                gt::bg_offset(e, *this);
            break;
        case s3k_hcz::kTriggerFall: s3k_hcz::trigger_fall(*this); break;
        case s3k_screw::kTriggerBoss: HCZ_SpawnBoss(); break;
        case s3k_mgz::kTriggerFall: s3k_mgz::trigger_fall(*this); break;
        case s3k_mgz::kTriggerMusic: s3k_mgz::trigger_music(*this); break;
        case s3k_cnz::kTriggerIntro: s3k_cnz::trigger_intro(*this); break;
        case s3k_cnz::kTriggerMiniboss: s3k_cnz::trigger_miniboss(*this); break;
        case s3k_cnz::kTriggerBackwards: s3k_cnz::trigger_backwards(*this); break;
        case s3k_cnz::kTriggerBoss: s3k_cnz::trigger_boss(*this); break;
        case s3k_cnz::kTriggerWater: s3k_cnz::trigger_water(*this); break;
        case s3k_cnz::kTriggerCapsule: s3k_cnz::trigger_capsule(*this); break;
        case s3k_cnz::kTriggerMarkersOn: s3k_cnz::trigger_markers_on(*this); break;
        case s3k_cnz::kTriggerMarkersOff: s3k_cnz::trigger_markers_off(*this); break;
        case s3k_icz::kTriggerWrap:
        case s3k_icz::kTriggerNoWrap:
        case s3k_icz::kTriggerSlide:
        case s3k_icz::kTriggerNoSlide:
        case s3k_icz::kTriggerMusic:
        case s3k_icz::kTriggerNextAct:
        case s3k_icz::kTriggerOut: s3k_icz::trigger(callback, *this); break;
        case s3k_lbz::kTriggerWalls:
        case s3k_lbz::kTriggerLand:
        case s3k_lbz::kTriggerFall: s3k_lbz::trigger(callback, *this); break;
        case s3k_lbz::kTriggerKnuckles:
        case s3k_lbz::kTriggerClears:
        case s3k_lbz::kTriggerBreaks: s3k_lbz::end_trigger(callback, *this); break;
        case s3k_lbz::kTriggerHangs:
        case s3k_lbz::kTriggerPasses:
        case s3k_lbz::kTriggerMobile:
        case s3k_lbz::kTriggerArena:
        case s3k_lbz::kTriggerThrown:
        case s3k_lbz::kTriggerFades:
        case s3k_lbz::kTriggerMusic:
        case s3k_lbz::kTriggerJumps: s3k_lbz::space_trigger(callback, e, *this); break;
        case gt::kNextLevel:
            gt::next_level(e, *this);
            // The players fall for the fade's 103 frames, longer than the bounds are deep below Angel Island: on the way to
            // the next level they would die in the dark, with the sound of it. Not from here on (the original does not do this).
            if (e.i32(0xa0) != 0) {
                for (int32 &bound : Zone->deathBoundary) bound = 0x7fff0000;
            }
            break;
        default:
            s3k_mgz::run_trigger(callback, *this);
            break;
    }
}

} // namespace s3k
