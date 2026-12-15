# Configuration

Everything the plugin reads or offers, with defaults. Written for Hyprland 0.57.2 with the Lua config (`~/.config/hypr/hyprland.lua`).

> The Lua syntax below follows from Hyprland's source (see `docs/RESEARCH_NOTES.md`, section 2). It has **not yet been tried in a running Hyprland**. If it doesn't work for you, please open an issue in this repo.

## Loading the plugin

```lua
hl.plugin.load("/home/you/.local/lib/hyprland-plugins/hypr-custom-splash.so")
```

Use the absolute path to the `.so` you built or installed.

## Config values

| Hyprland name | Lua key | Type | Default | What it does |
| ------------- | ------- | ---- | ------- | ------------ |
| `plugin:hypr-custom-splash:text` | `plugin.hypr_custom_splash.text` | string | `""` | Text to show as the splash. Can use templates (below). Empty keeps Hyprland's own random splash. At most 1024 bytes before templates are filled in. |

Hyprland turns `:` into `.` and `-` into `_` when it names a plugin value for Lua, which is why the Lua key uses `hypr_custom_splash`.

Either form should work:

```lua
hl.config({
  plugin = {
    hypr_custom_splash = {
      text = "hello from my arch box",
    },
  },
})
```

```lua
hl.config({ ["plugin.hypr_custom_splash.text"] = "hello from my arch box" })
```

The text is applied when the plugin loads and again after every config reload (`hyprctl reload`, or saving `hyprland.lua`).

## Templates

Both the config text and `set(text)` can use these placeholders:

| Placeholder | Example | Source |
| ----------- | ------- | ------ |
| `{user}` | `sangam` | `$USER`, or the password database |
| `{hostname}` | `archbox` | `gethostname()` |
| `{kernel}` | `6.18.2-arch1-1` | `uname -r` |
| `{uptime}` | `3h 12m`, `2d 3h 4m` | system uptime |
| `{time}` | `14:05` | local time, 24-hour |
| `{date}` | `2026-12-15` | local date |

- An unknown placeholder stays as written: `{weather}` shows `{weather}`.
- `{{` and `}}` give a literal `{` and `}`: `{{user}}` shows `{user}`.
- Names are lower case letters, digits and `_`. `{ user }` or `{User}` is plain text.
- With `{time}`, `{date}` or `{uptime}` in the text, the splash is refreshed just after each full minute. The screen is only redrawn when the text changed. Without them, no timer runs.

```lua
hl.config({
  plugin = {
    hypr_custom_splash = {
      text = "{user}@{hostname} · up {uptime}",
    },
  },
})
```

## Lua functions

All live under `hl.plugin.hypr_custom_splash`. You can call them from `hyprland.lua`, from a keybind, or with `hyprctl dispatch '<lua>'`.

| Function | Returns | What it does |
| -------- | ------- | ------------ |
| `set(text)` | `true`, or `nil, message` | Show `text` instead of the configured text. Stays until `reset()` is called, also across config reloads. Refuses an empty string or more than 1024 bytes. |
| `reset()` | `true` | Forget `set()` and show a new random Hyprland splash. The configured `text` comes back on the next config reload. |
| `get()` | string | The splash text Hyprland is showing now, with templates filled in. |

Example:

```bash
hyprctl dispatch 'hl.plugin.hypr_custom_splash.set("deploy day")'
```

## Hyprland's own splash options

These are Hyprland's, not the plugin's, and still apply to the text the plugin sets:

| Option | Status in this research |
| ------ | ----------------------- |
| `misc:disable_splash_rendering` | Confirmed in 0.57.2 source. Hides the splash, including the plugin's text. |
| `misc:col.splash` | Not confirmed for 0.57.2. |
| `misc:splash_font_family` | Not confirmed for 0.57.2. |
| `misc:splash_font_size` | **Not found.** The splash size is computed from the monitor height. |

## Unloading

`hyprctl plugin unload <path>` removes the Lua functions and puts back the splash Hyprland had before the plugin changed it.
