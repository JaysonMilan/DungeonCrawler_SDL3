cmake_minimum_required(VERSION 3.20)
project(DungeonCrawlerSDL3 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Choose build type" FORCE)
endif()

if(MSVC)
    add_compile_options(/W4 /WX- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    list(APPEND CMAKE_VS_GLOBALS "VcpkgApplocalDeps=false")
endif()

# ============================================================================
# Dependencies
# ============================================================================

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()

if(WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(VCPKG_HINTS
        "C:/vcpkg/installed/x64-windows"
        "$ENV{USERPROFILE}/vcpkg/installed/x64-windows"
    )
    foreach(VCPKG_PATH ${VCPKG_HINTS})
        if(EXISTS "${VCPKG_PATH}")
            list(APPEND CMAKE_PREFIX_PATH "${VCPKG_PATH}")
        endif()
    endforeach()
endif()

find_package(SDL3 REQUIRED CONFIG)
find_package(SDL3_image REQUIRED CONFIG)
find_package(SDL3_ttf REQUIRED CONFIG)

include(FetchContent)
FetchContent_Declare(
    EnTT
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG v3.13.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(EnTT)

# dr_mp3 for MP3 decoding (arrow_shot.mp3)
set(AUDIO_DECODER_DIR ${CMAKE_BINARY_DIR}/third_party/audio)
file(MAKE_DIRECTORY ${AUDIO_DECODER_DIR})
if(NOT EXISTS ${AUDIO_DECODER_DIR}/dr_mp3.h)
    message(STATUS "Downloading dr_mp3.h")
    file(DOWNLOAD
        "https://raw.githubusercontent.com/mackron/dr_libs/master/dr_mp3.h"
        ${AUDIO_DECODER_DIR}/dr_mp3.h
        SHOW_PROGRESS
        TLS_VERIFY ON)
endif()

# ============================================================================
# Source Files
# ============================================================================

set(SOURCES
    src/main.cpp
    src/Core/Application.cpp
    src/Utils/TextureLoader.cpp
    src/Audio/AudioSystem.cpp
)

set(HEADERS
    src/Core/Application.h
    src/Core/RAII_SDL.h
    src/Utils/Constants.h
    src/Utils/TextureLoader.h
    src/Utils/LevelLoader.h
    src/Components/Core.h
    src/Components/SpriteComponents.h
    src/Components/Tags.h
    src/Components/GameState.h
    src/Entities/EntityFactory.h
    src/Systems/InputSystem.h
    src/Systems/MovementSystem.h
    src/Systems/EnemyAISystem.h
    src/Systems/WeaponSystem.h
    src/Systems/ProjectileSystem.h
    src/Systems/ItemSystem.h
    src/Systems/AnimationSystem.h
    src/Systems/DamageTextSystem.h
    src/Systems/RenderSystem.h
    src/Systems/HUDSystem.h
    src/Audio/AudioSystem.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${AUDIO_DECODER_DIR}
)

if(MSVC)
    set_source_files_properties(src/Audio/AudioSystem.cpp PROPERTIES
        COMPILE_FLAGS "/W1 /wd4244 /wd4245 /wd4267 /wd4456 /wd4457 /wd4701 /wd4703")
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
    EnTT::EnTT
)

# ============================================================================
# Asset copying
# ============================================================================

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/levels
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/levels
    COMMENT "Copying assets and levels"
)

if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3_image::SDL3_image>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying SDL3 DLLs"
    )

    find_file(LIBPNG_DLL NAMES libpng16.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(ZLIB_DLL NAMES zlib1.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(FREETYPE_DLL NAMES freetype.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(BROTLI_COMMON_DLL NAMES brotlicommon.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(BROTLI_DEC_DLL NAMES brotlidec.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(BZ2_DLL NAMES bz2.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)
    find_file(HARFBUZZ_DLL NAMES harfbuzz.dll PATHS ENV VCPKG_ROOT PATH_SUFFIXES installed/x64-windows/bin)

    set(EXTRA_DLLS ${LIBPNG_DLL} ${ZLIB_DLL} ${FREETYPE_DLL}
                   ${BROTLI_COMMON_DLL} ${BROTLI_DEC_DLL} ${BZ2_DLL} ${HARFBUZZ_DLL})
    foreach(DLL ${EXTRA_DLLS})
        if(DLL)
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DLL}" $<TARGET_FILE_DIR:${PROJECT_NAME}>
            )
        endif()
    endforeach()
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets DESTINATION bin)
install(DIRECTORY ${CMAKE_SOURCE_DIR}/levels DESTINATION bin)

message(STATUS "============================================")
message(STATUS "  Dungeon Crawler SDL3 Configuration")
message(STATUS "  Build type:   ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "============================================")
