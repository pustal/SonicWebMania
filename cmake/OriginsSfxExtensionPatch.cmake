# Independent Origins SFX compatibility patch, with no submodule mutation.
# If the Origins audio balance patch is also enabled, extend its existing
# source overlay. Otherwise create our own copy of the engine source tree.
option(SWM_ORIGINS_SFX_EXTENSION_FIX "Resolve missing Origins OGG sound effects via WAV aliases" ON)
if(SWM_ORIGINS_SFX_EXTENSION_FIX)
    find_program(SWM_SFX_PATCH_EXECUTABLE patch REQUIRED)
    set(_sfx_patch "${SWM_ROOT}/patches/origins-sfx-extension.patch")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_sfx_patch}")
    if(SWM_ORIGINS_AUDIO_TEST_FIX AND DEFINED SWM_RSDK_OVERLAY)
        set(_sfx_overlay "${SWM_RSDK_OVERLAY}")
    else()
        set(_sfx_overlay "${CMAKE_BINARY_DIR}/rsdk-sfx-extension-overlay")
        file(GLOB_RECURSE _sfx_engine_sources CONFIGURE_DEPENDS "${SWM_RSDK_DIR}/RSDKv5/*")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_sfx_engine_sources})
        file(REMOVE_RECURSE "${_sfx_overlay}/RSDKv5")
        file(MAKE_DIRECTORY "${_sfx_overlay}")
        file(COPY "${SWM_RSDK_DIR}/RSDKv5" DESTINATION "${_sfx_overlay}")

        # The platform file has already created RetroEngine in the engine's
        # directory scope. Replace only its engine sources, not dependencies
        # or the port's launcher.
        get_target_property(_sfx_sources RetroEngine SOURCES)
        list(TRANSFORM _sfx_sources REPLACE "^RSDKv5/" "${_sfx_overlay}/RSDKv5/")
        set_property(TARGET RetroEngine PROPERTY SOURCES "${_sfx_sources}")
        target_include_directories(RetroEngine BEFORE PRIVATE "${_sfx_overlay}/RSDKv5")
    endif()
    execute_process(COMMAND "${SWM_SFX_PATCH_EXECUTABLE}" -p1 --batch --forward --fuzz=0 -i "${_sfx_patch}"
                    WORKING_DIRECTORY "${_sfx_overlay}"
                    RESULT_VARIABLE _sfx_patch_result OUTPUT_VARIABLE _sfx_patch_out ERROR_VARIABLE _sfx_patch_err)
    if(NOT _sfx_patch_result EQUAL 0)
        message(FATAL_ERROR "Origins SFX extension patch does not match the engine revision:\n${_sfx_patch_out}\n${_sfx_patch_err}")
    endif()
    message(STATUS "Using Origins SFX extension fallback")
endif()
