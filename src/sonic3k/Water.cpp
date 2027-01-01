// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include "EntityLayout.hpp"
#include "player_input.hpp"
#include "player_physics.hpp"
#include "water.hpp"

#include <deque>
#include <set>

namespace s3k {

ObjectWater *Water = nullptr;

namespace {

namespace sw = s3k_water;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kAnimator = 0x110 - offsetof(Animator, frameID);
static_assert(kAnimator + sizeof(Animator) <= kWaterEntitySize, "the animator must end inside the entity");
constexpr std::size_t kPlayerFlyTarget = 0x328; // a player's FlyToPlayer target: a pointer
constexpr std::size_t kPlayerCamera    = 0x130; // a player's camera: a pointer
constexpr std::size_t kPlayerAnimator  = 0x140 - offsetof(Animator, frameID);

// The Zone static's draw groups, as the original Zone's stage load sets them.
constexpr std::uint8_t kGroup25e = 2, kGroup260 = 4, kGroup261 = 12, kGroup262 = 14;

void ReportStandIn(std::uint64_t callback, const char *what)
{
    static std::set<std::uint64_t> reported;
    if (reported.insert(callback).second)
        RSDK.PrintLog(PRINT_NORMAL, "[Sonic 3 & Knuckles] Water %s 0x%llx is not reconstructed yet", what,
                      static_cast<unsigned long long>(callback));
}

sw::WaterContext Context()
{
    sw::WaterContext c;
    c.game_mode      = 0;
    c.stage_kind     = 4;
    c.field_4c34dc   = 0;
    c.zone_timer     = Zone ? Zone->timer : 0;
    c.zone_group_25e = kGroup25e;
    c.zone_group_260 = kGroup260;
    c.zone_group_261 = kGroup261;
    c.zone_group_262 = kGroup262;
    c.player_count = 0;
    while (Player && c.player_count < 4) {
        const Entity *p = static_cast<const Entity *>(RSDK.GetEntity(static_cast<uint16>(c.player_count)));
        if (p->classID != Player->classID)
            break;
        ++c.player_count;
    }
    c.shield_slot  = kPlayerCount;
    c.dust_class   = 0;
    c.zone_layers  = Zone ? Zone->fgLayers : 0;
    c.field_4c3510 = 0;
    c.scene_state  = SceneInfo->state;
    return c;
}

/** A core struct loaded from an entity, written back when the glue is done. */
template <class T> struct Cached {
    uint8 *e;
    T v;
};

/** The engine side of the core: every entity the core touches is loaded once and stored back at the end. */
struct Glue {
    sw::WaterStatic &w;
    uint8 *selfEntity = nullptr;
    std::deque<Cached<sw::WaterEntity>> waters;
    std::deque<Cached<sw::WaterPlayer>> players;
    std::deque<Cached<sw::BreathPlayer>> breaths;
    sw::WaterDust scratchDust;
    std::deque<Cached<sw::WaterShield>> shields;

    explicit Glue(sw::WaterStatic &statics) : w(statics) {}
    ~Glue() { Flush(); }

    template <class T> T &Get(std::deque<Cached<T>> &list, uint8 *e)
    {
        for (Cached<T> &c : list)
            if (c.e == e)
                return c.v;
        list.push_back({ e, T{} });
        load(list.back().v, e);
        return list.back().v;
    }
    template <class T> uint8 *Where(std::deque<Cached<T>> &list, const T &v)
    {
        for (Cached<T> &c : list)
            if (&c.v == &v)
                return c.e;
        return nullptr;
    }
    void Flush()
    {
        for (Cached<sw::WaterEntity> &c : waters) store(c.v, c.e);
        for (Cached<sw::WaterPlayer> &c : players) store(c.v, c.e);
        for (Cached<sw::BreathPlayer> &c : breaths) store(c.v, c.e);
        for (Cached<sw::WaterShield> &c : shields) store(c.v, c.e);
    }
    /** Runs @p f on the entity of @p v itself (an engine call), keeping the cached struct in step. */
    template <class T, class F> auto OnEntity(std::deque<Cached<T>> &list, T &v, F f)
    {
        uint8 *e = Where(list, v);
        store(v, e);
        auto result = f(e);
        load(v, e);
        return result;
    }
    sw::WaterEntity &Self(uint8 *e)
    {
        selfEntity = e;
        return Get(waters, e);
    }
    Animator *animator(uint8 *e) { return reinterpret_cast<Animator *>(e + kAnimator); }

