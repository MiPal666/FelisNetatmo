# Changelog

All notable changes to Felis Netatmo are documented here.

This project follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) conventions. Application versions and RPM package release revisions are separate: the first public application version is **0.1.0**, and the tested RPM build is **0.1.0-15**. Earlier `-1` through `-14` packages were internal development/test iterations, not separate public releases.

## [1.0.1] — Unreleased

### Security

- Move Netatmo OAuth credentials and tokens to Sailfish Secrets with verified migration, owner-only access, crash-recovery journal, and explicit recovery of unsaved rotated tokens while the process remains open.
- Reject HTTP redirects, require verified TLS 1.2 or later, and bound OAuth and measurements responses.
- Keep Sailjail enabled with Internet and Secrets permissions only; add executable hardening build flags.

### Changed

- Update English/Czech help and error messages. Preserve measurements, cover, refresh interval, HS/GST fallback and offline readings.

## [1.0.0] — 2026-12-06

### Changed

- Stable release, RPM version 1.0.0-1.
- Standardised About page with the original application icon, dynamic RPM version, credits and project links.
- Separate Help page accessible from the main menu and About, preserving all existing help and privacy information and adding Netatmo API setup instructions.
- Updated Czech translations for About and Help.
- Updated documentation and RPM metadata.
- Measurement handling, Netatmo API, credentials, refresh behaviour and cover are unchanged.

## [0.1.0] — 2026-10-14

### Added

- First public release of a native Sailfish OS Netatmo weather-station viewer.
- Readings for one main indoor station and one `NAModule1` outdoor module.
- Compact outside-first interface with Felis cat artwork, temperature readouts, humidity, pressure, noise and outdoor battery state.
- Four-level indoor CO₂ indicator with matching leaf artwork: green below 1,000 ppm; yellow 1,000–1,399; orange 1,400–1,999; red from 2,000 ppm.
- `homestatus` (**HS**) readings with `getstationsdata` (**GST**) discovery/fallback; visible API source and timestamps including seconds.
- Netatmo OAuth2 token renewal, including persistence of rotated refresh tokens.
- Manual Refresh from the PullDownMenu and cover; configurable automatic refresh every 1–60 minutes while running (default 5).
- Offline caching of the last valid readings, visible error indication and recovery after successful refresh.
- Native Sailfish cover displaying indoor and outdoor temperatures.
- English default language, Czech localisation and About page.
- Demo data before the account is configured; hidden after credentials are saved.
- GPL-3.0-or-later licensing and build instructions.

### Notes

- The initial release supports **only one indoor base and one outdoor module**. Rain gauges, wind gauges, additional modules and multiple stations are not displayed.
- The CO₂ colours are **application display choices**, not manufacturer-certified thresholds.
- In the HS response, outdoor battery is displayed as a qualitative state when a battery percentage is not available.
- SDK packaging deliberately uses `%setup -q`, installs individual QML assets and compiles translations directly with `lrelease`, for compatibility with tested Sailfish build tooling.
