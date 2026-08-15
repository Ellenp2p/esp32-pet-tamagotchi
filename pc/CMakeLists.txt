cmake_minimum_required(VERSION 3.16)

project(esp32-pet-pc LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Paths (relative to this file, i.e. pc/).
# ---------------------------------------------------------------------------
set(ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
set(LVGL_DIR "${ROOT_DIR}/managed_components/lvgl__lvgl")
set(CJSON_DIR "${ROOT_DIR}/managed_components/espressif__cjson/cJSON")

# ---------------------------------------------------------------------------
# SDL2 (desktop dev package). Override SDL2_DIR to point at your install.
# ---------------------------------------------------------------------------
set(SDL2_DIR "C:/SDL2/SDL2-2.30.9/cmake" CACHE PATH "Path to the SDL2 cmake config dir")
find_package(SDL2 CONFIG REQUIRED)

# ---------------------------------------------------------------------------
# LVGL (same source tree the ESP32 build uses; desktop config via lv_conf.h).
# ---------------------------------------------------------------------------
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/lv_conf.h" CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
add_subdirectory(${LVGL_DIR} lvgl_build)

# The built-in SDL driver is compiled inside the lvgl target when
# LV_USE_SDL is on, so lvgl itself needs SDL2 headers + library.
target_include_directories(lvgl PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(lvgl PRIVATE SDL2::SDL2)

# ---------------------------------------------------------------------------
# Shared application sources (compiled for BOTH esp32 and desktop).
# ---------------------------------------------------------------------------
set(SHARED_SOURCES
    ${ROOT_DIR}/main/app/pet_state.cpp
    ${ROOT_DIR}/main/app/pet_meta.cpp
    ${ROOT_DIR}/main/app/pet_save.cpp
    ${ROOT_DIR}/main/app/pet_pages.cpp
    ${ROOT_DIR}/main/app/pet_ui.cpp
    ${ROOT_DIR}/main/app/pet_game_whack.cpp
    ${ROOT_DIR}/main/app/pet_game_sequence.cpp
    ${ROOT_DIR}/main/app/pet_game_gacha.cpp
    ${ROOT_DIR}/main/app/pet_idle_events.cpp
    ${ROOT_DIR}/main/app/pet_ai_usage.cpp
    ${ROOT_DIR}/main/app/ui_main_task.cpp
    ${ROOT_DIR}/main/app/util/clock_util.cpp
    ${ROOT_DIR}/main/app/ui_font.cpp
)

set(PC_SOURCES
    main_pc.cpp
    sdl_lvgl.cpp
    plat_pc.cpp
    stubs/app/wifi_manager.cpp
    stubs/app/screen_power.cpp
    stubs/app/ble_pet.cpp
    stubs/app/util/HttpClient.cpp
)

# ---------------------------------------------------------------------------
# App executable. Include order matters: pc/stubs shadows ESP32-only headers.
# ---------------------------------------------------------------------------
add_executable(esp32_pet_pc ${SHARED_SOURCES} ${PC_SOURCES})

target_include_directories(esp32_pet_pc PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/stubs          # must come first (stub headers)
    ${ROOT_DIR}/main/plat
    ${ROOT_DIR}/main/app
    ${ROOT_DIR}/main/app/util
    ${ROOT_DIR}/main
    ${CJSON_DIR}
    ${LVGL_DIR}
    ${LVGL_DIR}/src
)

# cJSON.c is C; keep it that way.
set_source_files_properties(${CJSON_DIR}/cJSON.c PROPERTIES LANGUAGE C)
target_sources(esp32_pet_pc PRIVATE ${CJSON_DIR}/cJSON.c)

target_link_libraries(esp32_pet_pc PRIVATE
    lvgl
    SDL2::SDL2
    SDL2::SDL2main
)

target_compile_definitions(esp32_pet_pc PRIVATE
    LV_CONF_INCLUDE_SIMPLE
)

if(MSVC)
    target_compile_options(esp32_pet_pc PRIVATE /utf-8 /W3)
endif()
