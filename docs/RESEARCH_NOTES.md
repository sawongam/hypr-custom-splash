# Research notes

How Hyprland 0.57.2 handles the splash and plugins, as far as this plugin depends on it. Everything here was checked on 2026-12-20 on Arch Linux against the installed `hyprland 0.57.2-4` (commit `11cbc6c577b84ffb1edf4df3fc5b6128c3ae6947`): the headers in `/usr/include/hyprland`, the Lua stubs in `/usr/share/hypr/stubs/hl.meta.lua`, and the running compositor (nested sessions, see [`TESTING.md`](TESTING.md)).

An earlier draft of these notes was written in a cloud container without Hyprland, from source excerpts fetched over the web. The plugin from that draft never compiled. The corrections are listed at the end.

`ItsOhen/splash_thing` (GPL) was not used. Nothing in this project comes from it.

## 1. How the splash works

| What | Where | Notes |
| ---- | ----- | ----- |
| Text | `CCompositor::m_currentSplash` (`src/Compositor.hpp`, public `std::string`) | Set once at startup by `setRandomSplash()`, which is **private**. Not changed again by Hyprland: reloads keep it. |
| Built-in list | `NSplashes::SPLASHES` (`src/helpers/Splashes.hpp`) | An `inline const std::vector` in a header. Not used by the plugin, since that would compile a second copy of it into the `.so`. |
| Texture | `CMonitor::m_splash` (`src/output/Monitor.hpp`, `SP<Render::ITexture>`) | Re-rendered from `m_currentSplash` on the next background draw whenever it is empty. Hyprland empties it when it applies a monitor rule (setup, mode, scale). |
| Monitors | `State::monitorState()->monitors()` (`src/state/MonitorState.hpp`) | `const std::vector<PHLMONITOR>&` |
| Redraw | `g_pHyprRenderer->damageMonitor(PHLMONITOR)` (`src/render/Renderer.hpp`) | |

So changing the splash means: write `m_currentSplash`, reset each `m_splash`, damage each monitor. Hyprland renders the text with its own font, colour and size, and new or changed monitors pick it up by themselves. No monitor listeners are needed.

Options: `misc:disable_splash_rendering`, `misc:col.splash` and `misc:splash_font_family` exist and apply to the plugin's text. `misc:splash_font_size` does not exist (`hyprctl getoption`: "no such option").

`hyprctl splash` prints `m_currentSplash`.

## 2. Plugin API used

From `src/plugins/PluginAPI.hpp`:

```cpp
bool addConfigValueV2(HANDLE, SP<Config::Values::IValue>);          // name must start with "plugin:"
bool addLuaFunction(HANDLE, const std::string& ns, const std::string& name, PLUGIN_LUA_FN);  // int (*)(lua_State*)
bool removeLuaFunction(HANDLE, const std::string& ns, const std::string& name);
bool addNotification(HANDLE, const std::string& text, const CHyprColor&, float timeMs);
const char* __hyprland_api_get_hash();                // running Hyprland
const char* __hyprland_api_get_client_hash();          // headers the plugin was built with (inline)
```

