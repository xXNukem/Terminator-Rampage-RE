cmake_minimum_required(VERSION 3.21)
project(TerminatorRampageRE VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(VORTEX_ENABLE_GPU "Enable Vortex GPU scenes with CPU fallback" ON)
option(TR_INSTALLED_VORTEX "Use an installed SDK including FM" OFF)
include(CTest)
include(FetchContent)
find_package(SDL3 3.4 CONFIG REQUIRED)
function(tr_vortex)
    set(BUILD_TESTING OFF)
    set(VORTEX_ENABLE_FM ON)
    set(VORTEX_ENABLE_SDL3 ON)
    if(TR_INSTALLED_VORTEX)
        set(components Core CPU Audio AudioSDL PresentationSDL InputSDL)
        if(VORTEX_ENABLE_GPU)
            list(APPEND components GPU)
        endif()
        find_package(Vortex CONFIG REQUIRED COMPONENTS ${components})
        if(NOT Vortex_HAS_FM)
            message(FATAL_ERROR "Vortex SDK requires VORTEX_ENABLE_FM")
        endif()
    else()
        # A local override must already provide the regional sampling API.
        # Only the private build-tree download receives the release patch.
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        find_package(Git REQUIRED)
        set(VORTEX_BUILD_GPU_DEMO OFF)
        FetchContent_Declare(vortex
            URL https://codeload.github.com/xXNukem/Vortex-Engine/tar.gz/245890276b11dd48d41ebc4d2e53c519c121b4e8
            URL_HASH SHA256=1d4ce3a993b2c48ec7ea568deea893b95bc478509098799635dd45eb741cd6b4
            PATCH_COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=<SOURCE_DIR>/.."
                "${GIT_EXECUTABLE}" apply --no-index "${PROJECT_SOURCE_DIR}/packaging/vortex.patch")
        FetchContent_MakeAvailable(vortex)
        if(NOT EXISTS "${vortex_SOURCE_DIR}/include/vortex/render/first_person/regional_sampling.h" OR
           NOT EXISTS "${vortex_SOURCE_DIR}/include/vortex/render/first_person/sprites/indexed_image_cache.h")
            message(FATAL_ERROR "Vortex needs the indexed image cache and regional sampling. Use a fresh build without a source override.")
        endif()
        set(logo_root "${vortex_SOURCE_DIR}" PARENT_SCOPE)
    endif()
endfunction()
tr_vortex()
add_library(rampage STATIC)
add_subdirectory(src)
target_include_directories(rampage PUBLIC src)
target_link_libraries(rampage PUBLIC Vortex::Core Vortex::CPU Vortex::Audio Vortex::AudioSDL
    Vortex::InputSDL Vortex::PresentationSDL SDL3::SDL3)
if(VORTEX_ENABLE_GPU)
    target_link_libraries(rampage PUBLIC Vortex::GPU)
    target_compile_definitions(rampage PUBLIC TR_GPU)
endif()
if(MSVC)
    target_compile_options(rampage PUBLIC /W4 /permissive- /utf-8)
else()
    target_compile_options(rampage PUBLIC -Wall -Wextra -Wpedantic)
endif()
# Keep the verified engine artwork in the executable, independent of the
# working directory. Installed SDK builds can provide the same PNG explicitly.
if(TR_INSTALLED_VORTEX)
    set(logo_root "${PROJECT_SOURCE_DIR}/../VortexEngine")
endif()
set(TR_VORTEX_LOGO "${logo_root}/docs/images/vortex-engine-logo.png"
    CACHE FILEPATH "Official Vortex Engine logo")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TR_VORTEX_LOGO}")
set(tr_icon "${PROJECT_SOURCE_DIR}/packaging/icons/Rampage128.png")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${tr_icon}")
file(READ "${tr_icon}" TR_ICON_HEX HEX)
file(READ "${TR_VORTEX_LOGO}" TR_LOGO_HEX HEX)
foreach(asset IN ITEMS ICON LOGO)
    string(REGEX REPLACE "(..)" "0x\\1," TR_${asset}_BYTES "${TR_${asset}_HEX}")
    # Break long lines for MSVC.
    string(REGEX REPLACE "(0x..,0x..,0x..,0x..,0x..,0x..,0x..,0x..,)" "\\1\n" TR_${asset}_BYTES "${TR_${asset}_BYTES}")
