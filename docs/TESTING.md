# Testing

Two kinds of tests:

- **Unit tests** for the parts with no Hyprland dependency. Run with `make test`.
- **Manual tests** for everything that needs a running Hyprland. The checklist below is the record. Tick an item only after running it, and write the date, Hyprland version and machine.

## Log of what has been run

| Date | Where | What | Result |
| ---- | ----- | ---- | ------ |
| 2026-12-15 | Cloud container, Ubuntu 24.04, g++ 13.3, no Hyprland | v0.1 `main.cpp` and `hyprland_glue.cpp` compiled with `-fsyntax-only -Wall -Wextra -std=c++23` against hand-written stand-ins for the researched Hyprland declarations | No errors, no warnings. Says nothing about the real headers. |
| 2026-12-15 | Same | v0.2 `make test` | 65 checks, 0 failed. Same result with `-fsanitize=address,undefined`. No warnings with `-Wall -Wextra -Wpedantic` (g++ 13.3, clang). |
| 2026-12-15 | Same | v0.2 plugin logic in a throwaway harness (not in the repo) that fakes the Hyprland calls: empty config leaves the splash alone; `set` with a template fills it in and redraws both fake monitors; reload with the same text doesn't redraw; bad `set` input returns `nil, message`; `reset`; config text with `{{x}}`; `{time}` starts the timer and plain text stops it; empty config restores; unload restores and removes the Lua functions; the listener is gone after unload; ten load and unload cycles. With sanitizers. | All passed. Tests the plugin's own decisions only. |

## Manual checklist (needs a running Hyprland 0.57.x)

Safest first: a nested session (start `Hyprland` from inside your current Wayland session) or a second TTY. Load into your main session only after that works.

### Build

- [ ] `make` builds `build/hypr-custom-splash.so` against `/usr/include/hyprland` with no errors.
- [ ] `nm -D --defined-only build/hypr-custom-splash.so | grep plugin` shows `pluginAPIVersion`, `pluginInit`, `pluginExit`.
- [ ] `readelf -Ws build/hypr-custom-splash.so | grep UNIQUE` prints nothing (so it can be unloaded).

### Load and show text

- [ ] `hyprctl plugin load $PWD/build/hypr-custom-splash.so` succeeds; `hyprctl plugin list` shows it.
- [ ] With no config text, the splash doesn't change.
- [ ] `hyprctl dispatch 'hl.plugin.hypr_custom_splash.set("test one")'` shows "test one" on every monitor.
- [ ] `hyprctl splash` prints "test one" (if that command exists in 0.57).
- [ ] `hyprctl dispatch 'hl.plugin.hypr_custom_splash.get()'` returns the text (check how hyprctl shows return values).
- [ ] `set(42)` and `set("")` return an error and change nothing.

### Config

- [ ] `hl.config({ plugin = { hypr_custom_splash = { text = "from config" } } })` in `hyprland.lua` plus `hyprctl reload` shows "from config".
- [ ] The dotted form `["plugin.hypr_custom_splash.text"]` works too.
- [ ] Try the dashed form `["hypr-custom-splash"]` and record whether it works.
- [ ] Change the text in the config and reload: the new text shows.
- [ ] Empty the text and reload: Hyprland's original splash comes back.
- [ ] After `set()`, a reload keeps the runtime text.
- [ ] `reset()` shows a random Hyprland splash; the next reload brings the config text back.
- [ ] `misc:disable_splash_rendering = true` hides it; the plugin doesn't fight it.
- [ ] Check whether `misc:col.splash` and `misc:splash_font_family` exist (`hyprctl getoption`).

### Templates (v0.2)

- [ ] `set("{user}@{hostname} {kernel}")` shows the real values.
- [ ] `set("{time}")` changes at the next full minute, and not more often (watch `hyprctl` / GPU use, or add a log).
- [ ] `set("plain")` after a `{time}` text stops the minute refresh.
- [ ] `set("{{time}}")` shows `{time}` literally and doesn't start a timer.

### Monitors

- [ ] Turn a monitor off and on (`hyprctl keyword` / Lua equivalent, or unplug): text is kept.
- [ ] Change scale or resolution: text is kept and re-rendered at the right size.
- [ ] Hotplug a second monitor: it shows the text.

### Unload and reload

- [ ] `hyprctl plugin unload <path>` restores the splash that was there before.
- [ ] Load and unload ten times in a row without a crash or leak in behaviour.
- [ ] After unload, `hl.plugin.hypr_custom_splash` is gone.

### Wrong version

- [ ] A `.so` built against other headers refuses to load and shows a notification (e.g. build against a different Hyprland version in a container).

### hyprpaper

- [ ] With hyprpaper running and `splash = true` (its default), does hyprpaper show the plugin's text? After `set()`? After restarting hyprpaper?
- [ ] With `splash = false` in `hyprpaper.conf`, is any splash visible?
- [ ] Record the result in the README's "where the splash shows up" section.
