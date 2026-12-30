# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- `make install-hook` (Arch): a pacman hook that rebuilds the plugin after every Hyprland update. `make uninstall-hook` removes it.
- `make rebuild`: clean build and install, for use after a Hyprland update.

### Changed

- `make install` swaps the new file into place instead of copying over the old one, so it is safe while Hyprland has the plugin loaded.
- The config examples check that the plugin is loaded, so a plugin that needs a rebuild no longer causes a config error.

### Fixed

- `make smoke` failed with "Permission denied" in a fresh clone.

## [0.1.0] - 2026-12-26

First version. Target: Hyprland 0.57.2.

### Added

- Config value `plugin:hypr-custom-splash:text` (Lua: `plugin.hypr_custom_splash.text`). Empty, the default, changes nothing. Text over 1024 bytes is reported as a config error.
- Templates: `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}`, `{date}`, with `{{` and `}}` for literal braces. Unknown placeholders stay as written.
- A refresh just after each full minute, only when the text uses `{time}`, `{date}` or `{uptime}`, and a redraw only when the text changed.
- Lua functions `hl.plugin.hypr_custom_splash.set(text)`, `reset()` and `get()`.
- The text is kept across config reloads, monitor hotplug, and resolution and scale changes.
- Version check: refuses to load on a different Hyprland build, with a notification.
- Unloading stops the timer, removes the Lua functions and puts Hyprland's splash back.
- `tests/smoke.sh` (`make smoke`): end-to-end checks in a nested Hyprland.
- Lua recipes for rotating lists, splash files and random picks in `docs/CONFIG.md`.

### Not built, and why

- A `setsplash` dispatcher: in 0.57, `addDispatcherV2` is a stub that always fails. Lua functions replace it.
- Rotation and splash packs inside the plugin: Hyprland's Lua config already has `hl.timer` and `io`, so a few lines of config do this (tested recipes in `docs/CONFIG.md`). The plugin stays small.

### Tested

On Arch Linux with Hyprland 0.57.2, in nested Hyprland sessions. See `docs/TESTING.md`.
