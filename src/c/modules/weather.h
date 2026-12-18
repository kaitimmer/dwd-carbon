/**
 * Weather module
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 * @link      https://github.com/kaitimmer/dwd-carbon
 */

#pragma once
#include <pebble.h>

#define WEATHER_HOURLY_COUNT 36
#define WEATHER_CITY_MAX_LEN 24

typedef enum {
	WEATHER_CONDITION_CLEAR = 0,
	WEATHER_CONDITION_PARTLY_CLOUDY,
	WEATHER_CONDITION_MOSTLY_CLOUDY,
	WEATHER_CONDITION_CLOUDY,
	WEATHER_CONDITION_FOG,
	WEATHER_CONDITION_WINDY,
	WEATHER_CONDITION_DRIZZLE,
	WEATHER_CONDITION_RAIN,
	WEATHER_CONDITION_RAIN_HEAVY,
	WEATHER_CONDITION_SLEET,
	WEATHER_CONDITION_SNOW,
	WEATHER_CONDITION_SNOW_HEAVY,
	WEATHER_CONDITION_HAIL,
	WEATHER_CONDITION_STORM,
	WEATHER_CONDITION_STORM_SEVERE,
	WEATHER_CONDITION_TORNADO,
	WEATHER_CONDITION_UNKNOWN,
} WeatherCondition;

// Matches WEATHER_ERROR in src/pkjs/weather-errors.js.
typedef enum {
	WEATHER_ERROR_NONE = 0,
	WEATHER_ERROR_LOCATION_DENIED,
	WEATHER_ERROR_LOCATION_UNAVAILABLE,
	WEATHER_ERROR_NETWORK,
	WEATHER_ERROR_PROVIDER,
} WeatherError;

typedef struct {
	int16_t current_temp;
	int16_t high_temp;
	int16_t low_temp;
	uint8_t weather_code;
	uint8_t sunrise_hour;
	uint8_t sunset_hour;
	uint8_t precip_prob[WEATHER_HOURLY_COUNT];
	int8_t temp_hourly[WEATHER_HOURLY_COUNT];
	int8_t apparent_temp_hourly[WEATHER_HOURLY_COUNT];
	uint8_t cloud_cover[WEATHER_HOURLY_COUNT];
	uint8_t hourly_weather_code[WEATHER_HOURLY_COUNT];
	char city_name[WEATHER_CITY_MAX_LEN];
	bool is_valid;
	time_t fetch_time;   // unix timestamp of last successful fetch
	uint8_t valid_hours; // hourly entries valid starting from fetch_time
	                     // (0-WEATHER_HOURLY_COUNT)
} WeatherData;

// Low/mid/high cloud cover (0-100). Kept apart from WeatherData: together
// they would exceed PERSIST_DATA_MAX_LENGTH, and old persisted WeatherData
// blobs stay loadable. All zeros means "no layer data" (total-only view).
typedef struct {
	uint8_t low[WEATHER_HOURLY_COUNT];
	uint8_t mid[WEATHER_HOURLY_COUNT];
	uint8_t high[WEATHER_HOURLY_COUNT];
} WeatherCloudLayers;

_Static_assert(sizeof(WeatherData) <= PERSIST_DATA_MAX_LENGTH,
               "WeatherData exceeds PERSIST_DATA_MAX_LENGTH");

/**
 * Converts a WMO weather code (0-99) to a WeatherCondition enum.
 */
WeatherCondition weather_code_to_condition(uint8_t wmo_code);

/**
 * Short status text for the city line, or NULL when there is nothing to
 * report. A lost phone connection takes priority over a phone-side error.
 */
const char *weather_status_text(bool phone_connected, uint8_t error);
