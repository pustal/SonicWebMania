# Sonic 3 & Knuckles in the Plus menu's Games page, with no submodule mutation:
# patches/sonic3-game.patch adds the game after Sonic 2 and accepts its Sonic
# Origins pack (an RSDKv5U pack, retro/sonic3-origins.rsdk) and its Sonic Origins
# audio files to the converter. Applied to the
# engine source overlay the Origins SFX patch made, or to an overlay of its own.
find_program(SWM_S3K_PATCH_EXECUTABLE patch REQUIRED)
set(_s3k_patch "${SWM_ROOT}/patches/sonic3-game.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_s3k_patch}")
if(DEFINED _sfx_overlay)
    set(_s3k_overlay "${_sfx_overlay}")
else()
    set(_s3k_overlay "${CMAKE_BINARY_DIR}/rsdk-sonic3-overlay")
    file(GLOB_RECURSE _s3k_engine_sources CONFIGURE_DEPENDS "${SWM_RSDK_DIR}/RSDKv5/*")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_s3k_engine_sources})
    file(REMOVE_RECURSE "${_s3k_overlay}/RSDKv5")
    file(MAKE_DIRECTORY "${_s3k_overlay}")
    file(COPY "${SWM_RSDK_DIR}/RSDKv5" DESTINATION "${_s3k_overlay}")
    get_target_property(_s3k_sources RetroEngine SOURCES)
    list(TRANSFORM _s3k_sources REPLACE "^RSDKv5/" "${_s3k_overlay}/RSDKv5/")
    set_property(TARGET RetroEngine PROPERTY SOURCES "${_s3k_sources}")
    target_include_directories(RetroEngine BEFORE PRIVATE "${_s3k_overlay}/RSDKv5")
endif()
execute_process(COMMAND "${SWM_S3K_PATCH_EXECUTABLE}" -p1 --batch --forward --fuzz=0 -i "${_s3k_patch}"
                WORKING_DIRECTORY "${_s3k_overlay}"
                RESULT_VARIABLE _s3k_patch_result OUTPUT_VARIABLE _s3k_patch_out ERROR_VARIABLE _s3k_patch_err)
if(NOT _s3k_patch_result EQUAL 0)
    message(FATAL_ERROR "Sonic 3 & Knuckles game patch does not match the engine revision:\n${_s3k_patch_out}\n${_s3k_patch_err}")
endif()
# Decoded sound effects kept between scenes (patches/OriginsSfxCache.hpp), and SWM_PreloadEffect for the next scene's.
set(_s3k_cache "${SWM_ROOT}/patches/OriginsSfxCache.hpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_s3k_cache}")
configure_file("${_s3k_cache}" "${_s3k_overlay}/RSDKv5/RSDK/Audio/OriginsSfxCache.hpp" COPYONLY)
file(READ "${_s3k_overlay}/RSDKv5/RSDK/Audio/Audio.cpp" _s3k_audio)
set(_s3k_decode "&& Hca::DecodeEffect(file.data(), info.fileSize, &samples, &stereo))")
string(FIND "${_s3k_audio}" "${_s3k_decode}" _s3k_at)
if(_s3k_at EQUAL -1)
    # Without the Origins audio overlay (SWM_ORIGINS_AUDIO_TEST_FIX): no cache.
    message(STATUS "Sonic 3 & Knuckles without the sound effect cache")
    string(APPEND _s3k_audio "\nvoid SWM_PreloadEffect(const char *) {}\n")
else()
string(REPLACE "#include \"HcaAudio.cpp\"\n" "#include \"HcaAudio.cpp\"\n#include \"OriginsSfxCache.hpp\"\n" _s3k_audio "${_s3k_audio}")
string(REPLACE "${_s3k_decode}"
               "&& SWMSfxCache::Decode(file.data(), (uint32)info.fileSize, &samples, &stereo, Hca::DecodeEffect))"
               _s3k_audio "${_s3k_audio}")
