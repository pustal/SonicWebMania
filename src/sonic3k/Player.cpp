// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"
#include "RawGlue.hpp"

#include "EntityLayout.hpp"
#include "act_clear.hpp"
#include "cylinder.hpp"
#include "player_abilities.hpp"
#include "player_air_logic.hpp"
#include "player_bubble_bounce.hpp"
#include "player_climb.hpp"
#include "player_crouch_lookup.hpp"
#include "player_create.hpp"
#include "player_death.hpp"
#include "player_drop_dash.hpp"
#include "player_fly.hpp"
#include "player_hurt.hpp"
#include "player_object_collision.hpp"
#include "player_ground_animation.hpp"
#include "player_ground_logic.hpp"
#include "player_hammer.hpp"
#include "player_input.hpp"
#include "player_jump_logic.hpp"
#include "player_late_update.hpp"
#include "player_physics.hpp"
#include "player_super.hpp"
#include "player_roll_spindash.hpp"
#include "player_tube_roll.hpp"
#include "player_state_air.hpp"
#include "player_state_ground.hpp"
#include "player_placement.hpp"
#include "player_respawn.hpp"
#include "player_fly_scripted.hpp"
#include "player_carry.hpp"
#include "player_sidekick.hpp"
#include "player_sprites.hpp"
#include "SceneGlobals.hpp"
#include "player_update.hpp"
#include "big_shaker.hpp"
#include "cnz_carriers.hpp"
#include "cnz_setup.hpp"
#include "cnz_tubes.hpp"
#include "icz_ice.hpp"
#include "icz_intro.hpp"
#include "icz_setup.hpp"
#include "lbz_cylinder.hpp"
#include "lbz_rides.hpp"
#include "lbz_setup.hpp"
#include "hcz_badniks.hpp"
#include "hcz_bars.hpp"
#include "hcz_flood.hpp"
#include "hcz_slides.hpp"
#include "hcz_transition.hpp"
#include "screw_mobile.hpp"

#include <deque>
#include <set>
#include <tuple>
#include <utility>
#include <type_traits>

namespace s3k {

ObjectPlayer *Player = nullptr;

namespace {

namespace sp = s3k_player;
using s3k_layout::load;
using s3k_layout::store;

// Original state addresses not named by the cores' headers.
constexpr std::uint64_t kInputP1 = 0x1e42a0;

constexpr std::size_t kAnimator = kPlayerAnimator;
static_assert(offsetof(Animator, animationID) - offsetof(Animator, frameID) == 4 && offsetof(Animator, speed) - offsetof(Animator, frameID) == 8,
              "the animator must match the original's");
constexpr std::size_t kTailAnimator = 0x160 - offsetof(Animator, frameID);
constexpr std::size_t kGravity2c4 = 0x2c4; // cleared by Gravityfalse
constexpr std::size_t kCamera = 0x130;     // the player's camera: a pointer (player 1's, else null)

constexpr std::uint32_t kSceneOptions = 8;
constexpr std::int32_t kNoTopBound = -0x7fffffff - 1, kNoBottomBound = 0x7fffffff;
std::int32_t ZoneTop(int32 slot) { return Zone ? Zone->playerBoundsT[slot & 3] : kNoTopBound; }
std::int32_t ZoneBottom(int32 slot) { return Zone ? Zone->playerBoundsB[slot & 3] : kNoBottomBound; }

namespace pd = s3k_player_death;

pd::DeathContext NewGame()
{
    pd::DeathContext c;
    c.saved_lives = 3;
    c.save_slot   = -1;
    return c;
}
pd::DeathContext death = NewGame();
int32 savedFlags = 0;
int32 savedRings = 0, savedNextRingLife = 100;

/** The fields State_Fly reads of the leading player (GetEntity(0)). */
struct FlyLeader {
    sp::StateSlot state;
    std::int32_t field_1e8;
    std::int32_t field_30c;
};

constexpr float kSpindashPitch[13] = { 1.0f,       1.0614005f, 1.1255310f, 1.1926451f, 1.2630343f, 1.3370349f, 1.4150375f,
                                       1.4974997f, 1.5849625f, 1.6780719f, 1.7776076f, 1.8845228f, 2.0f };

int Sin256(int angle) { return RSDK.Sin256(angle); }
int Cos256(int angle) { return RSDK.Cos256(angle); }

#define S3K_HAS_MEMBER(name)                                                                                                   \
    template <class T, class = void> struct Has_##name : std::false_type {};                                                   \
    template <class T> struct Has_##name<T, std::void_t<decltype(std::declval<T &>().name)>> : std::true_type {};
S3K_HAS_MEMBER(air)
S3K_HAS_MEMBER(has_linked)
S3K_HAS_MEMBER(has_camera)
S3K_HAS_MEMBER(linked_state)
S3K_HAS_MEMBER(camera_state)
S3K_HAS_MEMBER(linked_b8)
S3K_HAS_MEMBER(linked_bc)
S3K_HAS_MEMBER(linked_c4)
S3K_HAS_MEMBER(camera_bc)
S3K_HAS_MEMBER(camera_offset)
S3K_HAS_MEMBER(camera_screen)
S3K_HAS_MEMBER(camera)
#undef S3K_HAS_MEMBER

constexpr std::size_t kCamState = 0x60, kCamScreen = 0x78, kCamLook = 0xb0, kCamB8 = 0xb8, kCamBc = 0xbc, kCamC4 = 0xc4;

template <class T> void CamGet(T &v, const uint8 *cam, std::size_t at) { std::memcpy(&v, cam + at, sizeof(v)); }
template <class T> void CamPut(const T &v, uint8 *cam, std::size_t at) { std::memcpy(cam + at, &v, sizeof(v)); }
void CamGet(sp::StateSlot &v, const uint8 *cam, std::size_t at)
{
    CamGet(v.callback, cam, at);
    CamGet(v.timer, cam, at + 8);
    CamGet(v.priority, cam, at + 0xf);
}
void CamPut(const sp::StateSlot &v, uint8 *cam, std::size_t at)
{
    CamPut(v.callback, cam, at);
    CamPut(v.timer, cam, at + 8);
    CamPut(v.priority, cam, at + 0xf);
}
void CamGet(s3k_player_update::UpdateCamera &c, const uint8 *cam, std::size_t)
{
    CamGet(c.state, cam, kCamState);
    CamGet(c.look_offset, cam, kCamLook);
}
void CamPut(const s3k_player_update::UpdateCamera &c, uint8 *cam, std::size_t)
{
    CamPut(c.state, cam, kCamState);
    CamPut(c.look_offset, cam, kCamLook);
}
void CamGet(s3k_player_late_update::LateCamera &c, const uint8 *cam, std::size_t)
{
    CamGet(c.state, cam, kCamState);
    CamGet(c.field_c4, cam, kCamC4);
}
void CamPut(const s3k_player_late_update::LateCamera &c, uint8 *cam, std::size_t)
{
    CamPut(c.state, cam, kCamState);
    CamPut(c.field_c4, cam, kCamC4);
}
void CamGet(pd::DeathCamera &c, const uint8 *cam, std::size_t)
{
    std::memcpy(&c.y, cam + s3k_layout::host(0xc), 4);
    CamGet(c.screen, cam, kCamScreen);
    CamGet(c.offset_y, cam, 0x88);
}
void CamPut(const pd::DeathCamera &c, uint8 *cam, std::size_t)
{
    std::memcpy(cam + s3k_layout::host(0xc), &c.y, 4);
    CamPut(c.screen, cam, kCamScreen);
    CamPut(c.offset_y, cam, 0x88);
}
void CamGet(sp::BubbleCamera &c, const uint8 *cam, std::size_t)
{
    CamGet(c.field_b8, cam, kCamB8);
    CamGet(c.field_bc, cam, kCamBc);
}
void CamPut(const sp::BubbleCamera &c, uint8 *cam, std::size_t)
{
    CamPut(c.field_b8, cam, kCamB8);
    CamPut(c.field_bc, cam, kCamBc);
}

template <class P> class CameraLink
{
public:
    CameraLink(P &p, uint8 *player) : p_(p)
    {
        std::memcpy(&cam_, player + kCamera, sizeof(cam_));
        if (cam_)
            std::memcpy(snap_, cam_, sizeof(snap_));
        Read(p_);
    }
    ~CameraLink()
    {
        if (!cam_)
            return;
        uint8 after[kCameraEntitySize];
        std::memcpy(after, snap_, sizeof(after));
        Write(p_, after);
        for (std::size_t i = 0; i < sizeof(after); ++i) {
            if (after[i] != snap_[i])
                cam_[i] = after[i];
        }
    }
    CameraLink(const CameraLink &)            = delete;
    CameraLink &operator=(const CameraLink &) = delete;

private:
    template <class Q> void Read(Q &q)
    {
        if constexpr (Has_air<Q>::value)
            Read(q.air);
        if constexpr (Has_has_linked<Q>::value)
            q.has_linked = cam_ != nullptr;
        if constexpr (Has_has_camera<Q>::value)
            q.has_camera = cam_ != nullptr;
        if constexpr (Has_camera<Q>::value)
            q.camera = nullptr;
        if (!cam_)
            return;
        if constexpr (Has_linked_state<Q>::value)
            CamGet(q.linked_state, cam_, kCamState);
        if constexpr (Has_camera_state<Q>::value)
            CamGet(q.camera_state, cam_, kCamState);
        if constexpr (Has_camera_screen<Q>::value)
            CamGet(q.camera_screen, cam_, kCamScreen);
        if constexpr (Has_camera_offset<Q>::value)
            CamGet(q.camera_offset, cam_, kCamLook);
        if constexpr (Has_linked_b8<Q>::value)
            CamGet(q.linked_b8, cam_, kCamB8);
        if constexpr (Has_linked_bc<Q>::value)
            CamGet(q.linked_bc, cam_, kCamBc);
        if constexpr (Has_camera_bc<Q>::value)
            CamGet(q.camera_bc, cam_, kCamBc);
        if constexpr (Has_linked_c4<Q>::value)
            CamGet(q.linked_c4, cam_, kCamC4);
        if constexpr (Has_camera<Q>::value) {
            using Linked = std::remove_pointer_t<decltype(q.camera)>;
            Linked &linked = std::get<Linked>(linked_);
            CamGet(linked, cam_, 0);
            q.camera = &linked;
        }
    }
    template <class Q> void Write(const Q &q, uint8 *cam)
    {
        if constexpr (Has_air<Q>::value)
            Write(q.air, cam);
        if constexpr (Has_linked_state<Q>::value)
            CamPut(q.linked_state, cam, kCamState);
        if constexpr (Has_camera_state<Q>::value)
            CamPut(q.camera_state, cam, kCamState);
        if constexpr (Has_camera_screen<Q>::value)
            CamPut(q.camera_screen, cam, kCamScreen);
        if constexpr (Has_camera_offset<Q>::value)
            CamPut(q.camera_offset, cam, kCamLook);
        if constexpr (Has_linked_b8<Q>::value)
            CamPut(q.linked_b8, cam, kCamB8);
        if constexpr (Has_linked_bc<Q>::value)
            CamPut(q.linked_bc, cam, kCamBc);
        if constexpr (Has_camera_bc<Q>::value)
            CamPut(q.camera_bc, cam, kCamBc);
        if constexpr (Has_linked_c4<Q>::value)
            CamPut(q.linked_c4, cam, kCamC4);
        if constexpr (Has_camera<Q>::value) {
            if (q.camera)
                CamPut(*q.camera, cam, 0);
        }
    }

    P &p_;
    uint8 *cam_ = nullptr;
    uint8 snap_[kCameraEntitySize];
    std::tuple<s3k_player_update::UpdateCamera, s3k_player_late_update::LateCamera, sp::BubbleCamera, pd::DeathCamera> linked_;
};

/** The engine side of every core: the entity, the scene's values, and what the cores call. */
struct Glue;
void RunCarry(Glue &g);

constexpr std::int32_t kSuperSonicColours[3][30] = {
    { 0x6060e0, 0x2040c0, 0x202080, 0x8080e0, 0x6060c0, 0x404080, 0xa0a0e0, 0x8080c0, 0x6060a0, 0xc0c0e0, 0xa0a0e0,
      0x8080c0, 0xe0e0e0, 0xc0c0e0, 0xa0a0e0, 0xe0e0e0, 0xe0e0e0, 0xe0e0e0, 0xe0e0c0, 0xe0e0c0, 0xe0e0a0, 0xe0e0a0,
      0xe0e080, 0xc0c060, 0xe0e080, 0xe0e000, 0xa0a000, 0xe0e0a0, 0xe0e080, 0xc0c060 },
    { 0x2080a0, 0x006080, 0x004060, 0x8080e0, 0x6060c0, 0x404080, 0xa0a0e0, 0x8080c0, 0x6060a0, 0xc0c0e0, 0xa0a0e0,
      0x8080c0, 0xe0e0e0, 0xc0c0e0, 0xa0a0e0, 0xe0e0e0, 0xe0e0e0, 0xe0e0e0, 0xe0e0c0, 0xc0e0c0, 0xc0e0a0, 0xc0e0a0,
      0xc0e080, 0xa0c060, 0xc0e080, 0xa0e040, 0x80a040, 0xe0e0c0, 0xc0e0c0, 0xc0e0a0 },
    { 0x6060c0, 0x4040a0, 0x402060, 0xe08080, 0xc06060, 0x804040, 0xe0a0a0, 0xc08080, 0xa06060, 0xe0c0c0, 0xe0a0a0,
      0xc08080, 0xe0e0e0, 0xe0c0c0, 0xe0a0a0, 0xe0e0e0, 0xe0e0e0, 0xe0e0e0, 0xc0e0e0, 0xc0e0c0, 0xa0e0c0, 0xa0e0c0,
      0x80e0c0, 0x60c0a0, 0x80e0c0, 0x40e0a0, 0x40a080, 0xc0e0e0, 0xc0e0c0, 0xa0e0c0 },
};
s3k_player_super::SuperContext SuperScene()
{
    s3k_player_super::SuperContext c;
    c.player_class = Player->classID;
    c.sprite_sonic = Player->sonicFrames;
    c.settings_3c  = SceneInfo->timeEnabled;
    c.music_258    = *Music_RestartTrack();
    c.second_bank  = Water != nullptr;
    for (int bank = 0; bank < 2; ++bank) c.palettes.sonic[bank] = c.palettes.sonic_hyper[bank] = kSuperSonicColours[bank];
    if (RSDK.CheckSceneFolder("3K_HCZ1") || RSDK.CheckSceneFolder("3K_HCZ2") || RSDK.CheckSceneFolder("3K_CNZ")
        || RSDK.CheckSceneFolder("3K_LBZ1") || RSDK.CheckSceneFolder("3K_LBZ2"))
        c.palettes.sonic[1] = c.palettes.sonic_hyper[1] = kSuperSonicColours[2];
    for (int i = 0; i < 3; ++i) c.palettes.sonic_index[i] = static_cast<std::uint8_t>(2 + i);
    return c;
}

struct Glue {
    EntityPlayer *self;
    uint8 *e;

