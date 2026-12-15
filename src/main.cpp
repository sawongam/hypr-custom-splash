// hypr-custom-splash: show your own text as the Hyprland splash.
//
// This file holds the plugin entry points and everything users can call.
// It only uses the public plugin API (PluginAPI.hpp, config values, the event
// bus). Anything that reaches into Hyprland internals is in hyprland_glue.cpp.
//
// Rule for every function Hyprland calls (Lua callbacks, event handlers):
// catch everything. An exception that escapes into Hyprland can crash it.

#include "hyprland_glue.hpp"
#include "sysinfo.hpp"
#include "template.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/config/values/types/StringValue.hpp>
#include <hyprland/src/event/EventBus.hpp>

extern "C" {
#include <lua.h>
}

namespace {

    constexpr const char* PLUGIN_NAME    = "hypr-custom-splash";
    constexpr const char* PLUGIN_VERSION = "0.2.0";
    constexpr const char* CONFIG_TEXT    = "plugin:hypr-custom-splash:text";

    // Lua names can't contain '-', so the namespace uses '_':
    // hl.plugin.hypr_custom_splash.set(...)
    constexpr const char* LUA_NAMESPACE = "hypr_custom_splash";

    // Longer text is refused. The splash is one line at the bottom of the
    // screen; a huge string would only make a huge texture.
    constexpr std::size_t MAX_TEXT_BYTES = 1024;

    // Plugin state. Only touched on Hyprland's main thread.
    HANDLE                           g_handle = nullptr;
    SP<Config::Values::CStringValue> g_textValue;
    CHyprSignalListener              g_onConfigReloaded;
    std::optional<std::string>       g_runtimeText; // set with hl.plugin.hypr_custom_splash.set()

    // Config::STRING is std::string in 0.57; this also copes with const char*.
    template <typename T> std::string toStdString(const T& value) {
        if constexpr (std::is_pointer_v<T>)
            return value ? std::string{value} : std::string{};
        else
            return std::string{value};
    }

    std::string configuredText() {
        if (!g_textValue)
            return {};
        return toStdString(g_textValue->value());
    }

    // Show an error notification. Best effort: if it fails there is nothing
    // else to do.
    void notifyError(const std::string& text) {
        HyprlandAPI::addNotificationV2(g_handle, {
                                                     {"text", std::string{"[hypr-custom-splash] "} + text},
                                                     {"time", static_cast<uint64_t>(8000)},
                                                     {"color", CHyprColor{1.0F, 0.3F, 0.3F, 1.0F}},
                                                 });
    }

    bool usesChangingValues(std::string_view text) {
        const auto names = hcs::tmpl::placeholders(text);
        return std::ranges::any_of(names, [](const std::string& name) { return hcs::sysinfo::changesOverTime(name); });
    }

    void refreshSplash();

    void onMinuteTimer() {
        refreshSplash(); // exceptions are caught by the timer in hyprland_glue.cpp
    }

    // Decide what the splash should be and apply it.
    //   runtime text (from set()) wins over the config value;
    //   if both are empty, put back whatever Hyprland had before we touched it.
    //   placeholders like {user} are filled in; if the text uses {time},
    //   {date} or {uptime}, a timer refreshes it once a minute.
    void refreshSplash() {
        const std::string text = g_runtimeText.value_or(configuredText());

        if (text.empty()) {
            hcs::glue::stopMinuteTimer();
            hcs::glue::restoreOriginalSplash(); // no-op if we never changed it
            return;
        }

        if (text.size() > MAX_TEXT_BYTES) {
            hcs::glue::stopMinuteTimer();
            notifyError("splash text is longer than 1024 bytes, ignoring it");
            return;
        }

        // setSplash() only redraws when the result differs, so the timer
        // causes at most one redraw per minute, and none if nothing changed.
        hcs::glue::setSplash(hcs::tmpl::render(text, hcs::sysinfo::lookup));

        if (usesChangingValues(text))
            hcs::glue::startMinuteTimer(onMinuteTimer);
        else
            hcs::glue::stopMinuteTimer();
    }

    // ---- Lua functions: hl.plugin.hypr_custom_splash.<name>(...) ----
    //
    // On success they return true (or a value). On bad input they return
    // nil, "message". They never call lua_error/luaL_check*: those longjmp
    // over C++ frames, which is undefined behaviour.

    int luaReturnError(lua_State* L, const char* message) {
        lua_pushnil(L);
        lua_pushstring(L, message);
        return 2;
    }

