<p align="center">
  <img src="icons/172x172/harbour-felisnetatmo.png" width="132" alt="Felis Netatmo app icon">
</p>

<h1 align="center">Felis Netatmo</h1>
<p align="center">
  A small, native Netatmo weather-station viewer for <strong>Sailfish OS</strong>.<br>
  Current measurements, a readable cover, and nothing you do not need.
</p>

<p align="center">
  <strong>Version 1.0.1</strong> · English / Czech · GPL-3.0-or-later
</p>

<p align="center">
  <img src="docs/screenshots/main.png" width="350" alt="Felis Netatmo main screen with outdoor and indoor readings">
</p>

## Features

- **Outside first:** outdoor temperature, relative humidity and outdoor-module battery status, with the Felis cat artwork.
- **Inside:** temperature, humidity, CO₂, sound level and air pressure.
- **CO₂ air-quality dial:** a coloured arc and leaf, with the actual ppm reading below.
- **Live measurements:** prefer Netatmo's `homestatus` API (**HS**), with `getstationsdata` (**GST**) as a fallback. The source and sensor measurement time (to the second) are shown on each panel.
- **Refresh:** pull down on the main page or use the cover action for a manual refresh; automatic refresh is adjustable from **1 to 60 minutes** (default **5 minutes**) while the app is running, including in cover mode.
- **Offline behaviour:** retain the last valid values and their source if fetching fails; indicate the error without confusing it with a dangerous CO₂ reading. Show placeholders if nothing has been received yet.
- **Sailfish-native interface:** Silica, system Ambience background, an app cover with both temperatures, responsive layout and scroll fallback on smaller screens.
- **English** as the source/fallback language, **Czech** translation. No graphs, history or independent background service.

The main pull-down menu contains separate **About** and **Help** pages. Help explains supported equipment, API setup, data sources, measurements, CO₂ colours, refresh behaviour and privacy. It is also accessible from About.

## Supported equipment

> **Intentionally limited:** one main indoor Netatmo station (**NAMain**) and one outdoor module (**NAModule1**).

Only the first station returned by the account and its first `NAModule1` are used. Multiple stations, additional indoor modules, rain gauges and wind gauges are **not displayed**. This release was developed and tested with the one-indoor/one-outdoor setup only.

The cat illustration is decorative. It does **not** indicate actual cloud, rain or sunshine conditions.

## Set up Netatmo access

Each user supplies credentials for **their own** Netatmo developer application; nothing is compiled into the source code or RPM.

