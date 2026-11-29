#include "ota_logic.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "cJSON.h"

#define STAGE_FINAL 3

typedef struct {
    long major, minor, patch;
    long stage;  // alpha 0, beta 1, rc 2, final 3
    long stage_number;
    long commits;  // after the tag
} version_t;

static bool number(const char **text, long *out)
{
    if (!isdigit((unsigned char)**text)) {
        return false;
    }
    long value = 0;
    while (isdigit((unsigned char)**text)) {
        value = value * 10 + (**text - '0');
        if (value > 1000000) {
            return false;
        }
        (*text)++;
    }
    *out = value;
    return true;
}

static bool word(const char **text, const char *expected)
{
    const size_t length = strlen(expected);
    if (strncmp(*text, expected, length) != 0) {
        return false;
    }
    *text += length;
    return true;
}

static bool parse_version(const char *text, version_t *out)
{
    *out = (version_t){.stage = STAGE_FINAL};
    if (!number(&text, &out->major) || !word(&text, ".") || !number(&text, &out->minor) ||
        !word(&text, ".") || !number(&text, &out->patch)) {
        return false;
    }
    static const char *const stages[] = {"-alpha", "-beta", "-rc"};
    for (int i = 0; i < STAGE_FINAL; i++) {
        if (word(&text, stages[i])) {
            out->stage = i;
            if (word(&text, ".") && !number(&text, &out->stage_number)) {
                return false;
            }
            break;
        }
    }
    if (text[0] == '-' && isdigit((unsigned char)text[1])) {
        text++;
        if (!number(&text, &out->commits) || !word(&text, "-g") ||
            !isxdigit((unsigned char)*text)) {
            return false;
        }
        while (isxdigit((unsigned char)*text)) {
            text++;
        }
    }
    word(&text, "-dirty");
    return *text == '\0';
}

bool ota_version_compare(const char *a, const char *b, int *result)
{
    version_t x, y;
    if (!parse_version(a, &x) || !parse_version(b, &y)) {
        return false;
    }
    const long left[] = {x.major, x.minor, x.patch, x.stage, x.stage_number, x.commits};
    const long right[] = {y.major, y.minor, y.patch, y.stage, y.stage_number, y.commits};
    *result = 0;
    for (size_t i = 0; i < sizeof(left) / sizeof(left[0]); i++) {
        if (left[i] != right[i]) {
            *result = left[i] < right[i] ? -1 : 1;
            break;
        }
    }
    return true;
}

// Copies a string member that has to exist, fit and contain printable ASCII only.
static bool text_member(const cJSON *object, const char *name, char *out, size_t size)
{
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    if (!cJSON_IsString(item) || !item->valuestring[0] || strlen(item->valuestring) >= size) {
        return false;
    }
    for (const char *c = item->valuestring; *c; c++) {
        if (*c <= ' ' || *c > '~') {
            return false;
        }
    }
    strcpy(out, item->valuestring);
    return true;
}

static bool lower_hex(const char *text, size_t length)
{
    return strlen(text) == length && strspn(text, "0123456789abcdef") == length;
}

static bool read_release(const cJSON *entry, ota_release_t *out)
{
    const cJSON *size = cJSON_GetObjectItemCaseSensitive(entry, "size");
    int order;
    if (!text_member(entry, "version", out->version, sizeof(out->version)) ||
        !text_member(entry, "min_version", out->min_version, sizeof(out->min_version)) ||
        !text_member(entry, "url", out->url, sizeof(out->url)) ||
        !text_member(entry, "sha256", out->sha256, sizeof(out->sha256)) ||
        !text_member(entry, "sig", out->signature, sizeof(out->signature)) ||
        !cJSON_IsNumber(size) || size->valuedouble < 1 || size->valuedouble > 16 * 1024 * 1024) {
        return false;
    }
    out->size = (uint32_t)size->valuedouble;
    return lower_hex(out->sha256, 64) &&
           ota_version_compare(out->version, out->min_version, &order);
}

bool ota_manifest_parse(const char *json, size_t length, const char *board, ota_release_t *out)
{
    memset(out, 0, sizeof(*out));
    if (length > OTA_MANIFEST_MAX) {
        return false;
    }
    cJSON *root = cJSON_ParseWithLength(json, length);
    const cJSON *schema = cJSON_GetObjectItemCaseSensitive(root, "v");
    const cJSON *boards = cJSON_GetObjectItemCaseSensitive(root, "boards");
    const bool ok = cJSON_IsNumber(schema) && schema->valuedouble == 1 &&
                    read_release(cJSON_GetObjectItemCaseSensitive(boards, board), out);
    cJSON_Delete(root);
    return ok;
}

size_t ota_message(const char *board, const ota_release_t *release, char *out, size_t size)
{
    const int length = snprintf(out, size, "oeradio-cockpit-ota-1\n%s\n%s\n%s\n%u\n%s\n", board,
                                release->version, release->min_version, (unsigned)release->size,
                                release->sha256);
    return length > 0 && (size_t)length < size ? (size_t)length : 0;
}

ota_decision_t ota_decide(const char *installed, const ota_release_t *release)
{
    int order;
    if (!ota_version_compare(release->version, installed, &order) || order <= 0) {
        return OTA_NOT_NEWER;
    }
    if (ota_version_compare(installed, release->min_version, &order) && order < 0) {
        return OTA_NEEDS_USB;
    }
    return OTA_NEWER;
}