    // Scene values (the original's scene and statics); the defaults of a normal stage.
    uint8 floorMode   = 0;
    int32 tileMode    = 1;
    int32 gameMode    = 0; // scene +0: 0 normal, 3 competition
    sp::GroundContext ground;
    sp::Trig trig{ Sin256, Cos256 };
    sp::StateSlot scratchSlot; // a dust entity's state slot, until the Dust class exists
    sp::SpindashDust scratchDust;

    explicit Glue(EntityPlayer *player) : self(player), e(reinterpret_cast<uint8 *>(player)) { ground.floor_mode = floorMode; }

    Animator *animator() { return reinterpret_cast<Animator *>(e + kAnimator); }
    Animator *tailAnimator() { return reinterpret_cast<Animator *>(e + kTailAnimator); }

    /** Runs @p f on the entity as core struct @p To, keeping @p from (another core's struct) in step. */
    template <class To, class From, class F> void as(From &from, F f)
    {
        store(from, e);
        To to;
        load(to, e);
        {
            CameraLink<To> link(to, e);
            f(to);
        }
        store(to, e);
        load(from, e);
    }
    /** Runs @p f on the entity itself (an engine call), keeping @p p in step. */
    template <class P, class F> auto onEntity(P &p, F f)
    {
        store(p, e);
        auto result = f();
        load(p, e);
        return result;
    }

    template <class P> void set_animation(P &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        onEntity(p, [&] {
            RSDK.SetSpriteAnimation(frames, anim, animator(), force, frame);
            return 0;
        });
    }
    template <class P> void set_animation(std::uint16_t frames, std::uint16_t anim, P &p, bool force, std::int32_t frame)
    {
        set_animation(p, frames, anim, force, frame);
    }
    template <class P> void set_animation(P &p, std::uint16_t frames, std::uint16_t anim) { set_animation(p, frames, anim, true, 0); }
    void set_animation(sp::SpindashDust &, std::uint16_t, std::uint16_t, bool, std::int32_t) {} // Stand-in: no Dust class yet.
    template <class P> void set_tail_animation(P &p, std::uint16_t frames, int anim)
    {
        onEntity(p, [&] {
            RSDK.SetSpriteAnimation(frames, static_cast<uint16>(anim), tailAnimator(), false, 0);
            return 0;
        });
    }
    template <class P> void process_tail_animation(P &p)
    {
        onEntity(p, [&] {
            RSDK.ProcessAnimation(tailAnimator());
            return 0;
        });
    }
    template <class P> void process_animation(P &p)
    {
        onEntity(p, [&] {
            RSDK.ProcessAnimation(animator());
            return 0;
        });
    }

