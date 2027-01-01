// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "breakable_wall.hpp"
#include "collapsing_platform.hpp"

namespace s3k {

ObjectCollapsingPlatform *CollapsingPlatform = nullptr;
ObjectBreakableWall *BreakableWall           = nullptr;

namespace {

namespace cp = s3k_collapsing_platform;
namespace bw = s3k_breakable_wall;

void Load(cp::CollapsingEntity &e, const uint8 *raw)
{
    s3k_layout::load(e, raw);
    std::memcpy(e.tiles, raw + 0x9c, sizeof(e.tiles));
    std::memcpy(&e.hitbox, raw + 0x29c, sizeof(e.hitbox));
    std::memcpy(&e.fall_factor, raw + 0x2d0, sizeof(e.fall_factor));
}

void Store(const cp::CollapsingEntity &e, uint8 *raw)
{
    s3k_layout::store(e, raw);
    std::memcpy(raw + 0x9c, e.tiles, sizeof(e.tiles));
    std::memcpy(raw + 0x29c, &e.hitbox, sizeof(e.hitbox));
    std::memcpy(raw + 0x2d0, &e.fall_factor, sizeof(e.fall_factor));
}

cp::CollapsingStatic CStatic()
{
    cp::CollapsingStatic s;
    s.class_id = CollapsingPlatform->classID;
    s.frames   = CollapsingPlatform->aniFrames;
    s.sfx      = CollapsingPlatform->sfxBreak;
    return s;
}

cp::PieceStatic PStatic()
{
    cp::PieceStatic s;
    s.class_id  = BreakableWall->classID;
    s.far_plane = BreakableWall->farPlane;
    return s;
}

cp::CollapsingContext Context()
{
    cp::CollapsingContext c;
    if (Zone) {
        c.zone_25e = Zone->drawGroups[2];
        c.zone_25f = Zone->drawGroups[3];
    }
    c.zone_242     = RSDK.GetTileLayerID("FG Low");
    c.zone_244     = RSDK.GetTileLayerID("FG High");
    c.scene_4c3404 = 4; // S3K: the break's sound is Stage/LedgeBreak3.wav
    c.in_editor    = SceneInfo->inEditor;
    c.has_debug    = Player != nullptr;
    c.debug_flag   = Player ? Player->debugFlag : 0;
    c.has_wrap     = ScreenWrap_Get(c.wrap_74, c.wrap_78);
    return c;
}

struct PlayerRef {
    uint8 *raw;
    cp::CollapsingPlayer f;
};

/** The engine side of the core, for a platform (self) and the pieces it makes or a piece (self). */
struct Glue {
    uint8 *self                    = nullptr;
    cp::CollapsingEntity *platform = nullptr;
    uint8 *pieceRaw[cp::kMaxTiles] = {};
    cp::PieceEntity pieces[16];
    int npiece = 0;

    void storeSelf()
    {
        if (platform)
            Store(*platform, self);
    }

