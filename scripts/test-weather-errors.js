/**
 * Self-check for weather failure handling (run: npm test). Loads
 * src/pkjs/index.js against fake PebbleKit globals and asserts on the
 * AppMessages it actually emits.
 */

var assert = require('assert');
var Module = require('module');
var path = require('path');
var errors = require('../src/pkjs/weather-errors');
var E = errors.WEATHER_ERROR;

// Classification
assert.strictEqual(errors.classifyGeolocationError({ code: 1 }), E.LOCATION_DENIED);
assert.strictEqual(errors.classifyGeolocationError({ code: 2 }), E.LOCATION_UNAVAILABLE);
assert.strictEqual(errors.classifyGeolocationError(undefined), E.LOCATION_UNAVAILABLE);
assert.strictEqual(errors.classifyWeatherError('HTTP 503 for https://x: oops'), E.PROVIDER);
assert.strictEqual(errors.classifyWeatherError('XHR error for https://x'), E.NETWORK);
assert.strictEqual(errors.classifyWeatherError('XHR timeout for u after 10000ms'), E.NETWORK);
assert.strictEqual(errors.classifyWeatherError('invalid weather payload'), E.PROVIDER);

// Usable forecast
function temps(n) { var a = []; for (var i = 0; i < n; i++) a.push(i); return a; }
assert.strictEqual(errors.hasUsableForecast(5, temps(36)), true);
assert.strictEqual(errors.hasUsableForecast(5, temps(35)), false);
var withNull = temps(36); withNull[10] = null;
assert.strictEqual(errors.hasUsableForecast(5, withNull), false);
assert.strictEqual(errors.hasValidOptionalSeries({ apparent_temp_hourly: 5 }), false);
assert.strictEqual(errors.hasValidOptionalSeries({ apparent_temp_hourly: [1] }), true);
assert.strictEqual(errors.hasValidOptionalSeries({}), true);
assert.strictEqual(errors.hasUsableForecast(NaN, temps(36)), false);
assert.strictEqual(errors.hasUsableForecast(undefined, temps(36)), false);
assert.strictEqual(errors.hasUsableForecast(5, []), false);
assert.strictEqual(errors.hasUsableForecast(5, [null]), false);

var CACHE_KEY = 'carbon.weather.v3';
var INDEX = path.resolve(__dirname, '../src/pkjs/index.js');

function goodWeather(mutate) {
	var n = 36;
	function arr(v) { var a = []; for (var i = 0; i < n; i++) a.push(v); return a; }
	var obj = {
		current: { temperature_2m: 12.4, weather_code: 3 },
		hourly: {
			precipitation_probability: arr(10), temperature_2m: arr(12),
			apparent_temperature: arr(11), cloud_cover: arr(50),
			cloud_cover_low: arr(1), cloud_cover_mid: arr(1), cloud_cover_high: arr(1),
			weather_code: arr(3),
		},
		daily: { sunrise: [1700000000], sunset: [1700030000], temperature_2m_min: [8], temperature_2m_max: [15] },
	};
	if (mutate) mutate(obj);
	return JSON.stringify(obj);
}

