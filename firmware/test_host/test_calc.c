#include <math.h>
#include <string.h>

#include "calc.h"
#include "check.h"

#define NEAR(a, b, tolerance) (fabs((double)(a) - (double)(b)) <= (tolerance))

static void test_locator(void)
{
    double lat = 0, lon = 0;
    CHECK(calc_locator("JN66ur", &lat, &lon));
    CHECK(NEAR(lat, 46.729, 0.001) && NEAR(lon, 13.708, 0.001));
    CHECK(calc_locator("AA00aa", &lat, &lon) && NEAR(lat, -89.979, 0.001));
    CHECK(!calc_locator("JN66", &lat, &lon));
    CHECK(!calc_locator("XX00xx", &lat, &lon));
}

// Reference values from the NOAA solar calculator, a few minutes tolerance.
static void test_sun(void)
{
    // Carinthia, 21 June (day 172) and 21 December (day 355)
    sun_times_t times = calc_sun_times(172, 46.729, 13.708);
    CHECK(times.kind == SUN_NORMAL);
    CHECK(NEAR(times.rise_min, 3 * 60 + 8, 4) && NEAR(times.set_min, 19 * 60 + 5, 4));
    times = calc_sun_times(355, 46.729, 13.708);
    CHECK(NEAR(times.rise_min, 6 * 60 + 45, 4) && NEAR(times.set_min, 15 * 60 + 20, 4));

    // Equator at the March equinox (day 79)
    times = calc_sun_times(79, 0, 0);
    CHECK(NEAR(times.rise_min, 6 * 60 + 4, 3) && NEAR(times.set_min, 18 * 60 + 11, 3));

    CHECK(calc_sun_times(172, 78, 15).kind == SUN_ALWAYS_UP);
    CHECK(calc_sun_times(355, 78, 15).kind == SUN_ALWAYS_DOWN);

    // East of the date line the times wrap around midnight.
    times = calc_sun_times(79, 0, 179);
    CHECK(times.rise_min > 17 * 60 && times.set_min > 5 * 60 && times.set_min < 7 * 60);
}

static void test_subsolar(void)
{
    double lat = 0, lon = 0;
    calc_subsolar(1782043200, &lat, &lon);  // 2026-06-21 12:00 UTC
    CHECK(NEAR(lat, 23.44, 0.2) && NEAR(lon, 0.4, 0.6));
    calc_subsolar(1797811200, &lat, &lon);  // 2026-12-21 00:00 UTC
    CHECK(NEAR(lat, -23.43, 0.2) && NEAR(fabs(lon), 179.5, 0.6));

    CHECK(calc_sun_cos_zenith(0, 0, 0, 0) > 0.999);
    CHECK(calc_sun_cos_zenith(0, 180, 0, 0) < -0.999);
}

static void test_band_and_age(void)
{
    CHECK(strcmp(calc_band(14285), "20m") == 0);
    CHECK(strcmp(calc_band(7000), "40m") == 0 && strcmp(calc_band(7300), "40m") == 0);
    CHECK(strcmp(calc_band(432200), "70cm") == 0);
    CHECK(strcmp(calc_band(7301), "") == 0 && strcmp(calc_band(-1), "") == 0);

    char text[8];
    const struct {
        int64_t age;
        const char *text;
    } ages[] = {{-10, "<1min"},  {0, "<1min"},     {59, "<1min"},    {60, "1min"},
                {3599, "59min"}, {3600, "1h"},   {86399, "23h"}, {86400, "1d"},
                {(int64_t)5000 * 86400, "999d"}};
    for (size_t i = 0; i < sizeof(ages) / sizeof(ages[0]); i++) {
        calc_age(text, sizeof(text), 1000000000, 1000000000 - ages[i].age);
        CHECK(strcmp(text, ages[i].text) == 0);
    }
    CHECK(!calc_stale(1000, 910, 30) && calc_stale(1000, 909, 30));
}

static void test_filter(void)
{
    // bit 5 = 20m, mode bits: 0 = CW, 1 = SSB
    CHECK(calc_spot_visible(0, 0, "", "20m", 14285, "", "OE8YML"));
    CHECK(calc_spot_visible(1u << 5, 0, "", "20m", 14285, "SSB", "OE8YML"));
    CHECK(!calc_spot_visible(1u << 5, 0, "", "40m", 7100, "SSB", "OE8YML"));
    CHECK(calc_spot_visible(1u << 5, 0, "", "", 14285, "SSB", "OE8YML"));  // band from kHz
    CHECK(calc_spot_visible(0, 1u << 1, "", "20m", 14285, "usb", "OE8YML"));
    CHECK(!calc_spot_visible(0, 1u << 0, "", "20m", 14285, "SSB", "OE8YML"));
    CHECK(!calc_spot_visible(0, 1u << 0, "", "20m", 14025, "", "OE8YML"));  // unknown mode
    CHECK(calc_spot_visible(0, 0, "DL,OE", "20m", 14285, "", "oe8yml/p"));
    CHECK(calc_spot_visible(0, 0, "DL", "20m", 14285, "", "DL/OE8YML"));
    CHECK(!calc_spot_visible(0, 0, "DL,OE", "20m", 14285, "", "S51AA"));
    CHECK(!calc_spot_visible(0, 0, "OE8", "20m", 14285, "", "OE"));
}

static void test_displayable(void)
{
    char out[32];
    // Umlauts, sharp s, degree and typographic punctuation have glyphs and stay.
    const char *const kept = "K\xc3\xa4rnten \xc3\x9f \xc2\xb0 \xe2\x80\xa6 \xe2\x82\xac";
    calc_displayable(out, sizeof(out), kept);
    CHECK(strcmp(out, kept) == 0);
    calc_displayable(out, sizeof(out), "a\xf0\x9f\x93\xa1z");  // emoji
    CHECK(strcmp(out, "a?z") == 0);
    calc_displayable(out, sizeof(out), "a\tb\xc3z\x80");  // control, truncated, stray byte
    CHECK(strcmp(out, "a b?z?") == 0);
    char small[3];
    calc_displayable(small, sizeof(small), "a\xc3\xbc");  // never splits a character
    CHECK(strcmp(small, "a") == 0);
}

int main(void)
{
    test_locator();
    test_sun();
    test_subsolar();
    test_band_and_age();
    test_filter();
    test_displayable();
    puts("calc: ok");
    return 0;
}