    // --- Players ---
    sw::WaterPlayer &player(std::uint16_t slot) { return Get(players, static_cast<uint8 *>(RSDK.GetEntity(slot))); }
    std::uint64_t handle(sw::WaterPlayer &p) { return reinterpret_cast<std::uintptr_t>(Where(players, p)); }
    std::uint16_t slot_of(sw::WaterPlayer &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(Where(players, p))); }
    bool fly_target(sw::WaterPlayer &p, std::int32_t &x, std::int32_t &y)
    {
        const Entity *target = nullptr;
        std::memcpy(&target, Where(players, p) + kPlayerFlyTarget, sizeof(target));
        if (!target)
            return false;
        x = target->position.x;
        y = target->position.y;
        return true;
    }
    std::int32_t can_act(sw::WaterPlayer &p)
    {
        return OnEntity(players, p, [](uint8 *e) {
            s3k_player_input::InputPlayer input;
            load(input, e);
            s3k_player_input::InputContext context;
            context.player_class = Player->classID;
            return s3k_player_input::can_act(input, context) ? 1 : 0;
        });
    }
    void update_physics(sw::WaterPlayer &p)
    {
        OnEntity(players, p, [](uint8 *e) {
            s3k_player_physics::PhysicsPlayer f;
            load(f, e);
            s3k_player_physics::PhysicsContext context;
            context.game_mode  = 0;
            context.floor_mode = 0;
            s3k_player_physics::update_physics_state(f, context);
            store(f, e);
            return 0;
        });
    }
    std::int16_t hitbox_bottom(sw::WaterPlayer &p) { return Player_HitboxBottom(Where(players, p)); }