/** Fresh index.js with fake globals; returns a handle for driving it. */
function load(settings) {
	var h = { sent: [], timers: [], now: 1e12, geo: null, handlers: {}, xhr: null, store: {} };
	h.store['clay-settings'] = JSON.stringify(Object.assign({
		SETTING_WEATHER_SOURCE: 0, SETTING_GEOCODE_ENABLED: false,
		SETTING_TEMP_UNIT: 0,
	}, settings));
	h.nackNext = false;
	var realNow = Date.now;
	Date.now = function () { return h.now; };
	global.localStorage = {
		getItem: function (k) { return k in h.store ? h.store[k] : null; },
		setItem: function (k, v) { h.store[k] = String(v); },
		removeItem: function (k) { delete h.store[k]; },
	};
	Object.defineProperty(global, 'navigator', {
		configurable: true,
		value: {
			language: 'en-GB',
			geolocation: { getCurrentPosition: function (ok, fail) { h.geo = { ok: ok, fail: fail }; } },
		},
	});
	global.Pebble = {
		addEventListener: function (n, f) { h.handlers[n] = f; },
		getActiveWatchInfo: function () { return { language: 'en_GB' }; },
		sendAppMessage: function (dict, ok, fail) {
			h.sent.push(dict);
			if (h.nackNext) { h.nackNext = false; h.lastFail = fail; } else if (ok) ok();
		},
		openURL: function () { },
	};
	global.setTimeout = function (f, ms) { h.timers.push({ f: f, at: h.now + ms }); };
	// url -> response text, or an Error for a network failure.
	h.responses = {};
	global.XMLHttpRequest = function () {
		var x = this;
		x.open = function (m, url) { x.url = url; };
		x.send = function () {
			var r = h.responses.weather;
			if (r instanceof Error) { x.onerror(); return; }
			x.status = 200; x.responseText = r; x.onload();
		};
	};
	var origLoad = Module._load;
	// Real Clay stores the submitted settings when parsing the response.
	h.submit = function (newSettings) {
		h.pendingSettings = newSettings;
		h.handlers.webviewclosed({ response: 'x' });
	};
	Module._load = function (request, parent, isMain) {
		if (request === '../../.buildinfo.json') return {};
		if (request === '@rebble/clay') {
			return function Clay() {
				this.meta = {};
				this.registerComponent = function () { };
				this.getSettings = function () {
					h.store['clay-settings'] = JSON.stringify(h.pendingSettings);
					return {};
				};
				this.generateUrl = function () { return ''; };
			};
		}
		if (request === './config' || request === './config/custom' || request === './config/debug') return {};
		return origLoad.apply(this, arguments);
	};
	delete require.cache[INDEX];
	require(INDEX);
	Module._load = origLoad;
	h.restore = function () { Date.now = realNow; };
	h.advance = function (ms) {
		h.now += ms;
		var due = h.timers.filter(function (t) { return t.at <= h.now; });
		h.timers = h.timers.filter(function (t) { return t.at > h.now; });
		due.forEach(function (t) { t.f(); });
	};
	h.weatherMessages = function () {
		return h.sent.filter(function (d) { return 'WEATHER_ERROR' in d; });
	};
	h.cache = function () { return h.store[CACHE_KEY]; };
	return h;
}

function seedCache(h, temp) {
	h.store[CACHE_KEY] = JSON.stringify({
		expiresAt: h.now - 1,
		payload: {
			lat: 1, lon: 2, temp_unit: 'celsius', current_temp: temp, city_name: '',
			temp_hourly: [temp], precip_prob: [0], apparent_temp_hourly: [temp],
			cloud_cover: [0], hourly_weather_code: [0], fetch_time: 1,
		},
	});
}

var POS = { coords: { latitude: 52.5, longitude: 13.4 } };

function run(name, fn) {
	var h = null;
	try { fn(function (s) { return (h = load(s)); }); } finally { if (h) h.restore(); }
	console.log('ok - ' + name);
}

run('network failure with cache sends cached weather plus NETWORK', function (mk) {
	var h = mk();
	seedCache(h, 7);
	h.responses.weather = new Error('down');
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	var msgs = h.weatherMessages();
	assert.strictEqual(msgs.length, 1);
	assert.strictEqual(msgs[0].WEATHER_ERROR, E.NETWORK);
	assert.strictEqual(msgs[0].WEATHER_TEMP, 7);
});

run('network failure without cache sends only the error code', function (mk) {
	var h = mk();
	h.responses.weather = new Error('down');
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	assert.deepStrictEqual(h.weatherMessages(), [{ WEATHER_ERROR: E.NETWORK }]);
});

run('success sends weather with no error and caches it', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather();
	h.handlers.ready();
	h.geo.ok(POS);
	var msgs = h.weatherMessages();
	assert.strictEqual(msgs.length, 1);
	assert.strictEqual(msgs[0].WEATHER_ERROR, E.NONE);
	assert.strictEqual(msgs[0].WEATHER_TEMP, 12);
	assert.ok(h.cache());
});

run('geolocation denial with cache reports LOCATION_DENIED', function (mk) {
	var h = mk();
	seedCache(h, 7);
	h.handlers.ready();
	h.geo.fail({ code: 1, message: 'denied' });
	var msgs = h.weatherMessages();
	assert.strictEqual(msgs.length, 1);
	assert.strictEqual(msgs[0].WEATHER_ERROR, E.LOCATION_DENIED);
	assert.strictEqual(msgs[0].WEATHER_TEMP, 7);
});

