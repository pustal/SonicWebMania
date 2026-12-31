// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"

#include <cstring>

#include "EntityLayout.hpp"
#include "button.hpp"

namespace s3k {

ObjectButton *Button                 = nullptr;
ObjectFXTileModifier *FXTileModifier = nullptr;

namespace {

namespace bt = s3k_button;
using s3k_layout::host;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }

void Load(bt::ButtonEntity &s, const uint8 *e)
{
    load(s, e);
    std::memcpy(&s.hitbox, e + 0x84, sizeof(s.hitbox));
}
void Store(const bt::ButtonEntity &s, uint8 *e)
{
    store(s, e);
    std::memcpy(e + 0x84, &s.hitbox, sizeof(s.hitbox));
}

/** What a floor check that only asks puts back of a player: the original's offsets. */
struct Kept {
    Vector2 position, velocity;
    int32 groundVel, onGround;
    uint8 sensors[0x30];
    int32 field_1e0;

    void swap(uint8 *player, bool back)
    {
        Entity *p = reinterpret_cast<Entity *>(player);
        auto one  = [&](void *kept, void *at, std::size_t size) { back ? std::memcpy(at, kept, size) : std::memcpy(kept, at, size); };
        one(&position, &p->position, sizeof(position));
        one(&velocity, &p->velocity, sizeof(velocity));
        one(&groundVel, &p->groundVel, sizeof(groundVel));
        one(&onGround, &p->onGround, sizeof(onGround));
        one(sensors, player + 0xf0, sizeof(sensors));
        one(&field_1e0, player + 0x1e0, sizeof(field_1e0));
    }
};

/** The engine side of the Button's core: the entity and the loop's player are stored before and loaded after each engine
 * call that reads them. */
struct Glue {
    uint8 *self;
    bt::ButtonEntity &core;
    uint8 *player = nullptr;
    Kept kept     = {};

    void set_animation(bt::ButtonEntity &, int part, int animation, int frame)
    {
        RSDK.SetSpriteAnimation(Button->aniFrames, static_cast<uint16>(animation), AnimatorAt(self, 0x90 + 0x20 * part), true, frame);
    }
    template <class F> void for_each_player(F f)
    {
        void *entityPtr = nullptr;
        while (Player && RSDK.GetActiveEntities(Player->classID, &entityPtr)) {
            player = reinterpret_cast<uint8 *>(entityPtr);
            bt::ButtonPlayer p;
            load(p, player);
            f(p);
            store(p, player);
        }
    }
    void keep(bt::ButtonPlayer &p)
    {
        store(p, player);
        kept.swap(player, false);
    }
    void put_back(bt::ButtonPlayer &p)
    {
        store(p, player);
        kept.swap(player, true);
        load(p, player);
    }
    template <class F> auto check(bt::ButtonPlayer &p, const bt::Box &h, F f)
    {
        Hitbox box{ h.left, h.top, h.right, h.bottom };
        store(p, player);
        Store(core, self);
        auto r = f(player, self, &box);
        Load(core, self);
        load(p, player);
        return r;
    }
    int solid(bt::ButtonPlayer &p, bt::ButtonEntity &, const bt::Box &h) { return check(p, h, Player_CheckCollisionBox); }
    bool lands(bt::ButtonPlayer &p, bt::ButtonEntity &, const bt::Box &h) { return check(p, h, Player_CheckCollisionPlatform) != 0; }
    bool touch(bt::ButtonPlayer &p, bt::ButtonEntity &, const bt::Box &h) { return check(p, h, Player_CheckCollisionTouch) != 0; }
    bt::Box player_hitbox(bt::ButtonPlayer &)
    {
        const Hitbox *h = RSDK.GetHitbox(reinterpret_cast<Animator *>(player + kPlayerAnimator), 0);
        return h ? bt::Box{ h->left, h->top, h->right, h->bottom } : bt::Box{};
    }
    void play_sfx() { RSDK.PlaySfx(Button->sfxButton, false, 0xff); }
    void draw(int part, std::int32_t x, std::int32_t y)
    {
        Vector2 at{ x, y };
        RSDK.DrawSprite(AnimatorAt(self, 0x90 + 0x20 * part), &at, false);
    }
};

template <class F> void OnSelf(F f)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    bt::ButtonEntity core;
    Load(core, e);
    Glue glue{ e, core };
    f(core, glue);
    Store(core, e);
}

void Button_Update(void)
{
    OnSelf([](auto &e, auto &g) { bt::update(e, bt::ButtonStatic{}, g); });
}
void Button_Draw(void)
{
    OnSelf([](auto &e, auto &g) { bt::draw(e, g); });
}
void Button_Create(void *)
{
    bt::ButtonContext c;
    c.in_editor = SceneInfo->inEditor != 0;
    if (Zone)
        c.draw_group = Zone->drawGroups[2];
    OnSelf([&](auto &e, auto &g) { bt::create(e, bt::ButtonStatic{}, c, g); });
}
void Button_StageLoad(void)
{
    Button->aniFrames = ZoneSprites("Button.bin");
    Button->sfxButton = RSDK.GetSfx("Stage/Button.wav");
}
void Button_Serialize(void)
{
    const uint8 id = static_cast<uint8>(Button->classID);
    RSDK.SetEditableVar(VAR_INT32, "type", id, 0x60);
    RSDK.SetEditableVar(VAR_BOOL, "walkOnto", id, 0x64);
    RSDK.SetEditableVar(VAR_UINT8, "tag", id, 0x68);
    RSDK.SetEditableVar(VAR_BOOL, "silent", id, 0xd0);
}

struct ModifierGlue {
    uint8 *self;
    bool gone = false;

