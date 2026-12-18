# Headless UI simulator: the real UI sources on LVGL, hardware and network stubbed.
# LVGL comes from managed_components (after "idf.py build") or -DLVGL_DIR=<path>,
# cJSON from ESP-IDF (IDF_PATH) or -DCJSON_DIR=<path>.
cmake_minimum_required(VERSION 3.16)
project(oeradio-cockpit-sim C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LVGL_DIR "${ROOT}/managed_components/lvgl__lvgl" CACHE PATH "LVGL 9 sources")
set(CJSON_DIR "$ENV{IDF_PATH}/components/json/cJSON" CACHE PATH "directory with cJSON.c")
if(NOT EXISTS "${LVGL_DIR}/lvgl.h" OR NOT EXISTS "${CJSON_DIR}/cJSON.c")
    message(FATAL_ERROR "Set LVGL_DIR and CJSON_DIR (or IDF_PATH)")
endif()

file(GLOB_RECURSE LVGL_SOURCES ${LVGL_DIR}/src/*.c)
add_library(lvgl STATIC ${LVGL_SOURCES})
target_include_directories(lvgl PUBLIC ${LVGL_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)

file(GLOB UI_SOURCES ${ROOT}/main/ui/*.c ${ROOT}/main/ui/pages/*.c ${ROOT}/main/ui/fonts/*.c)
set(C ${ROOT}/components)
add_executable(sim sim.c stubs.c ${UI_SOURCES}
    ${C}/calc/calc.c ${C}/store/parse.c ${C}/store/settings.c ${C}/store/text.c
    ${C}/board/board_math.c ${C}/ota/ota_logic.c ${CJSON_DIR}/cJSON.c)
target_include_directories(sim PRIVATE stubs ${ROOT}/main/ui ${C}/board ${C}/board/include
    ${C}/calc/include ${C}/store/include ${C}/net/include ${C}/ota/include ${CJSON_DIR})
set(BRANDING oeradio CACHE STRING "oeradio or generic")
if(BRANDING STREQUAL "generic")
    target_compile_definitions(sim PRIVATE CONFIG_COCKPIT_BRANDING_GENERIC=1)
endif()
set(BOARD tdeck CACHE STRING "tdeck, touchdown or es3c35p")
if(BOARD STREQUAL "touchdown")
    target_compile_definitions(sim PRIVATE CONFIG_IDF_TARGET_ESP32=1)
elseif(BOARD STREQUAL "es3c35p")
    target_compile_definitions(sim PRIVATE CONFIG_COCKPIT_BOARD_ES3C35P=1)
endif()
target_compile_options(sim PRIVATE -Wall -Wextra -Wno-unused-parameter -g
    -fsanitize=address,undefined -fno-sanitize-recover=all)
target_link_options(sim PRIVATE -fsanitize=address,undefined -Wl,--wrap=time)
target_link_libraries(sim lvgl m)