1. Create an app at [Netatmo Connect](https://dev.netatmo.com/apps).
2. Use the developer portal's token generator with the **`read_station`** permission to obtain a refresh token.
3. Open **Felis Netatmo → Settings** and enter **Client ID**, **Client Secret** and **Refresh Token**, then save.
4. Let the first request finish. After an initial `getstationsdata` request discovers the home's ID, Felis Netatmo normally uses `homestatus` for fresher readings.

OAuth2 access tokens are renewed automatically. Netatmo can **rotate refresh tokens** during renewal; the app stores the latest token. When changing only the refresh interval, leave the secret/token fields empty to keep the saved credentials.

Before credentials are configured, a clearly marked **Demo data** mode is available. That action is hidden once credentials are saved, to avoid mistaking demo values for actual readings.

### Understanding API and timestamps

| Label | Meaning |
|---|---|
| `API: HS` | Values came from `homestatus`; often fresher, particularly for the main indoor station. |
| `API: GST` | Values came from `getstationsdata`, used to discover the home ID or as a fallback. |
| `Measured` / `Měřeno` | **Sensor measurement time**, not the moment the request completed. |

The outdoor module can update less frequently than the main station. Repeating a successful request does not guarantee a new sensor measurement. If HS fails but GST succeeds, the displayed source is GST. Rate limiting (HTTP 429) is not followed by an additional fallback request.

With HS, Netatmo may expose only a qualitative battery state (such as *Full*). Its raw `battery_level` value is **not a percentage**. A numeric percentage is shown only when the API provides a genuine percentage.

### CO₂ colour guide

The dial uses **Felis Netatmo display thresholds**, inspired by the Netatmo interface; they are **not** an officially verified Netatmo air-quality classification.

| Indoor CO₂ | Colour |
|---:|---|
| Below 1,000 ppm | Green |
| 1,000–1,399 ppm | Yellow |
| 1,400–1,999 ppm | Orange |
| 2,000 ppm and above | Red |

The dial visually stops at 2,000 ppm, but the displayed ppm value does **not** stop there. When no valid CO₂ reading exists, the indicator is neutral gray.

## Install via Harpoon

Open [Harpoon](https://github.com/JuhaniLehtimaeki/Harpoon), choose **Scan QR code** and scan the code below to add the application and receive future updates from GitHub Releases. Alternatively, add the [repository URL](https://github.com/MiPal666/FelisNetatmo) manually.

<img src="docs/harpoon-qr.svg" alt="Harpoon QR code for FelisNetatmo" width="222">

## Build and install

Use a Sailfish SDK build engine and an installed target matching your device's architecture (for example, an **aarch64** target). This project uses **Qt 5, C++11, qmake and Sailfish Silica**.

```sh
sfdk config target=<your-installed-aarch64-target>
sfdk build
```

The resulting RPM is created under `RPMS/`, for example `harbour-felisnetatmo-1.0.1-1.aarch64.rpm`. Install it on your Sailfish device using your usual RPM installation workflow. Restart the application completely (including its cover) after upgrading an installed RPM.

**Important build details:** keep the `rpm/harbour-felisnetatmo.spec` preparation step as `%setup -q`. QML pages and images are installed **file by file** instead of copying the whole QML tree recursively; on some Sailfish SDK hosts recursive copying fails with `Value too large for defined data type`. Czech `.qm` is compiled directly from the `.ts` catalogue using `lrelease` without running a recursive `lupdate` scan.

## Translations

English strings are the source texts in QML/C++. The Czech catalogue is at:

`translations/harbour-felisnetatmo-cs.ts`

To add another language, create a `translations/harbour-felisnetatmo-<locale>.ts` catalogue, add it to `TRANSLATIONS` in `harbour-felisnetatmo.pro` and ensure the build produces its `.qm`. On affected SDK hosts, update translations by passing **individual source files** to `lupdate` rather than recursively scanning `src/` or `qml/`.

The application follows the Sailfish system language; other locales fall back to English.

## Privacy, security and limitations

- The app connects **directly to Netatmo** over HTTPS. No separate Felis cloud, analytics backend or Raspberry Pi relay is used.
- Client ID, Client Secret, refresh and access tokens are stored in **Sailfish Secrets**, using standalone device-lock secrets with owner-only access. Existing `credentials.json` is migrated on first startup and removed only after verified secure storage. No plaintext fallback is used.
- The owner-restricted directory `~/.config/cz.mipal/harbour-felisnetatmo/` contains `credential-state.json` (secret identifiers only), `preferences.json` and `readings.json` (latest measurements and home ID). **Do not commit or share** these files or old backups of `credentials.json`. The RPM/source archive contains no user-specific tokens.
- OAuth and measurement requests use verified HTTPS (TLS 1.2 or newer), reject all redirects, and enforce a 20-second request deadline and response limits (64 KiB for OAuth, 2 MiB for measurements).
- If a rotated token cannot be stored, automatic fetching stops. Keep the app open and select **Retry secure storage**; a token not yet durably stored may be lost if the process exits. Netatmo may require a new refresh token after such a failure.
- Cached data are limited to the **latest readings** needed for offline display; there is no historical measurement database.
- Automatic updates require the application process to be running. When the device sleeps, refresh timers may be delayed; the app checks again when it resumes.
- The HS endpoint may behave differently for other Netatmo devices or change in the future. GST provides a fallback where possible.

If a refresh fails, the last measurements remain visible along with their original timestamps and API source. A pale-red warning indicates that the update failed; successful renewal clears it. With no cached reading, values are replaced by dashes. Diagnostic logs report status codes and generic errors, not credentials or device/home identifiers. Review logs before sharing.

## Project and licence

- **Package:** `harbour-felisnetatmo`
- **Project maintainer:** [MiPal666](https://github.com/MiPal666)
- **Created by Michal with the assistance of Klára (AI).**
- **Felis application family:** [apps.feliscatus.cz](https://apps.feliscatus.cz)
- **Source licence:** [GNU General Public License v3 or later](LICENSE) (`GPL-3.0-or-later`)
- **Changes:** [CHANGELOG.md](CHANGELOG.md)

© 2026 MiPal666 and Felis Netatmo contributors.

Felis Netatmo is an independent community project and is **not affiliated with or endorsed by Netatmo**. Netatmo and Sailfish OS names belong to their respective owners.