endforeach()
configure_file(src/cinema/vortex_logo.h.in generated/vortex_logo.h @ONLY)
target_include_directories(rampage PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
add_executable(TerminatorRampageRE MACOSX_BUNDLE src/main.cpp)
target_link_libraries(TerminatorRampageRE PRIVATE rampage)
if(WIN32)
    enable_language(RC)
    target_sources(TerminatorRampageRE PRIVATE packaging/icon.rc)
    target_include_directories(TerminatorRampageRE PRIVATE packaging)
elseif(APPLE)
    target_sources(TerminatorRampageRE PRIVATE packaging/icons/Rampage.icns)
    set_source_files_properties(packaging/icons/Rampage.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(TerminatorRampageRE PROPERTIES MACOSX_BUNDLE_ICON_FILE Rampage.icns)
endif()
set_target_properties(TerminatorRampageRE PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_NAME "The Terminator: Rampage RE"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.vortex.TerminatorRampageRE")
function(tr_tool name source)
    add_executable(${name} EXCLUDE_FROM_ALL "${source}")
    target_link_libraries(${name} PRIVATE rampage)
endfunction()

tr_tool(tr_art tools/art.cpp)
if(BUILD_TESTING)
    set(TR_TEST_DATA_DIR "$ENV{HOME}/Desktop/RAMPAGE" CACHE PATH "Private original installation for integration tests")
    add_executable(tr_tests
        tests/art.cpp
        tests/audio.cpp
        tests/branding.cpp
        tests/campaign.cpp
        tests/encounters.cpp
        tests/fidelity.cpp
        tests/gallery.cpp
        tests/hud.cpp
        tests/indexed.cpp
        tests/levels.cpp
        tests/main.cpp
        tests/materials.cpp
        tests/plane_sampling.cpp
        tests/preferences.cpp
        tests/replay.cpp
        tests/save.cpp
        tests/session.cpp
        tests/sprite_sampling.cpp
        tests/table.cpp
        tests/visual.cpp
        tests/wall_sampling.cpp
    )
    target_link_libraries(tr_tests PRIVATE rampage)
    tr_tool(tr_hud_compare tools/tr005/hud/replay.cpp)
    tr_tool(tr_viewpoints tools/tr005/viewpoints.cpp)
    add_test(NAME malformed COMMAND tr_tests malformed)
    add_test(NAME preferences COMMAND tr_tests preferences)
    if(IS_DIRECTORY "${TR_TEST_DATA_DIR}")
        foreach(test data branding levels table indexed plane_sampling wall_sampling sprite_sampling materials art hud visual audio films gallery save game fidelity encounters campaign normal hard settings session replay)
            add_test(NAME ${test} COMMAND tr_tests ${test} "${TR_TEST_DATA_DIR}")
            if(NOT test MATCHES "^(branding|indexed|sprite_sampling|materials)$")
                set_tests_properties(${test} PROPERTIES ENVIRONMENT "SDL_AUDIO_DRIVER=dummy;SDL_VIDEO_DRIVER=dummy")
            endif()
        endforeach()
        add_test(NAME render COMMAND TerminatorRampageRE --data-dir "${TR_TEST_DATA_DIR}" --headless --validate-scenes --renderer cpu)
    endif()
endif()
if(APPLE AND BUILD_TESTING)
    if(VORTEX_ENABLE_GPU)
        tr_tool(tr_world_compare tools/tr004/compare.cpp)
        tr_tool(tr_world_pairs tools/tr005/visual.cpp)
    endif()
    enable_language(OBJCXX)
    add_executable(tr_controls MACOSX_BUNDLE EXCLUDE_FROM_ALL tests/controls.mm)
    target_link_libraries(tr_controls PRIVATE rampage "-framework Cocoa")
    set_target_properties(tr_controls PROPERTIES OBJCXX_STANDARD 17)
endif()
tr_tool(tr_contacts tools/contacts.cpp)

if(BUILD_TESTING)
    tr_tool(tr_ui_review tools/ui001/review.cpp)
endif()

if(WIN32)
    foreach(target TerminatorRampageRE tr_tests tr_art tr_hud_compare tr_viewpoints tr_contacts tr_ui_review)
        if(TARGET ${target})
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${target}>
                    $<TARGET_FILE_DIR:${target}> COMMAND_EXPAND_LISTS)
        endif()
    endforeach()
endif()