    // --- The players the bubbles and countdown numbers look at ---
    static uint8 *Pointer(std::uint64_t handle) { return reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(handle)); }
    sw::BreathPlayer &breath_player(std::uint64_t link) { return Get(breaths, Pointer(link)); }
    std::uint64_t handle(sw::BreathPlayer &p) { return reinterpret_cast<std::uintptr_t>(Where(breaths, p)); }
    std::uint16_t slot_of(sw::BreathPlayer &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(Where(breaths, p))); }
    std::int32_t can_act(sw::BreathPlayer &p)
    {
        return OnEntity(breaths, p, [](uint8 *e) {
            s3k_player_input::InputPlayer input;
            load(input, e);
            s3k_player_input::InputContext context;
            context.player_class = Player->classID;
            return s3k_player_input::can_act(input, context) ? 1 : 0;
        });
    }
    template <class F> void for_each_active_player(F f)
    {
        void *e = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &e)) f(Get(breaths, static_cast<uint8 *>(e)));
    }
    void set_player_animation(sw::BreathPlayer &p, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        OnEntity(breaths, p, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, reinterpret_cast<Animator *>(e + kPlayerAnimator), force, frame);
            return 0;
        });
    }
    void player2_field_2e8(std::int32_t value)
    {
        std::memcpy(static_cast<uint8 *>(RSDK.GetEntity(1)) + 0x2e8, &value, sizeof(value));
    }
    void countdown_target(std::uint64_t link, std::int32_t &x, std::int32_t &y)
    {
        const uint8 *p      = Pointer(link);
        const Entity *target = nullptr;
        std::memcpy(&target, p + kPlayerCamera, sizeof(target));
        if (!target)
            target = reinterpret_cast<const Entity *>(p);
        x = target->position.x;
        y = target->position.y;
    }

    // --- The water entities ---
    template <class F> void for_each_active_water(F f)
    {
        void *e = nullptr;
        while (RSDK.GetActiveEntities(Water->classID, &e)) {
            uint8 *entity = static_cast<uint8 *>(e);
            f(Get(waters, entity), static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(entity)));
        }
    }
    template <class F> void for_each_water(F f)
    {
        void *e = nullptr;
        while (RSDK.GetAllEntities(Water->classID, &e)) f(Get(waters, static_cast<uint8 *>(e)));
    }
    int touch_water(sw::WaterEntity &pool, std::uint64_t, sw::WaterEntity &other) // CheckObjectCollisionTouchBox
    {
        uint8 *poolEntity = Where(waters, pool);
        store(pool, poolEntity);
        return OnEntity(waters, other, [&](uint8 *e) {
            return Object_CheckTouch(poolEntity, reinterpret_cast<Hitbox *>(poolEntity + 0xcc), e,
                                     reinterpret_cast<Hitbox *>(w.hitbox_player))
                       ? 1
                       : 0;
        });
    }
    bool tile_collision(sw::WaterEntity &water, std::uint8_t layers, std::uint8_t mode, std::uint8_t plane, std::int32_t xo, std::int32_t yo)
    {
        return OnEntity(waters, water, [&](uint8 *e) { return RSDK.ObjectTileCollision(e, layers, mode, plane, xo, yo, false) != 0; });
    }
    int on_screen(sw::WaterEntity &water)
    {
        return OnEntity(waters, water, [](uint8 *e) {
            return static_cast<int>(RSDK.CheckOnScreen(e, &reinterpret_cast<Entity *>(e)->updateRange));
        });
    }
    void set_water_animation(sw::WaterEntity &water, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        OnEntity(waters, water, [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, animator(e), force, frame);
            return 0;
        });
    }
    void draw_rect(std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height, std::uint32_t color,
                   std::int32_t alpha, std::int32_t ink, bool screenRelative)
    {
        RSDK.DrawRect(x, y, width, height, color, alpha, ink, screenRelative);
    }
    void draw_sprite(sw::WaterEntity &water, std::int32_t x, std::int32_t y)
    {
        OnEntity(waters, water, [&](uint8 *e) {
            Vector2 position{ x, y };
            RSDK.DrawSprite(animator(e), &position, false);
            return 0;
        });
    }
    // Draw_Water and the palette hooks: SceneInfo's current screen, the waves' frame width, the wake.
    sw::WaterScreen screen()
    {
        const RSDKScreenInfo &info = ScreenInfo[SceneInfo->currentScreenID];
        sw::WaterScreen v;
        v.x      = info.position.x;
        v.y      = info.position.y;
        v.width  = info.size.x;
        v.height = info.size.y;
        return v;
    }
    std::int32_t frame_width(sw::WaterEntity &water)
    {
        const SpriteFrame *frame = RSDK.GetFrame(Water->body.ani_frames, water.animation, water.frame_id);
        return frame ? frame->width : 1; // no frame (no sprites loaded): one px, never a division by 0
    }
    void draw_wake(sw::WaterEntity &water, std::int32_t x, std::int32_t y)
    {
        OnEntity(waters, water, [&](uint8 *) {
            Vector2 position{ x, y };
            RSDK.DrawSprite(&Water->wakeAnimator, &position, false);
            return 0;
        });
    }
    void set_active_palette(std::uint8_t bank, std::int32_t start, std::int32_t end) { RSDK.SetActivePalette(bank, start, end); }
    void set_water_draw_pos(std::int32_t line) { ScreenInfo[SceneInfo->currentScreenID].waterDrawPos = line; }

    int touch_pool(sw::WaterEntity &pool, std::uint64_t, sw::WaterPlayer &p) // CheckObjectCollisionTouchBox
    {
        uint8 *poolEntity = Where(waters, pool);
        store(pool, poolEntity);
        return OnEntity(players, p, [&](uint8 *e) {
            return Object_CheckTouch(poolEntity, reinterpret_cast<Hitbox *>(poolEntity + 0xcc), e,
                                     reinterpret_cast<Hitbox *>(w.hitbox_player))
                       ? 1
                       : 0;
        });
    }
    std::uint16_t slot_of_entity(std::uint64_t handle)
    {
        return static_cast<std::uint16_t>(RSDK.GetEntitySlot(reinterpret_cast<void *>(static_cast<std::uintptr_t>(handle))));
    }
    sw::PoolRef water_at(std::uint16_t slot)
    {
        uint8 *e = static_cast<uint8 *>(RSDK.GetEntity(slot));
        sw::PoolRef r;
        r.handle = reinterpret_cast<std::uintptr_t>(e);
        for (Cached<sw::WaterPlayer> &c : players) // a player the core changed is written back at the end
            if (c.e == e) {
                r.y = c.v.y;
                std::memcpy(&r.size_y, e + 0xa8, 4);
                return r;
            }
        const sw::WaterEntity &water = Get(waters, e);
        r.y      = water.y;
        r.size_y = water.size_y;
        return r;
    }
    std::int32_t pool_surface(std::uint64_t link)
    {
        const sw::WaterEntity &pool = Get(waters, reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(link)));
        return pool.y - (pool.size_y >> 1);
    }
    sw::WaterEntity &create_water(int data, std::int32_t x, std::int32_t y)
    {
        Entity *e = RSDK.CreateEntity(Water->classID, reinterpret_cast<void *>(static_cast<std::intptr_t>(data)), x, y);
        return Get(waters, reinterpret_cast<uint8 *>(e));
    }
    sw::WaterDust &create_dust(std::uint16_t, std::int32_t, std::int32_t) { return scratchDust = {}, scratchDust; }
    sw::WaterShield &entity_shield(std::uint16_t slot) { return Get(shields, static_cast<uint8 *>(RSDK.GetEntity(slot))); }
    void reset(sw::WaterShield &shield)
    {
        OnEntity(shields, shield, [](uint8 *e) {
            RSDK.ResetEntity(e, TYPE_BLANK, nullptr);
            return 0;
        });
    }
    void reset(sw::WaterEntity &water)
    {
        OnEntity(waters, water, [](uint8 *e) {
            RSDK.ResetEntity(e, 0, nullptr);
            return 0;
        });
    }
    /** Kind 0: the Player class's entities (GetAllEntities), kind 1: DebugMode's (none here); slot and position. */
    template <class F> void for_each_entity(int kind, F f)
    {
        if (kind != 0 || !Player)
            return;
        void *e = nullptr;
        while (RSDK.GetAllEntities(Player->classID, &e)) {
            const Entity *entity = static_cast<const Entity *>(e);
            f(static_cast<std::uint16_t>(RSDK.GetEntitySlot(e)), entity->position.x, entity->position.y);
        }
    }

    // --- Animation ---
    void process_animation(sw::WaterEntity &water)
    {
        OnEntity(waters, water, [&](uint8 *e) {
            RSDK.ProcessAnimation(animator(e));
            return 0;
        });
    }
    std::int32_t frame_id(sw::WaterEntity &water) { return animator(Where(waters, water))->frameID; }
    std::int16_t sprite_frame_id(sw::WaterEntity &water) { return RSDK.GetFrameID(animator(Where(waters, water))); }
    std::uint16_t frame_count(sw::WaterEntity &water) { return animator(Where(waters, water))->frameCount; }
    void set_animation(int which, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        if (which == sw::kWakeAnimator) {
            RSDK.SetSpriteAnimation(frames, anim, &Water->wakeAnimator, force, frame);
            return;
        }
        // The entity's own: the one updated or created. Its struct holds the animator's fields: keep it in step.
        OnEntity(waters, Get(waters, selfEntity), [&](uint8 *e) {
            RSDK.SetSpriteAnimation(frames, anim, animator(e), force, frame);
            return 0;
        });
    }

    // --- Sound, palette, maths ---
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, 0, 0xff); }
    std::int32_t play_sfx_loop(std::uint16_t sfx, std::int32_t loop) { return RSDK.PlaySfx(sfx, loop, 0xff); }
    void stop_sfx(std::uint16_t sfx) { RSDK.StopSfx(sfx); }
    void set_channel(std::uint8_t channel, float volume, float pan, float speed)
    {
        RSDK.SetChannelAttributes(channel, volume, pan, speed);
    }
    void process_wake() { RSDK.ProcessAnimation(&Water->wakeAnimator); }
    void drown_jingle(int track) { Music_PlayJingle(track); }
    void music(int track, int transition) { Music_JingleFadeOut(track, transition); }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.Rand(lo, hi); }
    std::int32_t sin(std::int32_t angle) { return RSDK.Sin512(angle); }
    std::int32_t sin256(std::int32_t angle) { return RSDK.Sin256(angle); }
    std::uint32_t palette(std::uint8_t bank, std::uint8_t i) { return RSDK.GetPaletteEntry(bank, i); }
    void set_palette(std::uint8_t bank, std::uint8_t i, std::uint32_t colour) { RSDK.SetPaletteEntry(bank, i, colour); }

    // --- Loading ---
    bool check_folder(const char *folder) { return RSDK.CheckSceneFolder(folder); }
    std::uint16_t load_sprite(const char *path) { return RSDK.LoadSpriteAnimation(path, SCOPE_STAGE); }
    std::uint16_t get_sfx(const char *path) { return RSDK.GetSfx(path); }
};