run('stale GPS callbacks after switching to fixed location are ignored', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather();
	h.handlers.ready();
	var oldGeo = h.geo;
	h.advance(6000);
	h.submit({
		SETTING_WEATHER_SOURCE: 0, SETTING_GEOCODE_ENABLED: false, SETTING_TEMP_UNIT: 0,
		SETTING_USE_STATIC_LOCATION: true, SETTING_STATIC_LAT: '48.1', SETTING_STATIC_LON: '11.5',
	});
	var afterSwitch = h.weatherMessages();
	assert.strictEqual(afterSwitch.length, 1);
	assert.strictEqual(afterSwitch[0].WEATHER_ERROR, E.NONE);
	// Late GPS error and success from the superseded request must not emit.
	oldGeo.fail({ code: 2, message: 'timeout' });
	oldGeo.ok(POS);
	assert.strictEqual(h.weatherMessages().length, 1);
});

run('stale send retries are dropped when a newer send starts', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather();
	h.nackNext = true;
	h.handlers.ready();
	h.geo.ok(POS);
	assert.strictEqual(h.weatherMessages().length, 1);
	h.sent.length = 0;
	// A newer fetch supersedes the first send's pending retry.
	h.advance(6000);
	h.submit({
		SETTING_WEATHER_SOURCE: 0, SETTING_GEOCODE_ENABLED: false, SETTING_TEMP_UNIT: 0,
		SETTING_LAYERED_CLOUDS: true,
	});
	h.geo.ok(POS);
	h.lastFail && h.lastFail({ error: 'nack' });
	h.advance(60000);
	assert.strictEqual(h.weatherMessages().length, 1);
});

run('bad provider data keeps good cache and reports PROVIDER', function (mk) {
	var h = mk();
	seedCache(h, 7);
	var before = h.cache();
	h.responses.weather = JSON.stringify({ current: { temperature_2m: 12 }, hourly: {} });
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	var msgs = h.weatherMessages();
	assert.strictEqual(msgs.length, 1);
	assert.strictEqual(msgs[0].WEATHER_ERROR, E.PROVIDER);
	assert.strictEqual(msgs[0].WEATHER_TEMP, 7);
	assert.strictEqual(h.cache(), before);
});

run('non-finite current temperature is rejected', function (mk) {
	var h = mk();
	h.responses.weather = JSON.stringify({ current: {}, hourly: { temperature_2m: [1] } });
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	assert.deepStrictEqual(h.weatherMessages(), [{ WEATHER_ERROR: E.PROVIDER }]);
	assert.strictEqual(h.cache(), undefined);
});

run('short temperature series is rejected, not zero-padded', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather(function (o) { o.hourly.temperature_2m = o.hourly.temperature_2m.slice(0, 10); });
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	assert.deepStrictEqual(h.weatherMessages(), [{ WEATHER_ERROR: E.PROVIDER }]);
	assert.strictEqual(h.cache(), undefined);
});

run('non-array optional hourly field errors instead of throwing', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather(function (o) { o.hourly.apparent_temperature = 5; });
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(60000); h.advance(60000); h.advance(60000);
	assert.deepStrictEqual(h.weatherMessages(), [{ WEATHER_ERROR: E.PROVIDER }]);
	assert.strictEqual(h.cache(), undefined);
});

run('queued send retry does not fire after a newer send supersedes it', function (mk) {
	var h = mk();
	h.responses.weather = goodWeather();
	h.nackNext = true;
	h.handlers.ready();
	h.geo.ok(POS);
	h.advance(6000);
	h.lastFail({ error: 'nack' }); // schedules a retry timer
	h.sent.length = 0;
	h.submit({
		SETTING_WEATHER_SOURCE: 0, SETTING_GEOCODE_ENABLED: false, SETTING_TEMP_UNIT: 0,
		SETTING_LAYERED_CLOUDS: true,
	});
	h.geo.ok(POS);
	var before = h.sent.length;
	h.advance(60000); // queued retry fires now; must not send
	assert.strictEqual(h.sent.length, before);
});

console.log('weather error checks passed');