# A looped effect repeats where its file says: Sonic Origins ignores the scripts' loop points, and one can lie
# behind the end of its sound, which would read past the samples.
set(_s3k_loop_store "originsStereoSfx[slot] = stereo;")
set(_s3k_loop_reset "originsStereoSfx[slot] = false;")
set(_s3k_loop_play "    if (loopPoint >= 2)\n        channels[slot].loop = loopPoint;")
foreach(_s3k_text IN ITEMS "${_s3k_loop_store}" "${_s3k_loop_reset}" "${_s3k_loop_play}")
    string(FIND "${_s3k_audio}" "${_s3k_text}" _s3k_at)
    if(_s3k_at EQUAL -1)
        message(FATAL_ERROR "The engine's Audio.cpp has changed: no place for the effects' loop points")
    endif()
endforeach()
string(REPLACE "${_s3k_loop_store}"
               "${_s3k_loop_store}\n                SWM_ReadSfxLoop(file.data(), (uint32)info.fileSize, sfxLoops[slot]);"
               _s3k_audio "${_s3k_audio}")
string(REPLACE "${_s3k_loop_reset}" "${_s3k_loop_reset}\n        sfxLoops[slot] = SfxLoop();" _s3k_audio "${_s3k_audio}")
string(REPLACE "${_s3k_loop_play}"
               "    if (loopPoint && sfxLoops[sfx].end > sfxLoops[sfx].start) {
        channels[slot].loop         = sfxLoops[sfx].start;
        channels[slot].sampleLength = sfxLoops[sfx].end;
    }
    else if (loopPoint >= 2)
        channels[slot].loop = loopPoint;"
               _s3k_audio "${_s3k_audio}")
