// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "Objects.hpp"
#include "RawGlue.hpp"

#include "EntityLayout.hpp"
#include "debris.hpp"
#include "debris_fragments.hpp"
#include "aiz_fire_burn.hpp"
#include "aiz_path.hpp"
#include "saruder.hpp"

namespace s3k {

ObjectDebris *Debris = nullptr;

namespace {

namespace db = s3k_debris;
using s3k_layout::load;
using s3k_layout::store;

Animator *AnimatorAt(uint8 *e, std::size_t off) { return reinterpret_cast<Animator *>(e + off + 8 - offsetof(Animator, frameID)); }

db::DebrisContext Context()
{
    db::DebrisContext c;
    c.in_editor  = SceneInfo->inEditor != 0;
    c.draw_group = Zone ? Zone->drawGroups[3] : 0;
    c.screen_wrap = false;                          // a ScreenWrap in Competition
    return c;
}

struct Glue {
    uint8 *self;
    db::DebrisEntity *core;
    bool gone = false;

    void clear_animators(db::DebrisEntity &)
    {
        RSDK.SetSpriteAnimation(0xffff, 0, AnimatorAt(self, 0x90), true, 0);
        RSDK.SetSpriteAnimation(0xffff, 0, AnimatorAt(self, 0xb0), true, 0);
    }
    void process_animation(db::DebrisEntity &) { RSDK.ProcessAnimation(AnimatorAt(self, 0x70)); }
    int frame_id(db::DebrisEntity &) { return RSDK.GetFrameID(AnimatorAt(self, 0x70)); }
    void destroy(db::DebrisEntity &)
    {
        RSDK.ResetEntity(self, TYPE_BLANK, nullptr);
        gone = true;
    }
    bool run_state(db::DebrisEntity &e, std::uint64_t callback)
    {
        if (callback == s3k_fragments::kGone) { // it has burst
            destroy(e);
            return false;
        }
        if (callback == s3k_fragments::kFragments) {
            store(e, self);
            RawGlue w;
            s3k_fragments::fragments(s3k_raw::Ent{ self }, w);
            load(e, self);
            return true;
        }
        if (callback == s3k_saruder::kStateDebrisFollow) { // a Saruder's body
            store(e, self);
            Saruder_DebrisFollow(self);
            load(e, self);
        }
        store(e, self);
        if (AIZEnd_RunDebris(self, callback) || HCZ_RunDebris(self, callback)
            || LBZ_RunDebris(self, callback)) { // FlameMobile's splashes and shots, a Gusher's pieces, a WaterSpout's drops
            if (reinterpret_cast<Entity *>(self)->classID != Debris->classID) {
                gone = true;
                return false;
            }
            load(e, self);
            return true;
        }
        bool fireBreath = false;
        const bool fireGone = FireBreath_RunPiece(self, callback, &fireBreath);
        if (fireBreath) { // a FireBreath's bomb, flash or flame
            if (fireGone) {
                gone = true;
                return false;
            }
            load(e, self);
            return true;
        }
        if (callback == s3k_aiz_burn::kStateMini) { // a piece of jungle the fire throws
            store(e, self);
            if (S3K_AIZFire_PieceMini(self)) {
                gone = true;
                return false;
            }
            load(e, self);
        }
        if (callback == s3k_aiz_path::kDebrisHandle) { // a SwingRope's handle
            store(e, self);
            if (SwingRope_RunHandle(self)) {
                gone = true;
                return false;
            }
            load(e, self);
        }
        return true;
    }
    void check_players(db::DebrisEntity &e)
    {
        store(e, self);
        RawGlue w;
        s3k_fragments::hurt_players(s3k_raw::Ent{ self }, w);
        load(e, self);
    }
    bool on_screen(db::DebrisEntity &e)
    {
        store(e, self); // the check reads the entity's moved position
        Entity *s = reinterpret_cast<Entity *>(self);
        return RSDK.CheckOnScreen(s, &s->updateRange) != 0;
    }
    int layer_height() { return 0; }
};

void Debris_Update(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    db::DebrisEntity self;
    load(self, e);
    Glue glue{ e, &self };
    db::update(self, Context(), glue);
    if (!glue.gone)
        store(self, e);
}

void Debris_LateUpdate(void) {}

void Debris_StaticUpdate(void) {}

void Debris_Draw(void)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    std::uint64_t draw;
    std::memcpy(&draw, e + 0x138, sizeof(draw)); // the priority byte is 0
    if (LBZ_DrawDebris(e, draw)) // the fleeing Eggman, with a flame
        return;
    for (std::size_t off : { std::size_t(0x70), std::size_t(0x90), std::size_t(0xb0) }) {
        Animator *a = AnimatorAt(e, off);
        if (a->frames)
            RSDK.DrawSprite(a, nullptr, false);
    }
}

void Debris_Create(void *data)
{
    uint8 *e = reinterpret_cast<uint8 *>(SceneInfo->entity);
    db::DebrisEntity self;
    load(self, e);
    Glue glue{ e, &self };
    db::create(self, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(data)), Context(), glue);
    store(self, e);
}

} // namespace

void Debris_Move(uint8 *debris)
{
    db::DebrisEntity self;
    load(self, debris);
    Glue glue{ debris, &self };
    if (db::state_move(self, true, glue))
        store(self, debris);
}

void Debris_Drift(uint8 *debris)
{
    db::DebrisEntity self;
    load(self, debris);
    Glue glue{ debris, &self };
    if (db::state_move(self, false, glue))
        store(self, debris);
}

void Debris_Register()
{
    RSDK.RegisterObject(reinterpret_cast<void **>(&Debris), "Debris", sizeof(EntityDebris), sizeof(ObjectDebris),
                        Debris_Update, Debris_LateUpdate, Debris_StaticUpdate, Debris_Draw, Debris_Create, nullptr,
                        nullptr, nullptr, nullptr, nullptr);
}

} // namespace s3k