    std::uint16_t get_tile(std::uint16_t layer, std::int32_t x, std::int32_t y) { return RSDK.GetTile(layer, x, y); }
    void set_tile(std::uint16_t layer, std::int32_t x, std::int32_t y, std::uint16_t t) { RSDK.SetTile(layer, x, y, t); }
    std::uint8_t layer_draw_group(std::uint16_t id)
    {
        TileLayer *l = RSDK.GetTileLayer(id);
        return l ? l->drawGroup[0] : 0;
    }
    bool in_folder(const char *name) { return RSDK.CheckSceneFolder(name); }
    template <class F> void for_each_switch(int, F) {} // no Button or TurretSwitch yet
    void link_switch(cp::CollapsingEntity &, cp::SwitchRef &) {}
    int switch_count(cp::CollapsingEntity &) { return 0; }
    int switch_value(cp::CollapsingEntity &, int) { return 0; }
    bool check_on_screen(cp::CollapsingEntity &)
    {
        storeSelf();
        return RSDK.CheckOnScreen(self, &reinterpret_cast<Entity *>(self)->updateRange);
    }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            PlayerRef p{ reinterpret_cast<uint8 *>(entityPtr), {} };
            s3k_layout::load(p.f, p.raw);
            if (!f(p))
                return; // the core has broken the loop
        }
    }
    cp::CollapsingPlayer &fields(PlayerRef &p) { return p.f; }
    int check_platform(PlayerRef &p, cp::CollapsingEntity &, const cp::Hitbox *h)
    {
        Hitbox box = { h->left, h->top, h->right, h->bottom };
        storeSelf();
        return Player_CheckCollisionTouch(p.raw, self, &box) ? 1 : 0;
    }
    void break_loop() { RSDK.BreakForeachLoop(); }
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void destroy(cp::CollapsingEntity &e)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        Load(e, self); // the blank entity
    }
    cp::PieceEntity &create_piece(cp::CollapsingEntity &, std::int32_t x, std::int32_t y)
    {
        storeSelf();
        const int i = npiece < 16 ? npiece++ : 15;
        pieceRaw[i] = reinterpret_cast<uint8 *>(RSDK.CreateEntity(BreakableWall->classID, reinterpret_cast<void *>(2), x, y));
        s3k_layout::load(pieces[i], pieceRaw[i]);
        return pieces[i];
    }
    void piece_done(cp::PieceEntity &p)
    {
        const int i = static_cast<int>(&p - pieces);
        s3k_layout::store(p, pieceRaw[i]);
        if (i == npiece - 1)
            --npiece;
    }
    void piece_gone(cp::PieceEntity &p);
    void draw_line(int x1, int y1, int x2, int y2, int color, int alpha, int ink, bool screen)
    {
        RSDK.DrawLine(x1, y1, x2, y2, static_cast<uint32>(color), alpha, ink, screen);
    }
    void draw_tic(const cp::CollapsingStatic &, cp::CollapsingEntity &, std::int32_t x, std::int32_t y)
    {
        storeSelf();
        Vector2 pos{ x, y };
        RSDK.DrawSprite(&CollapsingPlatform->animator, &pos, false);
    }
    std::uint16_t load_frames(const char *name) { return RSDK.LoadSpriteAnimation(name, SCOPE_STAGE); }
    void set_tic_animation(std::uint16_t frames) { RSDK.SetSpriteAnimation(frames, 0, &CollapsingPlatform->animator, true, 0); }
    std::uint16_t get_sfx(const char *name) { return RSDK.GetSfx(name); }
    void run_state(cp::CollapsingEntity &e, std::uint64_t cb);

    // A piece as self.
    cp::PieceEntity *piece = nullptr;
    const cp::PieceStatic *ps = nullptr;
    const cp::CollapsingContext *c = nullptr;
    void storePiece()
    {
        if (piece)
            s3k_layout::store(*piece, self);
    }
    int rand(int lo, int hi) { return RSDK.Rand(lo, hi); }
    bool piece_on_screen(cp::PieceEntity &)
    {
        storePiece();
        return RSDK.CheckOnScreen(self, &reinterpret_cast<Entity *>(self)->updateRange);
    }
    void piece_destroy(cp::PieceEntity &p)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        s3k_layout::load(p, self);
    }
    void draw_tile(cp::PieceEntity &, std::uint16_t tile, const std::int32_t *pos)
    {
        storePiece();
        Vector2 v{ pos ? pos[0] : 0, pos ? pos[1] : 0 };
        RSDK.DrawTile(&tile, 1, 1, pos ? &v : nullptr, nullptr, false);
    }
    void draw_wall_tic(cp::PieceEntity &, std::int32_t x, std::int32_t y)
    {
        Vector2 pos{ x, y };
        RSDK.DrawSprite(&BreakableWall->animator, &pos, false);
    }
    void run_state(cp::PieceEntity &p, std::uint64_t cb)
    {
        switch (cb) {
            case cp::kPieceWait: cp::piece_wait(p, *ps, *c, *this); break;
            case cp::kPieceFall: cp::piece_fall(p, *c, *this); break;
            case cp::kPieceDraw: cp::piece_draw_tile(p, *this); break;
            default: break;
        }
    }
};

