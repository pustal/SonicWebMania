// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <deque>
#include <utility>

#include "EntityLayout.hpp"
#include "item_box.hpp"
#include "player_physics.hpp"

namespace s3k {

ObjectItemBox *ItemBox = nullptr;

namespace {

namespace ib = s3k_item_box;
using s3k_layout::load;
using s3k_layout::store;

constexpr std::size_t kAnimators[4] = { 0xa8 + 8 - offsetof(Animator, frameID), 0xc8 + 8 - offsetof(Animator, frameID),
                                        0xe8 + 8 - offsetof(Animator, frameID), 0x108 + 8 - offsetof(Animator, frameID) };

Animator *AnimatorOf(uint8 *e, int which) { return reinterpret_cast<Animator *>(e + kAnimators[which]); }

ib::Hitbox Core(const Hitbox &h) { return { h.left, h.top, h.right, h.bottom }; }
Hitbox Host(const ib::Hitbox &h) { return { h.left, h.top, h.right, h.bottom }; }

ib::ItemBoxContext Context()
{
    ib::ItemBoxContext c;
    c.in_editor          = SceneInfo->inEditor == 1;
    c.current_draw_group = static_cast<std::uint8_t>(SceneInfo->currentDrawGroup);
    c.entity_slot        = static_cast<std::uint16_t>(SceneInfo->entitySlot);
    c.minutes            = SceneInfo->minutes;
    c.seconds            = SceneInfo->seconds;
    c.screen_x           = ScreenInfo->position.x;
    c.screen_y           = ScreenInfo->position.y;
    c.screen_center_y    = ScreenInfo->center.y;
    c.screen_w           = ScreenInfo->size.x;
    c.screen_h           = ScreenInfo->size.y;
    if (Zone) {
        c.draw_group_low     = Zone->drawGroups[2];
        c.draw_group_high    = Zone->drawGroups[3];
        c.draw_group_players = Zone->drawGroups[5];
        c.collision_layers   = Zone->fgLayers;
        c.zone_timer         = static_cast<std::uint8_t>(Zone->timer);
    }
    c.music_slot.callback = Music_SpeedState(true);
    c.game_mode  = 0; // scene +0: normal (as the Player's glue)
    c.ring_style = 4;
    c.floor_mode = 0;
    c.box_hitbox     = Core(ItemBox->hitboxItemBox);
    c.hidden_hitbox  = Core(ItemBox->hitboxHidden);
    c.broken_counter = ItemBox->brokenFrame;
    c.frames         = ItemBox->aniFrames;
    c.sfx_destroy    = ItemBox->sfxDestroy;
    c.sfx_teleport   = ItemBox->sfxTeleport;
    c.sfx_hyper_ring = ItemBox->sfxHyperRing;
    c.sfx_power_down = ItemBox->sfxPowerDown;
    c.sfx_recovery   = ItemBox->sfxRecovery;
    if (Shield) {
        c.sfx_blue      = Shield->sfxBlueShield;
        c.sfx_bubble    = Shield->sfxBubbleShield;
        c.sfx_fire      = Shield->sfxFireShield;
        c.sfx_lightning = Shield->sfxLightningShield;
    }
    c.sfx_swap_fail  = ItemBox->sfxPowerDown;
    if (Player)
        c.player_class = Player->classID;
    if (Explosion)
        c.explosion_class = Explosion->classID;
    if (InvincibleStars)
        c.stars_class = InvincibleStars->classID;
    c.player_count = kPlayerCount;
    return c;
}

void Keep(const ib::ItemBoxContext &c)
{
    ItemBox->hitboxItemBox = Host(c.box_hitbox);
    ItemBox->hitboxHidden  = Host(c.hidden_hitbox);
    ItemBox->brokenFrame   = c.broken_counter;
}

/** The engine side of the core: the box (stored before and loaded after each engine call on it), the players
 * (loaded once, stored around the Player's checks and at the end) and the entities it creates. */
struct Glue {
    uint8 *self;
    ib::ItemBoxEntity *box;
    std::deque<std::pair<uint8 *, ib::ItemPlayer>> players;
    std::deque<ib::CreatedEntity> created;
    std::deque<uint8 *> created_at;

