# hypr-custom-splash

A Hyprland plugin that replaces the random splash text on the default wallpaper with your own text.

> **Unofficial third-party plugin.** It is not made or supported by the Hyprland project. Please report problems here, not to Hyprland.

## Why

Hyprland draws a random line ("Help I forgot to install kitty", ...) at the bottom of its default wallpaper. The lines are compiled into Hyprland, and you can change their color, font or turn them off, but not what they say. The maintainers decided not to add this to core ([hyprwm/Hyprland#4354](https://github.com/hyprwm/Hyprland/issues/4354)) and pointed people to plugins. This is that plugin.

## Features

- Set the splash from `hyprland.lua`, with live values: `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}`, `{date}`
- Change it at runtime from Lua, a keybind or `hyprctl`: `set(text)`, `reset()`, `get()`
- Keeps your text across config reloads, new monitors, and resolution or scale changes
- `{time}`, `{date}` and `{uptime}` refresh once a minute, and only when the text uses them
- Rotating lists and splash files are a few lines of Lua (see [recipes](docs/CONFIG.md#recipes))
- Changes nothing if you set no text, and puts Hyprland's own splash back when unloaded
- Refuses to load on a Hyprland version it wasn't built for, instead of crashing

## Install

You need Hyprland 0.57.x, CMake, pkg-config and a C++23 compiler. On Arch, the `hyprland` package already includes the headers.

```bash
git clone https://github.com/sawongam/hypr-custom-splash
cd hypr-custom-splash
make            # builds build/hypr-custom-splash.so
make install    # copies it to ~/.local/lib/hyprland-plugins/
```

Load it from `~/.config/hypr/hyprland.lua`:

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")
```

Or try it once without editing your config: `hyprctl plugin load "$PWD/build/hypr-custom-splash.so"`.

**Rebuild after every Hyprland update.** Plugins are tied to one Hyprland build. This one shows an error and refuses to load on any other.

<details>
<summary>hyprpm (not tested yet)</summary>

On Arch, `hyprpm` is a separate package: `sudo pacman -S hyprpm`. The repo has a `hyprpm.toml`, but installing through hyprpm hasn't been tested yet.

```bash
hyprpm update
hyprpm add https://github.com/sawongam/hypr-custom-splash
hyprpm enable hypr-custom-splash
```

</details>

## Usage

```lua
hl.config({
  plugin = {
    hypr_custom_splash = {
      text = "{user}@{hostname} · {time}",
    },
  },
})
```

Note the underscores: Hyprland turns `-` into `_` in plugin names for Lua.

At runtime:

```bash
hyprctl eval 'hl.plugin.hypr_custom_splash.set("deploy day")'
hyprctl eval 'hl.plugin.hypr_custom_splash.reset()'   # back to the configured text
hyprctl splash                                        # prints the current splash
```

Use `hyprctl eval`, not `hyprctl dispatch`: in 0.57, `dispatch` expects a dispatcher, not Lua code.

Every option, function and recipe is in [`docs/CONFIG.md`](docs/CONFIG.md).

## Where the splash shows up

Hyprland draws the splash on its built-in background. What you see depends on your wallpaper tool:

| Setup | What you see |
| ----- | ------------ |
| No wallpaper tool | Your text, updated immediately. |
| **hyprpaper** | hyprpaper draws the splash itself on top of your wallpaper (its `splash` option, on by default). It reads the text **once, when hyprpaper starts**. Text set in `hyprland.lua` shows up normally. After `set()` at runtime, restart hyprpaper to see the change. |
| swww, swaybg and similar | Nothing. They cover Hyprland's background. |

`misc:disable_splash_rendering = true` hides Hyprland's splash, including this plugin's text. `misc:col.splash` and `misc:splash_font_family` still style it. There is no font size option: Hyprland sizes the splash from the monitor height.

## Compatibility

| Hyprland | Status |
| -------- | ------ |
| 0.57.2 (Arch `hyprland 0.57.2-4`) | Tested: builds without warnings, and all end-to-end checks in `tests/smoke.sh` pass. |

CI (`.github/workflows/ci.yml`) builds against whatever Hyprland Arch ships on the day it runs, and runs the unit tests.

## Development

```bash
make test     # unit tests, no Hyprland needed
make smoke    # end-to-end checks in a nested Hyprland window; your session is not touched
make format   # clang-format
```

How it works and why it's done this way: [`docs/RESEARCH_NOTES.md`](docs/RESEARCH_NOTES.md). Test log and manual checklist: [`docs/TESTING.md`](docs/TESTING.md).

## Contributing

Issues and pull requests are welcome in this repo. Please don't report problems with this plugin to the Hyprland project, since they didn't write it.

## License

MIT. See [`LICENSE`](LICENSE).

## About

I'm [Sangam](https://github.com/sawongam). I build small tools for problems I run into myself, such as [droidkit](https://github.com/sawongam/droidkit), [gnirehtet-gui](https://github.com/sawongam/gnirehtet-gui) and [zed-flutter-run](https://github.com/sawongam/zed-flutter-run). This is my first Hyprland plugin.