const cp::CollapsingContext *currentContext = nullptr;

void Glue::run_state(cp::CollapsingEntity &e, std::uint64_t cb)
{
    switch (cb) {
        case cp::kStateLeft: cp::collapse(e, *currentContext, *this, false); break;
        case cp::kStateRight: cp::collapse(e, *currentContext, *this, true); break;
        case cp::kStateType2: cp::collapse_middle(e, *this); break;
        case cp::kStateGone: cp::collapse_gone(e, *this); break;
        default: break;
    }
}

/** A piece takes its tile out of the layer and is gone. */
void Glue::piece_gone(cp::PieceEntity &p)
{
    uint8 *raw              = pieceRaw[&p - pieces];
    const cp::PieceStatic s = PStatic();
    Glue glue;
    glue.self  = raw;
    glue.piece = &p;
    glue.ps    = &s;
    glue.c     = currentContext;
    s3k_player::state_run(p.state, p, glue);
    RSDK.ResetEntity(raw, TYPE_BLANK, nullptr);
    --npiece;
}

// ---- CollapsingPlatform ----

void CollapsingPlatform_Update(void)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    cp::CollapsingEntity e;
    Load(e, raw);
    const cp::CollapsingContext c = Context();
    currentContext                = &c;
    Glue glue;
    glue.self     = raw;
    glue.platform = &e;
    cp::update(e, CStatic(), c, glue);
    Store(e, raw);
}

void CollapsingPlatform_Draw(void)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    cp::CollapsingEntity e;
    Load(e, raw);
    Glue glue;
    glue.self     = raw;
    glue.platform = &e;
    cp::draw(e, CStatic(), glue);
    Store(e, raw);
}

void CollapsingPlatform_Create(void *data)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    cp::CollapsingEntity e;
    Load(e, raw);
    const cp::CollapsingContext c = Context();
    Glue glue;
    glue.self     = raw;
    glue.platform = &e;
    cp::create(e, data, CStatic(), c, glue);
    Store(e, raw);
}

void CollapsingPlatform_StageLoad(void)
{
    cp::CollapsingStatic s        = CStatic();
    const cp::CollapsingContext c = Context();
    Glue glue;
    cp::stage_load(s, c, glue);
    CollapsingPlatform->aniFrames = s.frames;
    CollapsingPlatform->sfxBreak  = s.sfx;
}

void CollapsingPlatform_Serialize(void)
{
    const uint8 id = static_cast<uint8>(CollapsingPlatform->classID);
    RSDK.SetEditableVar(VAR_VECTOR2, "size", id, 0x70);
    RSDK.SetEditableVar(VAR_BOOL, "respawn", id, 0x78);
    RSDK.SetEditableVar(VAR_UINT16, "targetLayer.id", id, 0x7c);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x7e);
    RSDK.SetEditableVar(VAR_INT32, "delay", id, 0x80);
    RSDK.SetEditableVar(VAR_BOOL, "eventOnly", id, 0x84);
    RSDK.SetEditableVar(VAR_BOOL, "mightyOnly", id, 0x88);
    RSDK.SetEditableVar(VAR_INT32, "buttonTag", id, 0x8c);
    RSDK.SetEditableVar(VAR_UINT8, "shift", id, 0x90);
}

void CollapsingPlatform_StaticLoad(void *)
{
    cp::CollapsingStatic s;
    cp::static_load(s);
    CollapsingPlatform->aniFrames = s.frames;
    CollapsingPlatform->sfxBreak  = s.sfx;
}

// ---- BreakableWall (the wall, data 0) ----

void Load(bw::WallEntity &e, const uint8 *raw)
{
    s3k_layout::load(e, raw);
    std::memcpy(&e.hitbox, raw + 0xb0, sizeof(e.hitbox));
}

