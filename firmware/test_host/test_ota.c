#include <string.h>

#include "check.h"
#include "ota_logic.h"

static int compare(const char *a, const char *b)
{
    int result = 0;
    CHECK(ota_version_compare(a, b, &result));
    return result;
}

static void test_versions(void)
{
    CHECK(compare("0.1.0", "0.1.0") == 0);
    CHECK(compare("0.2.0", "0.1.9") > 0);
    CHECK(compare("0.10.0", "0.9.0") > 0);
    CHECK(compare("1.0.0", "0.99.99") > 0);
    CHECK(compare("0.2.0-beta.1", "0.2.0") < 0);
    CHECK(compare("0.2.0-beta.2", "0.2.0-beta.1") > 0);
    CHECK(compare("0.2.0-rc.1", "0.2.0-beta.9") > 0);
    CHECK(compare("0.2.0-alpha", "0.2.0-beta") < 0);
    CHECK(compare("0.2.0-beta.1", "0.1.0") > 0);
    // Builds between two tags, as "git describe" names them.
    CHECK(compare("0.1.0-3-g1a2b3c4", "0.1.0") > 0);
    CHECK(compare("0.1.0-3-g1a2b3c4-dirty", "0.1.1") < 0);
    CHECK(compare("0.2.0-beta.1-2-gabcdef0", "0.2.0-beta.1") > 0);
    CHECK(compare("0.1.0-dirty", "0.1.0") == 0);

    int result;
    const char *const bad[] = {"",      "dev",      "1a2b3c4",  "1.0",     "1.0.0.0",
                               "v1.0.0", "1.0.0-x", "1.0.0-3", "1.0.0 ", "9999999999.0.0"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        CHECK(!ota_version_compare(bad[i], "1.0.0", &result));
        CHECK(!ota_version_compare("1.0.0", bad[i], &result));
    }
}

#define SHA "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
#define ENTRY                                                                              \
    "{\"version\":\"0.2.0\",\"min_version\":\"0.1.0\",\"url\":\"https://example.org/a.bin\"," \
    "\"size\":1000,\"sha256\":\"" SHA "\",\"sig\":\"MEUCIQ==\"}"

static bool parse(const char *json, const char *board, ota_release_t *out)
{
    return ota_manifest_parse(json, strlen(json), board, out);
}

static void test_manifest(void)
{
    static ota_release_t release;
    const char *good = "{\"v\":1,\"boards\":{\"tdeck\":" ENTRY "}}";
    CHECK(parse(good, "tdeck", &release));
    CHECK(release.size == 1000);
    CHECK(strcmp(release.version, "0.2.0") == 0);
    CHECK(strcmp(release.url, "https://example.org/a.bin") == 0);

    char message[OTA_MESSAGE_MAX];
    CHECK(ota_message("tdeck", &release, message, sizeof(message)) > 0);
    CHECK(strcmp(message, "oeradio-cockpit-ota-1\ntdeck\n0.2.0\n0.1.0\n1000\n" SHA "\n") == 0);
    CHECK(ota_message("tdeck", &release, message, 20) == 0);

    CHECK(!parse(good, "touchdown", &release));  // no entry for this board
    CHECK(!parse("{\"v\":2,\"boards\":{\"tdeck\":" ENTRY "}}", "tdeck", &release));
    CHECK(!parse("{\"v\":1,\"boards\":{\"tdeck\":{}}}", "tdeck", &release));
    CHECK(!parse("{\"v\":1,\"boards\":", "tdeck", &release));
    CHECK(!parse("[]", "tdeck", &release));
    // A line break in a value would change what is signed.
    CHECK(!parse("{\"v\":1,\"boards\":{\"tdeck\":{\"version\":\"0.2.0\\n\",\"min_version\":"
                 "\"0.1.0\",\"url\":\"https://x/a\",\"size\":1,\"sha256\":\"" SHA
                 "\",\"sig\":\"x\"}}}",
                 "tdeck", &release));
    CHECK(!parse("{\"v\":1,\"boards\":{\"tdeck\":{\"version\":\"0.2.0\",\"min_version\":"
                 "\"0.1.0\",\"url\":\"https://x/a\",\"size\":1,\"sha256\":\"ABC\","
                 "\"sig\":\"x\"}}}",
                 "tdeck", &release));
}

static void test_decision(void)
{
    ota_release_t release = {.version = "0.3.0", .min_version = "0.2.0"};
    CHECK(ota_decide("0.2.0", &release) == OTA_NEWER);
    CHECK(ota_decide("0.2.5", &release) == OTA_NEWER);
    CHECK(ota_decide("0.1.0", &release) == OTA_NEEDS_USB);
    CHECK(ota_decide("0.3.0", &release) == OTA_NOT_NEWER);
    CHECK(ota_decide("0.4.0", &release) == OTA_NOT_NEWER);  // never downgrade
    CHECK(ota_decide("dev", &release) == OTA_NOT_NEWER);
}

int main(void)
{
    test_versions();
    test_manifest();
    test_decision();
    puts("ota: ok");
    return 0;
}