    // --- Sound (no music or sound effects in this game's pack: Sonic Origins keeps them apart) ---
    std::int32_t play_sfx(std::uint16_t sfx) { return RSDK.PlaySfx(sfx, 0, 0xff); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void set_channel_attributes(std::int32_t channel, float volume, float pan, float speed)
    {
        if (channel >= 0)
            RSDK.SetChannelAttributes(static_cast<uint8>(channel), volume, pan, speed);
    }
    float spindash_pitch(std::int32_t count) { return kSpindashPitch[count < 0 ? 0 : count > 12 ? 12 : count]; }
    void music(int track, int transition) { Music_JingleFadeOut(track, transition); }

    void clear_time() { SceneInfo->timeEnabled = false; }

    // --- Maths ---
    std::int32_t atan2(std::int32_t x, std::int32_t y) { return RSDK.ATan2(x, y); }
    std::int32_t sin256(std::int32_t angle) { return RSDK.Sin256(angle); }
    std::int32_t cos256(std::int32_t angle) { return RSDK.Cos256(angle); }

    // --- The other cores ---
    template <class P> void smooth_rotation(P &p)
    {
        as<sp::GroundPlayer>(p, [&](sp::GroundPlayer &g) { sp::smooth_rotation(g, ground); });
    }
    template <class P> void ground_movement(P &p)
    {
        as<sp::GroundPlayer>(p, [&](sp::GroundPlayer &g) { sp::ground_movement(g, ground, trig); });
    }
    template <class P> void leave_ground(P &p)
    {
        as<sp::GroundPlayer>(p, [&](sp::GroundPlayer &g) { sp::leave_ground(g, ground, trig); });
    }
    template <class P> void ground_animation(P &p)
    {
        sp::GroundAnimScene scene;
        scene.floor_mode = floorMode;
        scene.sfx_skid   = Player->sfxSkid;
        as<sp::GroundAnimPlayer>(p, [&](sp::GroundAnimPlayer &a) { sp::ground_animation(a, scene, *this); });
    }
    template <class P> void jump_start(P &p)
    {
        as<sp::JumpPlayer>(p, [&](sp::JumpPlayer &j) { sp::jump_start(j, floorMode, Player->sfxJump, *this); });
    }
    template <class P> void roll_start(P &p)
    {
        as<sp::RollPlayer>(p, [&](sp::RollPlayer &r) { sp::roll_start(r, *this); });
    }
    template <class P> void roll_movement(P &p)
    {
        as<sp::RollMovePlayer>(p, [&](sp::RollMovePlayer &m) { sp::roll_movement(m, floorMode, *this); });
    }
    template <class P> void state_ground(P &p)
    {
        as<sp::GroundStatePlayer>(p, [&](sp::GroundStatePlayer &g) { sp::state_ground(g, floorMode, Player->sfxRoll, *this); });
    }
    template <class P> void update_physics(P &p)
    {
        s3k_player_physics::PhysicsContext context;
        context.game_mode  = gameMode;
        context.floor_mode = floorMode;
        as<s3k_player_physics::PhysicsPlayer>(p, [&](s3k_player_physics::PhysicsPlayer &f) { s3k_player_physics::update_physics_state(f, context); });
    }
    template <class P> std::int16_t hitbox_bottom(P &p)
    {
        return onEntity(p, [&] { return Player_HitboxBottom(e); });
    }
    template <class P> void restore_shield(P &p)
    {
        FlushShields();
        onEntity(p, [&] {
            Shield_Restore(e);
            return 0;
        });
    }
    template <class P> void try_transform(P &) {}
    void flip_gravity() {}
    s3k_player_late_update::LateShield lateShield;
    uint8 *lateShieldEntity = nullptr;
    s3k_player_late_update::LateShield &shield(std::uint16_t slot)
    {
        FlushShields();
        lateShieldEntity = reinterpret_cast<uint8 *>(RSDK.GetEntity(slot));
        load(lateShield, lateShieldEntity);
        return lateShield;
    }
    void set_shield_animation(std::uint16_t frames, int anim, s3k_player_late_update::LateShield &, bool force, int frame)
    {
        RSDK.SetSpriteAnimation(frames, static_cast<uint16>(anim), Shield_Animator(lateShieldEntity, 0), force, frame);
        load(lateShield, lateShieldEntity);
    }
    /** The engine side of the super form (player_super.hpp) for the player @p now. */
    struct SuperGlue {
        Glue &g;
        const s3k_player_super::SuperPlayer &now;
        template <class F> void for_each_player(std::uint16_t classID, F f)
        {
            EntityPlayer *entity = nullptr;
            while (RSDK.GetActiveEntities(classID, reinterpret_cast<void **>(&entity))) {
                if (entity == g.self) {
                    f(now);
                    continue;
                }
                s3k_player_super::SuperPlayer other;
                load(other, reinterpret_cast<const uint8 *>(entity));
                f(other);
            }
        }
        void reset_music_slots() { Music_ClearStack(); }
        void music_fade(float speed) { Music_RestoreFade(speed); }
        void set_palette(int bank, int index, std::int32_t colour)
        {
            RSDK.SetPaletteEntry(static_cast<uint8>(bank), static_cast<uint8>(index), static_cast<uint32>(colour));
        }
        template <class P> void set_animation(std::uint16_t frames, std::int32_t anim, P &p, bool force, std::int32_t frame)
        {
            g.set_animation(frames, anim, p, force, frame);
        }
        template <class P> void restore_shield(P &p) { g.restore_shield(p); }
        template <class P> void update_physics(P &p) { g.update_physics(p); }
    };
    /** The super form: its rings, its end and its colours' cycle (Player_Draw shows them). */
    template <class P> void super_form(P &p)
    {
        as<s3k_player_super::SuperPlayer>(p, [&](s3k_player_super::SuperPlayer &s) {
            s3k_player_super::SuperContext c = SuperScene();
            SuperGlue super{ *this, s };
            s3k_player_super::handle_super_form(s, c, super);
        });
    }
    bool hammer_allowed() { return false; }        // Amy's super hammer: not yet.
    void hammer_queue() {}

    // --- The abilities (player_abilities.hpp and the states they start) ---
    template <class P> void air_control(P &p)
    {
        as<sp::AirPlayer>(p, [&](sp::AirPlayer &a) { sp::air_control(a, floorMode); });
    }
    template <class P> void gravity_true(P &p)
    {
        as<sp::AirPlayer>(p, [&](sp::AirPlayer &a) { sp::air_update(a, floorMode); });
    }
    std::int32_t character_at(std::uint16_t slot)
    {
        std::int32_t character = 0;
        std::memcpy(&character, reinterpret_cast<uint8 *>(RSDK.GetEntity(slot)) + 0x1a8, 4);
        return character;
    }
    // The shield entities the abilities set up (the Shield object's, in the slot after the players): loaded when
    // first asked for, their animators the entity's own, stored before any other engine call on them and at the end.
    std::deque<std::pair<uint8 *, sp::ShieldEntity>> shields;
    ~Glue() { FlushShields(); }
    void FlushShields()
    {
        for (auto &k : shields)
            store(k.second, k.first);
        shields.clear();
    }
    static void LoadShield(sp::ShieldEntity &s, uint8 *entity)
    {
        load(s, entity);
        for (int i = 0; i < 2; ++i) {
            const Animator *an     = Shield_Animator(entity, i);
            sp::AbilityAnimator &a = i ? s.anim2 : s.anim;
            a.frame_id             = an->frameID;
            a.animation            = static_cast<std::uint16_t>(an->animationID);
            a.anim_speed           = static_cast<std::uint16_t>(an->speed);
        }
    }
    sp::ShieldEntity &shield_at(std::uint16_t slot)
    {
        uint8 *entity = reinterpret_cast<uint8 *>(RSDK.GetEntity(slot));
        for (auto &k : shields)
            if (k.first == entity)
                return k.second;
        shields.emplace_back(entity, sp::ShieldEntity());
        LoadShield(shields.back().second, entity);
        return shields.back().second;
    }
    template <class P> void reset_entity(sp::ShieldEntity &s, std::uint16_t classID, P &p)
    {
        for (auto &k : shields) {
            if (&k.second != &s)
                continue;
            onEntity(p, [&] {
                RSDK.ResetEntity(k.first, classID, e);
                return 0;
            });
            LoadShield(s, k.first);
        }
    }
    void report_stat(std::int32_t, std::int32_t, std::int32_t, std::int32_t) {}
    template <class P> void super_dash(P &) {}
    void camera_shake(std::int32_t screen, int x, int y, int periodX, int periodY) { Camera_ShakeScreen(screen, x, y, periodX, periodY); }
    std::int32_t cos512(std::int32_t angle) { return RSDK.Cos512(angle); }
    FlyLeader flyLeader;
    FlyLeader &leader_entity(std::uint16_t slot)
    {
        const uint8 *leader = reinterpret_cast<const uint8 *>(RSDK.GetEntity(slot));
        s3k_layout::detail::load_slot(flyLeader.state, leader + 0xf0);
        std::memcpy(&flyLeader.field_1e8, leader + 0x1e8, 4);
        std::memcpy(&flyLeader.field_30c, leader + 0x30c, 4);
        return flyLeader;
    }
    template <class P> void carry(P &p, FlyLeader &)
    {
        onEntity(p, [&] {
            RunCarry(*this);
            return 0;
        });
        leader_entity(0);
    }
    template <class P>
    std::int32_t tile_collision(P &p, std::uint8_t layers, std::uint8_t mode, std::uint8_t plane, std::int32_t xo, std::int32_t yo, bool setPos)
    {
        return onEntity(p, [&] { return RSDK.ObjectTileCollision(e, layers, mode, plane, xo, yo, setPos) ? 1 : 0; });
    }
    template <class P> sp::Hitbox get_hitbox(P &p, std::uint8_t id)
    {
        sp::Hitbox box;
        const Hitbox *engine = onEntity(p, [&] { return RSDK.GetHitbox(animator(), id); });
        if (engine)
            box = { engine->left, engine->top, engine->right, engine->bottom };
        return box;
    }
    template <class P> void move_with_hitbox(P &p, const sp::Hitbox &outer, const sp::Hitbox &inner, std::int32_t vx, std::int32_t vy)
    {
        onEntity(p, [&] {
            const Vector2 velocity = self->velocity;
            const int32 onGround   = self->onGround;
            Hitbox o{ outer.left, outer.top, outer.right, outer.bottom }, i{ inner.left, inner.top, inner.right, inner.bottom };
            self->velocity.x = vx;
            self->velocity.y = vy;
            RSDK.ProcessObjectMovement(e, &o, &i);
            self->velocity = velocity;
            self->onGround = onGround;
            return 0;
        });
    }
    const sp::Hitbox *hitbox(sp::DropDashPlayer &p, std::uint8_t id)
    {
        static_assert(sizeof(sp::Hitbox) == sizeof(Hitbox), "the hitboxes must match the engine's");
        static const sp::Hitbox kNone{};
        const Hitbox *box = onEntity(p, [&] { return RSDK.GetHitbox(animator(), id); });
        return box ? reinterpret_cast<const sp::Hitbox *>(box) : &kNone;
    }
    void set_animation(sp::AbilityAnimator &a, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        for (auto &k : shields) {
            if (&a != &k.second.anim && &a != &k.second.anim2)
                continue;
            Animator *an = Shield_Animator(k.first, &a == &k.second.anim ? 0 : 1);
            an->frameID  = a.frame_id;
            RSDK.SetSpriteAnimation(frames, anim, an, force, frame);
            a.frame_id   = an->frameID;
            a.animation  = static_cast<std::uint16_t>(an->animationID);
            a.anim_speed = static_cast<std::uint16_t>(an->speed);
        }
    }
    sp::DropDashDust scratchDropDust;
    sp::DropDashDust &spawn_dust(sp::DropDashPlayer &, std::uint16_t, std::int32_t, std::int32_t) { return scratchDropDust = {}, scratchDropDust; }
    void set_dust_animation(sp::DropDashDust &, std::uint16_t, std::uint16_t, bool, std::int32_t) {}

    // --- Dust (Stand-in: no Dust class yet, so its state goes nowhere) ---
    template <class P> sp::StateSlot &spawn_dust(P &, std::uint16_t, std::int32_t, std::int32_t) { return scratchSlot = {}, scratchSlot; }
    template <class P> sp::SpindashDust &spawn_spindash_dust(P &, std::uint16_t, std::int32_t, std::int32_t)
    {
        scratchDust = {};
        return scratchDust;
    }
    template <class F> void for_each_entity(std::uint16_t, F) {}

    // --- Tiles and movement ---
    /** The Zone's moving layer takes the offset the core gave it. */
    static void ShiftMoveLayer(std::int32_t x, std::int32_t y)
    {
        if (TileLayer *layer = RSDK.GetTileLayer(Zone->moveLayer))
            layer->position = { x, y };
    }
    s3k_player_update::TileLayer moveLayer;
    bool moveLayerSet = false;
    void shift_move_layer()
    {
        if (moveLayerSet)
            ShiftMoveLayer(moveLayer.scroll_x, moveLayer.scroll_y);
        moveLayerSet = false;
    }
    template <class P>
    std::int32_t tile_grip(P &p, std::uint8_t layers, std::uint8_t mode, std::uint8_t plane, std::int32_t xo, std::int32_t yo, std::int32_t tolerance)
    {
        return onEntity(p, [&] { return RSDK.ObjectTileGrip(e, layers, mode, plane, xo, yo, tolerance); });
    }
    template <class P> bool tile_collision(P &p, std::uint16_t layers, std::int32_t xo, std::int32_t yo)
    {
        shift_move_layer();
        return onEntity(p, [&] { return RSDK.ObjectTileCollision(e, layers, self->collisionMode, self->collisionPlane, xo, yo, false) != 0; });
    }
    /** The engine's movement, which takes the ground of a layer that has moved for the higher one even where it lies lower (it
     * compares heights within the layers): where the others' ground is higher he stands on that, as with Origins' own movement. */
    void MoveOverLayers(Hitbox *outer, Hitbox *inner)
    {
        const TileLayer *layer = RSDK.GetTileLayer(Zone->moveLayer);
        const uint8 others     = self->collisionLayers & ~static_cast<uint8>(Zone->moveLayers);
        if (!layer || layer->position.y <= 0 || !self->onGround || others == self->collisionLayers || self->collisionMode != CMODE_FLOOR) {
            RSDK.ProcessObjectMovement(e, outer, inner);
            return;
        }
        static uint8 before[sizeof(EntityPlayer)], fixed[sizeof(EntityPlayer)];
        const uint8 layers = self->collisionLayers;
        std::memcpy(before, e, sizeof(before));
        self->collisionLayers = others;
        RSDK.ProcessObjectMovement(e, outer, inner);
        self->collisionLayers = layers;
        std::memcpy(fixed, e, sizeof(fixed));
        std::memcpy(e, before, sizeof(before));
        RSDK.ProcessObjectMovement(e, outer, inner);
        const EntityPlayer *on = reinterpret_cast<const EntityPlayer *>(fixed);
        if (on->onGround && self->onGround && on->position.y < self->position.y)
            std::memcpy(e, fixed, sizeof(fixed));
    }
    template <class P> void move(P &p, std::int32_t dx, std::int32_t dy)
    {
        onEntity(p, [&] {
            self->position.x += dx;
            self->position.y += dy;
            return 0;
        });
    }
    template <class P> void move(P &p, std::int32_t dx, std::int32_t, bool)
    {
        onEntity(p, [&] {
            Hitbox outer, inner;
            std::memcpy(&outer, e + 0x198, sizeof(outer));
            std::memcpy(&inner, e + 0x1a0, sizeof(inner));
            self->velocity.x = dx;
            self->velocity.y = 0;
            RSDK.ProcessObjectMovement(e, &outer, &inner);
            return 0;
        });
    }
    s3k_player_input::SidekickPlayer leaderView;
    s3k_player_input::SidekickPlayer &leader()
    {
        load(leaderView, reinterpret_cast<const uint8 *>(RSDK.GetEntity(0)));
        return leaderView;
    }
    template <class P> const s3k_player_update::Hitbox *hitbox(P &p, std::uint8_t id)
    {
        static const s3k_player_update::Hitbox kNone{};
        const Hitbox *box = onEntity(p, [&] { return RSDK.GetHitbox(animator(), id); });
        return box ? reinterpret_cast<const s3k_player_update::Hitbox *>(box) : &kNone;
    }
    template <class P> void process_movement(P &p, const s3k_player_update::Hitbox *outer, const s3k_player_update::Hitbox *inner, bool)
    {
        static_assert(sizeof(s3k_player_update::Hitbox) == sizeof(Hitbox), "the hitboxes must match the engine's");
        onEntity(p, [&] {
            MoveOverLayers(reinterpret_cast<Hitbox *>(const_cast<s3k_player_update::Hitbox *>(outer)),
                           reinterpret_cast<Hitbox *>(const_cast<s3k_player_update::Hitbox *>(inner)));
            return 0;
        });
    }
    /** The Zone's moving layer: the core's to change, shifted before the next look at its tiles. */
    s3k_player_update::TileLayer &tile_layer(std::uint16_t id)
    {
        const TileLayer *layer = RSDK.GetTileLayer(id);
        moveLayer              = {};
        if (layer) {
            moveLayer.scroll_x = layer->position.x;
            moveLayer.scroll_y = layer->position.y;
            moveLayer.field_18 = layer->scrollSpeed;
        }
        moveLayerSet = layer != nullptr;
        return moveLayer;
    }

    // --- Entities and input ---
    std::uint16_t entity_class(std::uint16_t slot) { return static_cast<EntityPlayer *>(RSDK.GetEntity(slot))->classID; }
    template <class F> void for_each_player(std::uint16_t classID, F f)
    {
        EntityPlayer *other = nullptr;
        while (RSDK.GetAllEntities(classID, reinterpret_cast<void **>(&other))) {
            if (other == self && updating) { // this player as Player_Update holds it now, not as last stored
                f(*updating);
                continue;
            }
            s3k_player_update::UpdatePlayer p;
            load(p, reinterpret_cast<uint8 *>(other));
            f(p);
        }
    }
    const s3k_player_update::UpdatePlayer *updating = nullptr; // set while Player_Update runs
    template <class P> std::uint16_t entity_slot(P &) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(self)); }
    void reset_entity(std::uint16_t slot)
    {
        FlushShields();
        RSDK.ResetEntitySlot(slot, 0, nullptr);
    }
    void assign_input(std::uint8_t controller, std::int32_t device) { RSDK.AssignInputSlotToDevice(controller, static_cast<uint32>(device)); }
    void assign_controller(std::uint8_t controller, std::int32_t device) { assign_input(controller, device); }
    bool controller_connected(std::uint8_t) { return true; }
    void api_b0(bool) {}
    void api_b0(int) {}
    template <class P> bool in_range(P &p)
    {
        return onEntity(p, [&] { return RSDK.CheckOnScreen(self, &self->updateRange) != 0; });
    }
    void clear_210(std::uint16_t slot)
    {
        EntityPlayer *leader = static_cast<EntityPlayer *>(RSDK.GetEntity(slot));
        if (leader->classID == Player->classID)
            std::memset(reinterpret_cast<uint8 *>(leader) + 0x210, 0, 4);
    }
    void copy_frame(std::uint16_t, std::uint16_t, std::int32_t, std::uint16_t, std::int32_t) {}