void Store(const bw::WallEntity &e, uint8 *raw)
{
    s3k_layout::store(e, raw);
    std::memcpy(raw + 0xb0, &e.hitbox, sizeof(e.hitbox));
}

bw::WallStatic WStatic()
{
    bw::WallStatic s;
    s.class_id  = BreakableWall->classID;
    s.frames    = BreakableWall->aniFrames;
    s.sfx       = BreakableWall->sfxBreak;
    s.far_plane = BreakableWall->farPlane;
    s.scratch   = BreakableWall->scratch;
    s.no_score  = BreakableWall->noScore;
    s.floors    = BreakableWall->floors;
    s.kind      = BreakableWall->kind;
    s.zone_set  = BreakableWall->zoneSet;
    return s;
}

void StoreStatic(const bw::WallStatic &s)
{
    BreakableWall->aniFrames = s.frames;
    BreakableWall->sfxBreak  = s.sfx;
    BreakableWall->farPlane  = s.far_plane;
    BreakableWall->scratch   = s.scratch;
    BreakableWall->noScore   = s.no_score;
    BreakableWall->floors    = s.floors;
    BreakableWall->kind      = s.kind;
    BreakableWall->zoneSet   = s.zone_set;
}

bw::WallContext WContext()
{
    bw::WallContext c;
    if (Zone) {
        c.zone_25e   = Zone->drawGroups[2];
        c.zone_25f   = Zone->drawGroups[3];
        c.zone_261   = Zone->drawGroups[5];
        c.zone_timer = Zone->timer;
    }
    c.zone_242   = RSDK.GetTileLayerID("FG Low");
    c.zone_244   = RSDK.GetTileLayerID("FG High");
    c.zone_248   = RSDK.GetTileLayerID("Platform");
    c.debug_flag       = Player ? Player->debugFlag : 0;
    c.scene_4c3404     = 4; // S3K: Stage/LedgeBreak3.wav
    c.shield_slot_base = kPlayerCount;
    c.sfx_roll         = Player ? Player->sfxRoll : 0;
    int32 way;
    c.has_wrap = ScreenWrap_Get(way, c.wrap_78);
    return c;
}

struct WallPlayerRef {
    uint8 *raw;
    bw::WallPlayer f;
};

/** The engine side of the wall core, for a wall (self) and the pieces it makes. */
struct WallGlue {
    uint8 *self          = nullptr;
    bw::WallEntity *wall = nullptr;
    bw::WallStatic *s    = nullptr;
    const bw::WallContext *c = nullptr;
    uint8 *pieceRaw      = nullptr;
    cp::PieceEntity piece;

    void storeSelf()
    {
        if (wall)
            Store(*wall, self);
    }

