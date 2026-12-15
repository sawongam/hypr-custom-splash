# hypr-custom-splash

Put your own text on the Hyprland wallpaper instead of a random quote.

> **Unofficial third-party plugin.** It is not made or supported by the Hyprland project. Please report problems here, not to Hyprland.

> **Status: early development, nothing released.** v0.1 and v0.2 are written but have **not yet been built against the real Hyprland headers or loaded into Hyprland**. Until that happens, treat everything under "Usage" as expected behaviour, not tested behaviour. See [`docs/TESTING.md`](docs/TESTING.md) for what has and hasn't been run.

## Why this exists

When you start Hyprland with its default wallpaper, it draws a small line of text in the corner: "Help I forgot to install kitty", "something <time here> and still no new splash", and so on. It's picked at random from a list that is compiled into Hyprland itself.

You can change its color (`misc:col.splash`), its font (`misc:splash_font_family`) or turn it off (`misc:disable_splash_rendering`). You can't change what it says.

I wanted my own text there. Something personal that I see every time I log in to my Arch setup. Hyprland's maintainers have decided not to add this to core ([hyprwm/Hyprland#4354](https://github.com/hyprwm/Hyprland/issues/4354)), and a plugin is the way they point people to. So this is that plugin.

## What it does

**Written, not yet tested in Hyprland (v0.1, v0.2)**

- Set your own splash from your config: `plugin.hypr_custom_splash.text`
- Change it while Hyprland is running: `hl.plugin.hypr_custom_splash.set(text)`, `reset()`, `get()`
- Picks up config reloads; keeps your text on new monitors and after resolution or scale changes
- Leaves Hyprland's splash alone if you don't set anything, and puts it back when unloaded
- Templates in the text: `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}`, `{date}`, refreshed once a minute only when the text needs it (the template parser is unit tested)

**Planned**

- A list of splashes that rotate on a timer or on a keybind
- Splash packs: themed text files you can share
- Commands to read the current splash and pick another one

## Install

Requires Hyprland 0.57.x with its development headers (on Arch the `hyprland` package ships them in `/usr/include/hyprland`), a C++23 compiler, CMake and pkg-config.

### Build it yourself

```bash
git clone https://github.com/sawongam/hypr-custom-splash
cd hypr-custom-splash
make            # builds build/hypr-custom-splash.so
make install    # copies it to ~/.local/lib/hyprland-plugins/
make test       # unit tests; these don't need Hyprland
```

Then load it from `hyprland.lua`:

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")
```

Or try it once without touching your config:

```bash
hyprctl plugin load "$PWD/build/hypr-custom-splash.so"
```

Rebuild after every Hyprland update. The plugin refuses to load if it was built for a different Hyprland version.

### hyprpm (planned)

On Arch, `hyprpm` is its own package: `sudo pacman -S hyprpm`. The repo has a `hyprpm.toml`, but installing through hyprpm hasn't been tested yet.

```bash
hyprpm add https://github.com/sawongam/hypr-custom-splash
hyprpm enable hypr-custom-splash
```

## Usage

In `~/.config/hypr/hyprland.lua`:

```lua
hl.config({
  plugin = {
    hypr_custom_splash = {
      text = "hello from my arch box",
      -- or with templates: "{user}@{hostname} · {time}"
    },
  },
})
```

Note the underscores: Hyprland names plugin values for Lua with `-` turned into `_`.

At runtime:

```bash
hyprctl dispatch 'hl.plugin.hypr_custom_splash.set("new text")'
hyprctl dispatch 'hl.plugin.hypr_custom_splash.reset()'
```

Every option and function is in [`docs/CONFIG.md`](docs/CONFIG.md).

## Important: where the splash shows up

Hyprland draws the splash on its **built-in background**. What you see depends on your wallpaper tool:

- **No wallpaper tool:** you see Hyprland's splash, so you see this plugin's text.
- **hyprpaper:** hyprpaper draws Hyprland's splash on top of your wallpaper by default (its `splash` option, default `true`). Whether it picks up text set by this plugin, and when, **hasn't been tested yet**. It most likely reads the text once when hyprpaper starts.
- **swww, swaybg and similar:** they paint over Hyprland's background, so you won't see the splash.

`misc:disable_splash_rendering = true` hides the splash, including this plugin's text.

## Compatibility

Hyprland plugins are built against one specific Hyprland version and refuse to load on another.

| Hyprland | Status |
| -------- | ------ |
| 0.57.2 | Target. Written against its source; not yet built or loaded. |

The CI workflow in `.github/workflows/ci.yml` builds against whatever `hyprland` package Arch ships on the day it runs. It is not enabled yet.

## Contributing

Issues and pull requests are welcome, in this repo. Please don't report problems with this plugin to the Hyprland project, since they didn't write it.

## License

MIT. See `LICENSE`.

## About

I'm [Sangam](https://github.com/sawongam). I build small tools for problems I run into myself, such as [droidkit](https://github.com/sawongam/droidkit), [gnirehtet-gui](https://github.com/sawongam/gnirehtet-gui) and [zed-flutter-run](https://github.com/sawongam/zed-flutter-run). This is my first Hyprland plugin.