- `addDispatcherV2` / `removeDispatcher` exist in the header but always return `false` in 0.57 (from the earlier draft's reading of `PluginAPI.cpp`; consistent with dispatchers now being Lua functions). Not used.
- `PLUGIN_EXIT` is not called if `PLUGIN_INIT` throws, so init cleans up after itself.
- `CPlugin` (`src/plugins/PluginSystem.hpp`) tracks config values, dispatchers, hyprctl commands and layouts per plugin, but not Lua functions. The plugin removes its Lua functions itself. Tested: Hyprland removes the config value on unload.
- Loading a second copy fails at `addConfigValueV2` (duplicate name). Its cleanup calls `removeLuaFunction` with its own handle, and the first copy's functions keep working (tested).

### Config value

`Config::Values::CStringValue(name, description, Config::STRING def, SStringValueOptions{validator, refresh, deprecationNotice})` in `src/config/values/types/StringValue.hpp`. `Config::STRING` is `std::string` (`src/config/shared/Types.hpp`). The validator returns `std::expected<void, std::string>`, and a failure is shown in `hyprctl configerrors` as `error setting '<key>': <message>`. When the key is removed from the config, `value()` goes back to the default (`""`).

Lua name: `:` becomes `.` and `-` becomes `_`, so `plugin:hypr-custom-splash:text` is `plugin.hypr_custom_splash.text`. Nested tables and the dotted key both work in `hl.config`. The dashed key is "unknown config key".

### Lua functions

Exposed as `hl.plugin.<ns>.<name>`. A namespace can't contain `-`, hence `hypr_custom_splash`. The callbacks never call `lua_error` / `luaL_check*`, because those `longjmp` across C++ frames. They return `nil, message` instead.

**Lua version:** Hyprland links `liblua.so.5.5` (`ldd /usr/bin/Hyprland`). The plugin only needs `<lua.h>`, and it must be the 5.5 header. On Arch, pkg-config's `lua` is 5.5.1, while `lua54` / `lua5.4` also exist and would be wrong. The plugin doesn't link `liblua`: the symbols resolve from the Hyprland process.

**Load order:** a plugin named in `hl.plugin.load()` is loaded after the first pass over `hyprland.lua`, and the config is then read again. On the first pass `hl.plugin.hypr_custom_splash` is `nil`. A Lua error anywhere in `hyprland.lua` drops the whole config, including the plugin load. So config code must nil-check the namespace (see `CONFIG.md`). Unknown config keys are only warnings, which is why the `text` value works on both passes.

Hyprland also only (re)loads plugins when the config's plugin list changes. After `hyprctl plugin unload`, `hyprctl reload` with the same config does not load it again.

### Events and timers

- `Event::bus()->m_events.config.reloaded` (`Event<>`, `src/event/EventBus.hpp`) fires after every reload. `listen()` returns a `CHyprSignalListener`, and resetting it unsubscribes.
- `CEventLoopTimer(std::optional<Time::steady_dur>, std::function<void(SP<CEventLoopTimer>, void*)>, void*)` with `g_pEventLoopManager->addTimer/removeTimer` (`src/managers/eventLoop/`). It fires once; the callback re-arms with `updateTimeout`. The plugin keeps its own `SP`, because Hyprland only fires timers someone else still references.

### Symbols

`g_pCompositor`, `g_pHyprRenderer`, `g_pEventLoopManager` and `Log::logger` are header `inline` variables. Hyprland exports them (`nm -D /usr/bin/Hyprland`), so the plugin binds to Hyprland's instances. Built with `-fno-gnu-unique` so g++ doesn't emit `STB_GNU_UNIQUE` symbols, which would make the `.so` impossible to unload. Verified: 0 UNIQUE symbols, and the `.so` is unmapped from the process after unload.

## 3. Lua runtime features that replaced planned C++ features

`hyprctl repl 'return type(io), type(os), type(hl.timer), type(hl.on)'` → `table table function function`.

- Rotation: `hl.timer(fn, { timeout = ms, type = "repeat" })`. Hyprland drops these on reload, and the re-run config creates new ones, so they don't stack (tested over 3 reloads).
- Packs: `io.open` / `f:lines()`. In Lua 5.5 the `for` loop variable is read-only (`attempt to assign to const variable`).
- `math.random` is seeded by Lua itself.

## 4. hyprctl

- `hyprctl eval '<lua>'` runs Lua; `hyprctl repl '<lua>'` also prints return values.
- `hyprctl dispatch '<x>'` runs `hl.dispatch(<x>)`, which takes a dispatcher or a Lua function, so `hyprctl dispatch 'function() ... end'` works too.

## 5. hyprpaper (0.8.5)

hyprpaper draws the splash itself on its wallpaper layer (option `splash`, default on). It gets the text from Hyprland over IPC (`/splash`, seen in the binary's strings) **once, at startup**. Tested in a nested session: the plugin's text appears, and a later `set()` does not reach hyprpaper until it restarts. Hyprland's own splash is underneath, hidden by the wallpaper.

## 6. Packaging

- Build flags follow `hyprwm/hyprland-plugins`: C++23, `-fPIC -shared`, `-fno-gnu-unique` (g++), pkg-config for `hyprland pixman-1 libdrm pangocairo libinput libudev wayland-server xkbcommon`.
- `hyprpm` is its own Arch package (`extra/hyprpm 0.57.2-4`), not installed by `hyprland`. Not tested.
- `hyprpm.toml`: `[repository]` with `name`, `authors`, `commit_pins = [[hyprland_commit, plugin_commit]]`, plus one table per plugin with `description`, `authors`, `output`, `build`.

## 7. Risks

- **Internals** (section 1, timers) are not plugin API. Any Hyprland release may rename them, and the build then fails loudly. The version hash check stops a stale build from loading.
- **Shutdown:** on exit Hyprland unloads plugins while tearing down. Every global the plugin touches is null-checked. Tested: clean exit with a timer running.
- **Exceptions:** every entry point (init, exit, Lua callbacks, reload listener, timer) catches everything.

## Corrections to the earlier draft

| Draft said | Actually |
| ---------- | -------- |
| Reset with `g_pCompositor->setRandomSplash()` | It's private, so the draft didn't compile. `reset()` now goes back to the configured text or to Hyprland's original splash. |
| Lua headers from `lua54` / `lua5.4` | Hyprland links Lua 5.5. |
| `hyprctl dispatch 'hl.plugin....set("x")'` | Fails in 0.57. Use `hyprctl eval`. |
| `misc:col.splash`, `misc:splash_font_family` unconfirmed | Both exist and apply to the plugin's text. |
| How hyprpaper gets the text: unknown | Over IPC, once at hyprpaper start. |
| `hl.config` dashed key: unknown | Rejected as an unknown key. |