    std::uint16_t get_tile(std::uint16_t layer, std::int32_t x, std::int32_t y) { return RSDK.GetTile(layer, x, y); }
    void set_tile(std::uint16_t layer, std::int32_t x, std::int32_t y, std::uint16_t t) { RSDK.SetTile(layer, x, y, t); }
    std::uint8_t layer_draw_group(std::uint16_t id)
    {
        TileLayer *l = RSDK.GetTileLayer(id);
        return l ? l->drawGroup[0] : 0;
    }
    std::uint16_t layer_id(const char *name) { return RSDK.GetTileLayerID(name); }
    bool in_folder(const char *name) { return RSDK.CheckSceneFolder(name); }
    template <class F> void for_each_player(F f)
    {
        if (!Player)
            return;
        void *entityPtr = nullptr;
        while (RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            WallPlayerRef p{ reinterpret_cast<uint8 *>(entityPtr), {} };
            s3k_layout::load(p.f, p.raw);
            const bool go = f(p);
            s3k_layout::store(p.f, p.raw);
            if (!go)
                return;
        }
    }
    bw::WallPlayer &fields(WallPlayerRef &p) { return p.f; }
    int box(WallPlayerRef &p, bw::WallEntity &, const cp::Hitbox *h)
    {
        Hitbox hb = { h->left, h->top, h->right, h->bottom };
        storeSelf();
        s3k_layout::store(p.f, p.raw);
        const int side = Player_CheckCollisionBox(p.raw, self, &hb);
        s3k_layout::load(p.f, p.raw);
        return side;
    }
    bool hammer_check(bw::WallEntity &, int &, std::int32_t &) { return false; } // no thrown hammer (Amy's) yet
    bool hammer_check(bw::WallEntity &) { return false; }
    void break_loop() { RSDK.BreakForeachLoop(); }
    void copy_tile_layer(std::uint16_t dst, std::int32_t dx, std::int32_t dy, std::uint16_t src, std::int32_t sx, std::int32_t sy,
                         std::int32_t w, std::int32_t h)
    {
        RSDK.CopyTileLayer(dst, dx, dy, src, sx, sy, w, h);
    }
    bool touch(WallPlayerRef &p, bw::WallEntity &, const cp::Hitbox *h)
    {
        Hitbox hb = { h->left, h->top, h->right, h->bottom };
        storeSelf();
        s3k_layout::store(p.f, p.raw);
        const bool hit = Player_CheckCollisionTouch(p.raw, self, &hb) == 1;
        s3k_layout::load(p.f, p.raw);
        return hit;
    }
    int slot(WallPlayerRef &p) { return RSDK.GetEntitySlot(p.raw); }
    std::uint16_t shield_animation(std::uint16_t slot)
    {
        const uint8 *shield = reinterpret_cast<const uint8 *>(RSDK.GetEntity(slot));
        uint16 anim = 0;
        std::memcpy(&anim, shield + 0x94, sizeof(anim));
        return anim;
    }
    void set_animation(WallPlayerRef &p, std::uint16_t frames, int anim)
    {
        RSDK.SetSpriteAnimation(frames, static_cast<uint16>(anim), reinterpret_cast<Animator *>(p.raw + kPlayerAnimator), false, 0);
    }
    WallPlayerRef entity(int slot)
    {
        WallPlayerRef p{ reinterpret_cast<uint8 *>(RSDK.GetEntity(static_cast<uint16>(slot))), {} };
        s3k_layout::load(p.f, p.raw);
        return p;
    }
    void combo_score(WallPlayerRef &, std::int32_t, std::int32_t) {} // not yet
    void play_sfx(std::uint16_t sfx) { RSDK.PlaySfx(sfx, false, 0xff); }
    void destroy(bw::WallEntity &e)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        Load(e, self); // the blank entity
    }
    cp::PieceEntity &create_piece(bw::WallEntity &, std::int32_t x, std::int32_t y)
    {
        storeSelf();
        pieceRaw = reinterpret_cast<uint8 *>(RSDK.CreateEntity(BreakableWall->classID, reinterpret_cast<void *>(1), x, y));
        s3k_layout::load(piece, pieceRaw);
        return piece;
    }
    void piece_done(cp::PieceEntity &p) { s3k_layout::store(p, pieceRaw); }
    std::int32_t atan2(std::int32_t x, std::int32_t y) { return RSDK.ATan2(x, y); }
    std::int32_t sin256(std::int32_t a) { return RSDK.Sin256(a); }
    std::int32_t cos256(std::int32_t a) { return RSDK.Cos256(a); }
    void draw_line(int x1, int y1, int x2, int y2, int color, int alpha, int ink, bool screen)
    {
        RSDK.DrawLine(x1, y1, x2, y2, static_cast<uint32>(color), alpha, ink, screen);
    }
    void draw_tic(bw::WallEntity &, std::int32_t x, std::int32_t y)
    {
        storeSelf();
        Vector2 pos{ x, y };
        RSDK.DrawSprite(&BreakableWall->animator, &pos, false);
    }
    void draw_wall_tic(bw::WallEntity &e, std::int32_t x, std::int32_t y) { draw_tic(e, x, y); }
    void draw_tile(bw::WallEntity &, std::uint16_t tile, const std::int32_t *pos)
    {
        storeSelf();
        Vector2 v{ pos ? pos[0] : 0, pos ? pos[1] : 0 };
        RSDK.DrawTile(&tile, 1, 1, pos ? &v : nullptr, nullptr, false);
    }
    std::uint16_t load_frames(const char *name) { return RSDK.LoadSpriteAnimation(name, SCOPE_STAGE); }
    void set_tic_animation(std::uint16_t frames) { RSDK.SetSpriteAnimation(frames, 0, &BreakableWall->animator, true, 0); }
    std::uint16_t get_sfx(const char *name) { return RSDK.GetSfx(name); }
    void run_state(bw::WallEntity &e, std::uint64_t cb)
    {
        switch (cb) {
            case bw::kStateFloor: bw::state_floor(e, *s, *c, *this); break;
            case bw::kStateWall: bw::state_wall(e, *s, *c, *this); break;
            case bw::kStateBurrow: bw::state_burrow(e, *s, *c, *this); break;
            case bw::kStateBurrowUp: bw::burrow_floor_up(e, *s, *c, *this); break;
            case bw::kStateCeiling: bw::state_ceiling(e, *s, *c, *this); break;
            case bw::kStateCork: bw::state_cork(e, *s, *c, *this); break;
            case bw::kDrawFloor:
            case bw::kDrawWall:
            case bw::kDrawCork: bw::draw_floor(e, *c, *this); break;
            default: break;
        }
    }
};