void Water_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    std::uint64_t callback = 0;
    std::memcpy(&callback, e + 0x60, sizeof(callback));
    if (HCZ_RunWater(e, callback)) // the BigShaker's bubbles and splashes, and those on the way into Act 2
        return;
    Glue glue(Water->body);
    sw::WaterEntity &self = glue.Self(e);
    if (self.state.timer != 0)
        --self.state.timer;
    const sw::WaterContext c = Context();
    switch (self.state.callback) {
        case 0: break;
        case sw::kStateWater: sw::state_water(self, Water->body, c, glue); break;
        case sw::kStateSplash: sw::state_splash(self, Water->body, glue); break;
        case sw::kStateBubble: sw::state_bubble(self, Water->body, c, glue); break;
        case sw::kStateBubbleHeld: break; // only its debug name
        case sw::kStateBubbleBreathed: sw::state_bubble_breathed(self, glue); break;
        case sw::kStateCountdown: sw::state_countdown(self, Water->body, glue); break;
        case sw::kStateCountdownEnd: sw::state_countdown_end(self, glue); break;
        case sw::kStateBubbler: sw::state_bubbler(self, Water->body, c, glue); break;
        case sw::kStatePool: sw::state_pool(self, glue); break;
        case sw::kStateHeightTrigger: sw::state_height_trigger(self, Water->body, glue); break;
        case sw::kStateType5: break; // only its debug name
        default: ReportStandIn(self.state.callback, "state"); break;
    }
}

