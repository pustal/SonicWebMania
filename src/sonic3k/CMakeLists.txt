# Sonic 3 & Knuckles' game logic, linked next to Sonic Mania's (cmake/Sonic3.cmake).
add_library(swm_sonic3k STATIC
    AIZBridge.cpp
    AIZEnd.cpp
    AIZFire.cpp
    AIZIntro.cpp
    AIZPath.cpp
    AIZRockPile.cpp
    ActClear.cpp
    ActTransfer.cpp
    Animals.cpp
    Badnik.cpp
    BoundsMarker.cpp
    Button.cpp
    CNZ.cpp
    Camera.cpp
    CollapsingPlatform.cpp
    ContinueScreen.cpp
    Cyclone.cpp
    Cylinder.cpp
    Debris.cpp
    Dust.cpp
    Explosion.cpp
    FXAniTiles.cpp
    FireBreath.cpp
    Game.cpp
    GameOver.cpp
    HCZ.cpp
    HUD.cpp
    ICZ.cpp
    InvincibleStars.cpp
    ItemBox.cpp
    LBZ.cpp
    MGZ.cpp
    Meramora.cpp
    Music.cpp
    PlaneSwitch.cpp
    Platform.cpp
    Player.cpp
    RawGlue.cpp
    Ring.cpp
    Saruder.cpp
    SaveGame.cpp
    SaveMenu.cpp
    Shield.cpp
    SignPost.cpp
    Spikes.cpp
    Spring.cpp
    StarPost.cpp
    ThreePath.cpp
    TitleCard.cpp
    TitleSeq.cpp
    Tulippon.cpp
    Water.cpp
    WaterfallPlatform.cpp
    ZipRope.cpp
    Zone.cpp
)
target_compile_features(swm_sonic3k PUBLIC cxx_std_17)
target_include_directories(swm_sonic3k
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/.."
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/core" "${SWM_GAME_DIR}")
target_compile_options(swm_sonic3k PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>)
set(SWM_S3K_AUDIO_TABLE "${CMAKE_CURRENT_SOURCE_DIR}/PlusOriginsTableSonic3.hpp" CACHE INTERNAL "Names of the game's Sonic Origins audio")
