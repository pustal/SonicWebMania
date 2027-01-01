// Sonic 3 & Knuckles: the engine side of the cores that work on raw entities: the calls
// raw_world.hpp gives the tests, on the engine's entities and statics. The classes of these cores have no structs: their
// entities and statics are blocks of the original's sizes, whose fields only the cores know.
#pragma once

#include "Objects.hpp"

#include "raw_entity.hpp"

namespace s3k {

/** The static of a class that only a raw core knows. */
struct ObjectRaw {
    RSDK_OBJECT
};
/** The statics by s3k_raw::Cls; null for the classes with structs of their own. */
extern ObjectRaw *RawStatics[s3k_raw::kClassCount];

struct RawGlue {
    using Ent    = s3k_raw::Ent;
    using Static = s3k_raw::Static;
    using Cls    = s3k_raw::Cls;
    template <class T> using Ref = s3k_raw::Ref<T>;

    /** The Zone's static: its fields by the original's offsets. */
    struct ZoneFields {
        static uint8 *at(int off);
        Ref<std::int32_t> i32(int off) const { return { at(off) }; }
        Ref<std::uint32_t> u32(int off) const { return { at(off) }; }
        Ref<std::uint8_t> u8(int off) const { return { at(off) }; }
        Ref<std::uint16_t> u16(int off) const { return { at(off) }; }
        Ref<std::uint64_t> u64(int off) const { return { at(off) }; }
    };
    ZoneFields zone() { return {}; }
    Static music();
    /** The class' static, for the classes a raw core has (and Debris' and Animals' tables). */
    Static st(Cls c);
    static uint16 id(Cls c);

    Ref<std::int32_t> screen(int off);
    int screen_centre(int i) { return ScreenInfo[i].center.x; }
    Ref<std::int32_t> layer(int i, int off);
    int layer_named(const char *name)
    {
        const uint16 id = RSDK.GetTileLayerID(name);
        return id < LAYER_COUNT ? id : -1;
    }
    int ground_layer();
    int layer_lines(int i);
    Ref<std::int32_t> layer_parallax(int i, int line);
    Ref<std::int32_t> layer_line(int i, int line) { return layer(i, 0x2040 + 0x14 * line); }
    Ref<std::int16_t> layer_x(int i, int line) { return { layer_line(i, line).p + 2 }; }
    int layer_width(int i);
    void layer_group(int i, int group);
    bool in_editor() { return SceneInfo->inEditor == 1; }
    bool in_game() { return !SceneInfo->inEditor; }
    bool debug() { return false; }
    int scene_state() { return SceneInfo->state; }
    Ref<std::int32_t> scene(s3k_raw::SceneField f);
    int player_count() { return Player->playerCount; }
    void stop_clock() { SceneInfo->timeEnabled = false; }
    bool clock_runs() { return SceneInfo->timeEnabled != 0; }
    void start_clock()
    {
        SceneInfo->timeEnabled = true;
        SceneInfo->minutes = SceneInfo->seconds = SceneInfo->milliseconds = 0;
    }
    bool start_pressed() { return ControllerInfo[CONT_P1].keyStart.press != 0; }
    bool is_folder(const char *name) { return RSDK.CheckSceneFolder(name); }
    void next_scene() { ++SceneInfo->listPos; }
    /** the zone's table says its second act. */
    bool second_act() { return Zone->act >= 1; }

    static uint8 *raw(void *e) { return static_cast<uint8 *>(e); }
    Ent entity(int slot) { return { raw(RSDK.GetEntity(static_cast<uint16>(slot))) }; }
    int slot(Ent e) { return RSDK.GetEntitySlot(e.p); }
    bool is(Ent e, Cls c) { return id(c) != TYPE_BLANK && e.u16(0x3e) == id(c); }
    template <class F> void each(Cls c, bool all, F f)
    {
        const uint16 cls = id(c);
        if (cls == TYPE_BLANK)
            return;
        void *entityPtr = nullptr;
        while (all ? RSDK.GetAllEntities(cls, &entityPtr) : RSDK.GetActiveEntities(cls, &entityPtr)) {
            Ent e{ raw(entityPtr) };
            if constexpr (!std::is_void_v<decltype(f(e))>) {
                if (!f(e)) {
                    RSDK.BreakForeachLoop();
                    return;
                }
            }
            else {
                f(e);
            }
        }
    }
    Ent create_at(Cls c, void *data, std::int32_t x, std::int32_t y) { return { raw(RSDK.CreateEntity(id(c), data, x, y)) }; }
    Ent create(Cls c, std::uint64_t data, std::int32_t x, std::int32_t y)
    {
        return create_at(c, reinterpret_cast<void *>(static_cast<std::uintptr_t>(data)), x, y);
    }
    Ent create_with(Cls c, std::int32_t value, std::int32_t x, std::int32_t y) { return create_at(c, &value, x, y); }
    void reset(Ent e) { RSDK.ResetEntity(e.p, TYPE_BLANK, nullptr); }
    void reset_slot(int slot, Cls c) { RSDK.ResetEntitySlot(static_cast<uint16>(slot), id(c), nullptr); }

