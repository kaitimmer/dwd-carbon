[![Latest Release](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fraw.githubusercontent.com%2Fkaitimmer%2Fdwd-carbon%2Frefs%2Fheads%2Fmain%2Fpackage.json&query=%24.version&style=flat&label=latest)](https://github.com/kaitimmer/dwd-carbon/releases/latest)
[![Pebble Store Hearts](https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fappstore-api.repebble.com%2Fapi%2Fv1%2Fapps%2Fid%2Fd2a90024ac7e4010a1b5b949&query=%24.data%5B0%5D.hearts&style=flat&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI%2BPHRpdGxlPmhlYXJ0PC90aXRsZT48cGF0aCBmaWxsPSJ3aGl0ZSIgZD0iTTEyLDIxLjM1TDEwLjU1LDIwLjAzQzUuNCwxNS4zNiAyLDEyLjI3IDIsOC41QzIsNS40MSA0LjQyLDMgNy41LDNDOS4yNCwzIDEwLjkxLDMuODEgMTIsNS4wOEMxMy4wOSwzLjgxIDE0Ljc2LDMgMTYuNSwzQzE5LjU4LDMgMjIsNS40MSAyMiw4LjVDMjIsMTIuMjcgMTguNiwxNS4zNiAxMy40NSwyMC4wM0wxMiwyMS4zNVoiIC8%2BPC9zdmc%2B&label=pebble%20store&color=ff4700)](https://apps.repebble.com/dwd-carbon_d2a90024ac7e4010a1b5b949)

# DWD Carbon - Pebble Weather Watchface

A fork of [Carbon](https://github.com/cr0ybot/carbon) — a weather-focused, highly readable-at-a-glance Pebble watchface for the day ahead. This fork defaults to the [DWD](https://www.dwd.de) (Deutscher Wetterdienst) weather source via [Bright Sky](https://brightsky.dev), best for locations in/around Germany, with the free [Open-Meteo](https://open-meteo.com) API (worldwide coverage) still available as an option.

![Pebble Time 2 (emery)](./info/screenshots.emery.png)
![Pebble Round 2 (gabbro)](./info/screenshots.gabbro.png)
![Pebble Time (basalt)](./info/screenshots.basalt.png)
![Pebble 2 (diorite)](./info/screenshots.diorite.png)
![Pebble 2 Duo (flint)](./info/screenshots.flint.png)
![Pebble Classic (aplite)](./info/screenshots.aplite.png)

Layered clouds: Pebble Time 2, and Pebble Round 2 in its expanded layout (timezone and AM/PM off).

![Pebble Time 2 with layered clouds](./info/screenshots.layered.emery.png)
![Pebble Round 2 expanded layout with layered clouds](./info/screenshots.layered-expanded.gabbro.png)

There are several other weather-focused Pebble watchfaces that might look similar, but I found most of those *too* maximal for my needs (forecast for more than 24 hours, too visually busy, etc.). I wanted something focused just on the things that are most relevant to me over the next 24-hour period that I can grok at a glance.

## Features

- The current time, of course, with a large, high-contrast font.
- The current date and day of week in the system locale's language.
- The current location and timezone.
- Current temperature, shown below the weather condition icon.
- 24-hour temperature graph with secondary apparent temperature line, with the min/max for that 24-hour window shown to its left.
- 24-hour precipitation probability graph with cloud cover (optionally split into high, mid and low cloud rows).
- Daylight indicator with sunrise and sunset times.
- Moon phase on the midnight indicator.
- Current weather condition icon.
- Battery level and charging status, shown in red when critically low (below 15%, on color platforms).
- Bluetooth disconnect indicator.
- Respects system 12/24-hour time format.
- Temperature unit detection based on locale (defaults to Celsius, but Fahrenheit if you're in the US).

## Settings

- Temperature unit: Auto (default), Celsius, or Fahrenheit
- Weather source: DWD (default, Deutscher Wetterdienst via Bright Sky — best coverage in/around Germany) or Open-Meteo (worldwide coverage)
- Layered clouds (high/mid/low): Off (default) or On. With the DWD source, layers are fetched from Open-Meteo's DWD ICON model (extra request, only when on); with Off, DWD uses a total-only cloud estimate and makes no Open-Meteo request
- Date format: "Monday, 1/15" default, several other presets (please open an issue if your preferred date format isn't available)
- Battery indicator: Icon (default), Percentage, or Off
- Show Timezone: On (default) or Off
- Show AM/PM / 24h Indicator: On (default) or Off

| 24h indicator off | Timezone off | Battery critically low | Layered clouds on |
| --- | --- | --- | --- |
| ![24h/AM-PM indicator disabled](./info/screenshots.settings-24h-off.emery.png) | ![Timezone indicator disabled](./info/screenshots.settings-timezone-off.emery.png) | ![Battery icon shown in red below 15%](./info/screenshots.settings-battery-low.emery.png) | ![High, mid and low cloud rows](./info/screenshots.settings-layered-clouds.emery.png) |

---

## Weather errors

When a refresh fails, the cached forecast stays on screen and the city line shows a short status until the next successful refresh:

| Text | Meaning |
| --- | --- |
| Allow location | The phone denied location access. Allow it or set a fixed location. |
| No location fix | Location is on but no position was returned (timeout/unavailable). |
| Check connection | The forecast request failed to connect or timed out. A denied Internet permission looks the same as an outage here, so it is reported neutrally. |
| Weather unavailable | The provider answered with an HTTP error or unusable data. |
| Phone disconnected | The watch lost its phone connection (takes priority). |

City-name lookup failures are not forecast errors; the city is simply left blank. A fixed location skips location errors. The phone sends the code in message key `WEATHER_ERROR` (appended last; existing keys unchanged), and any successful forecast message clears it. Classification lives in `src/pkjs/weather-errors.js`, covered by `npm test`.

## Pebble Round 2 (gabbro)

Pebble Round 2 (260x260) has its own layout instead of the rectangular one; the other five targets are unchanged. All settings apply.

- The 24 hourly columns are 7px wide and centered, so every band and the temperature graph line up hour by hour.
- Daylight is a smooth arc inset along the upper edge of the circle, with a ray-disc sun at noon and the moon phase at midnight. Cloud, precipitation and event rows sit straight below it, aligned with the 24 hourly columns.
- Time is centered on the screen. Above it: battery, connection state, condition icon and temperature. City/status and date are inset and end in "…" when too long.
- The temperature graph fills down to the lower edge of the circle; the lower-circle label shows the window low/high (`L`/`H`).
- **Expanded layout:** when both the timezone and AM/PM labels are off (`show_timezone` and `show_ampm`), the sides of the clock are free. Columns widen from 7px to 8px (192px instead of 168px) for all layers, so the daylight arc bends further down along the circle (ends at y≈44 instead of 33), the rows and temperature plot move to fit, and the clock block shifts down 8px. Digits keep their size. If the sun or moon would hit the cloud row at an end column it slides inward along the arc. Turning either label on, or changing the setting live, switches back at once. Both layouts are defined in `round_geometry.h`.
- Geometry is pure integer math in `src/c/ui/round_geometry.h`, checked on the host by `scripts/test-round-geometry.c` (`npm test`). Round layers only redraw on data changes, as on the other targets.

Check it in QEMU with `DEMO=1 pebble build && pebble install --emulator gabbro` (add `DEMO_LAYERED=1` for the cloud rows).

## Reporting Issues

You may choose to report an issue either through the "contact developer" link in the Pebble app store or by opening a new issue on the project's GitHub repository.

If you're experiencing unexpected behavior, the **Debug** section at the bottom of the settings page can help identify the cause and gives us a snapshot of everything the watchface knows at that moment. Ideally, bug reports should include this debug information to assist in troubleshooting.

To access it:
1. Open the Pebble app and tap the gear icon next to DWD Carbon to open settings.
2. Scroll to the bottom of the settings page and expand the **Debug** section.
3. Review the data inline, or tap **Copy debug info to clipboard** to grab it all as JSON.

The clipboard JSON contains everything displayed in the **Debug** section, including:
- `activeWatchInfo` — watch hardware, platform, and firmware version
- `buildInfo` — build metadata including version, git commit hash, branch, dirty flag, and build date
- `cache` — the full weather payload including fetch time, expiry, and all hourly data
- `settings` — current Clay settings stored on the phone
- `eventLog` — log of recent communication and fetch events

> **Before sharing debug info in a GitHub issue, obfuscate the `lat` and `lon` values** inside `cache.payload` and anything else you deem sensitive to protect your location privacy.

---

## Development

> AI agents working in this repo: see [AGENTS.md](./AGENTS.md) first.

### Prerequisites

- [Pebble SDK](https://developer.repebble.com/sdk/) (includes the `pebble` CLI tool)
- [Node.js](https://nodejs.org) (for PKJS dependencies)

### Code completion

For code completion and linting, you can use [clangd](https://clangd.llvm.org/) with the `compile_commands.json` generated by the Waf build system. To get the most out of it, you'll want to have clangd 22+ for better docblock support. I had to install llvm via Homebrew and add it to my PATH to get a new enough version of clangd on MacOS.

### Build & run in emulator

Build the watchface using the Pebble CLI:

```sh
pebble build
```

Then install it on the emulator of your choice:

```sh
# Pebble Time 2 (rectangular, 200×228)
pebble install --emulator emery --logs

# Pebble 2 Duo (rectangular, 144×168)
pebble install --emulator flint --logs
```

Tested with Pebble SDK 4.44 and pebble-tool 5.4.0. The `sdkVersion` value `3` in `package.json` is not the installed SDK version.

`pebble build` uses Waf to produce one `.pbw` containing all six targets. Although the CLI has conversion commands, production SDK 4.44 does not ship the CMake configuration or flexible targets needed for `.pbb` bundles. `pebble convert-project --sdk 4.44` reports “No conversion required”.

SDK 4.44 defaults to manifest v2. Carbon requests `Internet` for forecasts (`api.open-meteo.com` and `api.brightsky.dev`). City lookup (`api.bigdatacloud.net`) and phone `Location` are optional: you can disable city names and set a fixed location. Declare new provider hosts in `pebble.usesPermissions` so users can review them at installation.

Note that adding/removing `messageKeys` in package.json will require a `pebble clean` before the next build to avoid stale generated code.

#### Emulator config page

To test the config page with the emulator:

```sh
pebble emu-app-config
```

### Install on your device

See [AGENTS.md](./AGENTS.md#install-on-a-real-device) for installing on a
real device via `pebble login` / `--cloudpebble`.

### Demo Build & Screenshots

See [AGENTS.md](./AGENTS.md#demo-builds--screenshots) for demo builds and
screenshot commands.

### Project Structure

See [AGENTS.md](./AGENTS.md#repository-layout) for the repository layout.

### Debug Info

The settings page includes a **Debug** section (collapsed by default) powered by the `debug-info` custom Clay component in `src/pkjs/config/debug.js`. It reads the weather cache and current Clay settings from `localStorage` at the moment the settings page is opened, merges in the active watch info from the Clay runtime, and renders each key as a collapsible `<details>` block.

Build metadata is written to `.buildinfo.json` (gitignored) at the start of every `pebble build` and bundled into the JS. It contains:

```json
{
  "version": "1.4.0",
  "hash": "abc1234",
  "branch": "main",
  "dirty": false,
  "buildDate": "2026-07-03T15:00:00+00:00"
}
```

To add new fields to the debug output, add keys to the object returned by `formatDebugInfo()` in `src/pkjs/index.js`. The component renders any key it receives without needing changes.

### Icons

This watchface uses icons from the [Carbon](https://carbondesignsystem.com/elements/icons/library/) icon set, which has the most exhaustive set of weather icons available. The name is a coincidence — the original watchface (which this is forked from) was named Carbon before the icon set was found.

See [AGENTS.md](./AGENTS.md#icons) for the icon editing/regeneration workflow.

---

## License

[GPL-3.0](LICENSE)

## Attribution

Weather data (and, for the DWD source with layered clouds on, cloud cover layers) from [Open-Meteo.com](https://open-meteo.com/) or [Deutscher Wetterdienst](https://www.dwd.de) (via the [Bright Sky](https://brightsky.dev) API), depending on the configured weather source

Reverse geocoding from [BigDataCloud](https://www.bigdatacloud.com/free-api/free-reverse-geocode-to-city-api)

Icons from the [Carbon Design System](https://carbondesignsystem.com/elements/icons/library/) icon set by IBM

Icons assembled with [IcoMoon](https://icomoon.io/)
