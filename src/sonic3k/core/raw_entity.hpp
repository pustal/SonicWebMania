// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>

#include "player_state_air.hpp"

namespace s3k_raw {

using s3k_player::StateSlot;

/** A field in memory, of any alignment; integers wrap around. */
template <class T> struct Ref {
    std::uint8_t* p;
    operator T() const {
        T v;
        std::memcpy(&v, p, sizeof(T));
        return v;
    }
    const Ref& operator=(T v) const {
        std::memcpy(p, &v, sizeof(T));
        return *this;
    }
    const Ref& operator=(const Ref& o) const { return *this = static_cast<T>(o); }
    const Ref& operator+=(std::int64_t v) const {
        return *this = static_cast<T>(static_cast<std::uint64_t>(static_cast<T>(*this))+static_cast<std::uint64_t>(v));
    }
    const Ref& operator-=(std::int64_t v) const { return *this += -v; }
    const Ref& operator|=(int v) const { return *this = static_cast<T>(static_cast<T>(*this) | v); }
    const Ref& operator&=(int v) const { return *this = static_cast<T>(static_cast<T>(*this) & v); }
};

/** A block of memory: an entity (@p Header) or a static. */
template <bool Header> struct Block {
    std::uint8_t* p = nullptr;
    explicit operator bool() const { return p!=nullptr; }
    bool operator==(const Block& o) const { return p==o.p; }
    std::uint8_t* at(int off) const { return p+(Header&&off>=8&&off<0x60 ? off-(8-static_cast<int>(sizeof(void*))) : off); }
    Ref<std::int32_t> i32(int off) const { return {at(off)}; }
    Ref<std::uint32_t> u32(int off) const { return {at(off)}; }
    Ref<std::int16_t> i16(int off) const { return {at(off)}; }
    Ref<std::uint16_t> u16(int off) const { return {at(off)}; }
    Ref<std::int8_t> i8(int off) const { return {at(off)}; }
    Ref<std::uint8_t> u8(int off) const { return {at(off)}; }
    Ref<std::uint64_t> u64(int off) const { return {at(off)}; }
    Ref<float> f32(int off) const { return {at(off)}; }
    /** The address of a field, as the original keeps it in another entity (8 bytes). */
    std::uint64_t address(int off = 0) const { return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(at(off))); }
};
using Ent = Block<true>;
using Static = Block<false>;

inline Ent entity_at(std::uint64_t address) { return {reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(address))}; }

template <class B> inline void set_state(B e, int off, std::uint64_t callback, std::uint8_t priority = 0) {
    StateSlot s;
    s.callback = e.u64(off);
    s.timer = e.i32(off+8);
    s.priority = e.u8(off+0xf);
    s3k_player::state_set(s, callback, priority);
    e.u64(off) = s.callback;
    e.i32(off+8) = s.timer;
    e.u8(off+0xf) = s.priority;
}
template <class B> inline std::uint64_t next_state(B e, int off) {
    if (e.i32(off+8)!=0) e.i32(off+8) -= 1;
    return e.u64(off);
}