    /** The animator at the original's offset @p off: its frame lies 8 bytes in. */
    static Animator *animator(Ent e, int off) { return reinterpret_cast<Animator *>(e.p + off + 8 - offsetof(Animator, frameID)); }
    void anim(Ent e, int off, int frames, int animation, bool force, int frame)
    {
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), animator(e, off), force, frame);
    }
    void process(Ent e, int off) { RSDK.ProcessAnimation(animator(e, off)); }
    /** The height of the frame a Capsule's animator shows, or of an animation's. */
    int frame_height(Ent e, int off)
    {
        const Animator *a = animator(e, off);
        return frame_height_of(st(s3k_raw::kCapsule).u16(4), a->animationID, a->frameID);
    }
    int frame_height(Ent e, int off, int frames) { return frame_height_of(frames, animator(e, off)->animationID, animator(e, off)->frameID); }
    int frame_height_of(int frames, int animation, int frame)
    {
        const SpriteFrame *f = RSDK.GetFrame(static_cast<uint16>(frames), static_cast<uint16>(animation), frame);
        return f ? f->height : 0;
    }
    s3k_raw::Box hitbox(Ent e, int off)
    {
        return hitbox(e, off, 0);
    }
    s3k_raw::Box hitbox(Ent e, int off, int id)
    {
        const Hitbox *h = RSDK.GetHitbox(animator(e, off), static_cast<uint8>(id));
        return h ? s3k_raw::Box{ h->left, h->top, h->right, h->bottom } : s3k_raw::Box{};
    }
    /** The character of an animation's @p frame, and of the one an animator shows. */
    int frame_char(Ent e, int off, int frame)
    {
        Animator other = *animator(e, off);
        other.frameID  = frame;
        return static_cast<std::uint16_t>(RSDK.GetFrameID(&other));
    }
    int frame_id(Ent e, int off) { return RSDK.GetFrameID(animator(e, off)); }
    void draw(Ent e, int off) { RSDK.DrawSprite(animator(e, off), nullptr, false); }
    void draw_at(Ent e, int off, std::int32_t x, std::int32_t y)
    {
        Vector2 at{ x, y };
        RSDK.DrawSprite(animator(e, off), &at, false);
    }
    bool on_screen(Ent e) { return on_screen(e, e.i32(0x20), e.i32(0x24)); }
    bool on_screen(Ent e, std::int32_t range_x, std::int32_t range_y)
    {
        Vector2 range{ range_x, range_y };
        return RSDK.CheckOnScreen(e.p, &range);
    }

    void play(int sfx) { RSDK.PlaySfx(static_cast<uint16>(sfx), false, 0xff); }
    void run_ledge(Ent e) { CollapsingPlatform_Run(e.p); }
    /** For how long an animation's first frame is shown. */
    int frame_duration(int frames, int animation)
    {
        Animator sprite = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &sprite, true, 0);
        return sprite.frameDuration;
    }
    int play_loop(int sfx, int loop) { return RSDK.PlaySfx(static_cast<uint16>(sfx), loop, 0xff); }
    void stop(int sfx) { RSDK.StopSfx(static_cast<uint16>(sfx)); }
    void set_channel(int channel, float volume, float pan, float speed)
    {
        RSDK.SetChannelAttributes(static_cast<uint8>(channel), volume, pan, speed);
    }
    /** Of the zone's own folder. */
    std::uint16_t sprites(const char *file);
    std::uint16_t sprites_of(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t sfx(const char *path) { return RSDK.GetSfx(path); }

    int check(s3k_raw::Check c, Ent player, Ent e, s3k_raw::Box b);
    void fire_hurt(Ent player, Ent e) { Player_FireHurt(player.p, e.p); }
    void arrive(Ent player, Ent leader) { Player_Arrive(player.p, leader.p); }
    void camera_bounds(std::uint64_t camera) { Camera_HorizontalBounds(s3k_raw::entity_at(camera).p); }
    void shake(int screen, int x, int y, int px, int py) { Camera_ShakeScreen(screen, x, y, px, py); }
    bool tile_collision(Ent e, int layers, int mode, int plane, std::int32_t x, std::int32_t y, bool set)
    {
        return RSDK.ObjectTileCollision(e.p, static_cast<uint16>(layers), static_cast<uint8>(mode), static_cast<uint8>(plane), x, y, set);
    }
    void setup_tiles(int animation, int frame);
    void palette(int bank, int index, std::uint32_t colour) { RSDK.SetPaletteEntry(static_cast<uint8>(bank), static_cast<uint8>(index), colour); }
    void palette_copy(int from, int first, int to, int at, int count)
    {
        RSDK.CopyPalette(static_cast<uint8>(from), static_cast<uint8>(first), static_cast<uint8>(to), static_cast<uint8>(at), static_cast<uint8>(count));
    }
    std::uint32_t palette_entry(int bank, int index) { return RSDK.GetPaletteEntry(static_cast<uint8>(bank), static_cast<uint8>(index)); }

    void give_score(Ent player, int score) { Player_GiveScore(player.p, score); }
    bool boss_hit(Ent player, Ent e) { return Player_CheckBossHit(player.p, e.p) != 0; }
    int rand(int low, int high) { return RSDK.Rand(low, high); }
    int rand_zone(int low, int high) { return RSDK.RandSeeded(low, high, &Zone->randSeed); }
    /** Not kept: the super forms' list of the badniks. */
    void badnik_class(Cls, int, int, int) {}
    void music_transition(int track, float speed) { Music_TransitionTrack(track, speed); }
    void music_play(int track, bool stop) { Music_PlayTrack(track, stop); }

    // The flight to Angel Island (AIZIntro.cpp).
    /** Stand-ins: no emeralds yet (they come from the special stages); no trail nor sparkles of the super forms. */
    int all_emeralds(int) { return 0; }
    int emerald_state(int) { return 0; }
    int trail_slot() { return 0; }
    void reset_as(Ent, Cls, Ent) {}
    uint16 player_sfx(int off);
    Ref<std::int32_t> fly_target_x() { return { reinterpret_cast<uint8 *>(&Player->sidekick.target_x) }; }
    Ref<std::int32_t> music_ref(int off);
    void music_clear() { Music_ClearStack(); }
    void music_restore(float speed) { Music_RestoreFade(speed); }
    void physics(Ent p) { Player_UpdatePhysics(p.p); }
    void move_debris(Ent d, std::int64_t by)
    {
        d.i32(8) += by;
        d.i32(0x118) += by;
    }
    void follow(Ent camera) { Camera_FollowNow(camera.p); }
    /** The camera follows by up to 22 px a frame from now on. */
    void camera_free();
    void play_at(int sfx, int x, int y) { PlaySfxAt(static_cast<uint16>(sfx), x * 0x10000, y * 0x10000); }
    void ani_tiles(int animation, int frame, int tile);
    Ref<std::uint8_t> act_clear_flag() { return { ActClear_Running() }; }
    Ref<std::uint8_t> pause_allowed();
    Ref<std::int32_t> intro_flag() { return { reinterpret_cast<uint8 *>(&S3K_AIZSetup->cb4) }; }
    void title_card(const char *name, int act = 0) { TitleCard_Start(name, static_cast<uint8>(act)); }
    void restore_input(Ent p) { Player_RestoreInputs(p.p); }
    void platform_create(Ent e) { Platform_CreateEntity(e.p); }
    void platform_update(Ent e) { Platform_UpdateEntity(e.p); }
    void platform_again(Ent e) { Platform_CreateEntity(e.p); }
    void platform_stood(Ent e, Ent p, int slot, int before) { Platform_PlayerStands(e.p, p.p, slot, before); }
    void break_wall(Ent wall, int side) { BreakableWall_Break(wall.p, side); }

    // Hydrocity (HCZ.cpp).
    bool has(Cls c) { return id(c) != TYPE_BLANK; }
    bool can_act(Ent p);
    bool in_bubble(Ent p);
    void move(Ent p, std::int32_t vx, std::int32_t vy, std::int32_t) { Player_MoveBy(p.p, vx, vy); }
    int touch_default(Ent p, Ent e, s3k_raw::Box b);
    /** The lists of addresses of the currents and doors: kept until the next stage (drop_links). */
    void grow(Ent e, int off, std::uint64_t address);
    static void drop_links();
    void rotate_palette(int bank, int first, int last, bool right)
    {
        RSDK.RotatePalette(static_cast<uint8>(bank), static_cast<uint8>(first), static_cast<uint8>(last), right);
    }
    int tile_at(int layer, int x, int y) { return RSDK.GetTile(static_cast<uint16>(layer), x, y); }
    void set_tile(int layer, int x, int y, int tile) { RSDK.SetTile(static_cast<uint16>(layer), x, y, static_cast<uint16>(tile)); }
    s3k_raw::Box box_at(std::uint64_t address)
    {
        s3k_raw::Box b;
        std::memcpy(&b, s3k_raw::entity_at(address).p, sizeof(b));
        return b;
    }
    void anim_static(Cls c, int off, int frames, int animation, bool force, int frame) { anim(Ent{ st(c).p }, off, frames, animation, force, frame); }
    void process_static(Cls c, int off) { process(Ent{ st(c).p }, off); }
    int frames_count(int frames, int animation)
    {
        Animator own = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &own, true, 0);
        return own.frameCount;
    }
    /** On the screen itself, without a range. */
    bool on_screen_now(Ent e) { return RSDK.CheckOnScreen(e.p, nullptr); }
    int frame_side(Ent e, int off, int frame, bool height);
    int frame_height_at(int frames, int animation, int frame) { return frame_height_of(frames, animation, frame); }
    void debris_move(Ent d) { Debris_Move(d.p); }
    int touch_boxes(Ent e, s3k_raw::Box b, Ent p, s3k_raw::Box pb)
    {
        Hitbox own{ b.left, b.top, b.right, b.bottom }, his{ pb.left, pb.top, pb.right, pb.bottom };
        return Object_CheckTouch(e.p, &own, p.p, &his);
    }
    int atan2(std::int32_t x, std::int32_t y) { return RSDK.ATan2(x, y); }
    void hit(Ent p, Ent e) { Player_CheckHit(p.p, e.i32(8)); }
    void jump(Ent p) { Player_JumpStart(p.p); }

    // Hydrocity's badniks.
    bool badnik_break(Ent p, Ent e, int destroy) { return Player_CheckBadnikBreak(p.p, e.p, destroy) != 0; }
    bool start_on_screen(Ent e, int off)
    {
        Vector2 at{ e.i32(off), e.i32(off + 4) }, range{ e.i32(0x20), e.i32(0x24) };
        return RSDK.CheckPosOnScreen(&at, &range);
    }
    bool tile_grip(Ent e, int layers, int mode, int plane, std::int32_t x, std::int32_t y, int tolerance)
    {
        return RSDK.ObjectTileGrip(e.p, static_cast<uint16>(layers), static_cast<uint8>(mode), static_cast<uint8>(plane), x, y, tolerance);
    }
    void hurt(Ent p) { Player_Hurt(p.p, false); }
    void projectile_hurt(Ent p, Ent e) { Player_ProjectileHurt(p.p, e.p); }
    bool thrown_back(Ent p, Ent e) { return Player_ProjectileHurt(p.p, e.p) != 0; }
    void ring_sound();
    int shield_slot() { return kPlayerCount; }
    s3k_raw::Box player_box(int) { return { -24, -24, 24, 24 }; }
    s3k_raw::Box own_box(Ent p);
    s3k_raw::Box water_centre();
    void draw_static(Cls c, int off, std::int32_t x, std::int32_t y) { draw_at(Ent{ st(c).p }, off, x, y); }
    void draw_turned(Ent, Cls c, int off, std::int32_t x, std::int32_t y) { draw_static(c, off, x, y); }

    // Hydrocity's bars, launchers and boss, and the way into its Act 2.
    void draw_frame(Ent e, int off, int frames, int animation, int frame, std::int32_t x, std::int32_t y)
    {
        Animator other = *animator(e, off);
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &other, true, frame);
        Vector2 at{ x, y };
        RSDK.DrawSprite(&other, &at, false);
    }
    bool check_hit(Ent p, Ent e) { return Player_CheckHit(p.p, e.i32(8)) != 0; }
    bool place_on_screen(Ent e, std::int32_t x, std::int32_t y)
    {
        Vector2 at{ x, y }, range{ e.i32(0x20), e.i32(0x24) };
        return RSDK.CheckPosOnScreen(&at, &range);
    }
    bool place_on_screen_now(Ent e)
    {
        Vector2 at{ e.i32(8), e.i32(0xc) };
        return RSDK.CheckPosOnScreen(&at, nullptr);
    }
    bool first_act() { return Zone->act == 0; }
    int frame_width(Ent e, int off, int frames)
    {
        const Animator *a    = animator(e, off);
        const SpriteFrame *f = RSDK.GetFrame(static_cast<uint16>(frames), a->animationID, a->frameID);
        return f ? f->width : 0;
    }
    void signpost_drop(std::int32_t x) { SignPost_Drop(x); }
    int draw_group() { return SceneInfo->currentDrawGroup; }
    void draw_list(int group, Ent e) { RSDK.AddDrawListRef(static_cast<uint8>(group), static_cast<uint16>(slot(e))); }
    int offscreen_timer() { return Player->offscreenTimer; }
    void offscreen_reset() { Player->offscreenTimer = 0; }
    void store_act(std::int32_t x, std::int32_t y);
    void restore_act(std::int32_t x, std::int32_t y, int mode);
    bool act_stored();
    void load_scene() { RSDK.LoadScene(); }

    // Hydrocity Act 2.
    void leave_super(Ent) {}
    bool sfx_playing(int sfx) { return RSDK.IsSfxPlaying(static_cast<uint16>(sfx)) != 0; }
    std::uint64_t layer_address(int i);

    // Hydrocity's second boss and the end of Act 2.
    void release_lock(Ent marker, int side) { BoundsMarker_ReleaseLock(marker.p, side); }
    void line(std::int32_t x, std::int32_t y, std::int32_t to_x, std::int32_t to_y, std::uint32_t colour)
    {
        RSDK.DrawLine(x, y, to_x, to_y, colour, 0, INK_NONE, false);
    }
    void draw_new(int frames, int animation, int frame, std::int32_t x, std::int32_t y)
    {
        Animator own = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &own, true, frame);
        Vector2 at{ x, y };
        RSDK.DrawSprite(&own, &at, false);
    }
    Ref<std::int32_t> stood(int player, int axis) { return { reinterpret_cast<uint8 *>(Platform_Stood(player, axis)) }; }
    void run_gravity(Ent p) { Player_RunGravity(p.p); }
    Ref<std::uint16_t> player_key(int off) { return { reinterpret_cast<uint8 *>(&Player->sidekick) + (off - 0x1178) }; }

    // Marble Garden.
    int layer_called(const char *name) { return RSDK.GetTileLayerID(name); }
    int layer_height(int i);
    int frame_count(Ent e, int off) { return animator(e, off)->frameCount; }
    s3k_raw::Box frames_box(int frames, int animation)
    {
        Animator own = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &own, true, 0);
        const Hitbox *h = RSDK.GetHitbox(&own, 0);
        return h ? s3k_raw::Box{ h->left, h->top, h->right, h->bottom } : s3k_raw::Box{};
    }
    /** As play_at; the channel, which nothing here uses. */
    int play_heard(int sfx, int x, int y)
    {
        play_at(sfx, x, y);
        return 0;
    }
    void music_speed(std::uint64_t faster, std::uint64_t slower) { Music_UseSpeedStates(faster, slower); }
    void update_player(Ent p) { Player_UpdateEntity(p.p); }

    // Marble Garden's Relief and Gakin.
    std::int32_t screen_place(int i, int axis) { return axis == 0 ? ScreenInfo[i].position.x : ScreenInfo[i].position.y; }
    std::uint32_t channel_pos(int channel) { return RSDK.GetChannelPos(static_cast<uint32>(channel)); }
    int play_channel(int sfx) { return RSDK.PlaySfx(static_cast<uint16>(sfx), false, 0xff); }
    void debris_drift(Ent d) { Debris_Drift(d.p); }
    s3k_raw::Box frames_box(int frames, int animation, int id)
    {
        Animator own = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &own, true, 0);
        const Hitbox *h = RSDK.GetHitbox(&own, static_cast<uint8>(id));
        return h ? s3k_raw::Box{ h->left, h->top, h->right, h->bottom } : s3k_raw::Box{};
    }
    int loop_index(Ent e, int off) { return animator(e, off)->loopIndex; }
    void set_frame(Ent e, int off, int frame) { animator(e, off)->frameID = frame; }
    /** A player as he was: the header and the original's fields. */
    uint8 kept[sizeof(EntityPlayer)];
    void keep(Ent p) { std::memcpy(kept, p.p, sizeof(kept)); }
    void put_back(Ent p) { std::memcpy(p.p, kept, sizeof(kept)); }

    // Marble Garden's badniks.
    std::uint64_t hitbox_at(Ent e, int off, int id)
    {
        return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(RSDK.GetHitbox(animator(e, off), static_cast<uint8>(id))));
    }
    s3k_raw::Pivot frame_pivot(int frames, int animation, int frame)
    {
        const SpriteFrame *f = RSDK.GetFrame(static_cast<uint16>(frames), static_cast<uint16>(animation), frame);
        return f ? s3k_raw::Pivot{ f->pivotX, f->pivotY } : s3k_raw::Pivot{};
    }
    s3k_raw::Pivot pivot(Ent e, int off, int frames) { return frame_pivot(frames, animator(e, off)->animationID, animator(e, off)->frameID); }

    // Marble Garden Act 2.
    int layer_group(int i)
    {
        const TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i));
        return layer ? layer->drawGroup[0] : 0x10;
    }
    Ref<std::int32_t> layer_speed(int i, int line)
    {
        return { reinterpret_cast<uint8 *>(&RSDK.GetTileLayer(static_cast<uint16>(i))->scrollInfo[line].scrollSpeed) };
    }
    /** What Knuckles keeps beside his static: his jumps and the bounds (cnz_act2.hpp). */
    Static knux_kept()
    {
        static uint8 kept[0x18];
        return { kept };
    }
    Ref<std::uint16_t> post_of(int player) { return { reinterpret_cast<uint8 *>(&StarPost_PostIDs()[player]) }; }
    Ref<std::int32_t> next_act() { return { reinterpret_cast<uint8 *>(ActClear_NextAct()) }; }
    int star_post() { return StarPost_PostIDs()[0]; }
    void palette_fade(int to, int a, int b, int part, int first, int last)
    {
        RSDK.SetLimitedFade(static_cast<uint8>(to), static_cast<uint8>(a), static_cast<uint8>(b), static_cast<int16>(part), first, last);
    }
    void open_lock(Ent marker, int side) { BoundsMarker_OpenLock(marker.p, side); }
    void apply_marker(Ent marker, Ent player, bool camera) { BoundsMarker_Apply(marker.p, player.p, camera); }
    void restore_marker(Ent marker, bool smooth) { BoundsMarker_Restore(marker.p, smooth); }
    void new_player(Ent p) { Player_MakeAnew(p.p); }
    void fly(Ent p) { Player_StartFlying(p.p); }

    // Carnival Night (CNZ.cpp).
    s3k_raw::Box inner_box(Ent p);
    int tile_angle(int tile, int plane, int mode) { return static_cast<uint8>(RSDK.GetTileAngle(static_cast<uint16>(tile), static_cast<uint8>(plane), static_cast<uint8>(mode))); }
    int tile_flags(int tile, int plane) { return RSDK.GetTileFlags(static_cast<uint16>(tile), static_cast<uint8>(plane)); }
    /** move for a player on something that moves: he has no tile mode of his own. */
    void move_on(Ent p, std::int32_t vx, std::int32_t vy);
    void palette_blend(int bank, int index, std::uint32_t a, std::uint32_t b, int part);
    void water_palette(int bank) { Water_UsePalette(static_cast<uint8>(bank)); }
    void super_colours(bool) {} // Player.cpp looks at the zone's folder
    void history_from(Ent p);
    void carry(Ent tails, Ent) { Player_CarryLeader(tails.p); }
    void run_state(Ent p) { Player_RunState(p.p); }
    void copy_tiles(int to, int x, int y, int from, int from_x, int from_y, int width, int height)
    {
        RSDK.CopyTileLayer(static_cast<uint16>(to), x, y, static_cast<uint16>(from), from_x, from_y, width, height);
    }
    Ref<std::uint8_t> long_wait() { return { ActClear_LongWait() }; }
    Ref<std::int32_t> no_music() { return { reinterpret_cast<uint8 *>(ActClear_NoMusic()) }; }
    Ref<std::int32_t> no_join() { return { reinterpret_cast<uint8 *>(&Player->sidekick.no_join) }; }
    void stop_channel(int channel) { RSDK.StopChannel(static_cast<uint32>(channel)); }
    void set_scene(const char *category, const char *name) { RSDK.SetScene(category, name); }
    Ref<std::int32_t> no_victory() { return { reinterpret_cast<uint8 *>(ActClear_NoVictory()) }; }
    void draw_tiles(Ent e, int tiles, int width, int height, int place)
    {
        Vector2 at{ e.i32(place), e.i32(place + 4) };
        RSDK.DrawTile(reinterpret_cast<uint16 *>(e.p + tiles), width, height, &at, nullptr, false);
    }
    void reset_to(Ent e, Cls c) { RSDK.ResetEntity(e.p, id(c), nullptr); }
    s3k_raw::Box frame_box(int frames, int animation, int frame)
    {
        Animator own = {};
        RSDK.SetSpriteAnimation(static_cast<uint16>(frames), static_cast<uint16>(animation), &own, true, frame);
        const Hitbox *h = RSDK.GetHitbox(&own, 0);
        return h ? s3k_raw::Box{ h->left, h->top, h->right, h->bottom } : s3k_raw::Box{};
    }
    s3k_raw::Shape frame_shape(int frames, int animation, int frame)
    {
        const SpriteFrame *f = RSDK.GetFrame(static_cast<uint16>(frames), static_cast<uint16>(animation), frame);
        return f ? s3k_raw::Shape{ f->width, f->height, f->pivotX, f->pivotY } : s3k_raw::Shape{};
    }

    // Icecap (ICZ.cpp).
    void layer_group_on(int i, int screen, int group)
    {
        if (TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i)))
            layer->drawGroup[screen] = static_cast<uint8>(group);
    }
    void layer_scanline(int i, std::uint64_t callback);
    int screen_middle(int i) { return ScreenInfo[i].center.y; }
    int screen_size(int i, int axis) { return axis == 0 ? ScreenInfo[i].size.x : ScreenInfo[i].size.y; }
    void tiles_static(Cls c, int off, int tile) { RSDK.DrawDynamicAniTiles(animator(Ent{ st(c).p }, off), static_cast<uint16>(tile)); }
    void music_track(int track, const char *path, int loop) { Music_SetTrack(track, path, static_cast<uint32>(loop)); }
    void ground_animation(Ent p) { Player_GroundAnimation(p.p); }
    /** What a zone does as the ScreenWrap moves the players round. */
    void run_input(Ent p, std::uint64_t input) { Player_RunInput(p.p, input); }
    /** The act's time, at the original's offsets: 0x44 centiseconds, 0x45 seconds, 0x46 minutes. */
    struct Clock {
        Ref<std::uint8_t> u8(int off) const { return { off == 0x46 ? &SceneInfo->minutes : off == 0x45 ? &SceneInfo->seconds : &SceneInfo->milliseconds }; }
    };
    Clock clock() { return {}; }
    void run_wrap(std::uint64_t callback);
    /** The StarPost in the slot @p at has been passed by @p p. */
    void pass_post(int at, Ent p);
    void sidekick_back(Ent p)
    {
        Player->offscreenTimer = 240;
        Player_SidekickOffscreen(p.p);
    }
    void camera_update(Ent camera) { Camera_LateUpdateEntity(camera.p); }
    void play_last(int sfx) { RSDK.PlaySfx(static_cast<uint16>(sfx), false, 0xfe); }
    /** No class of this game swings a hammer yet. */
    bool hammer(Ent, s3k_raw::Box) { return false; }
    Ent hammer_owner() { return entity(0); }
    Ent hammer_entity() { return entity(0); }
    void run_water(Ent e) { Water_RunEntity(e.p); }
    void movement(Ent e, s3k_raw::Box outer, s3k_raw::Box inner)
    {
        Hitbox o{ outer.left, outer.top, outer.right, outer.bottom }, i{ inner.left, inner.top, inner.right, inner.bottom };
        RSDK.ProcessObjectMovement(e.p, &o, &i);
    }
    s3k_raw::Box static_hitbox(Cls c, int off, int id) { return hitbox(Ent{ st(c).p }, off, id); }
    int static_frame_side(Cls c, int off, int frames, bool height)
    {
        const Ent shown{ st(c).p };
        return height ? frame_height(shown, off, frames) : frame_width(shown, off, frames);
    }
    // The sprite in a class' static: what its frame stands for, and the frame itself, whose cut and place the class changes.
    int static_frame_id(Cls c, int off) { return RSDK.GetFrameID(animator(Ent{ st(c).p }, off)); }
    s3k_raw::Static static_frame(Cls c, int off, int frames)
    {
        static_assert(offsetof(SpriteFrame, sprY) == 2 && offsetof(SpriteFrame, height) == 6 && offsetof(SpriteFrame, pivotY) == 0xa);
        static SpriteFrame none;
        const Animator *a = animator(Ent{ st(c).p }, off);
        SpriteFrame *f    = RSDK.GetFrame(static_cast<uint16>(frames), a->animationID, a->frameID);
        return { reinterpret_cast<uint8 *>(f ? f : &none) };
    }
    void draw_cut(Cls c, int off, std::int32_t x, std::int32_t y) { draw_static(c, off, x, y); }
    void parallax(int i)
    {
        if (TileLayer *layer = RSDK.GetTileLayer(static_cast<uint16>(i)))
            RSDK.ProcessParallax(layer);
    }
    void update_ani_tiles(Ent e);
    void play_as(int sfx, int importance) { RSDK.PlaySfx(static_cast<uint16>(sfx), false, importance); }
    /** the touch with the hitbox @p id of the player's frame. */
    int touch_part(Ent p, int id, Ent e, s3k_raw::Box b) { return touch_boxes(e, b, p, hitbox(p, 0x138, id)); }
    /** A sprite's own hitbox is changed. */
    void put_hitbox(Ent e, int off, int id, s3k_raw::Box b)
    {
        if (Hitbox *h = RSDK.GetHitbox(animator(e, off), static_cast<uint8>(id)))
            *h = { b.left, b.top, b.right, b.bottom };
    }
    void camera_bound();
    void camera_close();
    int current_slot() { return SceneInfo->entitySlot; }
    void reset_with(Ent e, Cls c, int data) { RSDK.ResetEntity(e.p, id(c), INT_TO_VOID(data)); }
    void draw_new_facing(Ent, int frames, int animation, int frame, std::int32_t x, std::int32_t y) { draw_new(frames, animation, frame, x, y); }
    void camera_ahead();

    void run_zone_state(Ent data);
    void run_trigger(std::uint64_t callback, Ent e);
    void fade_out(int speed, int colour) { Zone_StartFadeOut(speed, colour); }
    void music_fade(float speed) { Music_FadeOut(speed); }

    std::int32_t sin256(std::int32_t a) { return RSDK.Sin256(a); }
    std::int32_t cos256(std::int32_t a) { return RSDK.Cos256(a); }
    std::int32_t sin512(std::int32_t a) { return RSDK.Sin512(a); }
    std::int32_t cos512(std::int32_t a) { return RSDK.Cos512(a); }
    std::int32_t sin1024(std::int32_t a) { return RSDK.Sin1024(a); }
    std::int32_t cos1024(std::int32_t a) { return RSDK.Cos1024(a); }
};

