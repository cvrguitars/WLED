# Playlist Controller usermod

Provides two momentary button inputs to step forward/back through the currently active playlist.

Usage

- Place your momentary buttons between the configured GPIO and GND (default expects active-low). You can change pins in `cfg.json` under `playlist_controller` or override defaults via build flags.

Config keys (cfg.json)

- `playlist_controller.forwardPin` : GPIO for forward button (default -1)
- `playlist_controller.backPin`    : GPIO for back button (default -1)
- `playlist_controller.activeLow`  : boolean, true for pull-to-ground buttons (default true)
- `playlist_controller.debounceMs` : debounce time in milliseconds (default 50)

Enable

- Define `USERMOD_PLAYLIST_CONTROLLER` in your build flags (e.g. `platformio_override.ini`) and add the include/register lines to `wled00/usermods_list.cpp`.

Notes

- When a button is pressed the playlist is suspended (so it won't auto-advance) and the usermod steps the playlist index and applies the selected preset.
- This usermod follows conventions used by other usermods (uses `pinManager.allocatePin`).