    ~Glue()
    {
        for (auto &k : players)
            store(k.second, k.first);
        for (std::size_t i = 0; i < created.size(); ++i) {
            if (uint8 *e = created_at[i]) {
                Entity *n     = reinterpret_cast<Entity *>(e);
                n->drawGroup  = created[i].draw_group;
                n->visible    = created[i].visible;
                n->active     = created[i].active;
                n->position.y = created[i].y;
            }
        }
    }
    ib::ItemPlayer &player(uint8 *e)
    {
        for (auto &k : players)
            if (k.first == e)
                return k.second;
        players.emplace_back(e, ib::ItemPlayer());
        load(players.back().second, e);
        return players.back().second;
    }
    uint8 *entity_of(const ib::ItemPlayer &p)
    {
        for (auto &k : players)
            if (&k.second == &p)
                return k.first;
        return nullptr;
    }
    template <class F> auto on_player(ib::ItemPlayer &p, F f)
    {
        uint8 *e = entity_of(p);
        store(*box, self);
        store(p, e);
        auto r = f(e);
        load(p, e);
        load(*box, self);
        return r;
    }
    template <class F> auto on_box(F f)
    {
        store(*box, self);
        auto r = f();
        load(*box, self);
        return r;
    }

    // --- The box's own animators and drawing ---
    void set_animation(ib::ItemBoxEntity &, int which, std::uint16_t frames, std::uint16_t anim, bool force, std::int32_t frame)
    {
        on_box([&] {
            RSDK.SetSpriteAnimation(frames == 0xffff ? -1 : frames, anim, AnimatorOf(self, which), force, frame);
            return 0;
        });
    }
    void process_animation(ib::ItemBoxEntity &, int which)
    {
        on_box([&] {
            RSDK.ProcessAnimation(AnimatorOf(self, which));
            return 0;
        });
    }
    void draw(ib::ItemBoxEntity &e, int which, bool at_contents)
    {
        store(e, self);
        Vector2 pos = { e.contents_x, e.contents_y };
        RSDK.DrawSprite(AnimatorOf(self, which), at_contents ? &pos : nullptr, false);
    }
    void add_draw_list_ref(std::uint8_t group, std::uint16_t slot) { RSDK.AddDrawListRef(group, slot); }
    std::int32_t rand(std::int32_t lo, std::int32_t hi) { return RSDK.Rand(lo, hi); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void rotate_palette(int bank, int start, int end, bool right) { RSDK.RotatePalette(bank, start, end, right); }
    void reset_self(ib::ItemBoxEntity &) { RSDK.ResetEntity(self, TYPE_BLANK, nullptr); }
    int tile_collision(ib::ItemBoxEntity &, std::uint8_t layers, std::uint8_t mode, std::uint8_t plane, std::int32_t xo,
                       std::int32_t yo)
    {
        return on_box([&] { return RSDK.ObjectTileCollision(self, layers, mode, plane, xo, yo, true) ? 1 : 0; });
    }

    // --- The players ---
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            if (!f(player(static_cast<uint8 *>(entityPtr)))) {
                RSDK.BreakForeachLoop();
                break;
            }
        }
    }
    ib::ItemPlayer &get_entity(std::uint16_t slot) { return player(reinterpret_cast<uint8 *>(RSDK.GetEntity(slot))); }
    std::uint16_t entity_slot(const ib::ItemPlayer &p) { return static_cast<std::uint16_t>(RSDK.GetEntitySlot(entity_of(p))); }
    std::uint64_t address(const ib::ItemPlayer &p) { return reinterpret_cast<std::uintptr_t>(entity_of(p)); }
    ib::ItemPlayer &player_at(std::uint64_t a) { return player(reinterpret_cast<uint8 *>(static_cast<std::uintptr_t>(a))); }
    int check_box(ib::ItemPlayer &p, ib::ItemBoxEntity &, const ib::Hitbox &h)
    {
        Hitbox b = Host(h);
        return on_player(p, [&](uint8 *e) { return static_cast<int>(Player_CheckCollisionBox(e, self, &b)); });
    }
    int badnik_touch(ib::ItemPlayer &p, ib::ItemBoxEntity &, const ib::Hitbox &h)
    {
        Hitbox b = Host(h);
        return on_player(p, [&](uint8 *e) { return Player_CheckBadnikTouch(e, self, &b) ? 1 : 0; });
    }
    bool hammer_hits(ib::ItemBoxEntity &, const ib::Hitbox &) { return false; } // no Amy
    bool touch_circle(ib::ItemPlayer &p, std::int32_t r1, ib::ItemBoxEntity &, std::int32_t r2)
    {
        return on_player(p, [&](uint8 *e) { return RSDK.CheckObjectCollisionTouchCircle(e, r1, self, r2) != 0; });
    }
    ib::Hitbox player_hitbox(ib::ItemPlayer &p)
    {
        Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(entity_of(p) + kPlayerAnimator), 0);
        return h ? Core(*h) : ib::Hitbox();
    }