void Water_LateUpdate(void) {}
void Water_StaticUpdate(void)
{
    Glue glue(Water->body);
    sw::static_update(Water->body, Context(), glue);
}

void Water_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    std::uint64_t draw = 0;
    std::memcpy(&draw, e + 0x70, sizeof(draw));
    switch (draw) {
        case 0: break;
        case sw::kDrawSprite: { // the animator at the entity's position
            Entity *entity = reinterpret_cast<Entity *>(e);
            RSDK.DrawSprite(reinterpret_cast<Animator *>(e + kAnimator), &entity->position, false);
            break;
        }
        case sw::kDrawCountdown: {
            Glue glue(Water->body);
            sw::draw_countdown(glue.Self(e), Context(), glue);
            break;
        }
        case sw::kDrawPool: {
            Glue glue(Water->body);
            sw::draw_pool(glue.Self(e), glue);
            break;
        }
        case sw::kDrawWater: {
            Glue glue(Water->body);
            sw::draw_water(glue.Self(e), Water->body, glue);
            break;
        }
        default: ReportStandIn(draw, "draw"); break;
    }
}

// The underwater palette's draw-group hooks, which the stage
// setups register (Water_UsePalette).
void Water_DrawHook_Underwater(void)
{
    if (!Water)
        return;
    Glue glue(Water->body);
    sw::draw_hook_underwater(Water->body, glue);
}

