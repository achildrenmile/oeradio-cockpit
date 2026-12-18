# esp32 is the ESP32 TouchDown. esp32s3 is the LilyGO T-Deck or, set in Kconfig, the ES3C35P.
idf_build_get_property(target IDF_TARGET)
if(target STREQUAL "esp32")
    set(sources "touchdown/board_touchdown.c" "board_math.c")
elseif(CONFIG_COCKPIT_BOARD_ES3C35P)
    set(sources "es3c35p/board_es3c35p.c" "board_math.c" "board_lvmem.c")
else()
    set(sources "board.c" "board_display.c" "board_input.c" "board_power.c" "board_math.c"
                "board_lvmem.c")
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "."
    REQUIRES lvgl
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_i2c esp_driver_ledc esp_lcd esp_adc
                  esp_timer)

if(NOT target STREQUAL "esp32")
    # LVGL calls the PSRAM allocator of board_lvmem.c; keep it when linking.
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-u lv_mem_init")
endif()
