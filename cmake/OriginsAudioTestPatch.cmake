# Test patch applied to a private source overlay, never to the git submodule.
# The pinned engine's dependency tree is still used by its own CMake project.
option(SWM_ORIGINS_AUDIO_TEST_FIX "Experimental Origins cue gains and stereo SFX" ON)
if(SWM_ORIGINS_AUDIO_TEST_FIX)
    find_program(SWM_PATCH_EXECUTABLE patch REQUIRED)
    set(SWM_RSDK_OVERLAY "${CMAKE_CURRENT_BINARY_DIR}/rsdk-origins-overlay")
    set(_patch "${SWM_ROOT}/patches/origins-audio-balance.patch")
    set(_gain "${SWM_ROOT}/patches/OriginsGain.hpp")
    file(GLOB_RECURSE _engine_sources CONFIGURE_DEPENDS "${SWM_RSDK_DIR}/RSDKv5/*")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_patch}" "${_gain}" ${_engine_sources})
    file(REMOVE_RECURSE "${SWM_RSDK_OVERLAY}/RSDKv5")
    file(MAKE_DIRECTORY "${SWM_RSDK_OVERLAY}")
    file(COPY "${SWM_RSDK_DIR}/RSDKv5" DESTINATION "${SWM_RSDK_OVERLAY}")
    configure_file("${_gain}" "${SWM_RSDK_OVERLAY}/RSDKv5/RSDK/Audio/OriginsGain.hpp" COPYONLY)
    execute_process(COMMAND "${SWM_PATCH_EXECUTABLE}" -p1 --batch --forward --fuzz=0 -i "${_patch}"
                    WORKING_DIRECTORY "${SWM_RSDK_OVERLAY}"
                    RESULT_VARIABLE _patch_result OUTPUT_VARIABLE _patch_out ERROR_VARIABLE _patch_err)
    if(NOT _patch_result EQUAL 0)
        message(FATAL_ERROR "Origins test patch does not match the engine revision:\n${_patch_out}\n${_patch_err}")
    endif()
    message(STATUS "Using experimental Origins audio source overlay")
endif()