    // --- The death (player_death.hpp) ---
    /** The values of this frame in the death's context; the rest of it is kept (see NewGame). */
    void RefreshDeathContext()
    {
        death.game_mode       = gameMode;
        death.floor_mode      = floorMode;
        death.save_slot       = s3k::S3K_SceneGlobals().scene_slot;
        death.continues       = s3k::S3K_SceneGlobals().continues;
        death.options         = static_cast<std::uint8_t>(kSceneOptions);
        death.player_class    = Player->classID;
        death.field_1218      = Player->offscreenTimer;
        death.game_over_class = GameOver->classID;
        death.game_over_mask  = 0;
        death.zone_228        = Zone ? Zone->timeOver : 0;
        death.zone_draw_group = Zone ? Zone->drawGroups[5] : 0;
        death.list_pos        = SceneInfo->listPos;
        death.screen_y        = ScreenInfo->position.y;
        death.screen_h        = ScreenInfo->size.y;
        death.vs_hook         = false;
        death.bounds_markers  = false;
        death.water_level     = Water_Level();
        death.water_level_init = Water_TargetLevel();
    }
    bool has_stats() { return false; }
    void stats(int, int, int, int) {}
    void mission_failed() {}
    pd::DeathDust scratchDeathDust;    // Stand-in: no Dust class yet.
    pd::DeathDust &create_dust(std::uint16_t, int, std::int32_t, std::int32_t) { return scratchDeathDust = {}, scratchDeathDust; }
    std::uint64_t dust_ref(pd::DeathDust &) { return 0; }
    std::uint64_t leader_state()
    {
        std::uint64_t callback = 0;
        std::memcpy(&callback, static_cast<const uint8 *>(RSDK.GetEntity(0)) + 0xf0, 8);
        return callback;
    }
    void leader_position(std::int32_t &x, std::int32_t &y)
    {
        const EntityPlayer *leader = static_cast<const EntityPlayer *>(RSDK.GetEntity(0));
        x = leader->position.x;
        y = leader->position.y;
    }
    void remove_entity_class(int slot) { static_cast<EntityPlayer *>(RSDK.GetEntity(static_cast<uint16>(slot)))->classID = 0; }
    void camera_follow_self(pd::DeathCamera &)
    {
        uint8 *camera = nullptr;
        std::memcpy(&camera, e + kCamera, sizeof(camera));
        if (camera)
            std::memcpy(camera + 0x70, &camera, sizeof(camera));
    }
    void reset_entity(std::uint16_t slot, std::uint16_t classID, int data)
    {
        RSDK.ResetEntitySlot(slot, classID, reinterpret_cast<void *>(static_cast<intptr_t>(data)));
    }
    void reset_entity_slot(std::uint16_t slot, std::uint16_t classID, int data) { reset_entity(slot, classID, data); }
    void set_game_over_player(std::uint32_t player) { GameOver_SetPlayer(pd::kGameOverSlot, static_cast<int32>(player)); }
    pd::DeathSave saveRam; // the slot's fields the death writes
    pd::DeathSave *save_ram() { return &saveRam; }
    void ReadSlot()
    {
        const s3k_save::Slot &s = *SaveGame_Slot();
        saveRam = { s.lives, s.score, s.next_life, s.continues, s.character_flags, s.character_queue, s.characters };
    }
    void WriteSlot()
    {
        s3k_save::Slot &s = *SaveGame_Slot();
        s.lives           = saveRam.lives;
        s.score           = saveRam.score;
        s.next_life       = saveRam.score_extra_life;
        s.continues       = saveRam.continues;
        s.character_flags = saveRam.character_bit;
        s.character_queue = saveRam.character_queue;
        s.characters      = saveRam.characters;
    }
    void save_file()
    {
        WriteSlot();
        SaveGame_Write(nullptr);
    }
    void music_fade_out(float speed) { Music_FadeOut(speed); }
    void restart_fade()
    {
        Zone_StartFadeOut(16, 0);
        music_fade_out(pd::kMusicFadeSpeed);
    }
    template <class P> void competition_reset(P &) {} // competition only
    void vs_lost(std::uint16_t) {}
    template <class P> void bounds_apply_all(P &) {}  // the context says no BoundsMarker static here
    template <class F> void for_each_water(F f)
    {
        void *water = nullptr;
        while (Water && RSDK.GetAllEntities(Water->classID, &water)) {
            f(static_cast<uint8 *>(water)[0x80], static_cast<uint8 *>(water));
            *Water_Level() = Water_TargetLevel(); // the target a trigger may just have set
        }
    }
    void water_reset(uint8 *water) { Water_RunHeightTrigger(water); }

    // --- State slots ---
    void Dispatch(std::uint64_t callback);
    template <class P> void run_state(P &p, std::uint64_t callback)
    {
        store(p, e);
        Dispatch(callback);
        load(p, e);
    }
    template <class P> void run_state(std::uint64_t callback, P *owner)
    {
        if (!owner)
            return Music_RunSpeedState(callback);
        run_state(*owner, callback);
    }
};

void ReportMissingState(std::uint64_t callback)
{
    static std::set<std::uint64_t> reported;
    if (reported.insert(callback).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] Player state 0x%llx is not reconstructed yet", static_cast<unsigned long long>(callback));
}

template <class P, class F> void RunCore(uint8 *e, F f)
{
    P p;
    load(p, e);
    {
        CameraLink<P> link(p, e);
        f(p);
    }
    store(p, e);
}

namespace pr = s3k_player_respawn;
constexpr std::size_t kMarker = 0x328;
constexpr std::size_t kCamTarget = 0x70; // the camera's target entity: a pointer

uint8 *MarkerOf(const uint8 *e)
{
    uint8 *m = nullptr;
    std::memcpy(&m, e + kMarker, sizeof(m));
    return m;
}
void SetMarker(uint8 *e, uint8 *m)
{
    std::memset(e + kMarker, 0, 8);
    std::memcpy(e + kMarker, &m, sizeof(m));
}
void ReportZonePlayer()
{
    static bool reported = false;
    if (!reported)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] The Zone's player stand-in (+0x2c8) is not reconstructed: player 1 is the target");
    reported = true;
}

struct RespawnEngine {
    Glue &g;
    pr::RespawnTarget lead;
    pr::RespawnMarker mark;
    uint8 *markEntity = nullptr;

    explicit RespawnEngine(Glue &glue) : g(glue)
    {
        markEntity = MarkerOf(g.e);
        if (markEntity)
            load(mark, markEntity);
    }
    /** Writes the marker's copy back to its entity (if it is still there). */
    void Flush()
    {
        if (markEntity)
            store(mark, markEntity);
    }
    pr::RespawnTarget &leader()
    {
        load(lead, reinterpret_cast<const uint8 *>(RSDK.GetEntity(0)));
        return lead;
    }
    pr::RespawnTarget &zone_player()
    {
        ReportZonePlayer();
        return leader();
    }
    pr::RespawnMarker *create_marker(std::int32_t x, std::int32_t y)
    {
        markEntity = reinterpret_cast<uint8 *>(RSDK.CreateEntity(Dust ? Dust->classID : static_cast<uint16>(TYPE_BLANK), INT_TO_VOID(1), x, y));
        load(mark, markEntity);
        return &mark;
    }
    pr::RespawnMarker *marker(pr::RespawnPlayer &) { return markEntity ? &mark : nullptr; }
    void set_marker(pr::RespawnPlayer &, pr::RespawnMarker *m) { SetMarker(g.e, m ? markEntity : nullptr); }
    void reset_marker(pr::RespawnMarker &)
    {
        RSDK.ResetEntity(markEntity, TYPE_BLANK, nullptr);
        markEntity = nullptr;
    }
    void set_animation(pr::RespawnPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        g.set_animation(p, frames, anim, force, frame);
    }
    void follow_camera(pr::RespawnPlayer &p)
    {
        uint8 *camera = nullptr;
        std::memcpy(&camera, g.e + kCamera, sizeof(camera));
        if (!camera)
            return;
        int32 screen = 0;
        CamGet(screen, camera, kCamScreen);
        g.onEntity(p, [&] { return Camera_SetTargetEntity(screen, g.e); });
        sp::StateSlot state;
        CamGet(state, camera, kCamState);
        sp::state_set(state, pr::kCameraFollowXY);
        CamPut(state, camera, kCamState);
    }
    void clear_delayed_inputs() { std::memset(Player->sidekick.history, 0, sizeof(Player->sidekick.history)); }
    void update_physics(pr::RespawnPlayer &p) { g.update_physics(p); }
    void bounds_apply(pr::RespawnPlayer &p) { g.bounds_apply_all(p); }
    void water_reset()
    {
        std::int32_t *level = Water_Level();
        if (!level)
            return;
        g.for_each_water([&](std::uint8_t type, uint8 *water) {
            if (type == 3)
                g.water_reset(water);
            *level = Water_TargetLevel();
        });
    }
    void arrive(pr::RespawnPlayer &p, pr::RespawnTarget &target) { pr::arrive(p, target, Scene(), *this); }

    pr::Scene Scene() const
    {
        pr::Scene s;
        s.game_mode    = g.gameMode;
        s.floor_mode   = g.floorMode;
        s.tile_mode    = g.tileMode;
        s.player_class = Player->classID;
        s.screen_y     = ScreenInfo->position.y;
        s.screen_h     = ScreenInfo->size.y;
        s.zone_261     = Zone ? Zone->drawGroups[5] : 0;
        return s;
    }
};

/** State_FlyToPlayer's engine: the respawn's, with the partner and the marker as the flight sees them. */
struct FlyToEngine : RespawnEngine {
    sp::FlyPartner partner;
    sp::FlyMarker flyMark;

    using RespawnEngine::RespawnEngine;
    sp::FlyPartner &leader_entity(std::uint16_t slot)
    {
        load(partner, reinterpret_cast<const uint8 *>(RSDK.GetEntity(slot)));
        return partner;
    }
    sp::FlyPartner &zone_player()
    {
        ReportZonePlayer();
        return leader_entity(0);
    }
    void set_animation(sp::FlyScriptPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        g.set_animation(p, frames, anim, force, frame);
    }
    std::int32_t sin512(std::int32_t angle) { return RSDK.Sin512(angle); }
    void camera_set_target(std::int32_t screen, sp::FlyMarker &)
    {
        SyncMarker();
        Camera_SetTargetEntity(screen, markEntity);
    }
    void SyncMarker()
    {
        mark.x = flyMark.x;
        mark.y = flyMark.y;
        Flush();
    }
    void arrive(sp::FlyScriptPlayer &p, sp::FlyPartner &)
    {
        SyncMarker();
        g.onEntity(p, [&] {
            pr::RespawnPlayer r;
            load(r, g.e);
            pr::arrive(r, leader(), Scene(), static_cast<RespawnEngine &>(*this));
            store(r, g.e);
            return 0;
        });
    }
};

struct CarryEngine {
    struct Bound {
        sp::CarryPlayer *p;
        uint8 *e;
    };
    Bound a, b;

    uint8 *EntityOf(sp::CarryPlayer &p) { return &p == a.p ? a.e : b.e; }
    template <class F> auto On(sp::CarryPlayer &p, F f)
    {
        uint8 *e = EntityOf(p);
        store(p, e);
        auto result = f(e);
        load(p, e);
        return result;
    }
    void set_animation(sp::CarryPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        On(p, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kAnimator), force, frame);
            return 0;
        });
    }
    std::int32_t play_sfx(std::uint16_t sfx) { return RSDK.PlaySfx(sfx, 0, 0xff); }
    const sp::Hitbox *get_hitbox(sp::CarryPlayer &p, std::uint8_t id)
    {
        static_assert(sizeof(sp::Hitbox) == sizeof(Hitbox), "the hitboxes must match the engine's");
        return On(p, [&](uint8 *e) { return reinterpret_cast<const sp::Hitbox *>(RSDK.GetHitbox(reinterpret_cast<Animator *>(e + kAnimator), id)); });
    }
    const sp::Hitbox *default_hitbox()
    {
        static const sp::Hitbox zero;
        return &zero;
    }
    sp::TileLayer moveLayer;
    bool moveLayerSet;
    sp::TileLayer &tile_layer(std::uint16_t) // the core writes both offsets, then moves
    {
        moveLayerSet = true;
        return moveLayer;
    }
    void process_object_movement(sp::CarryPlayer &p, const sp::Hitbox *outer, const sp::Hitbox *inner)
    {
        if (moveLayerSet)
            Glue::ShiftMoveLayer(moveLayer.offset_x, moveLayer.offset_y);
        moveLayerSet = false;
        On(p, [&](uint8 *e) {
            RSDK.ProcessObjectMovement(e, reinterpret_cast<Hitbox *>(const_cast<sp::Hitbox *>(outer)),
                                       reinterpret_cast<Hitbox *>(const_cast<sp::Hitbox *>(inner)));
            return 0;
        });
    }
    void process_object_movement_alt(sp::CarryPlayer &p, sp::CarryPlayer &, const sp::Hitbox *outer, const sp::Hitbox *inner)
    {
        process_object_movement(p, outer, inner);
    }
    sp::CarryPlayer &player_entity(std::uint16_t) { return *b.p; } // State_Carried's GetEntity(1): bound as b
};

sp::CarryScene MakeCarryScene(const Glue &g)
{
    sp::CarryScene s;
    s.floor_mode = g.floorMode;
    s.sfx_jump   = Player->sfxJump;
    s.sfx_grab   = Player->sfxGrab;
    s.zone_246   = Zone->moveLayer;
    s.zone_254   = Zone->moveLayers;
    return s;
}

void RunCarry(Glue &g)
{
    uint8 *leader = reinterpret_cast<uint8 *>(RSDK.GetEntity(0));
    sp::CarryPlayer tails, carried;
    load(tails, g.e);
    load(carried, leader);
    CarryEngine engine{ { &tails, g.e }, { &carried, leader }, {}, false };
    sp::tails_carry(tails, carried, MakeCarryScene(g), engine);
    store(carried, leader);
    store(tails, g.e);
}

void RunCarried(Glue &g)
{
    uint8 *tailsEntity = reinterpret_cast<uint8 *>(RSDK.GetEntity(1));
    sp::CarryPlayer p, tails;
    load(p, g.e);
    load(tails, tailsEntity);
    CarryEngine engine{ { &p, g.e }, { &tails, tailsEntity }, {}, false };
    sp::state_carried(p, MakeCarryScene(g), engine);
    store(tails, tailsEntity);
    store(p, g.e);
}

// --- Tails' boss flight (State_FlyBoss, player_fly_scripted.hpp), which ends in State_Fly ---
sp::FlyScene MakeFlyScene(const Glue &g)
{
    sp::FlyScene s;
    s.floor_mode = g.floorMode;
    s.scene_0    = g.gameMode;
    s.slot       = static_cast<std::uint16_t>(RSDK.GetEntitySlot(g.self) & 3);
    for (int i = 0; i < 4; ++i) {
        s.bounds_top[i]    = ZoneTop(i);
        s.bounds_bottom[i] = ZoneBottom(i);
    }
    return s;
}