    String *name(int pair, bool source) { return reinterpret_cast<String *>(self + (source ? 0x80 : 0xa0) + 0x10 * pair); }
    bool has_layer(bt::ModifierEntity &, int pair, bool source) { return name(pair, source)->length != 0; }
    int layer(bt::ModifierEntity &, int pair, bool source)
    {
        const String *s = name(pair, source);
        char text[0x40] = {};
        for (int i = 0; i < s->length && i < 0x3f; ++i)
            text[i] = static_cast<char>(s->chars[i]);
        return RSDK.GetTileLayerID(text);
    }
    static const TileLayer *At(int layer) { return RSDK.GetTileLayer(static_cast<uint16>(layer)); }
    int layer_width(int layer) { return At(layer) ? At(layer)->width : 0; }
    int layer_height(int layer) { return At(layer) ? At(layer)->height : 0; }
    void copy(int dst, int x, int y, int src, int srcX, int srcY, int w, int h)
    {
        RSDK.CopyTileLayer(static_cast<uint16>(dst), x, y, static_cast<uint16>(src), srcX, srcY, w, h);
    }
    void clear(int layer, int x, int y) { RSDK.SetTile(static_cast<uint16>(layer), x, y, 0xffff); }
    void destroy(bt::ModifierEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        gone = true;
    }
};

void FXTileModifier_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    bt::ModifierEntity core;
    load(core, e);
    ModifierGlue glue{ e };
    bt::modifier_update(core, false, glue);
    if (!glue.gone)
        store(core, e);
}
void FXTileModifier_Create(void *)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    bt::ModifierEntity core;
    load(core, e);
    bt::modifier_create(core, SceneInfo->inEditor != 0, static_cast<uint8>(Zone ? Zone->drawGroups[6] : 0));
    store(core, e);
}
void FXTileModifier_Serialize(void)
{
    const uint8 id = static_cast<uint8>(FXTileModifier->classID);
    RSDK.SetEditableVar(VAR_STRING, "src1", id, 0x80);
    RSDK.SetEditableVar(VAR_STRING, "dst1", id, 0xa0);
    RSDK.SetEditableVar(VAR_STRING, "src2", id, 0x90);
    RSDK.SetEditableVar(VAR_STRING, "dst2", id, 0xb0);
    RSDK.SetEditableVar(VAR_VECTOR2, "copyOrigin", id, 0xc0);
    RSDK.SetEditableVar(VAR_VECTOR2, "copyRange", id, 0xc8);
    RSDK.SetEditableVar(VAR_VECTOR2, "updateRange", id, static_cast<int32>(host(0x20)));
    RSDK.SetEditableVar(VAR_INT32, "activationTime", id, 0xd4);
    RSDK.SetEditableVar(VAR_INT32, "activationCount", id, 0xd8);
    RSDK.SetEditableVar(VAR_VECTOR2, "activationAddOffset", id, 0xdc);
    RSDK.SetEditableVar(VAR_INT32, "parameter", id, 0xe8);
    RSDK.SetEditableVar(VAR_BOOL, "activated", id, 0xd0);
}

/** S3K_AIZSetup's side: the Buttons and what a press does. */
struct SetupGlue {
    uint16 sfxLargeWall;

    template <class F> void for_each_button(F f)
    {
        void *entityPtr = nullptr;
        while (Button && RSDK.GetAllEntities(Button->classID, &entityPtr)) {
            std::int32_t pressed = 0;
            std::memcpy(&pressed, reinterpret_cast<uint8 *>(entityPtr) + 0x74, sizeof(pressed));
            f(pressed);
        }
    }
    void shake() { Camera_ShakeScreen(0, 0, 5, 8, 8); }
    void play_wall() { RSDK.PlaySfx(sfxLargeWall, false, 0xff); }
    void activate(std::int32_t parameter, bool all = false)
    {
        if (!FXTileModifier)
            return;
        void *entityPtr = nullptr;
        while (all ? RSDK.GetAllEntities(FXTileModifier->classID, &entityPtr)
                   : RSDK.GetActiveEntities(FXTileModifier->classID, &entityPtr)) {
            uint8 *e          = reinterpret_cast<uint8 *>(entityPtr);
            std::int32_t mine = 0, on = 1;
            std::memcpy(&mine, e + 0xe8, sizeof(mine));
            if (mine == parameter)
                std::memcpy(e + 0xd0, &on, sizeof(on));
        }
    }
    void move_water(std::int32_t target, std::int32_t speed) { Water_MoveTo(target, speed); }
};

} // namespace

void AIZSetup_StartModifiers()
{
    if (const std::int32_t parameter = bt::setup_start_parameter(Player_Characters() & 0xff, Zone ? Zone->act : 0))
        SetupGlue{ 0 }.activate(parameter, true);
}
void AIZSetup_CheckButtons(int32 &done, uint16 sfxLargeWall)
{
    SetupGlue glue{ sfxLargeWall };
    bt::setup_buttons(done, glue);
}

void Button_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Button), "Button", sizeof(EntityButton), sizeof(ObjectButton), Button_Update,
                        nullptr, nullptr, Button_Draw, Button_Create, Button_StageLoad, nullptr, nullptr, Button_Serialize, nullptr);
    RSDK.RegisterObject(reinterpret_cast<void **>(&FXTileModifier), "FXTileModifier", sizeof(EntityFXTileModifier),
                        sizeof(ObjectFXTileModifier), FXTileModifier_Update, nullptr, nullptr, nullptr, FXTileModifier_Create, nullptr,
                        nullptr, nullptr, FXTileModifier_Serialize, nullptr);
}

} // namespace s3k
