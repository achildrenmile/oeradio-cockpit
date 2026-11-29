// Signed updates over the air (ADR 0008). All functions are thread safe.
#pragma once

#include "ota_logic.h"

typedef enum {
    OTA_STATE_DISABLED,  // this build has no public key
    OTA_STATE_IDLE,      // not checked yet
    OTA_STATE_CHECKING,
    OTA_STATE_UP_TO_DATE,
    OTA_STATE_AVAILABLE,
    OTA_STATE_NEEDS_USB,
    OTA_STATE_CHECK_FAILED,
    OTA_STATE_DOWNLOADING,
    OTA_STATE_INSTALL_FAILED,
    OTA_STATE_RESTARTING,
} ota_state_t;

typedef struct {
    ota_state_t state;
    char version[OTA_VERSION_SIZE];  // the offered one, empty if there is none
    int percent;                     // while downloading
} ota_status_t;

// Starts the update task: confirms a freshly installed firmware once Wi-Fi and MQTT worked,
// then looks for updates now and every 24 hours.
void ota_start(void);
void ota_status_get(ota_status_t *out);
// Look now, e.g. after the channel changed.
void ota_check(void);
// Installs the offered release and restarts. Only call this after the user confirmed.
void ota_install(void);