    // --- The contents ---
    void give_rings(ib::ItemPlayer &p, std::int32_t amount, bool sound)
    {
        on_player(p, [&](uint8 *e) {
            Ring_GiveRings(e, amount, sound);
            return 0;
        });
    }
    void give_life(ib::ItemPlayer &p)
    {
        on_player(p, [&](uint8 *e) {
            Ring_GiveLife(e);
            return 0;
        });
    }
    void check_hit(ib::ItemPlayer &p, ib::ItemBoxEntity &b)
    {
        on_player(p, [&](uint8 *e) { return Player_CheckHit(e, b.x); });
    }
    void update_physics(ib::ItemPlayer &p)
    {
        on_player(p, [](uint8 *e) {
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
    void apply_shield(ib::ItemPlayer &p)
    {
        on_player(p, [](uint8 *e) {
            Shield_Restore(e);
            return 0;
        });
    }
    void transform(ib::ItemPlayer &) {}
    void jingle(std::int32_t track) { Music_PlayJingle(track); }
    void music(std::int32_t track, std::int32_t transition) { Music_JingleFadeOut(track, transition); }
    void run_music_state(std::uint64_t callback) { Music_RunSpeedState(callback); }
    void achievement(std::int32_t, std::int32_t, std::int32_t, std::int32_t) {}
    // The invincibility's stars take the shield's slot (the InvincibleStars class, the player as data). Stand-in:
    // no ImageTrail class (its class id is 0): the speed shoes' trail slot is emptied.
    void reset_entity(std::uint16_t slot, std::uint16_t cls, std::uint64_t data)
    {
        // The players are written back first: the stars' Create reads the player.
        for (auto &k : players)
            store(k.second, k.first);
        RSDK.ResetEntitySlot(slot, cls, cls ? reinterpret_cast<void *>(static_cast<std::uintptr_t>(data)) : nullptr);
    }
    ib::CreatedEntity &create_entity(std::uint16_t cls, std::int64_t data, std::int32_t x, std::int32_t y)
    {
        // The blank entity the break makes and the explosions; no Dust class.
        uint8 *e = nullptr;
        if ((cls == TYPE_BLANK && data == 0) || (Explosion && cls == Explosion->classID && cls != TYPE_BLANK))
            e = reinterpret_cast<uint8 *>(RSDK.CreateEntity(cls, reinterpret_cast<void *>(static_cast<std::intptr_t>(data)), x, y));
        created.emplace_back();
        created_at.push_back(e);
        ib::CreatedEntity &c = created.back();
        c.y = y;
        if (e) {
            const Entity *n = reinterpret_cast<const Entity *>(e);
            c.active = n->active, c.draw_group = n->drawGroup, c.visible = n->visible;
        }
        c.address = reinterpret_cast<std::uintptr_t>(e);
        return c;
    }
};

void ItemBox_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ib::ItemBoxEntity self;
    load(self, e);
    ib::ItemBoxContext c = Context();
    {
        Glue glue{ e, &self, {}, {}, {} };
        ib::update(self, c, glue);
        store(self, e);
    }
    Keep(c);
}

void ItemBox_LateUpdate(void) {}

void ItemBox_StaticUpdate(void)
{
    Glue glue{ nullptr, nullptr, {}, {}, {} };
    ib::static_update(Context(), glue);
}

void ItemBox_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ib::ItemBoxEntity self;
    load(self, e);
    Glue glue{ e, &self, {}, {}, {} };
    ib::draw(self, Context(), glue);
    store(self, e);
}

void ItemBox_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    ib::ItemBoxEntity self;
    load(self, e);
    Glue glue{ e, &self, {}, {}, {} };
    if (ib::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), Context(), glue))
        store(self, e);
}

