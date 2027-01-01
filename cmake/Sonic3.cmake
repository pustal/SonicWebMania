# Sonic 3 & Knuckles' game logic (src/sonic3k), a library linked next to Sonic Mania's. Its sonic3k/Sonic3K.hpp gives
# the launcher s3k::kGameId and s3k::LinkGameLogic(). With SWM_SONIC3 off, the port offers the game nowhere.
option(SWM_SONIC3 "Sonic 3 & Knuckles, played from Sonic Origins' Sonic3ku.rsdk" ON)
set(SWM_SONIC3_DIR "${SWM_ROOT}/src/sonic3k" CACHE PATH "Folder of Sonic 3 & Knuckles' game logic")
mark_as_advanced(SWM_SONIC3_DIR)
if(SWM_SONIC3)
    set(SWM_HAS_SONIC3 ON)
    message(STATUS "Sonic 3 & Knuckles: game logic from ${SWM_SONIC3_DIR}")
    add_subdirectory("${SWM_SONIC3_DIR}" sonic3k)
    target_compile_definitions(swm_port PUBLIC SWM_HAS_SONIC3=1)
else()
    set(SWM_HAS_SONIC3 OFF)
endif()