struct FlyBossEngine {
    Glue &g;
    sp::FlyScriptPlayer &tails;
    uint8 *leader = reinterpret_cast<uint8 *>(RSDK.GetEntity(0));
    sp::FlyPartner partner{};
    bool loaded = false;

    bool Alone() const { return leader == g.e; }
    void Flush()
    {
        if (loaded && !Alone())
            store(partner, leader);
    }
    sp::FlyPartner &leader_entity(std::uint16_t)
    {
        if (Alone())
            store(tails, g.e);
        if (!loaded || Alone())
            load(partner, leader);
        loaded = true;
        return partner;
    }
    void restore_input(sp::FlyPartner &)
    {
        Flush();
        Player_RestoreInputs(leader);
        load(partner, leader);
    }
    void carry(sp::FlyScriptPlayer &p, sp::FlyPartner &)
    {
        Flush();
        g.onEntity(p, [&] {
            RunCarry(g);
            return 0;
        });
        load(partner, leader);
    }
    void air_control(sp::FlyScriptPlayer &p) { g.air_control(p); }
    void set_animation(sp::FlyScriptPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        g.set_animation(p, frames, anim, force, frame);
    }
    std::int32_t play_sfx(std::uint16_t sfx) { return g.play_sfx(sfx); }
};

void RunFlyBoss(Glue &g)
{
    sp::FlyBossScene scene;
    scene.fly      = MakeFlyScene(g);
    scene.screen_y = ScreenInfo->position.y;
    scene.screen_h = ScreenInfo->size.y;
    scene.sfx_boss = Player->sfxFlying;
    sp::FlyScriptPlayer p; // its camera and marker stay null: the boss flight does not use them
    load(p, g.e);
    FlyBossEngine engine{ g, p };
    sp::state_fly_boss(p, scene, engine);
    engine.Flush();
    store(p, g.e);
}

void RunRespawn(Glue &g, std::uint64_t callback)
{
    RespawnEngine engine(g);
    const pr::Scene scene = engine.Scene();
    RunCore<pr::RespawnPlayer>(g.e, [&](pr::RespawnPlayer &p) {
        if (callback == pr::kStateHoldRespawn)
            pr::state_hold_respawn(p, scene, engine);
        else
            pr::state_return_to_player(p, scene, engine);
    });
    engine.Flush();
}

void RunFlyToPlayer(Glue &g)
{
    FlyToEngine engine(g);
    if (!engine.markEntity) // a flight in without its marker: nothing to fly along with
        return ReportMissingState(sp::kStateFlyToPlayer);
    sp::FlyToScene scene;
    scene.floor_mode   = g.floorMode;
    scene.scene_0      = g.gameMode;
    scene.scene_4c34a8 = g.tileMode;
    scene.screen_y     = ScreenInfo->position.y;
    scene.screen_w     = ScreenInfo->size.x;
    scene.screen_h     = ScreenInfo->size.y;
    scene.center_x     = ScreenInfo->center.x;
    scene.center_y     = ScreenInfo->center.y;
    scene.has_water    = Water_Level() != nullptr;
    scene.water_level  = scene.has_water ? *Water_Level() : 0;
    scene.zone_220     = Zone ? Zone->autoScrollSpeed : 0;
    scene.zone_261     = Zone ? Zone->drawGroups[5] : 0;
    scene.static_0     = Player->classID;
    scene.static_1218  = Player->offscreenTimer;
    scene.dest_x       = Player->sidekick.target_x;
    scene.dest_y       = Player->sidekick.target_y;

    uint8 *camera = nullptr;
    std::memcpy(&camera, g.e + kCamera, sizeof(camera));
    sp::FlyCamera flyCamera;
    if (camera) {
        std::memcpy(&flyCamera.x, camera + s3k_layout::host(0x8), 4);
        std::memcpy(&flyCamera.y, camera + s3k_layout::host(0xc), 4);
        uint8 *target = nullptr;
        std::memcpy(&target, camera + kCamTarget, sizeof(target));
        flyCamera.targets_marker = target == engine.markEntity;
        CamGet(flyCamera.screen, camera, kCamScreen);
    }
    engine.flyMark.x = engine.mark.x;
    engine.flyMark.y = engine.mark.y;

    sp::FlyScriptPlayer p;
    load(p, g.e);
    p.camera = camera ? &flyCamera : nullptr;
    p.marker = &engine.flyMark;
    sp::state_fly_to_player(p, scene, engine);
    if (MarkerOf(g.e)) { // not arrived: the flight's copies go back
        store(p, g.e);
        engine.SyncMarker();
    }
    if (camera) {
        std::memcpy(camera + s3k_layout::host(0x8), &flyCamera.x, 4);
        std::memcpy(camera + s3k_layout::host(0xc), &flyCamera.y, 4);
    }
    Player->offscreenTimer = scene.static_1218;
}