/** StageLoad's engine side: the sprites, every placed box and the sounds. */
struct LoadGlue {
    std::uint16_t load_frames(const char *path) { return static_cast<std::uint16_t>(RSDK.LoadSpriteAnimation(path, SCOPE_STAGE)); }
    template <class F> void for_all_boxes(F f)
    {
        void *entityPtr = nullptr;
        while (RSDK.GetAllEntities(ItemBox->classID, &entityPtr)) {
            uint8 *e = static_cast<uint8 *>(entityPtr);
            ib::ItemBoxEntity b;
            load(b, e);
            f(b);
            if (static_cast<EntityItemBox *>(entityPtr)->classID == ItemBox->classID)
                store(b, e);
        }
    }
    void reset_box(ib::ItemBoxEntity &) {}
    std::uint16_t get_sfx(const char *name) { return static_cast<std::uint16_t>(RSDK.GetSfx(name)); }
};

void ItemBox_StageLoad(void)
{
    ib::ItemBoxContext c = Context();
    LoadGlue glue;
    ib::stage_load(c, glue);
    ItemBox->aniFrames    = c.frames;
    ItemBox->sfxDestroy   = c.sfx_destroy;
    ItemBox->sfxTeleport  = c.sfx_teleport;
    ItemBox->sfxHyperRing = c.sfx_hyper_ring;
    ItemBox->sfxPowerDown = c.sfx_power_down;
    ItemBox->sfxRecovery  = c.sfx_recovery;
    Keep(c);
}

void ItemBox_Serialize(void)
{
    const uint8 id = static_cast<uint8>(ItemBox->classID);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x70);
    RSDK.SetEditableVar(VAR_BOOL, "isFalling", id, 0x94);
    RSDK.SetEditableVar(VAR_BOOL, "hidden", id, 0x9c);
    RSDK.SetEditableVar(VAR_UINT8, "direction", id, offsetof(EntityItemBox, direction));
    RSDK.SetEditableVar(VAR_INT32, "planeFilter", id, 0xa0);
}

} // namespace

void ItemBox_Setup(uint8 *itemBox, int32 type)
{
    Entity *entity   = static_cast<Entity *>(SceneInfo->entity);
    SceneInfo->entity = reinterpret_cast<Entity *>(itemBox);
    ItemBox_Create(reinterpret_cast<void *>(static_cast<std::intptr_t>(type)));
    SceneInfo->entity = entity;
}

void ItemBox_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&ItemBox), "ItemBox", sizeof(EntityItemBox), sizeof(ObjectItemBox),
                        ItemBox_Update, ItemBox_LateUpdate, ItemBox_StaticUpdate, ItemBox_Draw, ItemBox_Create,
                        ItemBox_StageLoad, nullptr, nullptr, ItemBox_Serialize, nullptr);
}

} // namespace s3k