    // set(text): show `text` until reset() is called. Survives config reloads.
    int luaSet(lua_State* L) {
        try {
            if (lua_type(L, 1) != LUA_TSTRING)
                return luaReturnError(L, "set(text): text must be a string");

            std::size_t length = 0;
            const char* data   = lua_tolstring(L, 1, &length);
            std::string text{data, length};

            if (text.empty())
                return luaReturnError(L, "set(text): text is empty, use reset() instead");
            if (text.size() > MAX_TEXT_BYTES)
                return luaReturnError(L, "set(text): text is longer than 1024 bytes");

            g_runtimeText = std::move(text);
            refreshSplash();
            lua_pushboolean(L, 1);
            return 1;
        } catch (const std::exception& e) {
            return luaReturnError(L, e.what());
        } catch (...) {
            return luaReturnError(L, "set(text): unknown error");
        }
    }

    // reset(): forget set() and show a new random Hyprland splash.
    // The configured text comes back on the next config reload.
    int luaReset(lua_State* L) {
        try {
            g_runtimeText.reset();
            hcs::glue::stopMinuteTimer();
            hcs::glue::setRandomSplash();
            lua_pushboolean(L, 1);
            return 1;
        } catch (const std::exception& e) {
            return luaReturnError(L, e.what());
        } catch (...) {
            return luaReturnError(L, "reset(): unknown error");
        }
    }

    // get(): the splash text Hyprland is showing now.
    int luaGet(lua_State* L) {
        try {
            const std::string text = hcs::glue::currentSplash();
            lua_pushlstring(L, text.data(), text.size());
            return 1;
        } catch (const std::exception& e) {
            return luaReturnError(L, e.what());
        } catch (...) {
            return luaReturnError(L, "get(): unknown error");
        }
    }

    struct SLuaFunction {
        const char*   name;
        PLUGIN_LUA_FN fn;
    };

    constexpr SLuaFunction LUA_FUNCTIONS[] = {
        {"set", luaSet},
        {"reset", luaReset},
        {"get", luaGet},
    };

    void onConfigReloaded() {
        try {
            refreshSplash();
        } catch (...) {
            // Never let an exception reach Hyprland's event loop.
        }
    }

    // Undo everything registered so far. Safe to call more than once.
    void cleanup() {
        g_onConfigReloaded.reset();
        hcs::glue::stopMinuteTimer();

        for (const auto& f : LUA_FUNCTIONS)
            HyprlandAPI::removeLuaFunction(g_handle, LUA_NAMESPACE, f.name); // false if never added: fine

        hcs::glue::restoreOriginalSplash();
        g_runtimeText.reset();
        // The config value is owned by Hyprland's plugin record and removed on unload.
        g_textValue.reset();
    }

} // namespace

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    g_handle = handle;

    // Refuse to load if these headers are not the running Hyprland's.
    // Throwing is how a plugin tells Hyprland "don't load me".
    const std::string hyprlandHash = __hyprland_api_get_hash();
    const std::string pluginHash   = __hyprland_api_get_client_hash();
    if (hyprlandHash != pluginHash) {
        notifyError("built for a different Hyprland version. Rebuild it against the Hyprland you are running.");
        throw std::runtime_error("[hypr-custom-splash] version mismatch");
    }

    // PLUGIN_EXIT is not called when init fails, so undo our own work first.
    try {
        g_textValue = makeShared<Config::Values::CStringValue>(
            CONFIG_TEXT, "Text to show as the splash. Supports {user}, {hostname}, {kernel}, {uptime}, {time}, {date}. Empty keeps Hyprland's own splash.", "");
        if (!HyprlandAPI::addConfigValueV2(handle, g_textValue))
            throw std::runtime_error("could not register plugin:hypr-custom-splash:text");

        for (const auto& f : LUA_FUNCTIONS) {
            if (!HyprlandAPI::addLuaFunction(handle, LUA_NAMESPACE, f.name, f.fn))
                throw std::runtime_error(std::string{"could not register Lua function "} + f.name + " (is the Lua config in use?)");
        }

        g_onConfigReloaded = Event::bus()->m_events.config.reloaded.listen([] { onConfigReloaded(); });

        refreshSplash();
    } catch (const std::exception& e) {
        const std::string reason = e.what();
        try {
            cleanup();
            notifyError("failed to load: " + reason);
        } catch (...) {
        }
        throw std::runtime_error("[hypr-custom-splash] " + reason);
    } catch (...) {
        try {
            cleanup();
        } catch (...) {
        }
        throw std::runtime_error("[hypr-custom-splash] failed to load");
    }

    return {PLUGIN_NAME, "Show your own text as the Hyprland splash", "Sangam Adhikari", PLUGIN_VERSION};
}

APICALL EXPORT void PLUGIN_EXIT() {
    try {
        cleanup();
    } catch (...) {
        // Nothing sensible to do while being unloaded.
    }
}
