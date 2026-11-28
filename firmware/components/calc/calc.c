#include "calc.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"

#define PI 3.14159265358979323846
#define RAD (PI / 180.0)

bool calc_locator(const char *locator, double *lat, double *lon)
{
    char value[7];
    if (strlen(locator) != 6) {
        return false;
    }
    memcpy(value, locator, sizeof(value));
    if (!settings_normalize_locator(value)) {
        return false;
    }
    *lon = -180.0 + (value[0] - 'A') * 20.0 + (value[2] - '0') * 2.0 + (value[4] - 'a') / 12.0 +
           1.0 / 24.0;
    *lat = -90.0 + (value[1] - 'A') * 10.0 + (value[3] - '0') + (value[5] - 'a') / 24.0 + 1.0 / 48.0;
    return true;
}

// Declination in radians and equation of time in minutes for a fractional year angle.
static void solar_position(double gamma, double *declination, double *equation_of_time)
{
    *equation_of_time = 229.18 * (0.000075 + 0.001868 * cos(gamma) - 0.032077 * sin(gamma) -
                                  0.014615 * cos(2 * gamma) - 0.040849 * sin(2 * gamma));
    *declination = 0.006918 - 0.399912 * cos(gamma) + 0.070257 * sin(gamma) -
                   0.006758 * cos(2 * gamma) + 0.000907 * sin(2 * gamma) -
                   0.002697 * cos(3 * gamma) + 0.00148 * sin(3 * gamma);
}

static int wrap_day(double minutes)
{
    const int value = (int)lround(minutes) % 1440;
    return value < 0 ? value + 1440 : value;
}

sun_times_t calc_sun_times(int day_of_year, double lat, double lon)
{
    double declination, equation;
    solar_position(2 * PI / 365 * (day_of_year - 1), &declination, &equation);

    // 90.833 degrees: refraction and the radius of the sun.
    const double cos_hour =
        cos(90.833 * RAD) / (cos(lat * RAD) * cos(declination)) - tan(lat * RAD) * tan(declination);
    sun_times_t times = {.kind = SUN_NORMAL};
    if (cos_hour > 1) {
        times.kind = SUN_ALWAYS_DOWN;
    } else if (cos_hour < -1) {
        times.kind = SUN_ALWAYS_UP;
    } else {
        const double hour_angle = acos(cos_hour) / RAD;
        times.rise_min = wrap_day(720 - 4 * (lon + hour_angle) - equation);
        times.set_min = wrap_day(720 - 4 * (lon - hour_angle) - equation);
    }
    return times;
}

void calc_subsolar(time_t utc, double *lat, double *lon)
{
    struct tm date;
    gmtime_r(&utc, &date);
    const double minutes = date.tm_hour * 60 + date.tm_min + date.tm_sec / 60.0;
    double declination, equation;
    solar_position(2 * PI / 365 * (date.tm_yday + (date.tm_hour - 12) / 24.0), &declination,
                   &equation);
    *lat = declination / RAD;
    double longitude = -(minutes - 720 + equation) / 4;
    if (longitude > 180) {
        longitude -= 360;
    } else if (longitude < -180) {
        longitude += 360;
    }
    *lon = longitude;
}

double calc_sun_cos_zenith(double lat, double lon, double sun_lat, double sun_lon)
{
    return sin(lat * RAD) * sin(sun_lat * RAD) +
           cos(lat * RAD) * cos(sun_lat * RAD) * cos((lon - sun_lon) * RAD);
}

const char *calc_band(int32_t khz)
{
    static const struct {
        int32_t low, high;
        const char *name;
    } bands[] = {
        {135, 138, "2200m"},        {472, 479, "630m"},         {1800, 2000, "160m"},
        {3500, 4000, "80m"},        {5250, 5450, "60m"},        {7000, 7300, "40m"},
        {10100, 10150, "30m"},      {14000, 14350, "20m"},      {18068, 18168, "17m"},
        {21000, 21450, "15m"},      {24890, 24990, "12m"},      {28000, 29700, "10m"},
        {50000, 54000, "6m"},       {70000, 70500, "4m"},       {144000, 148000, "2m"},
        {430000, 450000, "70cm"},   {1240000, 1300000, "23cm"},
    };
    for (size_t i = 0; i < sizeof(bands) / sizeof(bands[0]); i++) {
        if (khz >= bands[i].low && khz <= bands[i].high) {
            return bands[i].name;
        }
    }
    return "";
}

