cmake_minimum_required(VERSION 3.26)
project(dawnlight_mod CXX)

# The Dusklight version to build against: a release tag (e.g. "v1.5.0") or a commit SHA.
if (NOT DUSKLIGHT_VERSION)
    set(DUSKLIGHT_VERSION "v2.0.0")
endif ()

# Fetches the Dusklight sources into ./dusklight and provides DUSKLIGHT_DIR.
# Use -DDUSKLIGHT_DIR= to point at an existing Dusklight checkout.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/FetchDusklight.cmake")
add_subdirectory("${DUSKLIGHT_DIR}/sdk" dusklight-sdk EXCLUDE_FROM_ALL)

# Dawnlight's touch aim compatibility hooks mirror Dusklight's private touch-control ABI.
# Desktop Linux has no touch UI, so keep the private host headers out of that build.
set(DAWNLIGHT_PRIVATE_TOUCH_UI_HEADERS ON)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR
   (APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS" AND CMAKE_OSX_ARCHITECTURES STREQUAL "arm64") OR
   (WIN32 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$"))
    set(DAWNLIGHT_PRIVATE_TOUCH_UI_HEADERS OFF)
endif()

if(DAWNLIGHT_PRIVATE_TOUCH_UI_HEADERS)
    # Fetch only the matching UI headers; the mod resolves all host functions at runtime.
    include(FetchContent)
    FetchContent_Declare(dawnlight_rmlui_headers
        URL https://github.com/mikke89/RmlUi/archive/f9b8c9e2935d5df2c7dff2c190d3968e99b0c3dc.tar.gz
        URL_HASH SHA256=42b830abc2509a8c07cf02ba3313505de3a4642725654f489402022d8fefdd79
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        SOURCE_SUBDIR dawnlight-headers-only
    )
    FetchContent_Declare(dawnlight_sdl3_headers
        URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.10.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        SOURCE_SUBDIR dawnlight-headers-only
    )
    FetchContent_MakeAvailable(dawnlight_rmlui_headers dawnlight_sdl3_headers)
endif()

# Read version from mod.json automatically
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mod.json" MOD_JSON_CONTENT)
string(JSON DAWNLIGHT_VER GET "${MOD_JSON_CONTENT}" "version")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mod.json")
set_source_files_properties(src/mod.cpp src/update_service.cpp PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mod.json")

add_mod(dawnlight_mod
    FEATURES game webgpu
    SOURCES
        src/aim_hooks.cpp
        src/survivors_performance.cpp
        src/survivors_roundtable.cpp
        src/survivors_roundtable_props.cpp
        src/dual_wield.cpp
        src/collection_dual_wield.cpp
        src/collection_service.cpp
        src/bow_modes.cpp
        src/bow_fire_resource.cpp
        src/bullet_time.cpp
        src/enemy_slow_motion.cpp
        src/enemy_hard_mode.cpp
        src/boss_hard_mode.cpp
        src/cave_randomizer.cpp
        src/player_hard_mode.cpp
        src/enemy_spawner.cpp
        src/enemy_slow_motion/boss.cpp
        src/enemy_slow_motion/darknut.cpp
        src/enemy_slow_motion/bokoblin.cpp
        src/enemy_slow_motion/mini_freezard.cpp
        src/enemy_slow_motion/keese.cpp
        src/enemy_slow_motion/tektite.cpp
        src/enemy_slow_motion/gibdo.cpp
        src/enemy_slow_motion/goron.cpp
        src/enemy_slow_motion/staltroop.cpp
        src/enemy_slow_motion/aeralfos.cpp
        src/enemy_slow_motion/chilfos.cpp
        src/enemy_slow_motion/freezard.cpp
        src/enemy_slow_motion/stalchild.cpp
        src/enemy_slow_motion/bubble.cpp
        src/enemy_slow_motion/rat.cpp
        src/enemy_slow_motion/white_wolfos.cpp
        src/enemy_slow_motion/puppet.cpp
        src/enemy_slow_motion/bomskit.cpp
        src/enemy_slow_motion/stalhound.cpp
        src/enemy_slow_motion/fire_toadpoli.cpp
        src/enemy_slow_motion/bulblin.cpp
        src/enemy_slow_motion/lizalfos.cpp
        src/enemy_slow_motion/dodongo.cpp
        src/enemy_slow_motion/dynalfos.cpp
        src/enemy_slow_motion/skulltula.cpp
        src/enemy_slow_motion/baba_serpent.cpp
        src/enemy_slow_motion/big_baba.cpp
        src/enemy_slow_motion/deku_baba.cpp
        src/enemy_slow_motion/stalfos.cpp
        src/enemy_slow_motion/helmasaur.cpp
        src/enemy_slow_motion/kargarok.cpp
        src/enemy_slow_motion/guay.cpp
        src/enemy_slow_motion/armos.cpp
        src/enemy_slow_motion/chu.cpp
        src/enemy_slow_motion/baby_gohma.cpp
        src/enemy_slow_motion/young_gohma.cpp
        src/enemy_slow_motion/diababa_head.cpp
        src/enemy_slow_motion/blizzeta_ice.cpp
        src/enemy_slow_motion/zant_magic.cpp
        src/enemy_slow_motion/zant_mobile.cpp
        src/enemy_slow_motion/darkhammer_ball.cpp
        src/enemy_slow_motion/morpheel.cpp
        src/enemy_slow_motion/heroes_shade.cpp
        src/enemy_slow_motion/argorok.cpp
        src/enemy_slow_motion/stallord.cpp
        src/enemy_slow_motion/fyrus.cpp
        src/enemy_slow_motion/diababa.cpp
        src/enemy_slow_motion/armogohma.cpp
        src/enemy_slow_motion/puppet_zelda.cpp
        src/enemy_slow_motion/ganondorf.cpp
        src/enemy_slow_motion/king_bulblin.cpp
        src/enemy_slow_motion/ook_boomerang.cpp
        src/enemy_slow_motion/ook.cpp
        src/enemy_slow_motion/phantom_zant.cpp
        src/enemy_slow_motion/death_sword.cpp
        src/enemy_slow_motion/blizzeta.cpp
        src/enemy_slow_motion/beast_ganon.cpp
        src/enemy_slow_motion/zant.cpp
        src/enemy_slow_motion/skull_kid.cpp
        src/enemy_slow_motion/deku_toad.cpp
        src/enemy_slow_motion/toado.cpp
        src/enemy_slow_motion/darkhammer.cpp
        src/enemy_slow_motion/dangoro.cpp
        src/hud_fade.cpp
        src/epona_spurs_hud.cpp
        src/combat_meter.cpp
        src/gale_counter.cpp
        src/config.cpp
        src/progression.cpp
        src/deferred_features.cpp
        src/enemy_scaling.cpp
        src/eye_movement.cpp
        src/fierce_deity.cpp
        src/fierce_deity_hud.cpp
        src/kh2_hud_compat.cpp
        src/fierce_deity_visual.cpp
        src/fierce_deity_eye_bloom.cpp
        src/fierce_deity_veil.cpp
        src/great_spin_projectile.cpp
        src/item_integrity.cpp
        src/item_slot_hooks.cpp
        src/jump_hooks.cpp
        src/glider_bmd.cpp
        src/glider_visual.cpp
        src/glider_reward.cpp
        src/glider_reward_icon.cpp
        src/manual_shield_hooks.cpp
        src/mod.cpp
        src/model_overlays.cpp
        src/new_save_modes.cpp
        src/survivors.cpp
        src/survivors_freeze_diagnostics.cpp
        src/survivors_title_logo.cpp
        src/survivors_enemy_hud.cpp
        src/survivors_integrity.cpp
        src/clear_timer.cpp
        src/cave_boss_visits.cpp
        src/boss_portal_symbols.cpp
        src/boss_portal_mirrors.cpp
        src/heroes_shade_encounter.cpp
        src/save_compat.cpp
        src/save_state.cpp
        src/stamina.cpp
        src/twilit_stamina.cpp
        src/touch_buttons.cpp
        src/ui.cpp
        src/update_service.cpp
    MOD_JSON mod.json
    RES_DIR res
)

# The native mod inventory header depends on the host's header-only JSON types.
include(FetchContent)
FetchContent_Declare(dawnlight_json_headers
    URL https://github.com/nlohmann/json/archive/refs/tags/v3.12.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    SOURCE_SUBDIR dawnlight-headers-only
)
FetchContent_MakeAvailable(dawnlight_json_headers)
set_property(SOURCE src/survivors_integrity.cpp APPEND PROPERTY INCLUDE_DIRECTORIES
    "${DUSKLIGHT_DIR}/src" "${dawnlight_json_headers_SOURCE_DIR}/include")

target_include_directories(dawnlight_mod PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_definitions(dawnlight_mod PRIVATE DAWNLIGHT_VERSION="${DAWNLIGHT_VER}")

# Cross-mod Z-slot, KH2 gauge and TE stamina guards read live ConfigVars on every platform.
# Keep private host headers scoped to these sources on non-touch builds.
set_property(SOURCE src/item_slot_hooks.cpp src/kh2_hud_compat.cpp src/twilit_stamina.cpp src/survivors.cpp src/survivors_enemy_hud.cpp APPEND PROPERTY
    INCLUDE_DIRECTORIES "${DUSKLIGHT_DIR}/src")

if(DAWNLIGHT_PRIVATE_TOUCH_UI_HEADERS)
    target_include_directories(dawnlight_mod PRIVATE
        "${DUSKLIGHT_DIR}/src"
        "${dawnlight_rmlui_headers_SOURCE_DIR}/Include"
        "${dawnlight_sdl3_headers_SOURCE_DIR}/include"
    )
endif()

# Include optional diagnostics; the persistent Performance Logs setting defaults Off.
option(DAWNLIGHT_FREEZE_DIAGNOSTICS "Include optional Survivors Performance Logs" ON)
if(DAWNLIGHT_FREEZE_DIAGNOSTICS)
    execute_process(COMMAND git rev-parse --short=12 HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE DAWNLIGHT_DIAGNOSTIC_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT DAWNLIGHT_DIAGNOSTIC_REVISION MATCHES "^[0-9a-f]+$")
        set(DAWNLIGHT_DIAGNOSTIC_REVISION "unknown")
    endif()
    set(DAWNLIGHT_DIAGNOSTIC_BUILD "$ENV{GITHUB_RUN_NUMBER}")
    if(NOT DAWNLIGHT_DIAGNOSTIC_BUILD MATCHES "^[0-9]+$")
        set(DAWNLIGHT_DIAGNOSTIC_BUILD "local")
    endif()
    target_compile_definitions(dawnlight_mod PRIVATE DAWNLIGHT_FREEZE_DIAGNOSTICS=1
        DAWNLIGHT_DIAGNOSTIC_REVISION="${DAWNLIGHT_DIAGNOSTIC_REVISION}"
        DAWNLIGHT_DIAGNOSTIC_BUILD="${DAWNLIGHT_DIAGNOSTIC_BUILD}")
endif()

# Only the diagnostic branch opts in automatically. Main, tags and local builds stay off.
option(DAWNLIGHT_VERTEX_PROBE "Measure Android Aurora frame boundaries" OFF)
if(ANDROID AND CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
    if(DAWNLIGHT_VERTEX_PROBE OR "$ENV{GITHUB_HEAD_REF}" STREQUAL "diagnose-android-vertex"
            OR "$ENV{GITHUB_REF}" STREQUAL "refs/heads/diagnose-android-vertex")
        target_sources(dawnlight_mod PRIVATE src/vertex_probe.cpp)
        target_compile_definitions(dawnlight_mod PRIVATE DAWNLIGHT_VERTEX_PROBE=1)
        message(STATUS "Dawnlight Android vertex probe enabled")
    endif()
endif()
