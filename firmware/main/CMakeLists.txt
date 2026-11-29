idf_component_register(
    SRCS "main.c" "ui/ui.c" "ui/theme.c" "ui/branding.c" "ui/fonts/ui_font_12.c"
         "ui/fonts/ui_font_16.c" "ui/fonts/ui_font_24.c" "ui/fonts/ui_font_48.c"
         "ui/statusbar.c" "ui/list.c" "ui/pages/page_main.c"
         "ui/pages/page_detail.c" "ui/pages/tab_clock.c" "ui/pages/worldview.c" "ui/pages/tab_band.c"
         "ui/pages/tab_pota.c" "ui/pages/tab_dx.c" "ui/pages/tab_mesh.c" "ui/pages/tab_news.c"
         "ui/pages/page_settings.c" "ui/pages/page_wifi.c" "ui/pages/page_hwtest.c" "ui/pages/page_update.c"
    INCLUDE_DIRS "." "ui"
    REQUIRES board calc net ota store nvs_flash esp_app_format)