void Glue::Dispatch(std::uint64_t callback)
{
    switch (callback) {
        case kInputP1:
        case s3k_player_input::STATE_INPUT_PARKED: {
            s3k_player_input::InputContext context;
            context.buttons      = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo);
            context.sticks       = reinterpret_cast<const std::int32_t(*)[18]>(AnalogStickInfoL);
            context.game_mode    = gameMode;
            context.floor_mode   = floorMode;
            context.player_class = Player->classID;
            context.idle_timer   = &Player->idleTimer;
            context.flag_12cc    = &Player->flag12cc;
            context.debug_flag   = &Player->debugFlag;
            RunCore<s3k_player_input::InputPlayer>(e, [&](s3k_player_input::InputPlayer &p) {
                if (callback == kInputP1)
                    s3k_player_input::input_p1(p, context, *this);
                else
                    s3k_player_input::input_parked(p, context, *this);
            });
            break;
        }
        case s3k_player_input::STATE_AI:
        case s3k_player_input::STATE_AI_3F30:
        case s3k_player_input::STATE_AI_4030:
        case s3k_player_input::STATE_AI_CATCH_UP:
        case s3k_player_input::STATE_INPUT_P2:
        case s3k_player_update::STATE_DELAYED_INPUTS: {
            namespace pi = s3k_player_input;
            pi::InputContext context;
            context.buttons      = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo);
            context.sticks       = reinterpret_cast<const std::int32_t(*)[18]>(AnalogStickInfoL);
            context.game_mode    = gameMode;
            context.floor_mode   = floorMode;
            context.player_class = Player->classID;
            context.idle_timer   = &Player->idleTimer;
            context.flag_12cc    = &Player->flag12cc;
            context.debug_flag   = &Player->debugFlag;
            if (callback == pi::STATE_INPUT_P2) {
                RunCore<pi::InputPlayer>(e, [&](pi::InputPlayer &p) { pi::input_p2(p, context, *this); });
                break;
            }
            RunCore<pi::SidekickPlayer>(e, [&](pi::SidekickPlayer &p) {
                switch (callback) {
                    case pi::STATE_AI: pi::input_ai(p, Player->sidekick, context, *this); break;
                    case pi::STATE_AI_3F30: pi::input_ai_spindash1(p, Player->sidekick, context, *this); break;
                    case pi::STATE_AI_4030: pi::input_ai_spindash2(p, Player->sidekick, context, *this); break;
                    case pi::STATE_AI_CATCH_UP: pi::input_ai_catch_up(p, Player->sidekick, context, *this); break;
                    default: pi::update_delayed_inputs(p, Player->sidekick, context, *this); break;
                }
            });
            break;
        }
        case s3k_water::kPlayerRunOnWater: // the Water object's
            if (Water)
                RunCore<s3k_water::RunPlayer>(e, [&](s3k_water::RunPlayer &p) { s3k_water::state_run_on_water(p, Water->body, *this); });
            break;
        case s3k_cylinder::kPlayerFixed: { // the Cylinder's: the ground state without the down input
            int32 down;
            std::memcpy(&down, e + 0x2ac, sizeof(down));
            s3k_cylinder::player_fixed(down);
            std::memcpy(e + 0x2ac, &down, sizeof(down));
        }
            [[fallthrough]];
        case sp::kStateGround:
            RunCore<sp::GroundStatePlayer>(e, [&](sp::GroundStatePlayer &p) { sp::state_ground(p, floorMode, Player->sfxRoll, *this); });
            break;
        case sp::kStateAir: RunCore<sp::AirStatePlayer>(e, [&](sp::AirStatePlayer &p) { sp::state_air(p, tileMode, floorMode, *this); }); break;
        case sp::kStateRoll: RunCore<sp::RollStatePlayer>(e, [&](sp::RollStatePlayer &p) { sp::state_roll(p, *this); }); break;
        case sp::kStateTubeRoll: RunCore<sp::TubePlayer>(e, [&](sp::TubePlayer &p) { sp::state_tube_roll(p, *this); }); break;
        case sp::kStateTubeAirRoll: RunCore<sp::TubePlayer>(e, [&](sp::TubePlayer &p) { sp::state_tube_air_roll(p, *this); }); break;
        case sp::kStateSpindash: {
            sp::SpindashScene scene;
            scene.scene_0     = gameMode;
            scene.sfx_charge  = Player->sfxCharge;
            scene.sfx_release = Player->sfxRelease;
            RunCore<sp::SpindashPlayer>(e, [&](sp::SpindashPlayer &p) { sp::state_spindash(p, scene, *this); });
            break;
        }
        case sp::kStateCrouch:
        case sp::kStateLookUp: {
            sp::CrouchScene scene;
            scene.floor_mode = floorMode;
            scene.look_delay = 0x3c;
            scene.look_limit = 0x60;
            scene.sfx_charge = Player->sfxCharge;
            RunCore<sp::CrouchPlayer>(e, [&](sp::CrouchPlayer &p) {
                if (callback == sp::kStateCrouch)
                    sp::state_crouch(p, scene, *this);
                else
                    sp::state_lookup(p, scene, *this);
            });
            break;
        }
        case s3k_player_create::ABILITY_SONIC:
        case s3k_player_create::ABILITY_TAILS:
        case s3k_player_create::ABILITY_KNUCKLES:
        case s3k_player_create::ABILITY_AMY: {
            sp::AbilityScene scene;
            scene.floor_mode       = floorMode;
            scene.scene_0          = gameMode;
            scene.flags_c2cb4      = kSceneOptions;
            scene.shield_slot_base = kPlayerCount;
            scene.sfx_drop_dash    = Player->sfxDropDash;
            scene.sfx_hammer       = Player->sfxHammerJump;
            scene.shield_class     = Shield->classID;
            scene.shield_frames    = Shield->aniFrames;
            scene.sfx_insta        = Shield->sfxInstaShield;
            scene.sfx_bubble       = Shield->sfxBubbleBounce;
            scene.sfx_fire         = Shield->sfxFireDash;
            scene.sfx_lightning    = Shield->sfxLightningJump;
            std::int32_t controller = 0;
            std::memcpy(&controller, e + 0x2a0, 4);
            if (controller >= 0 && controller < PLAYER_COUNT + 1)
                scene.transform_button = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo)[controller][25];
            RunCore<sp::AbilityPlayer>(e, [&](sp::AbilityPlayer &p) {
                switch (callback) {
                    case s3k_player_create::ABILITY_SONIC: sp::action_dbljump_sonic(p, scene, *this); break;
                    case s3k_player_create::ABILITY_TAILS: sp::action_dbljump_tails(p, scene, *this); break;
                    case s3k_player_create::ABILITY_KNUCKLES: sp::action_dbljump_knux(p, scene, *this); break;
                    default: sp::action_dbljump_amy(p, scene, *this); break;
                }
            });
            break;
        }
        case sp::kStateDropDash: {
            sp::DropDashScene scene;
            scene.floor_mode        = floorMode;
            scene.sfx_charge        = Player->sfxDropDash;
            scene.sfx_release       = Player->sfxRelease;
            scene.sfx_release_super = Player->sfxPeelRelease;
            RunCore<sp::DropDashPlayer>(e, [&](sp::DropDashPlayer &p) { sp::state_drop_dash(p, scene, *this); });
            break;
        }
        case sp::kStateBubbleBounce: {
            sp::BubbleScene scene;
            scene.floor_mode       = floorMode;
            scene.shield_slot_base = kPlayerCount;
            scene.shield_frames    = Shield->aniFrames;
            scene.sfx_bounce       = Shield->sfxBubbleBounce;
            RunCore<sp::BubblePlayer>(e, [&](sp::BubblePlayer &p) { sp::state_bubble_bounce(p, scene, *this); });
            break;
        }
        case sp::kStateFly: {
            const sp::FlyScene scene = MakeFlyScene(*this);
            RunCore<sp::FlyPlayer>(e, [&](sp::FlyPlayer &p) { sp::state_fly(p, scene, *this); });
            break;
        }
        case sp::kStateGlideLeft:
        case sp::kStateGlideRight:
        case sp::kStateGlideDrop:
        case sp::kStateGlideSlide: {
            sp::GlideScene scene;
            scene.floor_mode     = floorMode;
            scene.bounds_top     = ZoneTop(RSDK.GetEntitySlot(self));
            scene.bounds_bottom  = ZoneBottom(RSDK.GetEntitySlot(self));
            scene.sfx_charge     = Player->sfxCharge;
            scene.sfx_grab       = Player->sfxGrab;
            scene.sfx_land       = Player->sfxLand;
            scene.sfx_slide      = Player->sfxSlide;
            scene.sfx_super_grab = Player->sfxEarthquake;
            RunCore<sp::GlidePlayer>(e, [&](sp::GlidePlayer &p) {
                switch (callback) {
                    case sp::kStateGlideLeft: sp::glide_state(p, scene, false, *this); break;
                    case sp::kStateGlideRight: sp::glide_state(p, scene, true, *this); break;
                    case sp::kStateGlideDrop: sp::state_glide_drop(p, scene, *this); break;
                    default: sp::state_glide_slide(p, scene, *this); break;
                }
            });
            break;
        }
        case sp::kStateClimb:
        case sp::kStateLedgePullup: {
            sp::ClimbScene scene;
            scene.floor_mode    = floorMode;
            scene.scene_4c34a8  = tileMode;
            scene.bounds_top    = ZoneTop(RSDK.GetEntitySlot(self));
            scene.bounds_bottom = ZoneBottom(RSDK.GetEntitySlot(self));
            scene.sfx_jump      = Player->sfxJump;
            RunCore<sp::ClimbPlayer>(e, [&](sp::ClimbPlayer &p) {
                if (callback == sp::kStateClimb)
                    sp::state_climb(p, scene, *this);
                else
                    sp::state_ledge_pullup(p, scene, *this);
            });
            break;
        }
        case sp::kStateHammerDrop:
        case sp::kStateHammerRush: {
            sp::HammerScene scene;
            scene.floor_mode  = floorMode;
            scene.flags_c2cb4 = kSceneOptions;
            scene.sfx_charge  = Player->sfxDropDash;
            scene.sfx_slam    = Player->sfxHammerDash;
            RunCore<sp::HammerPlayer>(e, [&](sp::HammerPlayer &p) {
                if (callback == sp::kStateHammerDrop)
                    sp::state_hammer_drop(p, scene, *this);
                else
                    sp::state_hammer_rush(p, scene, *this);
            });
            break;
        }
        case sp::kGravityTrue: RunCore<sp::AirPlayer>(e, [&](sp::AirPlayer &p) { sp::air_update(p, floorMode); }); break;
        case sp::kGravityFalse: {
            uint8 *camera = nullptr;
            std::memcpy(&camera, e + kCamera, sizeof(camera));
            if (camera)
                std::memset(camera + kCamBc, 0, 4);
            std::memset(e + kGravity2c4, 0, 4);
            break;
        }
        case pd::kStateDeath:
        case pd::kStateDrown: {
            RefreshDeathContext();
            ReadSlot();
            RunCore<pd::DeathPlayer>(e, [&](pd::DeathPlayer &p) {
                if (callback == pd::kStateDeath)
                    pd::state_death(p, death, *this);
                else
                    pd::state_drown(p, death, *this);
            });
            WriteSlot();
            GameOver_SetMask(death.game_over_mask);
            Player->offscreenTimer = death.field_1218;
            break;
        }
        case pd::kStateDeathHold: pd::state_death_hold(death); break;
        case s3k_player_hurt::STATE_HURT:
            RunCore<s3k_player_hurt::HurtStatePlayer>(e, [&](s3k_player_hurt::HurtStatePlayer &p) { s3k_player_hurt::state_hurt(p, floorMode); });
            break;
        case s3k_player_update::STATE_GRAVITY_NULL: break; // nothing to do.
        case pr::kStateHoldRespawn:
        case pr::kStateReturnToPlayer: RunRespawn(*this, callback); break;
        case sp::kStateFlyToPlayer: RunFlyToPlayer(*this); break;
        case sp::kStateCarried: RunCarried(*this); break;
        case sp::kStateFlyBoss: RunFlyBoss(*this); break;
        case s3k_act_clear::kPlayerVictory: ActClear_StateVictory(e); break;
        case s3k_hcz::kCarriedDown:
        case s3k_hcz::kCarriedLeft:
        case s3k_hcz::kCarriedRight:
        case s3k_hcz::kCarriedUp: {
            RawGlue raw;
            s3k_hcz::carried(s3k_raw::Ent{ e }, callback, raw);
            break;
        }
        case s3k_badniks::kHeldAI:
        case s3k_badniks::kHeldP1:
        case s3k_badniks::kHeldP2: { // the inputs of a player a Kapukapu holds
            struct Inputs {
                Glue &glue;
                void run_input(s3k_raw::Ent, std::uint64_t input) { glue.Dispatch(input); }
            } inputs{ *this };
            s3k_badniks::held_input(s3k_raw::Ent{ e }, callback, inputs);
            break;
        }
        case s3k_bars::kOnBar: {
            RawGlue raw;
            s3k_bars::on_bar(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_shaker::kInPull: break; // in the BigShaker's water: only its debug name
        case s3k_screw::kLifted: break;  // in the ScrewMobile's whirl, the same
        case s3k_transition::kWhirl: {
            RawGlue raw;
            s3k_transition::whirl(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_slides::kSliding: { // on a SlideTrigger's slide
            struct Moves {
                Glue &glue;
                void ground_move(s3k_raw::Ent)
                {
                    RunCore<sp::GroundPlayer>(glue.e, [&](sp::GroundPlayer &p) { sp::ground_movement(p, glue.ground, glue.trig); });
                }
                void jump(s3k_raw::Ent p) { Player_JumpStart(p.p); }
            } moves{ *this };
            s3k_slides::sliding(s3k_raw::Ent{ e }, moves);
            break;
        }
        case s3k_icz::kSliding: { // on Icecap's slides
            struct Moves {
                Glue &glue;
                void ground_move(s3k_raw::Ent)
                {
                    RunCore<sp::GroundPlayer>(glue.e, [&](sp::GroundPlayer &p) { sp::ground_movement(p, glue.ground, glue.trig); });
                }
                void jump(s3k_raw::Ent p) { Player_JumpStart(p.p); }
            } moves{ *this };
            s3k_icz::sliding_state(s3k_raw::Ent{ e }, moves);
            break;
        }
        case s3k_lbz::kInCup: { // in a Teacup
            RawGlue raw;
            s3k_lbz::in_cup_state(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_lbz::kAround:
        case s3k_lbz::kAroundRolls: { // round and round a lying Cylinder
            struct Moves : RawGlue {
                Glue &glue;
                explicit Moves(Glue &g) : glue(g) {}
                void ground_move(s3k_raw::Ent)
                {
                    RunCore<sp::GroundPlayer>(glue.e, [&](sp::GroundPlayer &p) { sp::ground_movement(p, glue.ground, glue.trig); });
                }
                void roll_move(s3k_raw::Ent)
                {
                    RunCore<sp::RollMovePlayer>(glue.e, [&](sp::RollMovePlayer &p) { sp::roll_movement(p, glue.floorMode, glue); });
                }
            } moves{ *this };
            s3k_lbz::around_state(s3k_raw::Ent{ e }, callback, moves);
            break;
        }
        case s3k_lbz::kInTube: { // in a PneumaticTube
            RawGlue raw;
            s3k_lbz::in_tube_state(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_lbz::kBlown: s3k_lbz::blown_state(s3k_raw::Ent{ e }); break;     // from one ExhaustPort to the next
        case s3k_lbz::kLanding: s3k_lbz::landing_state(s3k_raw::Ent{ e }); break; // on the way into Launch Base
        case s3k_icz::kPlayerFrozen: s3k_icz::frozen_state(s3k_raw::Ent{ e }); break; // in the ice of a FrostBlower
        case s3k_icz::kPlayerFalls:
        case s3k_icz::kPlayerThrown:
        case s3k_icz::kBoardAir:
        case s3k_icz::kBoardGround:
        case s3k_icz::kSidewind:
        case s3k_icz::kBeamed:
        case s3k_icz::kBeamedUp: { // how the players come into Icecap
            RawGlue raw;
            s3k_icz::intro_player_state(s3k_raw::Ent{ e }, callback, raw);
            break;
        }
        case s3k_cnz::kOffCylinder: { // in the air as ever, in the tile mode the WireCylinder left him
            const std::int32_t mode = self->tileCollisions;
            Dispatch(sp::kStateAir);
            self->tileCollisions = mode;
            break;
        }
        case s3k_cnz::kOnCylinder: {
            RawGlue raw;
            s3k_cnz::on_cylinder_state(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_cnz::kInTube: { // in Carnival Night's tubes
            RawGlue raw;
            s3k_cnz::in_tube_state(s3k_raw::Ent{ e }, raw);
            break;
        }
        case s3k_cnz::kLanded:
        case s3k_cnz::kTailsLanded:
        case s3k_cnz::kTailsLeaves: { // how the players come into Carnival Night
            RawGlue raw;
            const s3k_raw::Ent p{ e };
            if (callback == s3k_cnz::kLanded)
                s3k_cnz::landed_state(p, raw);
            else if (callback == s3k_cnz::kTailsLanded)
                s3k_cnz::tails_landed_state(p, raw);
            else
                s3k_cnz::tails_leaves_state(p, raw);
            break;
        }
        case sp::kStateStatic: break; // only its debug name
        default: ReportMissingState(callback); break;
    }
}

s3k_player_update::UpdateContext MakeUpdateContext(const Glue &glue)
{
    s3k_player_update::UpdateContext context;
    context.game_mode    = glue.gameMode;
    context.floor_mode   = glue.floorMode;
    context.player_class = Player->classID;
    context.screen_x     = ScreenInfo->position.x;
    context.screen_y     = ScreenInfo->position.y;
    context.screen_w     = ScreenInfo->size.x;
    context.screen_cx    = ScreenInfo->center.x;
    context.screen_cy    = ScreenInfo->center.y;
    context.buttons      = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo);
    context.offscreen_timer = Player->offscreenTimer;
    context.zone_layer_244  = Zone->highLayer;
    context.zone_layer_246  = Zone->moveLayer;
    context.zone_layers_250 = static_cast<std::uint16_t>(Zone->highLayers);
    context.zone_layers_254 = Zone->moveLayers;
    return context;
}

void Player_Update(void)
{
    EntityPlayer *self = reinterpret_cast<EntityPlayer *>(SceneInfo->entity);
    Glue glue(self);
    s3k_player_update::UpdateContext context = MakeUpdateContext(glue);
    s3k_player_update::StateSlot slowDown;
    slowDown.callback  = Music_SpeedState(false);
    context.music_slot = &slowDown;
    RunCore<s3k_player_update::UpdatePlayer>(glue.e, [&](s3k_player_update::UpdatePlayer &p) {
        glue.updating = &p;
        s3k_player_update::update(p, context, glue);
    });
    Player->offscreenTimer = context.offscreen_timer;
}

void Player_LateUpdate(void)
{
    EntityPlayer *self = reinterpret_cast<EntityPlayer *>(SceneInfo->entity);
    Glue glue(self);

    s3k_player_late_update::LateContext context;
    context.game_mode     = glue.gameMode;
    context.floor_mode    = glue.floorMode;
    std::int32_t zoneTop[8] = { kNoTopBound, kNoTopBound, kNoTopBound, kNoTopBound, kNoBottomBound, kNoBottomBound, kNoBottomBound, kNoBottomBound };
    if (Zone) {
        std::memcpy(zoneTop, Zone->playerBoundsT, sizeof(Zone->playerBoundsT));
        std::memcpy(zoneTop + 4, Zone->playerBoundsB, sizeof(Zone->playerBoundsB));
    }
    context.zone_top      = zoneTop;
    context.zone_draw_group = Zone ? Zone->drawGroups[5] : 0;
    context.shield_base   = kPlayerCount;
    context.sfx_hurt      = Player->sfxHurt;
    context.sfx_drown     = Water ? Water->body.sfx_drown : Player->sfxDrown;
    context.shield_class  = Shield->classID;
    context.shield_frames = Shield->aniFrames;
    context.debug_setting = 0;
    context.buttons       = reinterpret_cast<const std::int32_t(*)[36]>(ControllerInfo);
    RunCore<s3k_player_late_update::LatePlayer>(glue.e, [&](s3k_player_late_update::LatePlayer &p) {
        const std::uint16_t id = p.player_id; // the top bounds are per player id: one of eight here
        p.player_id &= 7;
        s3k_player_late_update::late_update(p, context, glue);
        p.player_id = id;
    });

    // SWM_S3K_TRACE=1: the player's position, speeds, states, animation and the screen every 10 frames, in the log.
    static const bool trace = std::getenv("SWM_S3K_TRACE") != nullptr;
    static int32 frames = 0;
    if (trace && ++frames % 10 == 0) {
        std::uint64_t state = 0, gravity = 0;
        std::memcpy(&state, glue.e + 0xf0, 8);
        std::memcpy(&gravity, glue.e + 0x120, 8);
        int32 invincible = 0, ability = 0;
        std::memcpy(&invincible, glue.e + 0x1c4, 4);
        std::memcpy(&ability, glue.e + 0x2c4, 4);
        RSDK.PrintLog(PRINT_NORMAL, "[S3K trace] t=%d pos=%d,%d vel=%d,%d gvel=%d ground=%d mode=%d angle=%d state=%llx gravity=%llx anim=%d invincible=%d ability=%d screen=%d,%d",
                      frames, self->position.x >> 16, self->position.y >> 16, self->velocity.x, self->velocity.y,
                      self->groundVel, self->onGround, self->collisionMode, self->angle, static_cast<unsigned long long>(state),
                      static_cast<unsigned long long>(gravity), glue.animator()->animationID, invincible, ability,
                      ScreenInfo->position.x, ScreenInfo->position.y);
    }

}

void Player_StaticUpdate(void)
{
    void *entityPtr = nullptr;
    while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
        uint8 *e = static_cast<uint8 *>(entityPtr);
        std::memmove(e + 0x274, e + 0x26c, 8);
    }
}

void Player_Draw(void)
{
    // Stand-in for the original Draw: the body sprite, flipped and rotated as the entity says. As there,
    // a player flying in (State_FlyToPlayer) with its marker is drawn at the marker, its own place kept.
    EntityPlayer *self = reinterpret_cast<EntityPlayer *>(SceneInfo->entity);
    uint8 *e               = reinterpret_cast<uint8 *>(self);
    const Vector2 position = self->position;
    std::uint64_t state    = 0;
    std::memcpy(&state, e + 0xf0, sizeof(state));
    if (const uint8 *marker = MarkerOf(e); marker && state == sp::kStateFlyToPlayer)
        self->position = reinterpret_cast<const Entity *>(marker)->position;
    // Super Sonic's colours are the palette's while he is drawn. (The original sets them for everyone, always.)
    s3k_player_super::SuperPlayer super;
    load(super, e);
    const bool colours = super.super_state != 0 && super.character_id == 1;
    std::uint32_t kept[2][3] = {};
    if (colours) {
        for (int i = 0; i < 6; ++i) kept[i / 3][i % 3] = RSDK.GetPaletteEntry(static_cast<uint8>(i / 3), static_cast<uint8>(2 + i % 3));
        Glue glue(self);
        Glue::SuperGlue engine{ glue, super };
        s3k_player_super::palette_sonic(super, SuperScene(), engine, true);
    }
    RSDK.DrawSprite(reinterpret_cast<Animator *>(e + kAnimator), nullptr, false);
    if (colours)
        for (int i = 0; i < 6; ++i) RSDK.SetPaletteEntry(static_cast<uint8>(i / 3), static_cast<uint8>(2 + i % 3), kept[i / 3][i % 3]);
    self->position = position;
}

void Player_Create(void *data)
{
    (void)data;
    EntityPlayer *self = reinterpret_cast<EntityPlayer *>(SceneInfo->entity);
    if (SceneInfo->inEditor)
        return;
    Glue glue(self);
    uint8 *e = glue.e;

    // Stand-in for the stage load's choice of character: the scene's, else Sonic.
    int32 character = 0;
    std::memcpy(&character, e + 0x1a8, 4);
    if (character != 1 && character != 2 && character != 4 && character != 8)
        character = 1;
    std::memcpy(e + 0x1a8, &character, 4);

    s3k_player_create::CreateContext context;
    context.game_mode       = glue.gameMode;
    context.settings_26     = static_cast<std::uint16_t>(SceneInfo->entitySlot);
    context.scene_4c34a8    = glue.tileMode;
    context.zone_240        = Zone ? Zone->fgLayers : 0;
    context.byte_8c92       = ThreePath ? 1 : 0; // from the Zone's stage load: a scene with a ThreePath
    context.zone_260        = Zone ? Zone->drawGroups[4] : 0;
    context.sprite_sonic    = Player->sonicFrames;
    context.sprite_tails    = Player->tailsFrames;
    context.sprite_tails_tail = Player->tailSpriteFrames;
    context.sprite_knuckles = Player->knuxFrames;
    context.sprite_amy      = Player->amyFrames;
    context.saved_lives     = death.saved_lives;
    context.saved_score     = death.saved_score;
    context.saved_next_life = death.saved_score_extra_life;
    context.saved_rings     = savedRings;
    context.saved_1228      = savedNextRingLife;
    context.saved_flags     = savedFlags;
    context.sticks          = reinterpret_cast<std::int32_t(*)[18]>(AnalogStickInfoL);
    RunCore<s3k_player_create::CreatePlayer>(e, [&](s3k_player_create::CreatePlayer &p) { s3k_player_create::create(p, context, glue); });
    savedFlags        = context.saved_flags;
    savedRings        = context.saved_rings;
    savedNextRingLife = context.saved_1228;

    self->active        = ACTIVE_NORMAL;
    self->updateRange.x = 0x800000;
    self->updateRange.y = 0x800000;
    self->tileCollisions = TILECOLLISION_DOWN;
    self->collisionLayers = Zone ? Zone->fgLayers : 0;
    if (Player->leaderSlot < 0)
        Player->leaderSlot = RSDK.GetEntitySlot(self);
}

void Player_LoadSprites(uint8 *player)
{
    int32 character = 0;
    std::memcpy(&character, player + 0x1a8, 4);
    const s3k_player_sprites::SpriteLoads sets = s3k_player_sprites::player_sprites(4, character);
    for (int32 i = 0; i < sets.count; ++i) {
        const uint16 frames = RSDK.LoadSpriteAnimation(sets.loads[i].path, SCOPE_STAGE);
        switch (sets.loads[i].static_offset) {
            case s3k_player_sprites::kSonic: Player->sonicFrames = frames; break;
            case s3k_player_sprites::kSuperSonic: Player->superSonicFrames = frames; break;
            case s3k_player_sprites::kTails: Player->tailsFrames = frames; break;
            case s3k_player_sprites::kTailSprite: Player->tailSpriteFrames = frames; break;
            case s3k_player_sprites::kKnuckles: Player->knuxFrames = frames; break;
            default: Player->amyFrames = frames; break;
        }
    }
    if (sets.set_36c)
        std::memcpy(player + 0x36c, &sets.value_36c, 4);
}

void Player_StageLoad(void)
{
    {
        s3k::SceneGlobals &globals = s3k::S3K_SceneGlobals();
        const s3k_player_placement::Choice choice =
            s3k_player_placement::choose_players(globals.players, RSDK.CheckSceneFolder("MSZCutscene"), kSceneOptions);
        globals.players       = choice.players;
        SceneInfo->debugMode  = choice.debug_mode;
    }
    Player->sfxJump        = RSDK.GetSfx("Global/Jump.wav");
    Player->sfxRoll        = RSDK.GetSfx("Global/Roll.wav");
    Player->sfxSkid        = RSDK.GetSfx("Global/Skidding.wav");
    Player->sfxCharge      = RSDK.GetSfx("Global/Charge.wav");
    Player->sfxRelease     = RSDK.GetSfx("Global/Release.wav");
    Player->sfxHurt        = RSDK.GetSfx("Global/Hurt.wav");
    Player->sfxLoseRings   = RSDK.GetSfx("Global/LoseRings.wav");
    Player->sfxPimPom      = RSDK.GetSfx("Stage/PimPom.wav");
    Player->sfxDrown       = RSDK.GetSfx("Stage/Drown.wav");
    Player->sfxPeelRelease = RSDK.GetSfx("Global/PeelRelease.wav");
    Player->sfxDropDash    = RSDK.GetSfx("Global/DropDash.wav");
    Player->sfxGrab        = RSDK.GetSfx("Global/Grab.wav");
    Player->sfxTransform   = RSDK.GetSfx("Global/Transform2.wav");
    Player->sfxFlying      = RSDK.GetSfx("Global/Flying.wav");
    Player->sfxLand        = RSDK.GetSfx("Global/Land.wav");
    Player->sfxSlide       = RSDK.GetSfx("Global/Slide.wav");
    Player->sfxEarthquake  = RSDK.GetSfx("Global/Earthquake.wav");
    Player->sfxHammerJump  = RSDK.GetSfx("Global/HammerJump.wav");
    Player->sfxHammerDash  = RSDK.GetSfx("Global/HammerDash.wav");
    Player->leaderSlot     = -1;
    // the players' placement outside competition (player_placement.hpp).
    struct PlacementEngine {
        using Entity [[maybe_unused]] = uint8; // the core's entity type
        uint8 *e(void *p) { return static_cast<uint8 *>(p); }
        bool next_player(uint8 *&spawn)
        {
            void *entity = spawn;
            const bool found = RSDK.GetAllEntities(Player->classID, &entity) != 0;
            spawn = static_cast<uint8 *>(entity);
            return found;
        }
        uint8 &entity(std::uint16_t slot) { return *e(RSDK.GetEntity(slot)); }
        int32 &character(uint8 &p) { return *reinterpret_cast<int32 *>(&p + 0x1a8); }
        int32 &x(uint8 &p) { return reinterpret_cast<EntityPlayer *>(&p)->position.x; }
        int32 &y(uint8 &p) { return reinterpret_cast<EntityPlayer *>(&p)->position.y; }
        void set_class(uint8 &p, std::uint16_t classID) { reinterpret_cast<EntityPlayer *>(&p)->classID = classID; }
        void load_sprites(uint8 &p) { Player_LoadSprites(&p); }
        void copy_entity(uint8 &dst, uint8 &src) { RSDK.CopyEntity(&dst, &src, true); }
        void follow_camera(uint8 &p)
        {
            EntityCamera *camera = Camera ? Camera_SetTargetEntity(0, reinterpret_cast<EntityPlayer *>(&p)) : nullptr;
            std::memcpy(&p + kCamera, &camera, sizeof(camera));
        }
        void add_camera(uint8 &p, int screen)
        {
            EntityPlayer *entity = reinterpret_cast<EntityPlayer *>(&p);
            RSDK.AddCamera(&entity->position, ScreenInfo[screen].center.x << 16, ScreenInfo[screen].center.y << 16, true);
        }
        void reset_entity(uint8 &p) { RSDK.ResetEntity(&p, TYPE_BLANK, nullptr); }
    } placement;
    s3k::SceneGlobals &globals = s3k::S3K_SceneGlobals();
    s3k_player_placement::place_players(globals.players, 0, Player->classID, Player->sidekick.pos, placement);
    // the Player count and the sidekick's history start over.
    s3k_player_placement::SidekickStart start;
    if (s3k_player_placement::start_sidekick(start, 0, RSDK.GetEntityCount(Player->classID, false)))
    {
        const std::uint16_t one = 1;
        std::memcpy(static_cast<uint8 *>(RSDK.GetEntity(1)) + 0x196, &one, 2);
    }
    Player->playerCount = start.player_count;
    std::memcpy(Player->sidekick.history, start.history, sizeof(start.history));
    Player->sidekick.read    = start.read;
    Player->sidekick.write   = start.write;
    Player->sidekick.no_join = start.no_join;
    Player->offscreenTimer = 0;
    Player->idleTimer      = 0;
    Player->flag12cc       = 0;
    Player->debugFlag      = 0;
}

void Player_Serialize(void) { RSDK.SetEditableVar(VAR_INT32, "characterID", static_cast<uint8>(Player->classID), 0x1a8); }

} // namespace

void Player_NewGame()
{
    death = NewGame();
    S3K_SceneGlobals().cool_kept = 0;
}

int32 Player_Characters() { return S3K_SceneGlobals().players; }

void Player_SaveStats()
{
    const uint8 *leader = reinterpret_cast<const uint8 *>(RSDK.GetEntity(0));
    std::memcpy(&death.saved_lives, leader + 0xd4, 4);
    std::memcpy(&death.saved_score, leader + 0xd8, 4);
    std::memcpy(&death.saved_score_extra_life, leader + 0xe0, 4);
}

void Player_RunState(uint8 *player)
{
    Glue glue(reinterpret_cast<EntityPlayer *>(player));
    s3k_player::StateSlot state;
    std::memcpy(&state.callback, player + 0xf0, sizeof(state.callback));
    if (state.callback)
        glue.Dispatch(state.callback);
}

void Player_UpdateEntity(uint8 *player)
{
    Entity *entity    = SceneInfo->entity;
    SceneInfo->entity = reinterpret_cast<Entity *>(player);
    Player_Update();
    SceneInfo->entity = entity;
}

void Player_RunInput(uint8 *player, std::uint64_t input)
{
    Glue glue(reinterpret_cast<EntityPlayer *>(player));
    glue.Dispatch(input);
}
void Player_GroundAnimation(uint8 *player)
{
    Glue glue(reinterpret_cast<EntityPlayer *>(player));
    RunCore<sp::GroundPlayer>(glue.e, [&](sp::GroundPlayer &p) { glue.ground_animation(p); });
}

void Player_SidekickOffscreen(uint8 *player)
{
    Glue glue(reinterpret_cast<EntityPlayer *>(player));
    s3k_player_update::UpdateContext context = MakeUpdateContext(glue);
    RunCore<s3k_player_update::UpdatePlayer>(glue.e, [&](s3k_player_update::UpdatePlayer &p) {
        s3k_player_update::sidekick_offscreen(p, context, glue);
    });
    Player->offscreenTimer = context.offscreen_timer;
}

bool32 Player_CheckCollisionTouch(uint8 *player, void *entity, Hitbox *hitbox)
{
    int32 ghost = 0;
    std::memcpy(&ghost, player + 0x304, sizeof(ghost));
    if (ghost)
        return false;
    Hitbox *box = nullptr;
    std::memcpy(&box, player + 0x198, sizeof(box));
    if (!box)
        box = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kAnimator), 0);
    static Hitbox zero = {};
    return Object_CheckTouch(entity, hitbox, player, box ? box : &zero);
}

bool32 Player_CheckCollisionPlatform(uint8 *player, void *entity, Hitbox *hitbox)
{
    int32 ghost = 0;
    std::memcpy(&ghost, player + 0x304, sizeof(ghost));
    if (ghost)
        return false;
    Hitbox *box = nullptr;
    std::memcpy(&box, player + 0x198, sizeof(box));
    if (!box)
        box = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kAnimator), 0);
    static Hitbox zero = {};
    if (!RSDK.CheckObjectCollisionPlatform(entity, hitbox, player, box ? box : &zero, true))
        return false;
    // The side effects as s3k_player_collision::check_platform.
    Entity *p        = reinterpret_cast<Entity *>(player);
    const Entity *o  = reinterpret_cast<const Entity *>(entity);
    const uint8 floor = Glue(nullptr).floorMode;
    const int32 lock  = 0;
    std::memcpy(player + 0x2a4, &lock, sizeof(lock));
    p->collisionMode = floor;
    int32 lo, hi;
    if (o->direction & FLIP_X) {
        lo = o->position.x - (hitbox->right << 16);
        hi = o->position.x - (hitbox->left << 16);
    }
    else {
        lo = o->position.x + (hitbox->left << 16);
        hi = o->position.x + (hitbox->right << 16);
    }
    int32 mask = 0, sensor[5];
    std::memcpy(&mask, player + 0x250, sizeof(mask));
    std::memcpy(sensor, player + 0x254, sizeof(sensor));
    for (int32 i = 0; i < 5; ++i) {
        const int32 x = sensor[i] + p->position.x;
        if (x >= lo && x <= hi)
            mask |= 1 << i;
    }
    std::memcpy(player + 0x250, &mask, sizeof(mask));
    int32 flags = 0;
    std::memcpy(&flags, player + 0x21c, sizeof(flags));
    if (floor == 0 && o->velocity.y <= 0)
        flags |= 1;
    else if (floor == 2 && o->velocity.y >= 0)
        flags |= 2;
    std::memcpy(player + 0x21c, &flags, sizeof(flags));
    return true;
}

uint8 Player_CheckCollisionBox(uint8 *player, void *entity, Hitbox *hitbox)
{
    int32 ghost = 0;
    std::memcpy(&ghost, player + 0x304, sizeof(ghost));
    if (ghost || player[0x2fc])
        return 0;
    Hitbox *own = nullptr;
    std::memcpy(&own, player + 0x198, sizeof(own));
    if (!own)
        own = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kAnimator), 0);
    Hitbox box = own ? *own : Hitbox{};
    Entity *p = reinterpret_cast<Entity *>(player);
    if (p->onGround)
        box.top += 6;
    const uint8 floor = Glue(nullptr).floorMode;
    const uint8 side  = RSDK.CheckObjectCollisionBox(entity, hitbox, player, &box, true);
    // the side's effects (s3k_player_collision::check_box_with).
    namespace pc = s3k_player_collision;
    pc::Player core;
    std::memcpy(&core.control_lock, player + 0x2a4, sizeof(core.control_lock));
    std::memcpy(&core.balance_mask, player + 0x250, sizeof(core.balance_mask));
    std::memcpy(core.sensor, player + 0x254, sizeof(core.sensor));
    core.body.x              = p->position.x;
    core.body.collision_mode = p->collisionMode;
    pc::ObjectEntity object;
    const Entity *o  = reinterpret_cast<const Entity *>(entity);
    object.x         = o->position.x;
    object.direction = o->direction;
    pc::Context context;
    context.floor_mode = floor;
    const pc::Hitbox objectBox = { hitbox->left, hitbox->top, hitbox->right, hitbox->bottom };
    std::size_t store  = 0;
    switch (side) {
        case C_TOP:
            if (floor == 0)
                pc::land_on_object(core, object, objectBox, 1, context);
            store = 0xb0;
            break;
        case C_LEFT:
            if ((floor & 0xfd) == 0)
                core.control_lock = 0;
            store = 0xa0;
            break;
        case C_RIGHT:
            if ((floor & 0xfd) == 0)
                core.control_lock = 0;
            store = 0x98;
            break;
        case C_BOTTOM:
            if (floor == 2)
                pc::land_on_object(core, object, objectBox, 1, context);
            store = 0xa8;
            break;
        default: return 0;
    }
    std::memcpy(player + 0x2a4, &core.control_lock, sizeof(core.control_lock));
    std::memcpy(player + 0x250, &core.balance_mask, sizeof(core.balance_mask));
    p->collisionMode = core.body.collision_mode;
    std::memcpy(player + store, &entity, sizeof(entity));
    return side;
}

