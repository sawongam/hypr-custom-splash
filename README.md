# hypr-custom-splash

Put your own text on the Hyprland wallpaper instead of a random quote.

> **Status: early development.** Nothing below is released yet. The "Planned" sections describe where the project is going, not what works today.

## Why this exists

When you start Hyprland with its default wallpaper, it draws a small line of text in the corner: "Help I forgot to install kitty", "something <time here> and still no new splash", and so on. It's picked at random from a list that is compiled into Hyprland itself.

You can change its color (`misc:col.splash`), its font (`misc:splash_font_family`) or turn it off (`misc:disable_splash_rendering`). You can't change what it says.

I wanted my own text there. Something personal that I see every time I log in to my Arch setup. Hyprland's maintainers have decided not to add this to core ([hyprwm/Hyprland#4354](https://github.com/hyprwm/Hyprland/issues/4354)), and a plugin is the way they point people to. So this is that plugin.

## What it will do

**Planned for v0.1**

- Set one fixed splash from your config: `plugin:hypr-custom-splash:text`
- Change it while Hyprland is running, without a restart
- Pick up config reloads
- Keep Hyprland's own splash if you don't set anything

**Planned after that**

- Templates in the text: `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}`, `{date}`
- A list of splashes that rotate on a timer or on a keybind
- Splash packs: themed text files you can share
- A small `hyprctl` interface to read the current splash and pick another one

## Install (planned)

```bash
hyprpm add https://github.com/sawongam/hypr-custom-splash
hyprpm enable hypr-custom-splash
```

Or build it yourself:

```bash
git clone https://github.com/sawongam/hypr-custom-splash
cd hypr-custom-splash
make
```

Requires the Hyprland development headers (`hyprland` on Arch ships them in `/usr/include/hyprland`), a C++ compiler with C++23 support, CMake and pkg-config.

## Usage (planned)

In your Lua config (`~/.config/hypr/hyprland.lua`):

```lua
hl.config({
  plugin = {
    ["hypr-custom-splash"] = {
      text = "hello from my arch box",
    },
  },
})
```

At runtime:

```bash
hyprctl dispatch 'hl.plugin.hypr_custom_splash.set("new text")'
```

The exact option and function names may change before the first release.

## Important: where the splash shows up

Hyprland only draws the splash on its **built-in background**. If you use a wallpaper tool such as `hyprpaper`, `swww` or `swaybg`, that tool paints over it and you won't see the splash. This plugin does not change that. If you want your own text on top of a custom wallpaper, put it in the wallpaper image or use a widget tool instead.

## Compatibility

Hyprland plugins are built against one specific Hyprland version and refuse to load on another. The first target is **Hyprland 0.57.x**. Support for other versions will be listed here once it has been tested.

## Contributing

Issues and pull requests are welcome, in this repo. Please don't report problems with this plugin to the Hyprland project, since they didn't write it.

## License

MIT. See `LICENSE`.

## About

I'm [Sangam](https://github.com/sawongam). I build small tools for problems I run into myself, such as [droidkit](https://github.com/sawongam/droidkit), [gnirehtet-gui](https://github.com/sawongam/gnirehtet-gui) and [zed-flutter-run](https://github.com/sawongam/zed-flutter-run). This is my first Hyprland plugin.