void calc_age(char *out, size_t size, int64_t now, int64_t then)
{
    const int64_t seconds = now > then ? now - then : 0;
    if (seconds < 60) {
        snprintf(out, size, "<1min");
    } else if (seconds < 3600) {
        snprintf(out, size, "%dmin", (int)(seconds / 60));
    } else if (seconds < 86400) {
        snprintf(out, size, "%dh", (int)(seconds / 3600));
    } else {
        const int64_t days = seconds / 86400;
        snprintf(out, size, "%dd", (int)(days > 999 ? 999 : days));
    }
}

bool calc_stale(int64_t now, int64_t ts, int interval_s)
{
    return now - ts > 3 * (int64_t)interval_s;
}

static bool equal_ignore_case(const char *a, const char *b)
{
    while (*a && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == *b;
}

static bool mode_selected(uint8_t mask, const char *mode)
{
    // Sources spell a few modes differently.
    if (equal_ignore_case(mode, "USB") || equal_ignore_case(mode, "LSB")) {
        mode = "SSB";
    } else if (equal_ignore_case(mode, "PSK31")) {
        mode = "PSK";
    }
    for (int i = 0; i < SETTINGS_MODE_COUNT; i++) {
        if ((mask & (1u << i)) && equal_ignore_case(mode, settings_mode_names[i])) {
            return true;
        }
    }
    return false;
}

static bool band_selected(uint16_t mask, const char *band)
{
    for (int i = 0; i < SETTINGS_BAND_COUNT; i++) {
        if ((mask & (1u << i)) && equal_ignore_case(band, settings_band_names[i])) {
            return true;
        }
    }
    return false;
}

// "prefixes" is a normalized list like "OE,DL".
static bool prefix_selected(const char *prefixes, const char *callsign)
{
    while (*prefixes) {
        const size_t length = strcspn(prefixes, ",");
        size_t i = 0;
        while (i < length && toupper((unsigned char)callsign[i]) == prefixes[i]) {
            i++;
        }
        if (length && i == length) {
            return true;
        }
        prefixes += length + (prefixes[length] == ',');
    }
    return false;
}

bool calc_spot_visible(uint16_t band_mask, uint8_t mode_mask, const char *prefixes,
                       const char *band, int32_t khz, const char *mode, const char *callsign)
{
    if (band_mask && !band_selected(band_mask, band[0] ? band : calc_band(khz))) {
        return false;
    }
    if (mode_mask && !mode_selected(mode_mask, mode)) {
        return false;
    }
    return !prefixes[0] || prefix_selected(prefixes, callsign);
}

// Code point of the UTF-8 sequence at "in", its length in "length". Broken input yields 0.
static uint32_t decode(const char *in, size_t *length)
{
    const unsigned char lead = (unsigned char)in[0];
    const size_t expected = lead < 0x80             ? 1
                            : (lead & 0xE0) == 0xC0 ? 2
                            : (lead & 0xF0) == 0xE0 ? 3
                            : (lead & 0xF8) == 0xF0 ? 4
                                                    : 0;
    uint32_t code = expected == 1 ? lead : lead & (0x7F >> expected);
    size_t i = 1;
    while (i < expected && ((unsigned char)in[i] & 0xC0) == 0x80) {
        code = (code << 6) | ((unsigned char)in[i] & 0x3F);
        i++;
    }
    *length = i;
    return i == expected ? code : 0;
}

// The glyphs of the fonts, see assets/tools/build_assets.py.
static bool has_glyph(uint32_t code)
{
    return (code >= 0x20 && code <= 0x7E) || (code >= 0xA0 && code <= 0xFF) || code == '\n' ||
           code == 0x2013 || code == 0x2014 || (code >= 0x2018 && code <= 0x201A) ||
           (code >= 0x201C && code <= 0x201E) || code == 0x2022 || code == 0x2026 ||
           code == 0x20AC;
}

void calc_displayable(char *out, size_t size, const char *in)
{
    size_t used = 0;
    if (!size) {
        return;
    }
    while (*in) {
        size_t consumed = 1;
        const uint32_t code = decode(in, &consumed);
        const bool known = has_glyph(code);
        const size_t length = known ? consumed : 1;
        const char *replacement = *in == '\t' || *in == '\r' ? " " : "?";
        if (used + length >= size) {
            break;
        }
        memcpy(out + used, known ? in : replacement, length);
        used += length;
        in += consumed;
    }
    out[used] = '\0';
}
