# Configuration

Everything the plugin reads and offers. Written for Hyprland 0.57.2 with the Lua config (`~/.config/hypr/hyprland.lua`). Every example on this page was run in Hyprland 0.57.2 (see [`TESTING.md`](TESTING.md)).

## Loading

```lua
hl.plugin.load(os.getenv("HOME") .. "/.local/lib/hyprland-plugins/hypr-custom-splash.so")
```

## Config value

| Hyprland name | Lua key | Type | Default |
| ------------- | ------- | ---- | ------- |
| `plugin:hypr-custom-splash:text` | `plugin.hypr_custom_splash.text` | string | `""` |

The text to show as the splash, with [templates](#templates). Empty means the plugin changes nothing. The limit is 1024 bytes: longer text is reported in `hyprctl configerrors` and ignored.

Both forms work:

```lua
hl.config({ plugin = { hypr_custom_splash = { text = "hello from my arch box" } } })
hl.config({ ["plugin.hypr_custom_splash.text"] = "hello from my arch box" })
```

If the plugin isn't loaded, for example after a Hyprland update, Hyprland reports the key as unknown in a red banner. Check for the plugin first and you get Hyprland's own splash instead:

```lua
if hl.plugin.hypr_custom_splash then
  hl.config({ plugin = { hypr_custom_splash = { text = "hello from my arch box" } } })
end
```

The dashed form (`["hypr-custom-splash"]`) does **not** work. Hyprland reports it as an unknown key.

The value is applied when the plugin loads and after every config reload. If you remove it, Hyprland's own splash comes back.

## Templates

| Placeholder | Example | Source |
| ----------- | ------- | ------ |
| `{user}` | `sangam` | `$USER`, or the password database |
| `{hostname}` | `archbox` | `gethostname()` |
| `{kernel}` | `6.18.2-arch1-1` | `uname -r` |
| `{uptime}` | `4m`, `3h 12m`, `2d 3h 4m` | system uptime |
| `{time}` | `14:05` | local time, 24-hour |
| `{date}` | `2026-12-15` | local date |

- Unknown placeholders stay as written: `{weather}` shows `{weather}`.
- `{{` and `}}` give literal braces: `{{user}}` shows `{user}`.
- Names are lower-case letters, digits and `_`. `{ user }` and `{User}` are plain text.
- If the text uses `{time}`, `{date}` or `{uptime}`, the splash refreshes just after each full minute, and only redraws if the text changed. Otherwise no timer runs.

## Lua functions

Under `hl.plugin.hypr_custom_splash`:

| Function | Returns | What it does |
| -------- | ------- | ------------ |
| `set(text)` | `true`, or `nil, message` | Shows `text` (templates work) instead of the configured text, until `reset()`. Survives config reloads. Refuses anything that isn't a string of 1 to 1024 bytes, and changes nothing in that case. |
| `reset()` | `true` | Forgets `set()`. The configured text comes back, or Hyprland's own splash if there is none. |
| `get()` | string | The splash shown now, with templates filled in. Same as `hyprctl splash`. |

From a shell:

```bash
hyprctl eval 'hl.plugin.hypr_custom_splash.set("deploy day")'
hyprctl repl 'return hl.plugin.hypr_custom_splash.get()'   # repl prints return values
```

`hyprctl dispatch '<lua>'` does **not** work in 0.57: it wraps its argument in `hl.dispatch()`, which expects a dispatcher.

### Calling the functions from `hyprland.lua`

The functions only exist once the plugin has loaded. On the first pass over `hyprland.lua` they don't exist yet (Hyprland loads plugins after that pass, then reads the config again). A plain top-level call raises an error, and **an error in `hyprland.lua` makes Hyprland drop the whole config, including the plugin load**. So always look the namespace up when you need it and check it:

```lua
local function splash() return hl.plugin.hypr_custom_splash end -- nil until loaded

hl.bind("SUPER + F12", function()
  if splash() then splash().set("brb") end
end)
```

For fixed text, use the `text` config value instead. It has no such problem.

## Recipes

These replace a rotation and splash-pack feature in the plugin itself: Hyprland's Lua already has timers and file reading, so a few lines of config are enough, and you can shape them however you like.

### Rotate through a list

```lua
local splashes = { "ship it", "{user}@{hostname}", "up {uptime}" }
local i = 0

local function next_splash()
  local splash = hl.plugin.hypr_custom_splash -- nil until the plugin has loaded
  if not splash or #splashes == 0 then return end
  i = i % #splashes + 1
  splash.set(splashes[i])
end

next_splash()
hl.timer(next_splash, { timeout = 10 * 60 * 1000, type = "repeat" }) -- every 10 minutes
hl.bind("SUPER + F12", next_splash)                                  -- and on a key
```

Hyprland drops `hl.timer`s on config reload and the config creates a new one, so reloads don't stack timers.

### Splash packs: one splash per line in a file

```lua
-- ~/.config/hypr/splashes/mine.txt: one splash per line; blank lines and lines starting with # are skipped
local function read_pack(path)
  local list = {}
  local f = io.open(path)
  if not f then return list end -- missing file: empty list, no error
  for line in f:lines() do
    local s = line:match("^%s*(.-)%s*$") -- Lua 5.5: loop variables are read-only
    if s ~= "" and s:sub(1, 1) ~= "#" then list[#list + 1] = s end
  end
  f:close()
  return list
end

local splashes = read_pack(os.getenv("HOME") .. "/.config/hypr/splashes/mine.txt")
-- then use next_splash() and hl.timer from "Rotate through a list"
```

### A random pick each time Hyprland starts

```lua
local splashes = { "one", "two", "three" }
if hl.plugin.hypr_custom_splash then -- skipped if the plugin is not loaded
  hl.config({ plugin = { hypr_custom_splash = { text = splashes[math.random(#splashes)] } } })
end
```

## Hyprland's own splash options

These belong to Hyprland and apply to the plugin's text too:

| Option | In 0.57.2 |
| ------ | --------- |
| `misc:disable_splash_rendering` | Hides the splash, including this plugin's text. |
| `misc:col.splash` | Text color, e.g. `misc = { col = { splash = "rgba(ff3030ff)" } }`. |
| `misc:splash_font_family` | Font, e.g. `misc = { splash_font_family = "DejaVu Serif" }`. |
| `misc:splash_font_size` | Doesn't exist. The size comes from the monitor height. |

## Unloading

`hyprctl plugin unload <path>` removes the Lua functions and the config value, stops the timer, and puts back the splash Hyprland had before the plugin changed it.