/** The classes the cores ask the engine for. */
enum Cls : int {
    kNoClass, kPlayer, kBoundsMarker, kDebris, kExplosion, kBossBridge, kDrawBridge, kButton, kGenericTrigger, kFlameMobile,
    kEggMobile, kCapsule, kKnuckles, kAnimals, kBombing, kCutsceneSeq, kRing, kScoreBonus, kActClear, kMusic, kSignPost, kDust,
    kFXAniTiles, kTornado, kEmerald, kInvisibleBlock, kHUD, kBreakableWall, kImageTrail, kSuperSparkle, kTitleCard, kCurrent,
    kHCZOneWayDoor, kHCZIntroTunnel, kHCZLargeFan, kWater, kHCZSetup, kGusher, kFan, kHangConveyor,
    kHangConveyorSpikeball, kCollapsingPlatform, kShield, kPointer, kBunbun, kKapukapu, kPuff, kYadorinJet,
    kBreakBar, kHandLauncher, kBigShaker, kHCZTransition,
    kHCZ2WallEvent, kSlideTrigger, kTwistingSlide, kHCZSnakePlatform, kBridge,
    kJawzun, kWaterDrip, kDecoration, kForceUnstick, kItemBox,
    kPlatformClass, kScrewMobile, kHCZ2Outro,
    kMGZSetup, kScreenWrap, kSpikeFlail, kSpikeColumn, kDashWheel, kSinkingSand, kKoma, kCamera, kSuperFlicky, kHyudoro, kIceBlock,
    kPushSwitch, kSpikes,
    kPlatformControl, kPlatformNode, kRelief, kGakin, kSoundboard, kSoundboardMore,   // the last: the rest of the Soundboard's static in the tests
    kHarisenbo, kTogemane, kSpring,
    kFXTileModifier, kDrillMobile, kTilePlatform, kYoyoPulley,
    kCircleBumper, kBalloon, kBoostRing, kTriangleBump,
    kCannon, kWireCylinder, kStripedPole, kJumpInflator, kBarrel, kCNZSetup,
    kOneWayDoor, kTwistedTubes, kTransportTube, kTrapDoor,
    kBowlingSpin,
    kLightManage, kLightbulb, kGravitonMobile, kCNZ2Outro,
    kShellStar, kHalogen, kSparkle,
    kICZSetup, kICZSetupMore, kBGSwitch, kICZ1Intro, kIceColumn, kBigIcedus, kStarPost,   // the second: the rest of the setup's static in the tests
    kBreakableIce, kIceHazard, kStalactite, kFrostBlower,
    kPenPen, kUni, kTrampoline, kFreezerMobile,
    kLBZSetup, kExhaustPort, kDoorTrigger, kLBZFlamethrower, kReversingDoor,
    kSlapLauncher, kTeacup, kPneumaticTube, kZipline,
    kKeroppo, kLaser, kMoeve, kDenden,
    kTwinHammer, kLatchCrate, kFXFade,
    kBreakablePipe, kWaterSpout, kSpinLauncher, kScanLaser, kHangPoint, kBeamRocket, kBigArm,
    kBallShooter, kHalfway,
    kClassCount
};

/** The scene's globals the cores use. */
enum SceneField : int {
    kScenePlayers,   // +4: the characters
    kSceneGame,      // +4 for Sonic 3 & Knuckles
    kSceneMode34f8,  // +the bosses in a row, 0 in a normal game
    kSceneMode3510,
    kSceneBossRush,  // +its second byte, 2 once a boss of the row is beaten
    kSceneOneHit,    // +a boss has only one hit point
    kSceneVersus,    // +two players against each other, on two halves of the screen
    kScenePlay,      // +0: the kind of game, below 2 the normal ones
    kSceneRightBound,   // +the Zone's right bound kept over a cutscene
    kSceneCard,         // +a title card made within an act
    kSceneMusicKept,
    kSceneOptions,      // +bit 1 the super dash
    kSceneSuperMusic,   // +the super forms have a music
    kSceneTileMode,     // +the players' tile mode, 1 (down) normally
    kSceneKept,
    kSceneKeptEnd = kSceneKept+8,
    kSceneTimer = kSceneKeptEnd,   // +Icecap's timer, kept
    kSceneOutside,      // +the second act began in the first one's place
    kSceneClock,
    kSceneStored = kSceneClock+3,
    kSceneUpsideDown,   // +a byte: the way things fall, 0 down
    kSceneTakeover,     // +1 as Angel Island's fire takes over into its second act
};

/** A hitbox in pixels. */
struct Box {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

/** Where a frame of a sprite lies from its place, in pixels. */
struct Pivot {
    int x = 0, y = 0;
};

/** A frame of a sprite: its size and, from its place, where it begins. */
struct Shape {
    int width = 0, height = 0, x = 0, y = 0;
};

/** The player checks that take a hitbox. */
enum Check : int {
    kSolid,
    kPlatform,
    kTouch,
    kBadnikTouch,
};

}  // namespace s3k_raw
