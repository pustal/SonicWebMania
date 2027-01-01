// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
// The object classes of the Sonic 3 & Knuckles logic. Only the classes listed here exist; the engine
// reports every other class of the game's configuration as unimplemented and creates none of them.
#include "S3KLink.hpp"
#include "player_state_air.hpp"
#include "player_sidekick.hpp"
#include "water.hpp"
#include "save_game.hpp"
#include "starpost.hpp"

namespace s3k {

/** Registers every implemented class with the engine. */
void RegisterObjects();

constexpr std::size_t kPlayerEntitySize = 0x460;

struct EntityPlayer {
    RSDK_ENTITY
    uint8 body[kPlayerEntitySize - 0x5f];
};
// The engine's header is the original's, 4 bytes shorter with 32-bit pointers (s3k_layout::host() maps it).
constexpr std::size_t kHeaderShift = 8 - sizeof(void *);
static_assert(offsetof(EntityPlayer, position) == 0x8 - kHeaderShift, "the entity header must match the original layout");
static_assert(offsetof(EntityPlayer, onGround) == 0x50 - kHeaderShift, "the entity header must match the original layout");
static_assert(offsetof(EntityPlayer, collisionMode) == 0x5a - kHeaderShift, "the entity header must match the original layout");
static_assert(offsetof(EntityPlayer, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

constexpr std::size_t kPlayerAnimator = 0x140 - offsetof(Animator, frameID);

struct ObjectPlayer {
    RSDK_OBJECT
    uint16 sonicFrames;
    uint16 superSonicFrames;
    uint16 tailsFrames;
    uint16 tailSpriteFrames;
    uint16 knuxFrames;
    uint16 amyFrames;
    uint16 sfxJump;
    uint16 sfxRoll;
    uint16 sfxSkid;
    uint16 sfxCharge;
    uint16 sfxRelease;
    uint16 sfxHurt;
    uint16 sfxLoseRings;
    uint16 sfxPimPom;
    uint16 sfxDrown;
    uint16 sfxPeelRelease, sfxDropDash, sfxGrab, sfxLand, sfxSlide, sfxEarthquake, sfxHammerJump, sfxHammerDash;
    uint16 sfxTransform;
    uint16 sfxFlying;
    int32 leaderSlot;     // the entity slot of player 1 (the screen follows it)
    int32 playerCount;
    s3k_player_input::SidekickStatic sidekick;
    int32 offscreenTimer;
    int32 idleTimer;
    int32 flag12cc;
    uint8 debugFlag;
};
extern ObjectPlayer *Player;

void Player_Register();
void Player_DisableInputs(uint8 *player, bool park);
/** the physics of @p player's state (its speeds, in the water, super). */
void Player_UpdatePhysics(uint8 *player);
/** The player moved by (@p vx, @p vy) as far as the ground and walls let it. */
void Player_MoveBy(uint8 *player, std::int32_t vx, std::int32_t vy);
/** The sprite animation @p file of the zone's own folder ("3K_HCZ/" for 3K_HCZ1 and 3K_HCZ2, "3K_MGZ/" for 3K_MGZ). */
uint16 ZoneSprites(const char *file);
/** the input slot saved by Player_DisableInputs back (a sidekick's AI starts its catch-up). */
void Player_RestoreInputs(uint8 *player);
void Player_SavedStats(int32 **lives, int32 **score, int32 **flags);
void Player_NewGame();
void Player_StartStats(int32 **lives, int32 **score, int32 **nextLife);
void Player_StartWith(int32 rings, int32 nextRingLife, int32 flags);
/** Scene +4: the characters, the leader in the low byte, the sidekick above. */
int32 Player_Characters();
/** player 1's lives, score and next-life score kept for the next act. */
void Player_SaveStats();
void Player_RunState(uint8 *player);
void Player_UpdateEntity(uint8 *player);
/** One of @p player's input states run now. */
void Player_RunInput(uint8 *player, std::uint64_t input);
/** the animation of @p player on the ground, by his speed. */
void Player_GroundAnimation(uint8 *player);
/** a sidekick off screen for 240 frames comes back flying. */
void Player_SidekickOffscreen(uint8 *player);
int16 Player_HitboxBottom(uint8 *player);
uint8 Player_CheckCollisionBox(uint8 *player, void *entity, Hitbox *hitbox);
/** a sidekick flying in (or a player) joins @p leader where it is. */
void Player_Arrive(uint8 *player, uint8 *leader);
void Player_Hurt(uint8 *player, bool32 forceKill);
bool32 Player_CheckHit(uint8 *player, int32 entityX);
/** @p player jumps off. */
void Player_JumpStart(uint8 *player);
void Player_StartFlying(uint8 *player); // Tails takes off
void Player_MakeAnew(uint8 *player);
void Player_RunGravity(uint8 *player);
bool32 Object_CheckTouch(const void *self, const Hitbox *hitbox, const void *other, const Hitbox *otherHitbox);
bool32 Player_CheckCollisionTouch(uint8 *player, void *entity, Hitbox *hitbox);
bool32 Player_CheckBadnikTouch(uint8 *player, void *badnik, Hitbox *hitbox);
bool32 Player_CheckBadnikBreak(uint8 *player, void *badnik, int32 destroy);
bool32 Player_CheckBossHit(uint8 *player, void *boss);
void Player_GiveScore(uint8 *player, int32 score);
bool32 Player_FireHurt(uint8 *player, void *entity);
bool32 Player_ProjectileHurt(uint8 *player, void *projectile);
bool32 Player_CheckCollisionPlatform(uint8 *player, void *entity, Hitbox *hitbox);

constexpr std::size_t kZoneEntitySize = 0x90;

struct EntityZone {
    RSDK_ENTITY
    uint8 body[kZoneEntitySize - 0x5f];
};
static_assert(offsetof(EntityZone, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectZone {
    RSDK_OBJECT
    int32 act; // +4: the act, 0 for the first
    uint8 fgLayers;
    int32 ringFrame;
    int32 timer;
    int32 cameraBoundsL[4], cameraBoundsR[4], cameraBoundsT[4], cameraBoundsB[4];
    int32 playerBoundsL[4], playerBoundsR[4], playerBoundsT[4], playerBoundsB[4];
    int32 deathBoundary[4];
    int32 playerBoundActiveL[4], playerBoundActiveR[4], playerBoundActiveT[4], playerBoundActiveB[4];
    int32 autoScrollSpeed;
    uint16 fgLayer;
    uint16 highLayer, moveLayer;
    uint32 highLayers, moveLayers;
    uint8 drawGroups[7];
    s3k_player::StateSlot actEnd; // +8: what runs at an act's end, behind the results
    int32 field18;
    int32 field224;
    int32 timeOver;
    int32 postScene, postSceneBefore;
    int32 randSeed;
};
extern ObjectZone *Zone;

void Zone_Register();
void Zone_StartFadeOut(int32 speed, int32 colour);
/** the sound from a position in the scene, quieter with the distance from the first screen's middle and from
 * its side. */
void PlaySfxAt(uint16 sfx, int32 x, int32 y);

constexpr std::size_t kCameraEntitySize = 0x108;

struct EntityCamera {
    RSDK_ENTITY
    uint8 body[kCameraEntitySize - 0x5f];
};
static_assert(offsetof(EntityCamera, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectCamera {
    RSDK_OBJECT
    int32 maxX, maxY;
    int32 defaultX, defaultY;
};
extern ObjectCamera *Camera;

void Camera_Register();
EntityCamera *Camera_SetTargetEntity(int32 screen, void *target);
/** The Camera's LateUpdate run on @p camera now (for an object that moves its player late). */
void Camera_LateUpdateEntity(void *camera);
/** @p camera's screen at its place at once, within the bounds. */
void Camera_FollowNow(void *camera);
/** the horizontal bounds of @p camera follow the Zone's now. */
void Camera_HorizontalBounds(void *camera);
void Camera_ShakeScreen(int32 screen, int32 x, int32 y, int32 periodX, int32 periodY);

// ---------------------------------------------------------------------------------------------------
// BoundsMarker: narrows the Zone's camera and player bounds while a player is near it (the original's
// layout, as the Player's).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kBoundsMarkerEntitySize = 0x1a8;

struct EntityBoundsMarker {
    RSDK_ENTITY
    uint8 body[kBoundsMarkerEntitySize - 0x5f];
};
static_assert(offsetof(EntityBoundsMarker, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectBoundsMarker {
    RSDK_OBJECT
};
extern ObjectBoundsMarker *BoundsMarker;

void BoundsMarker_Register();
/** its left (0) or right (1) side is no longer locked, for every player. */
void BoundsMarker_ReleaseLock(uint8 *marker, int side);
void BoundsMarker_OpenLock(uint8 *marker, int side);
void BoundsMarker_Apply(uint8 *marker, uint8 *player, bool camera);
void BoundsMarker_Restore(uint8 *marker, bool smooth);

// ---------------------------------------------------------------------------------------------------
// PlaneSwitch: switches the collision plane and draw group of the players passing it (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kPlaneSwitchEntitySize = 0x90;

struct EntityPlaneSwitch {
    RSDK_ENTITY
    uint8 body[kPlaneSwitchEntitySize - 0x5f];
};
static_assert(offsetof(EntityPlaneSwitch, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectPlaneSwitch {
    RSDK_OBJECT
};
extern ObjectPlaneSwitch *PlaneSwitch;

void PlaneSwitch_Register();

// ---------------------------------------------------------------------------------------------------
// Ring: the stage's rings, their sparkles and the players' ring count (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kRingEntitySize = 0xe8;

struct EntityRing {
    RSDK_ENTITY
    uint8 body[kRingEntitySize - 0x5f];
};
static_assert(offsetof(EntityRing, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectRing {
    RSDK_OBJECT
    Hitbox hitbox;
    int32 panLeft;
    uint16 aniFrames;
    uint16 sfxRing;
};
extern ObjectRing *Ring;

void Ring_Register();
void Ring_LoseRings(int32 x, int32 y, int32 count, uint8 plane, uint8 drawGroup);
void Ring_LoseHyperRings(int32 x, int32 y, int32 count, uint8 plane);
void Ring_GiveRings(uint8 *player, int32 amount, bool32 playSound);
void Ring_GiveLife(uint8 *player);

// ---------------------------------------------------------------------------------------------------
// Spikes: rows and columns of spikes that hurt at their points, some moving out and in (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kSpikesEntitySize = 0xb0;

struct EntitySpikes {
    RSDK_ENTITY
    uint8 body[kSpikesEntitySize - 0x5f];
};
static_assert(offsetof(EntitySpikes, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectSpikes {
    RSDK_OBJECT
    Animator verticalAnimator;
    Animator horizontalAnimator;
    uint16 aniFrames;
    int32 unknown5c, unknown60;
    uint16 sfxMove;
    uint16 sfxSpike;
};
extern ObjectSpikes *Spikes;

void Spikes_Register();

// ---------------------------------------------------------------------------------------------------
// AIZRockPile: piles of rocks, solid, pushed along or smashed by the right moves into Debris (the original's layout).
// Debris: the pieces of broken things, flying and falling until off screen.
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kAIZRockPileEntitySize = 0xc8, kDebrisEntitySize = 0x148;

struct EntityAIZRockPile {
    RSDK_ENTITY
    uint8 body[kAIZRockPileEntitySize - 0x5f];
};
static_assert(offsetof(EntityAIZRockPile, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct EntityDebris {
    RSDK_ENTITY
    uint8 body[kDebrisEntitySize - 0x5f];
};
static_assert(offsetof(EntityDebris, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectAIZRockPile {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxBreak;
    uint16 sfxPush;
};
extern ObjectAIZRockPile *AIZRockPile;

struct ObjectDebris {
    RSDK_OBJECT
};
extern ObjectDebris *Debris;

void AIZRockPile_Register();
void Debris_Register();

// Dust: a stand-in for the global class (Dust.cpp): only made as the respawn's marker, no puffs.
struct EntityDust {
    RSDK_ENTITY
};
struct ObjectDust {
    RSDK_OBJECT
};
extern ObjectDust *Dust;
void Dust_Register();

// ---------------------------------------------------------------------------------------------------
// Spring: springs up, down, sideways and diagonally, launching the players (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kSpringEntitySize = 0xb8;

struct EntitySpring {
    RSDK_ENTITY
    uint8 body[kSpringEntitySize - 0x5f];
};
static_assert(offsetof(EntitySpring, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectSpring {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxSpring;
};
extern ObjectSpring *Spring;

void Spring_Register();

// ---------------------------------------------------------------------------------------------------
// ItemBox: the monitors, solid, broken by an attack into their contents (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kItemBoxEntitySize = 0x138;

struct EntityItemBox {
    RSDK_ENTITY
    uint8 body[kItemBoxEntitySize - 0x5f];
};
static_assert(offsetof(EntityItemBox, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectItemBox {
    RSDK_OBJECT
    Hitbox hitboxItemBox;
    Hitbox hitboxHidden;
    int32 brokenFrame;
    uint16 aniFrames;
    uint16 sfxDestroy;
    uint16 sfxTeleport;
    uint16 sfxHyperRing;
    uint16 sfxPowerDown;
    uint16 sfxRecovery;
};
extern ObjectItemBox *ItemBox;

void ItemBox_Register();
void ItemBox_Setup(uint8 *itemBox, int32 type);

constexpr std::uint16_t kPlayerCount = 4;

constexpr std::size_t kShieldEntitySize = 0xc8;

struct EntityShield {
    RSDK_ENTITY
    uint8 body[kShieldEntitySize - 0x5f];
};
static_assert(offsetof(EntityShield, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectShield {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxBlueShield;
    uint16 sfxBubbleShield;
    uint16 sfxFireShield;
    uint16 sfxLightningShield;
    uint16 sfxInstaShield;
    uint16 sfxBubbleBounce;
    uint16 sfxFireDash;
    uint16 sfxLightningJump;
};
extern ObjectShield *Shield;

void Shield_Register();
/** the player's shield entity made again for their shield (or a shield there destroyed without one). */
void Shield_Restore(uint8 *player);
inline Animator *Shield_Animator(void *shield, int which)
{
    return reinterpret_cast<Animator *>(static_cast<uint8 *>(shield) + (which ? 0xa8 : 0x88) + 8 - offsetof(Animator, frameID));
}

// ---------------------------------------------------------------------------------------------------
// Explosion: the explosions of broken things and their spawners (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kExplosionEntitySize = 0xd0;

struct EntityExplosion {
    RSDK_ENTITY
    uint8 body[kExplosionEntitySize - 0x5f];
};
static_assert(offsetof(EntityExplosion, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectExplosion {
    RSDK_OBJECT
    uint16 aniFrames;
    Hitbox hitboxHurt;
    uint16 sfxExplosion;
    uint16 sfxDestroy;
    int32 soundTimer;
    int32 chainOffsets[14];
};
static_assert(sizeof(ObjectExplosion) == 0x50, "the static must match the original layout");
extern ObjectExplosion *Explosion;

void Explosion_Register();

// ---------------------------------------------------------------------------------------------------
// InvincibleStars: the stars around an invincible player, in the slot after the players (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kInvincibleStarsEntitySize = 0x138;

struct EntityInvincibleStars {
    RSDK_ENTITY
    uint8 body[kInvincibleStarsEntitySize - 0x5f];
};
static_assert(offsetof(EntityInvincibleStars, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectInvincibleStars {
    RSDK_OBJECT
    uint16 aniFrames;
};
extern ObjectInvincibleStars *InvincibleStars;

void InvincibleStars_Register();

// ---------------------------------------------------------------------------------------------------
// Music: the scene's track and the music stack (slots 40..47) with the music slot 9 (the original's layout; the
// static's fields live in Music.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kMusicEntitySize = 0xd8;

struct EntityMusic {
    RSDK_ENTITY
    uint8 body[kMusicEntitySize - 0x5f];
};
static_assert(offsetof(EntityMusic, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectMusic {
    RSDK_OBJECT
};
extern ObjectMusic *Music;

void Music_Register();
void Music_PlayJingle(int32 track);
void Music_PlayTrack(int32 track, bool stop);
void Music_TransitionTrack(int32 track, float speed);
void Music_FadeOut(float speed);
void Music_UseAIZSpeed();
void Music_UseHCZSpeed(); // S3K_HCZSetup's
/** Another setup's, by the addresses of its two functions. */
void Music_UseSpeedStates(std::uint64_t faster, std::uint64_t slower);
std::uint64_t Music_SpeedState(bool fast); // the slot's function, 0 for none
void Music_RunSpeedState(std::uint64_t callback);
void Music_Stop();                                   // the music's channel stopped
void Music_JingleFadeOut(int32 track, int32 transition);
void Music_ClearStack();
void Music_RestoreFade(float speed);
void Music_SetTrack(int32 track, const char *path, uint32 loop);
int32 Music_ActiveTrack();
int32 *Music_NextTrack();
int32 *Music_RestartTrack();
int32 *Music_SuppressAuto();
void Music_RestoreNow();                             // the stage's (or the power up's) music at once

// ---------------------------------------------------------------------------------------------------
// StarPost: the checkpoints (the original's layout; the static's fields live in StarPost.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kStarPostEntitySize = 0x110;

struct EntityStarPost {
    RSDK_ENTITY
    uint8 body[kStarPostEntitySize - 0x5f];
};
static_assert(offsetof(EntityStarPost, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectStarPost {
    RSDK_OBJECT
};
extern ObjectStarPost *StarPost;

void StarPost_Register();
void StarPost_ResetStarPosts();
void StarPost_Checkpoint(int32 *x, int32 *y, uint8 *dir, uint16 *id);
uint16 *StarPost_PostIDs();
uint8 *StarPost_StoredTime();
int32 *StarPost_Stats();
/** The StarPost static's fields. */
s3k_starpost::StarPostStatic &StarPost_Static();

// ---------------------------------------------------------------------------------------------------
// HUD: score, time, rings and lives (the original's layout; the static's fields live in HUD.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kHudEntitySize = 0x340;

struct EntityHUD {
    RSDK_ENTITY
    uint8 body[kHudEntitySize - 0x5f];
};
static_assert(offsetof(EntityHUD, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectHUD {
    RSDK_OBJECT
};
extern ObjectHUD *HUD;

void HUD_Register();

// ---------------------------------------------------------------------------------------------------
// GameOver: GAME OVER and TIME OVER (the original's layout; the static's fields live in GameOver.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kGameOverEntitySize = 0x1e0;

struct EntityGameOver {
    RSDK_ENTITY
    uint8 body[kGameOverEntitySize - 0x5f];
};
static_assert(offsetof(EntityGameOver, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectGameOver {
    RSDK_OBJECT
};
extern ObjectGameOver *GameOver;

void GameOver_Register();
void GameOver_SetPlayer(uint16 slot, int32 player);
void GameOver_SetMask(uint32 mask);
/** The time limit at the end of the Zone's Update (slot 12). */
void GameOver_TimeLimit();

// ---------------------------------------------------------------------------------------------------
// The Continue screen (3K_Ending's scene 4): EndingProp, S3K_EndingSetup, UIText and EggRobo with the original's
// layouts, as far as that scene uses them; the statics' fields live in ContinueScreen.cpp.
// ---------------------------------------------------------------------------------------------------
struct EntityEndingProp {
    RSDK_ENTITY
    uint8 body[0xc8 - 0x5f];
};
static_assert(offsetof(EntityEndingProp, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectEndingProp {
    RSDK_OBJECT
};
extern ObjectEndingProp *EndingProp;

struct EntityUIText {
    RSDK_ENTITY
    uint8 body[0xc0 - 0x5f];
};
static_assert(offsetof(EntityUIText, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectUIText {
    RSDK_OBJECT
};
extern ObjectUIText *UIText;

struct EntityEggRobo {
    RSDK_ENTITY
    uint8 body[0xe8 - 0x5f];
};
static_assert(offsetof(EntityEggRobo, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectEggRobo {
    RSDK_OBJECT
};
extern ObjectEggRobo *EggRobo;

struct EntityS3K_EndingSetup {
    RSDK_ENTITY
};
struct ObjectS3K_EndingSetup {
    RSDK_OBJECT
};
extern ObjectS3K_EndingSetup *S3K_EndingSetup;

void ContinueScreen_Register(); // the four

// ---------------------------------------------------------------------------------------------------
// TitleCard and FXFade: the act's title card and the screen fade (the original's layouts; the statics' fields live
// in TitleCard.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kTitleCardEntitySize = 0x150;
constexpr std::size_t kFXFadeEntitySize    = 0xa8;

struct EntityTitleCard {
    RSDK_ENTITY
    uint8 body[kTitleCardEntitySize - 0x5f];
};
static_assert(offsetof(EntityTitleCard, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct EntityFXFade {
    RSDK_ENTITY
    uint8 body[kFXFadeEntitySize - 0x5f];
};
static_assert(offsetof(EntityFXFade, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectTitleCard {
    RSDK_OBJECT
};
struct ObjectFXFade {
    RSDK_OBJECT
};
extern ObjectTitleCard *TitleCard;
extern ObjectFXFade *FXFade;

void TitleCard_Register(); // TitleCard and FXFade
void TitleCard_Start(const char *name, uint8 act);

// ---------------------------------------------------------------------------------------------------
// Animals and ScoreBonus: the animals a destroyed badnik sets free and its points (the original's layouts; the
// statics' fields live in Animals.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kAnimalsEntitySize    = 0xb0;
constexpr std::size_t kScoreBonusEntitySize = 0x88;

struct EntityAnimals {
    RSDK_ENTITY
    uint8 body[kAnimalsEntitySize - 0x5f];
};
static_assert(offsetof(EntityAnimals, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct EntityScoreBonus {
    RSDK_ENTITY
    uint8 body[kScoreBonusEntitySize - 0x5f];
};
static_assert(offsetof(EntityScoreBonus, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectAnimals {
    RSDK_OBJECT
};
struct ObjectScoreBonus {
    RSDK_OBJECT
};
extern ObjectAnimals *Animals;
extern ObjectScoreBonus *ScoreBonus;

void Animals_Register(); // Animals and ScoreBonus
/** The fields of Animals' static, laid out as the original's. */
uint8 *Animals_StaticFields();

// ---------------------------------------------------------------------------------------------------
// Cyclone (Rhinobot): AIZ's running badnik (the original's layout; the static's fields live in Cyclone.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kCycloneEntitySize = 0xe8;

struct EntityCyclone {
    RSDK_ENTITY
    uint8 body[kCycloneEntitySize - 0x5f];
};
static_assert(offsetof(EntityCyclone, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectCyclone {
    RSDK_OBJECT
};
extern ObjectCyclone *Cyclone;

void Cyclone_Register();

// ---------------------------------------------------------------------------------------------------
// Tulippon (Bloominator): AIZ's shooting flower and its balls (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kTulipponEntitySize = 0x98;

struct EntityTulippon {
    RSDK_ENTITY
    uint8 body[kTulipponEntitySize - 0x5f];
};
static_assert(offsetof(EntityTulippon, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectTulippon {
    RSDK_OBJECT
};
extern ObjectTulippon *Tulippon;

void Tulippon_Register();

// ---------------------------------------------------------------------------------------------------
// Saruder (Monkey Dude): AIZ's climbing, coconut-throwing monkey and its coconuts (the original's layout); its body
// is a Debris that follows it.
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kSaruderEntitySize = 0x160;

struct EntitySaruder {
    RSDK_ENTITY
    uint8 body[kSaruderEntitySize - 0x5f];
};
static_assert(offsetof(EntitySaruder, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectSaruder {
    RSDK_OBJECT
};
extern ObjectSaruder *Saruder;

void Saruder_Register();
void Saruder_DebrisFollow(uint8 *debris);

// ---------------------------------------------------------------------------------------------------
// Platform: the moving platforms that carry the players (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kPlatformEntitySize = 0x148;

struct EntityPlatform {
    RSDK_ENTITY
    uint8 body[kPlatformEntitySize - 0x5f];
};
static_assert(offsetof(EntityPlatform, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectPlatform {
    RSDK_OBJECT
};
extern ObjectPlatform *Platform;

void Platform_Register();
void Platform_UpdateEntity(uint8 *platform);
/** The static's place (+8 + 8 * player) of a player who stands on something that moves: x (0) or y (1). */
int32 *Platform_Stood(int player, int axis);
uint16 Platform_PulleySfx();
uint16 Platform_Frames();
uint16 Platform_SlideSfx();
uint16 Platform_BreakSfx();
/** a player stands on it; @p before are the players who did the frame before. */
void Platform_PlayerStands(uint8 *platform, uint8 *player, int slot, int before);
void Platform_CreateEntity(uint8 *platform);

// ---------------------------------------------------------------------------------------------------
// CollapsingPlatform: a ledge of the stage's tiles that breaks into falling pieces under a player, and
// BreakableWall's falling tile pieces (the original's layouts).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kCollapsingPlatformEntitySize = 0x2d8;

struct EntityCollapsingPlatform {
    RSDK_ENTITY
    uint8 body[kCollapsingPlatformEntitySize - 0x5f];
};
static_assert(offsetof(EntityCollapsingPlatform, body) == 0x5f - kHeaderShift,
              "the entity header must match the original layout");

struct ObjectCollapsingPlatform {
    RSDK_OBJECT
    Animator animator; // the TicMarks (the original static's +8)
    uint16 aniFrames;
    uint16 sfxBreak;
};
extern ObjectCollapsingPlatform *CollapsingPlatform;

constexpr std::size_t kBreakableWallEntitySize = 0xd8;

struct EntityBreakableWall {
    RSDK_ENTITY
    uint8 body[kBreakableWallEntitySize - 0x5f];
};
static_assert(offsetof(EntityBreakableWall, body) == 0x5f - kHeaderShift,
              "the entity header must match the original layout");

struct ObjectBreakableWall {
    RSDK_OBJECT
    Animator animator;   // the TicMarks (the original static's +8)
    uint16 aniFrames;
    uint16 sfxBreak;
    uint16 farPlane;
    uint16 scratch;
    int32 noScore;
    int32 floors;
    int32 kind;
    int32 zoneSet;
};
extern ObjectBreakableWall *BreakableWall;

void CollapsingPlatform_Register();
/** the wall @p wall in pieces, flung from @p side (2 the bottom); it stays itself. */
void BreakableWall_Break(uint8 *wall, int32 side);

// ---------------------------------------------------------------------------------------------------
// FXAniTiles: animates a strip of the stage's tiles from the zone's AniTiles animation (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kFXAniTilesEntitySize = 0x98;

struct EntityFXAniTiles {
    RSDK_ENTITY
    uint8 body[kFXAniTilesEntitySize - 0x5f];
};
static_assert(offsetof(EntityFXAniTiles, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectFXAniTiles {
    RSDK_OBJECT
    uint16 aniFrames; // the static's +4: the zone's AniTiles animation
};
extern ObjectFXAniTiles *FXAniTiles;

void FXAniTiles_Register();

// ---------------------------------------------------------------------------------------------------
// Water: the water level, the players under water and drowning, and the splashes (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kWaterEntitySize = 0x128;

struct EntityWater {
    RSDK_ENTITY
    uint8 body[kWaterEntitySize - 0x5f];
};
static_assert(offsetof(EntityWater, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectWater {
    RSDK_OBJECT
    s3k_water::WaterStatic body;
    Animator wakeAnimator;
};
extern ObjectWater *Water;

void Water_Register();
/** The water level (Water static +4), or null without the Water class. */
/** The underwater palette from the water's level down, for a stage setup: its bank and its draw-group hooks. */
void Water_UsePalette(uint8 bank);
std::int32_t *Water_Level();
std::int32_t Water_TargetLevel();
void Water_RunHeightTrigger(uint8 *water);
/** The update of a Water out of its turn. */
void Water_RunEntity(uint8 *water);
void Water_MoveTo(std::int32_t target, std::int32_t speed);
// The underwater palette's draw-group hooks, for a stage setup to register.

// ---------------------------------------------------------------------------------------------------
// SaveGame: the save file and the slot in use (SaveGame.cpp).
// ---------------------------------------------------------------------------------------------------
struct EntitySaveGame {
    RSDK_ENTITY
};
struct ObjectSaveGame {
    RSDK_OBJECT
};
extern ObjectSaveGame *SaveGame;

void SaveGame_Register();
s3k_save::SaveRam &SaveGame_Ram();
s3k_save::Slot *SaveGame_Slot();              // the slot in use, without saving one of its own
bool SaveGame_Ready();                        // the file's load has ended
void SaveGame_ClearSession();                 // a new game without saving
void SaveGame_Load(void (*done)(bool));       // the file into the memory; done(whether it is there) may come later
void SaveGame_Write(void (*done)(bool));
void SaveGame_StoreProgress();                // an act done
void SaveGame_StoreCheckpoint(uint8 direction); // a StarPost of that direction touched
void SaveGame_LoadCheckpoint();
int32 SaveGame_Zone();                        // the zone of the scene's folder, or -1
bool SaveGame_Counts();                       // the scene counts for the save
int SaveGame_CategorySize();                  // the scenes of the category in use, and the i-th's folder and id
void SaveGame_CategoryScene(int i, const char *&folder, char &id);
char SaveGame_SceneID();                      // the first character of the scene's id

// ---------------------------------------------------------------------------------------------------
// S3K_MenuSetup, S3K_SaveMenu and S3K_SaveSlot: the data select, scene 3K_Menu (the original's layouts).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kS3K_SaveMenuEntitySize = 0xe0;
constexpr std::size_t kS3K_SaveSlotEntitySize = 0x180;

struct EntityS3K_MenuSetup {
    RSDK_ENTITY
};
struct EntityS3K_SaveMenu {
    RSDK_ENTITY
    uint8 body[kS3K_SaveMenuEntitySize - 0x5f];
};
static_assert(offsetof(EntityS3K_SaveMenu, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct EntityS3K_SaveSlot {
    RSDK_ENTITY
    uint8 body[kS3K_SaveSlotEntitySize - 0x5f];
};
static_assert(offsetof(EntityS3K_SaveSlot, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectS3K_MenuSetup {
    RSDK_OBJECT
};
struct ObjectS3K_SaveMenu {
    RSDK_OBJECT
};
struct ObjectS3K_SaveSlot {
    RSDK_OBJECT
    Animator emptyAnimator;
};
extern ObjectS3K_MenuSetup *S3K_MenuSetup;
extern ObjectS3K_SaveMenu *S3K_SaveMenu;
extern ObjectS3K_SaveSlot *S3K_SaveSlot;

void S3K_SaveMenu_Register(); // the three

// ---------------------------------------------------------------------------------------------------
// TitleSeq and TitleElement: the title scene, from the SEGA logo to the menu on the title picture (the original's
// layouts).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kTitleSeqEntitySize     = 0xa8;
constexpr std::size_t kTitleElementEntitySize = 0xf0;

struct EntityTitleSeq {
    RSDK_ENTITY
    uint8 body[kTitleSeqEntitySize - 0x5f];
};
static_assert(offsetof(EntityTitleSeq, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct EntityTitleElement {
    RSDK_ENTITY
    uint8 body[kTitleElementEntitySize - 0x5f];
};
static_assert(offsetof(EntityTitleElement, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectTitleSeq {
    RSDK_OBJECT
};
struct ObjectTitleElement {
    RSDK_OBJECT
};
extern ObjectTitleSeq *TitleSeq;
extern ObjectTitleElement *TitleElement;

void TitleSeq_Register(); // TitleSeq and TitleElement

// ---------------------------------------------------------------------------------------------------
// S3K_AIZFire: the end of Angel Island Act 1 (the players held and looking up, then Act 2 loaded).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kS3K_AIZFireEntitySize = 0xa8;

struct EntityS3K_AIZFire {
    RSDK_ENTITY
    uint8 body[kS3K_AIZFireEntitySize - 0x5f];
};
static_assert(offsetof(EntityS3K_AIZFire, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectS3K_AIZFire {
    RSDK_OBJECT
};
extern ObjectS3K_AIZFire *S3K_AIZFire;

void S3K_AIZFire_Register();
/** State_Mini of a piece of jungle the fire throws (a Debris): whether it was destroyed. */
bool S3K_AIZFire_PieceMini(uint8 *debris);

// ---------------------------------------------------------------------------------------------------
// FireBreath: Eggman's flame craft, Angel Island Act 1's miniboss (in the burnt jungle) and the craft that bombs
// the jungle after S3K_AIZFire. Its bombs, flashes, flames and pieces are Debris entities.
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kFireBreathEntitySize = 0x140;

struct EntityFireBreath {
    RSDK_ENTITY
    uint8 body[kFireBreathEntitySize - 0x5f];
};
static_assert(offsetof(EntityFireBreath, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectFireBreath {
    RSDK_OBJECT
};
extern ObjectFireBreath *FireBreath;

void FireBreath_Register();

// ---------------------------------------------------------------------------------------------------
// WaterfallPlatform: a ledge in AIZ's waterfalls that comes out of the water and goes back in on a beat of the
// zone's timer, solid while its frame has a hitbox (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kWaterfallPlatformEntitySize = 0xc8;

struct EntityWaterfallPlatform {
    RSDK_ENTITY
    uint8 body[kWaterfallPlatformEntitySize - 0x5f];
};
static_assert(offsetof(EntityWaterfallPlatform, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectWaterfallPlatform {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxSplash;
};
extern ObjectWaterfallPlatform *WaterfallPlatform;

void WaterfallPlatform_Register();

// ---------------------------------------------------------------------------------------------------
// ZipRope: AIZ's vine that a player in the air grabs and slides down on, then swings round its end or burns and
// falls away (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kZipRopeEntitySize = 0x158;

struct EntityZipRope {
    RSDK_ENTITY
    uint8 body[kZipRopeEntitySize - 0x5f];
};
static_assert(offsetof(EntityZipRope, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectZipRope {
    RSDK_OBJECT
    uint16 aniFrames;
};
extern ObjectZipRope *ZipRope;

void ZipRope_Register();

// ---------------------------------------------------------------------------------------------------
// SwingRope, BobbingLog, ForceSpin, FlingRamp: AIZ's swinging vine, the spiked log, the tunnels' ball triggers and the
// flinging ramps (the original's layouts), all in AIZPath.cpp.
// ---------------------------------------------------------------------------------------------------
struct EntitySwingRope {
    RSDK_ENTITY
    uint8 body[0x110 - 0x5f];
};
static_assert(offsetof(EntitySwingRope, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectSwingRope {
    RSDK_OBJECT
    uint16 aniFrames;
};
extern ObjectSwingRope *SwingRope;

struct EntityBobbingLog {
    RSDK_ENTITY
    uint8 body[0xb8 - 0x5f];
};
static_assert(offsetof(EntityBobbingLog, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectBobbingLog {
    RSDK_OBJECT
    uint16 aniFrames;
    Hitbox hitboxes[3];
};
extern ObjectBobbingLog *BobbingLog;

struct EntityForceSpin {
    RSDK_ENTITY
    uint8 body[0x88 - 0x5f];
};
static_assert(offsetof(EntityForceSpin, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectForceSpin {
    RSDK_OBJECT
    uint16 aniFrames;
};
extern ObjectForceSpin *ForceSpin;

struct EntityFlingRamp {
    RSDK_ENTITY
    uint8 body[0xa0 - 0x5f];
};
static_assert(offsetof(EntityFlingRamp, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectFlingRamp {
    RSDK_OBJECT
};
extern ObjectFlingRamp *FlingRamp;

bool SwingRope_RunHandle(uint8 *debris);
void AIZPath_Register();

// ---------------------------------------------------------------------------------------------------
// FlipBridge, WaterfallLog: AIZ2's bridge of turning planks and its waterfall's logs (the original's layouts), both in
// AIZBridge.cpp.
// ---------------------------------------------------------------------------------------------------
struct EntityFlipBridge {
    RSDK_ENTITY
    uint8 body[0xc0 - 0x5f];
};
static_assert(offsetof(EntityFlipBridge, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectFlipBridge {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxFlip;
    int32 nextGroup;
};
extern ObjectFlipBridge *FlipBridge;

struct EntityWaterfallLog {
    RSDK_ENTITY
    uint8 body[0x148 - 0x5f];
};
static_assert(offsetof(EntityWaterfallLog, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectWaterfallLog {
    RSDK_OBJECT
    uint16 aniFrames;
    int32 id;
    uint16 sfxSplash;
};
extern ObjectWaterfallLog *WaterfallLog;

/** The state @p callback of a WaterfallLog, from Platform's Update; whether it is one. */
bool WaterfallLog_RunState(uint8 *log, std::uint64_t callback);
void AIZBridge_Register();

// ---------------------------------------------------------------------------------------------------
// Meramora: AIZ2's caterpillar (the original's layout).
// ---------------------------------------------------------------------------------------------------
struct EntityMeramora {
    RSDK_ENTITY
    uint8 body[0x288 - 0x5f];
};
static_assert(offsetof(EntityMeramora, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectMeramora {
    RSDK_OBJECT
    uint16 aniFrames;
};
extern ObjectMeramora *Meramora;
void Meramora_Register();

// ---------------------------------------------------------------------------------------------------
// Button, FXTileModifier: the switches, and the stretches of the map that are copied over others (the original's layouts),
// both in Button.cpp with what S3K_AIZSetup does with them.
// ---------------------------------------------------------------------------------------------------
struct EntityButton {
    RSDK_ENTITY
    uint8 body[0xe0 - 0x5f];
};
static_assert(offsetof(EntityButton, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectButton {
    RSDK_OBJECT
    uint16 aniFrames;
    uint16 sfxButton;
};
extern ObjectButton *Button;

struct EntityFXTileModifier {
    RSDK_ENTITY
    uint8 body[0xf0 - 0x5f];
};
static_assert(offsetof(EntityFXTileModifier, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
struct ObjectFXTileModifier {
    RSDK_OBJECT
};
extern ObjectFXTileModifier *FXTileModifier;

void Button_Register();
/** S3K_AIZSetup's first frame: Knuckles' stretches of the map. */
void AIZSetup_StartModifiers();
void AIZSetup_CheckButtons(int32 &done, uint16 sfxLargeWall);

// ---------------------------------------------------------------------------------------------------
// Cylinder: here only its type 8, AIZ1's hollow tree that a running player spirals up (the original's layout).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kCylinderEntitySize = 0xe0;

struct EntityCylinder {
    RSDK_ENTITY
    uint8 body[kCylinderEntitySize - 0x5f];
};
static_assert(offsetof(EntityCylinder, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectCylinder {
    RSDK_OBJECT
};
extern ObjectCylinder *Cylinder;

void Cylinder_Register();

constexpr std::size_t kThreePathEntitySize = 0x88;

struct EntityThreePath {
    RSDK_ENTITY
    uint8 body[kThreePathEntitySize - 0x5f];
};
static_assert(offsetof(EntityThreePath, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectThreePath {
    RSDK_OBJECT
};
extern ObjectThreePath *ThreePath;

void ThreePath_Register();

/** One of FireBreath's Debris states (a bomb's, a flash's or a flame's) on @p debris: whether it is FireBreath's
 * (@p handled) and whether the debris was destroyed. */
bool FireBreath_RunPiece(uint8 *debris, std::uint64_t state, bool *handled);

// ---------------------------------------------------------------------------------------------------
// S3K_AIZSetup: Angel Island's setup; here only the takeover of Act 1's players in the burning jungle (3K_AIZ2).
// ---------------------------------------------------------------------------------------------------
struct EntityS3K_AIZSetup {
    RSDK_ENTITY
};

struct ObjectS3K_AIZSetup {
    RSDK_OBJECT
    int32 initDone;
    Animator aniTiles;
    int32 c9c;
    int32 ca8, cac, cb0, cb4;
    int32 buttonPressed;
    uint16 sfxLargeWall;
};
extern ObjectS3K_AIZSetup *S3K_AIZSetup;

void S3K_AIZSetup_Register();
/** the Zone's act end FireBreath leaves: Act 2's start behind the results, in the same scene. */
constexpr std::uint64_t kAIZAct2Start = 0x275bd0;
void S3K_AIZAct2Start();
/** The same for Act 2: the players run on to Knuckles' button (AIZEnd.cpp). */
constexpr std::uint64_t kAIZAct2End = 0x275ef0;
void AIZEnd_ActEnd();
/** S3K_AIZSetup's part of the flight to Angel Island (AIZIntro.cpp): whether Act 1 begins with it, and its first frame. */
void AIZIntro_StageLoad();
void AIZIntro_Start();
/** Its later frames: the skipped flight forgotten when the act is left. */
void AIZIntro_StaticUpdate();
/** The Platform's Update runs a Tornado's state: whether @p callback is one. */
bool AIZIntro_RunState(uint8 *entity, std::uint64_t callback);
/** A Debris' state @p callback, if it is one of FlameMobile's splashes and shots; whether it was. It may reset @p debris. */
bool AIZEnd_RunDebris(uint8 *debris, std::uint64_t callback);
bool ScreenWrap_Get(int32 &way, int32 &buffer);
/** The same for the states of a SpikeColumn, in the Platform's state slot (MGZ.cpp). */
bool MGZ_RunPlatform(uint8 *platform, std::uint64_t callback);
/** The states and the collision of a Barrel and a JumpInflator (CNZ.cpp). */
bool CNZ_RunPlatform(uint8 *platform, std::uint64_t callback);
/** The states of an IceColumn and an IceBlock (ICZ.cpp). */
bool ICZ_RunPlatform(uint8 *platform, std::uint64_t callback);
/** The states of a PneumaticTube, and a column of Launch Base's building as it falls (LBZ.cpp). */
bool LBZ_RunPlatform(uint8 *platform, std::uint64_t callback);
/** The state of a CollapsingPlatform, which breaks it. */
void CollapsingPlatform_Run(uint8 *platform);
/** The other places of a swing (Platform type 23), made with it. */
void ICZ_SwingParts(uint8 *platform, int frame);
void Player_CarryLeader(uint8 *tails);
/** The same for a Gusher's bricks and spray (HCZ.cpp). */
bool HCZ_RunDebris(uint8 *debris, std::uint64_t callback);
/** The same for a WaterSpout's drops. */
bool LBZ_RunDebris(uint8 *debris, std::uint64_t callback);
bool LBZ_DrawDebris(uint8 *debris, std::uint64_t callback);
bool LBZ_Act2End(std::uint64_t callback);
/** A Water's state, if it is one of the BigShaker's or of the way into Act 2; it may reset @p water. */
bool HCZ_RunWater(uint8 *water, std::uint64_t callback);
/** A step of the CutsceneSeq on the way into Hydrocity Act 2; whether it is done. */
bool HCZ_RunStep(uint8 *sequence, std::uint64_t step);
void HCZ_RecoverPlayers(uint8 *actClear);
constexpr std::uint64_t kHCZActEnd = 0x14b180;
void HCZ_ActEnd();
constexpr std::uint64_t kHCZAct2End = 0x14b230;
void HCZ_Act2End();
/** Marble Garden Act 1's end, once its results are gone. */
constexpr std::uint64_t kMGZActEnd = 0x172120;
void MGZ_ActEnd();
bool MGZ_Act2End(std::uint64_t callback);
/** Carnival Night Act 1's end. */
constexpr std::uint64_t kCNZActEnd = 0x113b70;
void CNZ_ActEnd();
constexpr std::uint64_t kCNZAct2End = 0x113c20;
void CNZ_Act2End();
constexpr std::uint64_t kICZActEnd = 0x228300, kICZActGoOn = 0x227f70;
void ICZ_ActEnd();
void ICZ_ActGoOn();
/** Act 2's, as FreezerMobile's results are over. */
constexpr std::uint64_t kICZAct2End = 0x228500;
void ICZ_Act2End();
/** Launch Base Act 1's end. */
constexpr std::uint64_t kLBZActEnd = 0x22e780;
void LBZ_ActEnd();
/** One of the steps of Carnival Night's cutscenes; @p done, whether it is through. */
bool CNZ_RunStep(uint8 *sequence, std::uint64_t step, bool &done);
/** The sequence as Icecap begins (ICZ.cpp). */
bool ICZ_RunStep(uint8 *sequence, std::uint64_t step, bool &done);
void HCZ_SpawnBoss();
void Debris_Move(uint8 *debris);
void Debris_Drift(uint8 *debris);

// ---------------------------------------------------------------------------------------------------
// SignPost: the sign that drops at the end of an act, and ActClear: its results (the original's layouts; the
// statics' fields live in SignPost.cpp and ActClear.cpp).
// ---------------------------------------------------------------------------------------------------
constexpr std::size_t kSignPostEntitySize = 0x170;
constexpr std::size_t kActClearEntitySize = 0x198;

struct EntitySignPost {
    RSDK_ENTITY
    uint8 body[kSignPostEntitySize - 0x5f];
};
static_assert(offsetof(EntitySignPost, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct EntityActClear {
    RSDK_ENTITY
    uint8 body[kActClearEntitySize - 0x5f];
};
static_assert(offsetof(EntityActClear, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");

struct ObjectSignPost {
    RSDK_OBJECT
};
struct ObjectActClear {
    RSDK_OBJECT
};
extern ObjectSignPost *SignPost;
extern ObjectActClear *ActClear;

void SignPost_Register();
void SignPost_Drop(int32 x);                       // a sign dropped above the screen
void SignPost_Setup(uint8 *sign, uint8 type);      // for the act transfer
bool SignPost_RunSparkle(uint8 *ring);
void ActClear_Register();
void ActClear_Victory();
void ActClear_StateVictory(uint8 *player);
int32 *ActClear_NextAct();
uint8 *ActClear_NoTimeBonus();
uint8 *ActClear_Running();
int32 *ActClear_NoVictory();
uint8 *ActClear_LongWait();
int32 *ActClear_NoMusic();

} // namespace s3k

