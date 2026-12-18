/**
 * Weather failure classification shared by index.js and tests.
 *
 * Codes match WeatherError in src/c/modules/weather.h. Phone/watch
 * disconnection is detected on the watch (connection service), not here.
 * XHR cannot tell a denied Internet permission from an outage, so both are
 * reported as NETWORK.
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 */

var FORECAST_HOURS = require('./constants').FORECAST_HOURS;

var WEATHER_ERROR = {
	NONE: 0,
	LOCATION_DENIED: 1,
	LOCATION_UNAVAILABLE: 2,
	NETWORK: 3,
	PROVIDER: 4,
};

// GeolocationPositionError.PERMISSION_DENIED
var GEO_PERMISSION_DENIED = 1;

/**
 * @param   {{code:number}=} geoError  Error passed to the geolocation error callback.
 * @returns {number}  WEATHER_ERROR code.
 */
function classifyGeolocationError(geoError) {
	return geoError && geoError.code === GEO_PERMISSION_DENIED
		? WEATHER_ERROR.LOCATION_DENIED
		: WEATHER_ERROR.LOCATION_UNAVAILABLE;
}

/**
 * Classify a forecast failure message produced by xhrGet/the weather sources.
 *
 * @param   {string} message
 * @returns {number}  WEATHER_ERROR code.
 */
function classifyWeatherError(message) {
	var text = String(message || '');
	if (/HTTP \d+/.test(text)) return WEATHER_ERROR.PROVIDER;
	if (/XHR (error|timeout)/.test(text)) return WEATHER_ERROR.NETWORK;
	return WEATHER_ERROR.PROVIDER;
}

/**
 * True when a forecast has a finite current temperature and FORECAST_HOURS
 * finite hourly temperatures, so padding zeros are never shown as data.
 *
 * @param   {*} currentTemp
 * @param   {*} hourlyTemps
 * @returns {boolean}
 */
function hasUsableForecast(currentTemp, hourlyTemps) {
	if (typeof currentTemp !== 'number' || !isFinite(currentTemp) ||
		!Array.isArray(hourlyTemps) || hourlyTemps.length < FORECAST_HOURS) {
		return false;
	}
	for (var i = 0; i < FORECAST_HOURS; i++) {
		if (typeof hourlyTemps[i] !== 'number' || !isFinite(hourlyTemps[i])) return false;
	}
	return true;
}

var OPTIONAL_HOURLY_FIELDS = [
	'precip_prob', 'apparent_temp_hourly', 'cloud_cover', 'cloud_cover_low',
	'cloud_cover_mid', 'cloud_cover_high', 'hourly_weather_code',
];

/**
 * True when every optional hourly field that is supplied is an array.
 *
 * @param   {Object} fields
 * @returns {boolean}
 */
function hasValidOptionalSeries(fields) {
	return OPTIONAL_HOURLY_FIELDS.every(function (name) {
		return fields[name] == null || Array.isArray(fields[name]);
	});
}

module.exports = {
	WEATHER_ERROR: WEATHER_ERROR,
	classifyGeolocationError: classifyGeolocationError,
	classifyWeatherError: classifyWeatherError,
	hasUsableForecast: hasUsableForecast,
	hasValidOptionalSeries: hasValidOptionalSeries,
};