void Water_DrawHook_Restore(void)
{
    if (!Water)
        return;
    Glue glue(Water->body);
    sw::draw_hook_restore(glue);
}

void Water_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    Glue glue(Water->body);
    sw::WaterEntity &self = glue.Self(e);
    sw::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), SceneInfo->inEditor ? 1 : 0, Water->body,
               Context(), glue);
}

/** Before any class's StageLoad: the stage's setup, which may come first, chooses the palette. */
void Water_StaticLoad(void *water) { sw::static_load(static_cast<ObjectWater *>(water)->body); }

void Water_StageLoad(void)
{
    Water->body.class_id = Water->classID;
    Water->wakeAnimator  = {};
    Glue glue(Water->body);
    sw::stage_load(Water->body, Context(), glue);
    Water->active = Water->body.active;
}

void Water_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Water->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x80);
    RSDK.SetEditableVar(VAR_UINT8, "numDuds", id, 0x98);
    RSDK.SetEditableVar(VAR_VECTOR2, "size", id, 0xa4);
    RSDK.SetEditableVar(VAR_VECTOR2, "height", id, 0xac);
    RSDK.SetEditableVar(VAR_INT32, "speed", id, 0xb4);
    RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, 0xb8);
    RSDK.SetEditableVar(VAR_UINT8, "r", id, 0xbc);
    RSDK.SetEditableVar(VAR_UINT8, "g", id, 0xbd);
    RSDK.SetEditableVar(VAR_UINT8, "b", id, 0xbe);
    RSDK.SetEditableVar(VAR_UINT8, "priority", id, 0xc4);
    RSDK.SetEditableVar(VAR_BOOL, "destroyOnTrigger", id, 0xc8);
    RSDK.SetEditableVar(VAR_BOOL, "surfaceWaves", id, 0x100);
}

} // namespace

void Water_RunHeightTrigger(uint8 *water)
{
    Glue glue(Water->body);
    sw::state_height_trigger(glue.Self(water), Water->body, glue);
}

void Water_RunEntity(uint8 *water)
{
    Entity *self      = SceneInfo->entity;
    SceneInfo->entity = reinterpret_cast<Entity *>(water);
    Water_Update();
    SceneInfo->entity = self;
}

void Water_UsePalette(uint8 bank)
{
    if (!Water || !Zone)
        return;
    Water->body.palette_bank = bank;
    RSDK.SetDrawGroupProperties(0, false, Water_DrawHook_Underwater);
    RSDK.SetDrawGroupProperties(Zone->drawGroups[6], false, Water_DrawHook_Restore);
}

std::int32_t *Water_Level() { return Water ? &Water->body.level : nullptr; }
std::int32_t Water_TargetLevel() { return Water ? Water->body.target_level : 0; }
void Water_MoveTo(std::int32_t target, std::int32_t speed)
{
    if (!Water)
        return;
    Water->body.target_level = target;
    Water->body.level_speed  = speed;
}

void Water_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Water), "Water", sizeof(EntityWater), sizeof(ObjectWater), Water_Update,
                        Water_LateUpdate, Water_StaticUpdate, Water_Draw, Water_Create, Water_StageLoad, nullptr, nullptr,
                        Water_Serialize, Water_StaticLoad);
}

} // namespace s3k