/** The object being updated, drawn or made. */
inline s3k_raw::Ent RawSelf() { return { reinterpret_cast<uint8 *>(SceneInfo->entity) }; }

/** The objects of Angel Island Act 2's end: BossBridge, DrawBridge, GenericTrigger, S3K_AIZBombing, FlameMobile, EggMobile,
 * Capsule, Knuckles, CutsceneSeq. */
void AIZEnd_Register();
/** S3K_AIZSetup's stage load: the callbacks of the GenericTriggers. */
void AIZEnd_SetTriggers();

/** A class whose entity (@p Size) and static have the original's sizes. */
template <std::size_t Size> struct EntityRaw {
    RSDK_ENTITY
    uint8 body[Size - 0x5f];
};
template <std::size_t Size>
void RegisterRaw(s3k_raw::Cls c, const char *name, uint32 staticSize, void (*update)(), void (*staticUpdate)(), void (*draw)(),
                 void (*create)(void *), void (*stageLoad)(), void (*serialize)(), void (*staticLoad)(ObjectRaw *), void (*lateUpdate)() = nullptr)
{
    static_assert(offsetof(EntityRaw<Size>, body) == 0x5f - kHeaderShift, "the entity header must match the original layout");
    RSDK.RegisterObject(reinterpret_cast<void **>(&RawStatics[c]), name, sizeof(EntityRaw<Size>), staticSize, update, lateUpdate, staticUpdate, draw,
                        create, stageLoad, nullptr, nullptr, serialize, reinterpret_cast<void (*)(void *)>(staticLoad));
}
/** A static cleared to the core's start values, but for the class id and activity the engine keeps in it. */
template <class F> void KeepHeader(ObjectRaw *object, F f)
{
    const ObjectRaw header = *object;
    f(s3k_raw::Static{ reinterpret_cast<uint8 *>(object) });
    *object = header;
}

