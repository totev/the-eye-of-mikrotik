cmake_minimum_required(VERSION 3.16)
project(router_dash_sim C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Build LVGL from the same managed_components copy the firmware uses.
# LV_BUILD_CONF_PATH points at the host-only config (SDL on, no Kconfig).
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# Prefer the ESP-IDF-managed copy (dependencies.lock: lvgl/lvgl 9.3.0).
# managed_components/ is gitignored, so a clean checkout has none. Fall
# back to a pinned, SHA-256-verified tarball of the same release, so
# `make sim-shot` works headless in CI without an IDF install. The hash
# was verified against the managed copy (identical lv_version.h).
# Override with -DSIM_LVGL_SOURCE_DIR=<dir> to use a local LVGL checkout.
set(SIM_LVGL_SOURCE_DIR "" CACHE PATH "Local LVGL source dir (optional)")
if(SIM_LVGL_SOURCE_DIR AND EXISTS "${SIM_LVGL_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory(${SIM_LVGL_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/lvgl)
elseif(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../managed_components/lvgl__lvgl/CMakeLists.txt)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../managed_components/lvgl__lvgl ${CMAKE_CURRENT_BINARY_DIR}/lvgl)
else()
    include(FetchContent)
    FetchContent_Declare(lvgl
        URL https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v9.3.0
        URL_HASH SHA256=4933becfd3603b29158a5d04138139582836ef2bc17beb6c39dccda9cb0d32e7)
    FetchContent_MakeAvailable(lvgl)
endif()

find_package(SDL2 REQUIRED)
# lv_sdl_window.c includes <SDL2/SDL.h>; propagate the include/link to LVGL itself.
target_link_libraries(lvgl PUBLIC SDL2::SDL2)

# Host-safe sources only: no HAL, Wi-Fi, MikroTik client, or FreeRTOS.
add_executable(router_dash_sim
    main.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/data/mikrotik_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/data/mock_data.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/signal_processing.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/dashboard.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/wifi_status.c
    ${CMAKE_CURRENT_SOURCE_DIR}/wifi_status_stub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/fonts/lv_font_roboto_42_ascii.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/fonts/lv_font_roboto_22_ascii.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/fonts/lv_font_roboto_26_ascii.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/fonts/lv_font_roboto_20_ascii.c
)

target_include_directories(router_dash_sim PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(router_dash_sim PRIVATE lvgl SDL2::SDL2 m)
