# Testing

| Kind | Command | Needs |
| ---- | ------- | ----- |
| Unit tests (template parser, system values) | `make test` | a C++23 compiler |
| End-to-end checks | `make smoke` | Hyprland and a running Wayland session, `jq` |
| Pacman hook | `tests/hook.sh` (also runs in CI) | root in a throwaway Arch container; it changes the system |
| Visual and edge cases | the checklist below | Hyprland |

`make smoke` starts a **nested** Hyprland (a window inside your session) with a throwaway config, runs every check against the real plugin, and closes it. Your own session and config are never touched. Run it after every Hyprland update, before changing the compatibility table.

## Log

| Date | Where | What | Result |
| ---- | ----- | ---- | ------ |
| 2026-12-20 | Arch Linux, Hyprland 0.57.2-4 (commit `11cbc6c`), g++ 16.2, Lua 5.5.1 | `make`: build against `/usr/include/hyprland` | No warnings (`-Wall -Wextra -Wpedantic`). Exports `pluginAPIVersion`, `pluginInit`, `pluginExit`; no `STB_GNU_UNIQUE` symbols. |
| 2026-12-20 | Same | `make test`, also with `-fsanitize=address,undefined`, and a clang++ syntax check | 46 checks, 0 failed; clean. |
| 2026-12-20 | Same, nested session | `tests/smoke.sh` | All 22 checks at the time pass. |
| 2026-12-20 | Same, nested session | Manual checklist below | All ticked items passed. |
| 2026-12-26 | Arch Linux, Hyprland 0.57.2-5 (commit `11cbc6c`), g++ 16.2.1, Lua 5.5.1 | `make`, `make test`, `tests/smoke.sh` | No warnings; 46 unit checks and all 23 smoke checks pass. Manual checklist not repeated. |
| 2026-12-30 | Arch Linux, Hyprland 0.57.2-6 (commit `11cbc6c`) | `make test`, `make smoke` | Unit tests and all 24 smoke checks pass. Manual checklist not repeated. |
| 2026-12-30 | `archlinux` Docker container | `tests/hook.sh` | Reinstalling `hyprland` with pacman rebuilds the plugin as the user; a failed build leaves the installed plugin alone; the hook uninstalls. |

## What `tests/smoke.sh` checks

Loads from `hyprland.lua`; config text with templates; no config errors; `set()`/`get()`/`reset()` and their return values; `set(42)`, `set("")` and over-long text are refused without changing anything; escapes and unknown placeholders; `set()` survives a reload; `reset()` brings back the config text; the dotted config key; over-long config text is a config error and is not shown; no text means Hyprland's own splash; text kept after hotplugging an output and changing its mode and scale; unload restores Hyprland's splash and removes the Lua functions; the guarded config from the README gives no error without the plugin; 10 load/unload cycles; the `.so` is unmapped after unload.

## Manual checklist

Tested 2026-12-20, Hyprland 0.57.2, nested session, with screenshots (`grim`):

- [x] The text is actually drawn on screen, bottom centre (screenshot).
- [x] Hotplugged output shows the text (screenshot).
- [x] After a mode and scale change it is redrawn at the new size (screenshot).
- [x] `misc:col.splash` and `misc:splash_font_family` style the plugin's text (red serif screenshot).
- [x] `{time}` changes right at the minute (observed 10:22 → 10:23 at :00.75); text without time placeholders starts no timer.
- [x] After unloading with a `{time}` timer running, Hyprland survives the next minute tick (timer really removed).
- [x] Loading a second copy fails cleanly, and the first copy keeps working.
- [x] A forced version mismatch (a scratch build with the check inverted) is refused with "version mismatch". Hyprland keeps running.
- [x] Exiting Hyprland with the plugin loaded and a timer running: exit code 0, no crash report.
- [x] hyprpaper 0.8.5: draws the plugin's text, read once at hyprpaper start; a later `set()` is not picked up until hyprpaper restarts (screenshots).
- [x] Recipes in `CONFIG.md`: rotation with `hl.timer` (no stacking after 3 reloads), splash file, random pick, keybind registration (`hyprctl binds`), from a cold start.
- [x] The dashed config key is rejected as an unknown key.
- [x] `hyprctl dispatch '<lua>'` doesn't run Lua in 0.57; `hyprctl eval` and `hyprctl repl` do.
- [ ] Pressing the keybind physically (registration checked, key press not simulated).
- [ ] The plugin's own notification on version mismatch, seen on screen (Hyprland's own error message was seen).
- [ ] A real monitor unplugged and plugged back in (nested outputs were used).
- [x] Loaded in a main (non-nested) session from `hyprland.lua` with `hyprctl reload` (2026-12-26, 0.57.2-5, one monitor).
- [ ] Install through `hyprpm`.
- [ ] swww / swaybg covering the splash.
