// Sonic 3 & Knuckles for the RSDKv5U engine.
#include "RawGlue.hpp"

#include "SceneGlobals.hpp"
#include "aiz_intro.hpp"
#include "title_card.hpp"

namespace s3k {

namespace {

using namespace s3k_raw;
namespace ai = s3k_intro;

RawGlue w;

void Tornado_Serialize()
{
    const uint8 id = static_cast<uint8>(w.id(kTornado));
    RSDK.SetEditableVar(VAR_ENUM, "type", id, 0x80);
    RSDK.SetEditableVar(VAR_UINT8, "subtype", id, 0xf5);
    RSDK.SetEditableVar(VAR_INT32, "parameter1", id, 0xf8);
    RSDK.SetEditableVar(VAR_INT32, "parameter2", id, 0xfc);
    RSDK.SetEditableVar(VAR_UINT8, "pilot", id, 0x100);
    RSDK.SetEditableVar(VAR_UINT8, "size", id, 0x101);
}

void Tornado_Create(void *data) { ai::create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); }

template <class F> void All(uint16 classID, F f)
{
    void *entity = nullptr;
    while (classID && RSDK.GetAllEntities(classID, &entity)) f(Ent{ static_cast<uint8 *>(entity) });
}

/** The markers with the parameter 4 give the players' cameras their height: the act begins there. */
void PlaceCameras()
{
    All(static_cast<uint16>(w.id(kBoundsMarker)), [](Ent marker) {
        if (marker.i32(ai::kMarkerType) != ai::kMarkerPlay)
            return;
        All(Player->classID, [&](Ent player) {
            const std::uint64_t camera = player.u64(ai::kCamera);
            if (!camera)
                return;
            const Ent c      = entity_at(camera);
            const int32 y    = marker.i32(0xc);
            const int center = ScreenInfo->center.y;
            c.i32(0xc)       = y;
            ai::pixels(c, 0xc, (y >> 16) - center / 2 - center);
        });
    });
}

} // namespace

void AIZIntro_StageLoad()
{
    // Act 1 starts with the flight; not again when the stage starts over (a death, or the flight skipped),
    // nor after a death in the burning jungle, nor for Knuckles. The check of the StarPost is this glue's: the save
    // can begin the act at one.
    S3K_AIZSetup->cb4 = 0;
    if (!Zone || Zone->act != 0 || !RawStatics[kTornado])
        return;
    const bool again = S3K_AIZSetup->initDone != 0;
    if (again) {
        if (w.st(kTornado).i32(ai::kSkipped) != 0)
            Music_PlayTrack(0, true);
    }
    else if (S3K_SceneGlobals().field_c3348 != 4 && (w.scene(kScenePlayers) & 0xff) != 4 && StarPost_PostIDs()[0] == 0)
        S3K_AIZSetup->cb4 = 1;
    if (S3K_AIZSetup->cb4 == 0)
        All(static_cast<uint16>(w.id(kTornado)), [](Ent t) {
            if (t.i32(ai::kType) == 0 && t.u8(ai::kSubtype) == 0)
                w.reset(t);
        });
}

void AIZIntro_Start()
{
    if (!Zone || Zone->act != 0 || StarPost_PostIDs()[0] != 0)
        return;
    PlaceCameras();
    if (S3K_AIZSetup->cb4 == 0) {
        w.ani_tiles(8, 1, 0);
        return;
    }
    if (TitleCard)
        All(TitleCard->classID, [](Ent card) {
            card.u8(0xd8) = static_cast<uint8>(card.i8(0xd8) / 2 - 8);
            card.u8(0x5d) = 0;
            set_state(card, 0x60, s3k_title_card::kStateWait);
            const Ent fade{ RawGlue::raw(RSDK.CreateEntity(FXFade->classID, nullptr, card.i32(8), card.i32(0xc))) };
            set_state(fade, 0x60, 0);
            fade.i32(0x70) = 0x200;
            fade.i32(0x74) = 0x20;
            fade.u8(0x57)  = Zone->drawGroups[6];
            fade.u8(0x54)  = 1;
            card.u64(0xe0) = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(fade.p));
            RSDK.SetEngineState(2);
        });
    if (HUD)
        All(HUD->classID, [](Ent hud) { hud.u8(0x5d) = 0; });
}

void AIZIntro_StaticUpdate()
{
    if (!Zone || Zone->act != 0 || !RawStatics[kTornado] || w.zone().i32(0x14c) != 2 || w.st(kTornado).i32(ai::kSkipped) == 0)
        return;
    w.st(kTornado).i32(ai::kSkipped) = 0;
    *Music_SuppressAuto()            = 0;
}

bool AIZIntro_RunState(uint8 *entity, std::uint64_t callback)
{
    const Ent e{ entity };
    if (!RawStatics[kTornado] || e.u16(0x3e) != w.id(kTornado))
        return false;
    ai::run_state(e, callback, w);
    return true;
}

void AIZIntro_Register()
{
    RegisterRaw<0x1e0>(
        kTornado, "Tornado", 0x7c, [] { ai::update(RawSelf(), w); }, [] { ai::static_update(w); }, [] { ai::draw(RawSelf(), w); }, Tornado_Create,
        [] { ai::stage_load(w); }, Tornado_Serialize, [](ObjectRaw *object) { KeepHeader(object, ai::static_load); });
    RegisterRaw<0xf0>(
        kEmerald, "Emerald", 0x80, [] { ai::emerald_update(RawSelf(), w); }, nullptr, [] { ai::emerald_draw(RawSelf(), w); },
        [](void *data) { ai::emerald_create(RawSelf(), static_cast<int>(reinterpret_cast<std::intptr_t>(data)), w); },
        [] { ai::emerald_stage_load(w); }, nullptr, nullptr);
}

} // namespace s3k
