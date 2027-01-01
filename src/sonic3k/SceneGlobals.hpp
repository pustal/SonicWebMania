// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include "act_transfer.hpp"
#include "aiz_fire.hpp"

namespace s3k {

struct SceneGlobals {
    s3k_act_transfer::TransferGlobals transfer;
    s3k_aiz_fire::FireGlobals fire;
    std::int32_t field_c3348 = 0;
    std::int32_t time_capped = 0;               // +the time stays at 9:59, the act began again after ten minutes
    std::int32_t scene_c = 0;
    std::int32_t scene_c30b8 = 0;               // +the next scene starts behind an act's results
    std::int32_t act_reset = 0;                 // +act 2 started in act 1's scene (its card shows no act 1)
    std::int32_t cool_bonus[4] = {};            // +by player id: 10000, less 1000 a hit
    std::int32_t cool_kept = 0;                 // +the cool bonus is the act's, set once
    std::int32_t scene_slot = -1;               // +the save's slot in use, -1 without saving
    std::int32_t continues = 0;
    std::int32_t character_queue = 0;
    std::int32_t character_flags = 0;
    std::uint8_t triggers[32] = {};             // +what the zones keep for a restart
    std::int32_t players = 0;                   // +4: the characters, the leader in the low byte, the sidekick above
};

/** The one set of scene globals. */
SceneGlobals &S3K_SceneGlobals();

void ActTransfer_Store(std::int32_t x, std::int32_t y);
/** the stored act made again, at (@p x, @p y). */
void ActTransfer_Restore(std::int32_t x, std::int32_t y, std::int32_t mode);
/** whether an act is stored for a stage that starts from its beginning. */
bool ActTransfer_Stored();

} // namespace s3k