namespace {

std::int32_t gotHit[4]    = {};

/** The engine side of Player_Hurt and Player_CheckHit. */
struct HurtGlue {
    uint8 *e;
    std::uint16_t entity_slot() { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(e)); }
    std::uint16_t entity_class(std::uint16_t slot) { return reinterpret_cast<Entity *>(RSDK.GetEntity(slot))->classID; }
    void reset_entity(std::uint16_t slot) { RSDK.ResetEntitySlot(slot, TYPE_BLANK, nullptr); }
    void set_animation(std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kAnimator), force, frame);
    }
    void lose_rings(bool hyper, std::int32_t rings, std::uint8_t plane, std::uint8_t drawGroup)
    {
        const Entity *self = reinterpret_cast<const Entity *>(e);
        if (hyper)
            Ring_LoseHyperRings(self->position.x, self->position.y, rings, plane);
        else
            Ring_LoseRings(self->position.x, self->position.y, rings, plane, drawGroup);
    }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, 0, 0xff); }
};

s3k_player_hurt::Context HurtContext()
{
    s3k_player_hurt::Context c;
    c.player_count        = kPlayerCount;
    c.got_hit             = gotHit;
    c.shield_class        = Shield->classID;
    c.sfx_lose_rings      = Player->sfxLoseRings;
    c.sfx_hurt            = Player->sfxHurt;
    c.game_mode           = Glue(nullptr).gameMode;
    c.cool_bonus          = S3K_SceneGlobals().cool_bonus;
    c.air_tile_collisions = Glue(nullptr).tileMode;
    c.floor_mode          = Glue(nullptr).floorMode;
    return c;
}

} // namespace

