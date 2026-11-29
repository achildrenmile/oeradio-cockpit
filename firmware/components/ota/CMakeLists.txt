idf_component_register(
    SRCS "ota.c" "ota_logic.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES net store json app_update esp_https_ota esp_http_client esp_app_format
                  esp_partition esp_timer mbedtls
    EMBED_TXTFILES "ota_pubkey.pem")
