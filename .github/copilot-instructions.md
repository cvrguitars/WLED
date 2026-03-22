## Purpose
Short, practical guidance to help AI coding agents be productive in this repository.

## Quick Start (build & test)
- **Install node deps:** `npm ci` in the repo root (used by HTML build). See [package.json](package.json).
- **Build HTML UI:** `npm run build` — produces `wled00/html_ui.h` and `wled00/html_*.h` via `tools/cdata.js`.
- **Build firmware (PlatformIO):** choose an environment from [platformio.ini](platformio.ini) and run:

```bash
platformio run -e <env>        # build a specific env
platformio run -e <env> -t upload  # build + upload
# or use the workspace tasks: "Build: HTML and binary" (invokes npm build + pio build)
```

Notes: `pio-scripts/build-html.py` will auto-run `npm ci` and `npm run build` if required. See [pio-scripts/build-html.py](pio-scripts/build-html.py).

## Big-picture architecture
- Source root: [wled00](wled00/) — main Arduino/ESP code (C++/headers). UI pages and web assets live in [wled00/data](wled00/data).
- Build glue: [platformio.ini](platformio.ini) defines dozens of build environments (ESP8266, ESP32 variants, S3, C3, etc.), board/partition CSVs live in `boards/` and `tools/`.
- HTML pipeline: web assets -> `tools/cdata.js` -> generated header(s) `wled00/html_ui.h` and `wled00/html_*.h` included in the firmware. The Node toolchain + npm scripts are required for UI changes.
- User extensions: [usermods/](usermods/) contains modular usermods; each follows local readme conventions and can be enabled via build flags or compiled-in by adding code and flags.
- Build scripts: pre/post PlatformIO scripts live in [pio-scripts/]; important ones are `set_version.py`, `build-html.py`, `output_bins.py`, `strip-floats.py`.

## Project-specific conventions and patterns
- `src_dir` is set to `./wled00` (PlatformIO). Avoid moving the main source tree.
- Web assets: author new UI/html pages under `wled00/data/*.htm`. The build script detects changes and regenerates headers.
- Board-specific customizations: use `platformio_override.ini` (sample provided) to make local board/env changes without altering upstream `platformio.ini`.
- Library versions are pinned in `platformio.ini` (`lib_deps`) — update with care to avoid breaking legacy builds.
- Build-flags: features and usermods are toggled via `-D` defines in `platformio.ini` (e.g. `-D USERMOD_<NAME>` or `-DWLED_USE_MY_CONFIG`). When adding a feature, add a corresponding define and document it in the usermod README.

## Integration points & external dependencies
- Node.js (npm) is required for the HTML generation pipeline. `npm ci` installs `dev` dependencies used by `tools/cdata.js`.
- PlatformIO toolchain for building/flashing firmware. Refer to `platformio.ini` for required platform versions and `platform_packages` settings.
- External libs are pulled via `lib_deps` (PlatformIO) and occasionally via direct Git URLs in `platformio.ini`.

## Common workflows for contributors
- Update UI: edit `wled00/data/*.htm` -> `npm run build` -> commit generated `wled00/html_ui.h` (CI expects generated headers present).
- Add a usermod: create `usermods/<YourMod>/` with source and `readme.md`, follow patterns in existing usermods, and add any required `-D` flags to `platformio_override.ini` for local testing.
- Release/testing: `pio-scripts/output_bins.py` collects firmware images into `build_output/` — inspect that directory for published artifacts.

## Files to read for examples
- [platformio.ini](platformio.ini) — full build matrix, flags, lib pins, and pre/post scripts.
- [pio-scripts/build-html.py](pio-scripts/build-html.py) — how HTML build is invoked automatically during firmware build.
- [package.json](package.json) and `tools/cdata.js` — JS pipeline that inlines and minifies the UI.
- [wled00/](wled00/) and [usermods/](usermods/) — C++ code and examples of extension patterns.

## Guidance for AI agents
- Prefer small, targeted patches consistent with existing style and preprocessor patterns; preserve `-D` flags and environment variants in `platformio.ini`.
- When touching UI, run `npm run build` and include regenerated header(s) in the same PR.
- When adding or modifying usermods, include `readme.md` under the new usermod directory following patterns in existing usermods.
- Avoid upgrading pinned library versions or platform packages unless a change is scoped to a single env and verified to build.

---
If anything here is unclear or you'd like me to expand a section (build examples, common env names to use, or a checklist for adding usermods), tell me which part to iterate on.
