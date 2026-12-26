# hypr-custom-splash

Hyprland puts a random line of text at the bottom of its default wallpaper, like "Help I forgot to install kitty". You can change its color and font, but not what it says. This plugin lets you write your own.

```lua
hl.config({
  plugin = {
    hypr_custom_splash = {
      text = "{user}@{hostname} · {time}",
    },
  },
})
```

You can use `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}` and `{date}`. The last three update every minute.

## Install

You need Hyprland 0.57.x with the Lua config, CMake, pkg-config and a C++23 compiler. Tested on Arch with Hyprland 0.57.2.

```bash
git clone https://github.com/sawongam/hypr-custom-splash
cd hypr-custom-splash
make install
```

Then load it in `~/.config/hypr/hyprland.lua`:

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")
```

Run `make install` again after every Hyprland update. The plugin won't load on a version it wasn't built for.

There is a `hyprpm.toml` too, but I haven't tested installing with hyprpm yet.

## Change it on the fly

```bash
hyprctl eval 'hl.plugin.hypr_custom_splash.set("deploy day")'
hyprctl eval 'hl.plugin.hypr_custom_splash.reset()'   # back to the text in your config
```

These work from keybinds as well. [docs/CONFIG.md](docs/CONFIG.md) has examples for that, for rotating through a list, and for reading splashes from a file.

## Not seeing your text?

- **hyprpaper** only reads the splash when it starts. Restart it after using `set()`.
- **swww, swaybg** and similar cover the splash completely.
- `misc:disable_splash_rendering = true` turns the splash off.

This isn't an official Hyprland project, so please report bugs here and not to them.
