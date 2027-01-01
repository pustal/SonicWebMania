// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
// Sonic 3 & Knuckles game logic, linked next to Sonic Mania's. The launcher passes the engine
// LinkGameLogic() instead of Sonic Mania's LinkGameLogicDLL() when the Plus module runs this game.
namespace s3k {
/** The game's id in the Plus module (its Games page, Plus.ini, the "retro" folder's pack names). */
constexpr const char *kGameId = "sonic3";
/** Links the logic: takes the engine's tables (an RSDK::EngineInfo) and registers its object classes. */
void LinkGameLogic(void *engineInfo);
} // namespace s3k
