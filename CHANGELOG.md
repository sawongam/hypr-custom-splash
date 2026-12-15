# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).
Nothing has been released yet.

## [0.2.0] - unreleased

Target: Hyprland 0.57.2.

### Added

- Templates in the splash text: `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}`, `{date}`. Unknown placeholders stay as written. `{{` and `}}` give literal braces.
- The parser (`src/template.cpp`) and the value lookup (`src/sysinfo.cpp`) have no Hyprland dependency and are unit tested (`make test`).
- If the text uses `{time}`, `{date}` or `{uptime}`, a timer refreshes it just after each full minute. The splash is only redrawn when the text actually changed. No timer runs for text without those placeholders.

### Tested

- `make test`: 65 checks pass, also under AddressSanitizer and UndefinedBehaviorSanitizer (g++ 13.3). Clean with `-Wall -Wextra -Wpedantic` on g++ and clang.
- The plugin logic (set, reset, get, reload, empty config, timer start and stop, unload, ten load and unload cycles) passes in a throwaway harness that fakes the few Hyprland functions the plugin calls, under sanitizers. This tests the plugin's own decisions, not Hyprland.
- **Still not built against the real Hyprland headers, and not loaded into Hyprland.**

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