bool IsWall(const uint8 *raw)
{
    std::uint64_t cb = 0;
    std::memcpy(&cb, raw + 0x60, sizeof(cb));
    return cb != cp::kPieceWait && cb != cp::kPieceFall && cb != 0;
}

// ---- BreakableWall (its pieces, and the wall) ----

void BreakableWall_Update(void)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    if (IsWall(raw)) {
        bw::WallEntity e;
        Load(e, raw);
        bw::WallStatic s           = WStatic();
        const bw::WallContext c    = WContext();
        WallGlue glue;
        glue.self = raw;
        glue.wall = &e;
        glue.s    = &s;
        glue.c    = &c;
        s3k_player::state_run(e.state, e, glue);
        Store(e, raw);
        return;
    }
    cp::PieceEntity p;
    s3k_layout::load(p, raw);
    const cp::CollapsingContext c = Context();
    const cp::PieceStatic s       = PStatic();
    Glue glue;
    glue.self  = raw;
    glue.piece = &p;
    glue.ps    = &s;
    glue.c     = &c;
    cp::piece_update(p, glue);
    s3k_layout::store(p, raw);
}

void BreakableWall_Draw(void)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    if (IsWall(raw)) {
        bw::WallEntity e;
        Load(e, raw);
        bw::WallStatic s                = WStatic();
        const bw::WallContext c         = WContext();
        const cp::CollapsingContext cc  = Context();
        WallGlue glue;
        glue.self = raw;
        glue.wall = &e;
        glue.s    = &s;
        glue.c    = &c;
        cp::piece_draw(e, cc, glue);
        Store(e, raw);
        return;
    }
    cp::PieceEntity p;
    s3k_layout::load(p, raw);
    const cp::CollapsingContext c = Context();
    const cp::PieceStatic s       = PStatic();
    Glue glue;
    glue.self  = raw;
    glue.piece = &p;
    glue.ps    = &s;
    glue.c     = &c;
    cp::piece_draw(p, c, glue);
    s3k_layout::store(p, raw);
}