/** Hydrocity (HCZ.cpp): Current, HCZOneWayDoor, HCZIntroTunnel, HCZLargeFan, Gusher, Fan, HangConveyor, its Spikeball, the
 * badniks and S3K_HCZSetup. */
void HCZ_Register();

/** Marble Garden (MGZ.cpp): S3K_MGZSetup, ScreenWrap, SpikeFlail, SpikeColumn, DashWheel, SinkingSand,
 * PlatformControl, PlatformNode, Soundboard, Relief, Gakin, Harisenbo, Togemane, TilePlatform, DrillMobile and YoyoPulley. */
void MGZ_Register();

/** Carnival Night (CNZ.cpp): S3K_CNZSetup, CircleBumper, Balloon, BoostRing, TriangleBump, Cannon, WireCylinder, StripedPole,
 * JumpInflator, Barrel, OneWayDoor, TwistedTubes, TransportTube, TrapDoor, BowlingSpin, LightManage, Lightbulb, GravitonMobile,
 * S3K_CNZ2Outro, ShellStar, Halogen and Sparkle. */
void CNZ_Register();

/** Icecap (ICZ.cpp): S3K_ICZSetup, BGSwitch and S3K_ICZ1Intro. */
void ICZ_Register();

/** Launch Base (LBZ.cpp): S3K_LBZSetup, ExhaustPort, DoorTrigger, ReversingDoor and LBZFlamethrower. */
void LBZ_Register();
/** What a layer of Launch Base 2's background does with its lines. */
void (*LBZ_SpaceLines(std::uint64_t callback))(ScanlineInfo *);

/** The flight to Angel Island and Knuckles there (AIZIntro.cpp): Tornado and Emerald. */
void AIZIntro_Register();

} // namespace s3k
