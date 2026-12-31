// Sonic 3 & Knuckles game logic: the link to the engine and the object registration.
#include "S3KLink.hpp"
#include "Sonic3K.hpp"
#include "Objects.hpp"

namespace s3k {

RSDKFunctionTable RSDK;
APIFunctionTable API;
RSDKSceneInfo *SceneInfo           = nullptr;
RSDKGameInfo *GameInfo             = nullptr;
RSDKControllerState *ControllerInfo = nullptr;
RSDKAnalogState *AnalogStickInfoL  = nullptr;
RSDKScreenInfo *ScreenInfo         = nullptr;

void LinkGameLogic(void *engineInfo)
{
    EngineInfo *info = static_cast<EngineInfo *>(engineInfo);
    std::memset(&RSDK, 0, sizeof(RSDK));
    std::memset(&API, 0, sizeof(API));
    if (info->functionTable)
        std::memcpy(&RSDK, info->functionTable, sizeof(RSDK));
    if (info->APITable)
        std::memcpy(&API, info->APITable, sizeof(API));
    GameInfo         = info->gameInfo;
    SceneInfo        = info->sceneInfo;
    ControllerInfo   = info->controllerInfo;
    AnalogStickInfoL = info->stickInfoL;
    ScreenInfo       = info->screenInfo;

    RegisterObjects();
}

} // namespace s3k