void BreakableWall_Create(void *data)
{
    uint8 *raw = reinterpret_cast<uint8 *>(SceneInfo->entity);
    cp::PieceEntity p;
    s3k_layout::load(p, raw);
    const cp::CollapsingContext c = Context();
    if (!data && !c.in_editor) {
        bw::WallEntity e;
        Load(e, raw);
        const bw::WallContext wc = WContext();
        WallGlue glue;
        glue.self = raw;
        glue.wall = &e;
        glue.c    = &wc;
        bw::create(e, wc, glue);
        Store(e, raw);
        return;
    }
    Glue glue;
    glue.self  = raw;
    glue.piece = &p;
    glue.c     = &c;
    cp::piece_create(p, static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(data)), c, glue);
    s3k_layout::store(p, raw);
}

void BreakableWall_StageLoad(void)
{
    bw::WallStatic s        = WStatic();
    const bw::WallContext c = WContext();
    WallGlue glue;
    bw::stage_load(s, c, glue);
    StoreStatic(s);
}

void BreakableWall_StaticUpdate(void)
{
    bw::WallStatic s        = WStatic();
    const bw::WallContext c = WContext();
    WallGlue glue;
    bw::static_update(s, c, glue);
    StoreStatic(s);
}

void BreakableWall_Serialize(void)
{
    const uint8 id = static_cast<uint8>(BreakableWall->classID);
    RSDK.SetEditableVar(VAR_UINT8, "type", id, 0x80);
    RSDK.SetEditableVar(VAR_BOOL, "onlyKnux", id, 0x84);
    RSDK.SetEditableVar(VAR_BOOL, "onlyMighty", id, 0x88);
    RSDK.SetEditableVar(VAR_INT32, "targetLayer.id", id, 0x9a);
    RSDK.SetEditableVar(VAR_VECTOR2, "size", id, 0x8c);
    RSDK.SetEditableVar(VAR_BOOL, "reverseX", id, 0xc8);
    RSDK.SetEditableVar(VAR_BOOL, "reverseY", id, 0xcc);
    RSDK.SetEditableVar(VAR_INT8, "repeat", id, 0xd0);
    RSDK.SetEditableVar(VAR_INT8, "topOffset", id, 0xd1);
    RSDK.SetEditableVar(VAR_BOOL, "unbreakableThrowingHammer", id, 0x94);
}

void BreakableWall_StaticLoad(void *)
{
    bw::WallStatic s;
    bw::static_load(s);
    StoreStatic(s);
}

} // namespace

void CollapsingPlatform_Run(uint8 *raw)
{
    cp::CollapsingEntity e;
    Load(e, raw);
    const cp::CollapsingContext c = Context();
    currentContext                = &c;
    Glue glue;
    glue.self     = raw;
    glue.platform = &e;
    s3k_player::state_run(e.state, e, glue);
    Store(e, raw);
}

void BreakableWall_Break(uint8 *raw, int32 side)
{
    bw::WallEntity e;
    Load(e, raw);
    bw::WallStatic s        = WStatic();
    const bw::WallContext c = WContext();
    WallGlue glue;
    glue.self = raw;
    glue.wall = &e;
    glue.s    = &s;
    glue.c    = &c;
    bw::make_pieces(e, s, c, glue, side);
    Store(e, raw);
}

void CollapsingPlatform_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&CollapsingPlatform), "CollapsingPlatform", sizeof(EntityCollapsingPlatform),
                        sizeof(ObjectCollapsingPlatform), CollapsingPlatform_Update, nullptr, nullptr, CollapsingPlatform_Draw,
                        CollapsingPlatform_Create, CollapsingPlatform_StageLoad, nullptr, nullptr, CollapsingPlatform_Serialize,
                        CollapsingPlatform_StaticLoad);
    RSDK.RegisterObject(reinterpret_cast<void **>(&BreakableWall), "BreakableWall", sizeof(EntityBreakableWall),
                        sizeof(ObjectBreakableWall), BreakableWall_Update, nullptr, BreakableWall_StaticUpdate, BreakableWall_Draw,
                        BreakableWall_Create, BreakableWall_StageLoad, nullptr, nullptr, BreakableWall_Serialize,
                        BreakableWall_StaticLoad);
}

} // namespace s3k
