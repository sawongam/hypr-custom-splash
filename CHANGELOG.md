# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).
Nothing has been released yet.

## [0.1.0] - unreleased

Target: Hyprland 0.57.2.

### Added

- Config value `plugin:hypr-custom-splash:text` (Lua key `plugin.hypr_custom_splash.text`). Empty, the default, leaves Hyprland's splash alone.
- Lua functions `hl.plugin.hypr_custom_splash.set(text)`, `.reset()` and `.get()`.
- The configured text is applied again after every config reload. New monitors and resolution or scale changes keep the text without extra work, because Hyprland re-draws the splash from the stored text.
- Version hash check: the plugin refuses to load against a different Hyprland build and shows a notification.
- Unloading restores the splash Hyprland had before the plugin changed it.
- `get()` (not in the original plan): returns the current splash, handy for scripts and for checking that the plugin works.

### Not built, and why

- The `setsplash` dispatcher from the plan: Hyprland 0.57 turned `addDispatcherV2` into a stub that always fails. Runtime control is through the Lua functions.

### Tested

- Compiles without warnings (g++ 13.3, `-Wall -Wextra`, C++23) against hand-written stand-ins of the Hyprland 0.57.2 declarations listed in `docs/RESEARCH_NOTES.md`. This checks the plugin's own C++, not that the declarations match the real headers.
- **Not yet built against the real Hyprland headers, and not yet loaded into Hyprland.** See `docs/TESTING.md`.