void Player_RestoreInputs(uint8 *player)
{
    s3k_player_input::InputPlayer p;
    load(p, player);
    s3k_player_input::restore_inputs(p);
    store(p, player);
}

void Player_SavedStats(int32 **lives, int32 **score, int32 **flags)
{
    *lives = &death.saved_lives;
    *score = &death.saved_score;
    *flags = &savedFlags;
}

void Player_StartStats(int32 **lives, int32 **score, int32 **nextLife)
{
    *lives    = &death.saved_lives;
    *score    = &death.saved_score;
    *nextLife = &death.saved_score_extra_life;
}

void Player_StartWith(int32 rings, int32 nextRingLife, int32 flags)
{
    savedRings        = rings;
    savedNextRingLife = nextRingLife;
    savedFlags        = flags;
}

void Player_DisableInputs(uint8 *player, bool park)
{
    s3k_player_input::InputPlayer p;
    load(p, player);
    s3k_player_input::disable_inputs(p, park);
    store(p, player);
}

void Player_CarryLeader(uint8 *tails)
{
    Glue glue(reinterpret_cast<EntityPlayer *>(tails));
    RunCarry(glue);
}

void Player_MoveBy(uint8 *player, std::int32_t vx, std::int32_t vy)
{
    EntityPlayer *self = reinterpret_cast<EntityPlayer *>(player);
    const EntityPlayer before = *self;
    Hitbox *boxes[2] = {};
    static Hitbox zero = {};
    for (int i = 0; i < 2; ++i) {
        std::memcpy(&boxes[i], player + 0x198 + 8 * i, sizeof(boxes[i]));
        if (!boxes[i])
            boxes[i] = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kAnimator), static_cast<uint8>(i));
        if (!boxes[i])
            boxes[i] = &zero;
    }
    self->velocity.x = vx;
    self->velocity.y = vy;
    self->onGround   = false;
    RSDK.ProcessObjectMovement(player, boxes[0], boxes[1]);
    const Vector2 position = self->position;
    *self                  = before;
    self->position         = position;
}

void Player_JumpStart(uint8 *player)
{
    Glue g(reinterpret_cast<EntityPlayer *>(player));
    RunCore<s3k_player::JumpPlayer>(player, [&](s3k_player::JumpPlayer &p) { g.jump_start(p); });
}

void Player_StartFlying(uint8 *player)
{
    Glue(reinterpret_cast<EntityPlayer *>(player)).Dispatch(s3k_player_create::ABILITY_TAILS);
}

void Player_MakeAnew(uint8 *player)
{
    Player_LoadSprites(player);
    Entity *const before  = SceneInfo->entity;
    const int32 slot      = SceneInfo->entitySlot;
    SceneInfo->entity     = reinterpret_cast<Entity *>(player);
    SceneInfo->entitySlot = RSDK.GetEntitySlot(player);
    Player_Create(nullptr);
    SceneInfo->entity     = before;
    SceneInfo->entitySlot = slot;
}

void Player_RunGravity(uint8 *player)
{
    Glue(reinterpret_cast<EntityPlayer *>(player)).Dispatch(sp::kGravityTrue);
}

void Player_UpdatePhysics(uint8 *player)
{
    Glue g(reinterpret_cast<EntityPlayer *>(player));
    RunCore<s3k_player_physics::PhysicsPlayer>(player, [&](s3k_player_physics::PhysicsPlayer &p) { g.update_physics(p); });
}

void Player_Arrive(uint8 *player, uint8 *leader)
{
    Glue g(reinterpret_cast<EntityPlayer *>(player));
    RespawnEngine engine(g);
    pr::RespawnTarget target;
    load(target, leader);
    RunCore<pr::RespawnPlayer>(player, [&](pr::RespawnPlayer &p) { pr::arrive(p, target, engine.Scene(), engine); });
    engine.Flush();
}

void Player_Hurt(uint8 *player, bool32 forceKill)
{
    s3k_player_hurt::Player p;
    load(p, player);
    HurtGlue glue{ player };
    // The player's own fields move as the hurt sets them; the animation (through the engine) before they are stored.
    s3k_player_hurt::hurt(p, forceKill != 0, HurtContext(), glue);
    store(p, player);
}

bool32 Player_CheckHit(uint8 *player, int32 entityX)
{
    s3k_player_hurt::Player p;
    load(p, player);
    HurtGlue glue{ player };
    const bool hit = s3k_player_hurt::check_hit(p, entityX, HurtContext(), glue);
    store(p, player);
    return hit;
}

int16 Player_HitboxBottom(uint8 *player)
{
    const Hitbox *box = nullptr;
    std::memcpy(&box, player + 0x198, sizeof(box));
    if (!box)
        box = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kAnimator), 0);
    return box ? box->bottom : 0;
}

void Player_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Player), "Player", sizeof(EntityPlayer), sizeof(ObjectPlayer), Player_Update,
                        Player_LateUpdate, Player_StaticUpdate, Player_Draw, Player_Create, Player_StageLoad, nullptr, nullptr,
                        Player_Serialize, nullptr);
}

void RegisterObjects()
{
    SaveGame_Register(); // the first of the game's own list: its stage load comes before the players'
    TitleSeq_Register();
    S3K_SaveMenu_Register();
    Zone_Register();
    GameOver_Register();
    ContinueScreen_Register();
    Camera_Register();
    BoundsMarker_Register();
    FXAniTiles_Register();
    Water_Register();
    PlaneSwitch_Register();
    Ring_Register();
    Spikes_Register();
    Debris_Register();
    Dust_Register();
    Spring_Register();
    ItemBox_Register();
    Shield_Register();
    Explosion_Register();
    InvincibleStars_Register();
    Music_Register();
    StarPost_Register();
    HUD_Register();
    TitleCard_Register();
    SignPost_Register();
    ActClear_Register();
    Animals_Register();
    Cyclone_Register();
    Tulippon_Register();
    Saruder_Register();
    Platform_Register();
    CollapsingPlatform_Register();
    AIZRockPile_Register();
    S3K_AIZFire_Register();
    FireBreath_Register();
    WaterfallPlatform_Register();
    ZipRope_Register();
    AIZPath_Register();
    AIZBridge_Register();
    Meramora_Register();
    Button_Register();
    AIZEnd_Register();
    AIZIntro_Register();
    HCZ_Register();
    MGZ_Register();
    CNZ_Register();
    ICZ_Register();
    LBZ_Register();
    Cylinder_Register();
    ThreePath_Register();
    S3K_AIZSetup_Register();
    Player_Register();
}

} // namespace s3k