string(REPLACE "#include \"OriginsSfxCache.hpp\"\n" [==[#include "OriginsSfxCache.hpp"

/** Where a looped effect repeats, in the mixer's samples; none where the end is 0. */
struct SfxLoop {
    uint32 start = 0, end = 0;
};
static SfxLoop sfxLoops[SFX_COUNT];
static void SWM_ReadSfxLoop(const uint8 *data, uint32 size, SfxLoop &loop)
{
    RSDK::Hca::Decoder decoder;
    clHCA_stInfo info;
    loop = SfxLoop();
    if (!RSDK::Hca::ReadHeader(decoder.hca, data, size, &info) || !info.loopEnabled || info.loopStartSample >= info.loopEndSample
        || info.loopEndSample > info.sampleCount)
        return;
    loop.start = (uint32)((uint64)info.loopStartSample * AUDIO_FREQUENCY / info.samplingRate);
    loop.end   = (uint32)((uint64)info.loopEndSample * AUDIO_FREQUENCY / info.samplingRate);
}
]==] _s3k_audio "${_s3k_audio}")
string(REPLACE "\nvoid RSDK::LoadSfxToSlot(" [==[

#if RETRO_USE_PLUS
/** Decodes an effect a later scene will load into the cache. */
void SWM_PreloadEffect(const char *filename)
{
    FileInfo info;
    InitFileInfo(&info);
    char path[0x80];
    sprintf_s(path, sizeof(path), "Data/SoundFX/%s", filename);
    if (!LoadFile(&info, path, FMODE_RB))
        return;
    std::vector<uint8> file(info.fileSize > 8 ? info.fileSize : 0);
    std::vector<float> samples;
    bool32 stereo = false;
    if (!file.empty() && ReadBytes(&info, file.data(), info.fileSize) == (size_t)info.fileSize && Hca::IsHca(file.data(), info.fileSize))
        SWMSfxCache::Decode(file.data(), (uint32)info.fileSize, &samples, &stereo, Hca::DecodeEffect);
    CloseFile(&info);
}
#endif

void RSDK::LoadSfxToSlot(]==] _s3k_audio "${_s3k_audio}")
endif()
file(WRITE "${_s3k_overlay}/RSDKv5/RSDK/Audio/Audio.cpp" "${_s3k_audio}")
# Decoded sprite sheets kept between scenes (patches/SpriteSheetCache.hpp) while a game asks for it: SWM_KeepSpriteSheets.
set(_s3k_sheets "${SWM_ROOT}/patches/SpriteSheetCache.hpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_s3k_sheets}")
configure_file("${_s3k_sheets}" "${_s3k_overlay}/RSDKv5/RSDK/Graphics/SpriteSheetCache.hpp" COPYONLY)
file(READ "${_s3k_overlay}/RSDKv5/RSDK/Graphics/Sprite.cpp" _s3k_sprite)
set(_s3k_sheet_load "        image.pixels = surface->pixels;\n        image.Load(NULL, false);\n")
set(_s3k_sheet_func "uint16 RSDK::LoadSpriteSheet(")
foreach(_s3k_text IN ITEMS "${_s3k_sheet_load}" "${_s3k_sheet_func}")
    string(FIND "${_s3k_sprite}" "${_s3k_text}" _s3k_at)
    if(_s3k_at EQUAL -1)
        message(FATAL_ERROR "The engine's Sprite.cpp has changed: no place for the sprite sheet cache")
    endif()
endforeach()
string(REPLACE "${_s3k_sheet_load}"
               "        image.pixels = surface->pixels;\n        SWM_LoadSheetPixels(image);\n" _s3k_sprite "${_s3k_sprite}")
string(REPLACE "${_s3k_sheet_func}" [==[
#include "SpriteSheetCache.hpp"

void SWM_KeepSpriteSheets(bool keep) { SWMSheetCache::Enable(keep); }

// The rest of a sheet whose header is read, to image.pixels.
static void SWM_LoadSheetPixels(ImageGIF &image)
{
    if (!SWMSheetCache::Get().enabled || !image.pixels || image.info.fileSize <= 10) {
        image.Load(NULL, false);
        return;
    }
    std::vector<uint8> file(image.info.fileSize);
    Seek_Set(&image.info, 0);
    const bool read               = ReadBytes(&image.info, file.data(), image.info.fileSize) == (size_t)image.info.fileSize;
    const SWMSheetCache::Key key  = SWMSheetCache::KeyOf(file.data(), (uint32)file.size());
    const size_t size             = (size_t)image.width * image.height;
    if (read && SWMSheetCache::Find(key, image.pixels, size))
        return;
    Seek_Set(&image.info, 10); // behind the sizes, where the header's Load() stops
    if (image.Load(NULL, false) && read)
        SWMSheetCache::Keep(key, image.pixels, size);
}

// Unpacks a sheet for a later scene, if it is not kept yet.
void SWM_PreloadSpriteSheet(const char *filename)
{
    if (!SWMSheetCache::Get().enabled)
        return;
    char path[0x100];
    sprintf_s(path, sizeof(path), "Data/Sprites/%s", filename);
    ImageGIF image;
    InitFileInfo(&image.info);
    if (image.Load(path, true)) {
        std::vector<uint8> pixels((size_t)image.width * image.height);
        image.pixels = pixels.data();
        SWM_LoadSheetPixels(image);
    }
    image.pixels = NULL;
    image.Close();
}

uint16 RSDK::LoadSpriteSheet(]==] _s3k_sprite "${_s3k_sprite}")
file(WRITE "${_s3k_overlay}/RSDKv5/RSDK/Graphics/Sprite.cpp" "${_s3k_sprite}")
# Its Sonic Origins audio table (names only), named by the game logic's CMakeLists.txt; without it the converter
# leaves the game out.
set(_s3k_table_copy "${_s3k_overlay}/RSDKv5/RSDK/Plus/PlusOriginsTableSonic3.hpp")
if(EXISTS "${SWM_S3K_AUDIO_TABLE}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${SWM_S3K_AUDIO_TABLE}")
    configure_file("${SWM_S3K_AUDIO_TABLE}" "${_s3k_table_copy}" COPYONLY)
    message(STATUS "Sonic 3 & Knuckles listed in the Games page, with its Sonic Origins audio table")
else()
    file(REMOVE "${_s3k_table_copy}")
    message(STATUS "Sonic 3 & Knuckles listed in the Games page (no Sonic Origins audio table: its audio is not converted)")
endif()
