# hypr-custom-splash

Hyprland puts a random line of text at the bottom of its default wallpaper, like "Help I forgot to install kitty". You can change its color and font, but not what it says. This plugin lets you write your own.

## Install

You need Hyprland 0.57.x with the Lua config. On Arch:

```bash
sudo pacman -S --needed base-devel cmake git
git clone https://github.com/sawongam/hypr-custom-splash
cd hypr-custom-splash
make install
```

On other distros you need CMake, pkg-config, a C++23 compiler and the Hyprland headers. I've only tested it on Arch with Hyprland 0.57.2.

## Set your text

Add this to the end of `~/.config/hypr/hyprland.lua`:

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")
if hl.plugin.hypr_custom_splash then -- skipped if the plugin is not loaded
  hl.config({ plugin = { hypr_custom_splash = { text = "welcome back, {user}" } } })
end
```

Save it, and `hyprctl splash` should print your text. If you use hyprpaper, restart it to see the text on screen.

Want a random one each time Hyprland starts? Use a list instead:

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")

local splashes = {
  "ship it",
  "welcome back, {user}",
  "it works on {hostname}",
}
if hl.plugin.hypr_custom_splash then -- skipped if the plugin is not loaded
  hl.config({ plugin = { hypr_custom_splash = { text = splashes[math.random(#splashes)] } } })
end
```

You can use `{user}`, `{hostname}`, `{kernel}`, `{uptime}`, `{time}` and `{date}` in the text.

## Updating

The plugin only loads in the exact Hyprland build it was compiled for, so it has to be rebuilt after every Hyprland update. That includes package updates where the version looks the same (`0.57.2-5` to `0.57.2-6`), because the libraries underneath may have changed.

On Arch, let pacman do it for you. Run this once, as your normal user:

```bash
make install-hook
```

It adds a pacman hook that rebuilds the plugin, as you and not as root, each time Hyprland is updated. Log out and back in after the update, as you would for Hyprland itself. Keep the cloned folder, since the hook builds from it; if you move it, run `make install-hook` again. `make uninstall-hook` removes the hook.

To rebuild by hand instead, then log out and back in:

```bash
make rebuild
```

To get a newer version of the plugin, run `git pull` first. You may need that after a big Hyprland release, which can change things the plugin relies on.

There is a `hyprpm.toml` too, but I haven't tested installing with hyprpm yet.

## Change it on the fly

```bash
hyprctl eval 'hl.plugin.hypr_custom_splash.set("deploy day")'
hyprctl eval 'hl.plugin.hypr_custom_splash.reset()'   # back to the text in your config
```

These work from keybinds as well. [docs/CONFIG.md](docs/CONFIG.md) has examples for that, for rotating on a timer, and for keeping your splashes in a text file.

## Not seeing your text?

- **`unknown config key 'plugin.hypr_custom_splash.text'`** means the plugin isn't loaded, usually because Hyprland was updated. Run `make rebuild`, then log out and back in. `hyprctl reload` doesn't retry a plugin that failed to load. To avoid logging out, run `hyprctl plugin load ~/.local/lib/hyprland-plugins/hypr-custom-splash.so`, then `hyprctl reload`.
- **hyprpaper** only reads the splash when it starts. Restart it after using `set()`.
- **swww, swaybg** and similar cover the splash completely.
- `misc:disable_splash_rendering = true` turns the splash off.

This isn't an official Hyprland project, so please report bugs here and not to them.
