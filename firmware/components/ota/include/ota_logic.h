// Update decisions without hardware: versions, manifest and the signed text.
// Pure C, also used by host tests.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OTA_VERSION_SIZE 32  // as in esp_app_desc_t
#define OTA_MANIFEST_MAX 4096
#define OTA_MESSAGE_MAX 256

typedef struct {
    char version[OTA_VERSION_SIZE];
    char min_version[OTA_VERSION_SIZE];  // older firmware has to be flashed over USB
    char url[200];
    char sha256[65];  // of the app image, lower case hex
    uint32_t size;    // of the app image in bytes
    char signature[128];  // base64 of the DER encoded ECDSA signature over ota_message()
} ota_release_t;

typedef enum { OTA_NOT_NEWER, OTA_NEWER, OTA_NEEDS_USB } ota_decision_t;

// Compares "X.Y.Z[-alpha|beta|rc[.N]][-N-g<hash>][-dirty]", the shape of "git describe".
// False if either text has another shape, e.g. a build without a version tag.
bool ota_version_compare(const char *a, const char *b, int *result);

// Reads the entry of "board" from a channel manifest. False if it is missing or invalid.
bool ota_manifest_parse(const char *json, size_t length, const char *board, ota_release_t *out);

// The text the release is signed over. Returns its length, 0 if it does not fit.
// tools/release builds the same text.
size_t ota_message(const char *board, const ota_release_t *release, char *out, size_t size);

ota_decision_t ota_decide(const char *installed, const ota_release_t *release);
