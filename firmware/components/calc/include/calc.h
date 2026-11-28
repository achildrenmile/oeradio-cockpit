// Hardware free calculations for the pages. Pure C, also used by host tests.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

// Centre of a 6 character Maidenhead locator, east and north positive.
bool calc_locator(const char *locator, double *lat, double *lon);

typedef enum { SUN_NORMAL, SUN_ALWAYS_UP, SUN_ALWAYS_DOWN } sun_kind_t;

typedef struct {
    sun_kind_t kind;
    int rise_min, set_min;  // minutes after 00:00 UTC, 0..1439
} sun_times_t;

// Sunrise and sunset after the NOAA approximation. "day_of_year" starts at 1.
sun_times_t calc_sun_times(int day_of_year, double lat, double lon);

// Where the sun is overhead.
void calc_subsolar(time_t utc, double *lat, double *lon);
// Cosine of the zenith angle at a place, > 0 means the sun is above the horizon.
double calc_sun_cos_zenith(double lat, double lon, double sun_lat, double sun_lon);

// Amateur band of a frequency, "" outside of all bands.
const char *calc_band(int32_t khz);

// "<1min", "5min", "2h", "3d". Not "m", which reads as metres to a radio amateur.
void calc_age(char *out, size_t size, int64_t now, int64_t then);
// Data older than three intervals counts as stale.
bool calc_stale(int64_t now, int64_t ts, int interval_s);

// Device side filter (ADR 0005). Empty masks and prefixes accept everything.
// The masks index settings_band_names and settings_mode_names, prefixes are matched
// against the start of the call sign.
bool calc_spot_visible(uint16_t band_mask, uint8_t mode_mask, const char *prefixes,
                       const char *band, int32_t khz, const char *mode, const char *callsign);

// The built in fonts only have ASCII, so spell out umlauts and the ellipsis.
// To be removed with the project fonts (phase 08).
void calc_displayable(char *out, size_t size, const char *in);
