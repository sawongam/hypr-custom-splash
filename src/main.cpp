// hypr-custom-splash: show your own text as the Hyprland splash.
//
// Hyprland internals used here are not plugin API and can change in any
// release (checked against 0.57.2):
//   g_pCompositor->m_currentSplash  the splash text. Hyprland sets it once at
//                                   startup and never again.
//   CMonitor::m_splash              each monitor's cached texture of that text.
//                                   When it is empty, the next background draw
//                                   renders m_currentSplash again. Hyprland
//                                   empties it on monitor setup, resolution
//                                   and scale changes, so those keep our text.
//   State::monitorState(), g_pHyprRenderer->damageMonitor(), CEventLoopTimer
// Changing the splash is therefore: write m_currentSplash, empty every
// m_splash, damage every monitor. Hyprland draws it with its own font,
// colour and size.
//
// Everything runs on Hyprland's main thread. Every function Hyprland calls
// (init, exit, Lua functions, event and timer callbacks) catches all
// exceptions, because one that escapes into Hyprland can crash it.

#include "template.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <expected>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <hyprland/src/Compositor.hpp>
#include <hyprland/src/config/values/types/StringValue.hpp>
#include <hyprland/src/event/EventBus.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopTimer.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/state/MonitorState.hpp>

extern "C" {
#include <lua.h>
}

namespace {

    constexpr const char* LUA_NAMESPACE  = "hypr_custom_splash"; // Lua names can't contain '-'
    constexpr std::size_t MAX_TEXT_BYTES = 1024;                 // one line on screen; refuse anything huge

    HANDLE                           g_handle = nullptr;
    SP<Config::Values::CStringValue> g_configText;
    std::optional<std::string>       g_override; // from set(); wins over the config
    std::optional<std::string>       g_original; // Hyprland's own splash, kept while ours is shown
    CHyprSignalListener              g_onReload;
    SP<CEventLoopTimer>              g_timer; // Hyprland only fires timers that someone else still holds

    void notify(const std::string& text) {
        HyprlandAPI::addNotification(g_handle, "[hypr-custom-splash] " + text, CHyprColor{1.0F, 0.3F, 0.3F, 1.0F}, 8000);
    }

    template <typename Fn> void guarded(Fn&& fn) noexcept {
        try {
            fn();
        } catch (const std::exception& e) {
            Log::logger->log(Log::ERR, "[hypr-custom-splash] {}", e.what());
        } catch (...) {
        }
    }

    // The null checks matter on shutdown, when Hyprland may already have
    // torn some of these down before it unloads plugins.
    void showSplash(const std::string& text) {
        if (!g_pCompositor || g_pCompositor->m_currentSplash == text)
            return; // unchanged: no redraw
        g_pCompositor->m_currentSplash = text;
        if (!State::monitorState() || !g_pHyprRenderer)
            return;
        for (const auto& monitor : State::monitorState()->monitors()) {
            if (!monitor)
                continue;
            monitor->m_splash.reset();
            g_pHyprRenderer->damageMonitor(monitor);
        }
    }

    // Just after the next full minute, so localtime has already rolled over.
    std::chrono::milliseconds untilNextMinute() {
        using namespace std::chrono;
        const auto now = system_clock::now();
        return duration_cast<milliseconds>(floor<minutes>(now) + minutes{1} + milliseconds{250} - now);
    }

    void stopTimer() {
        if (!g_timer)
            return;
        g_timer->cancel();
        if (g_pEventLoopManager)
            g_pEventLoopManager->removeTimer(g_timer);
        g_timer.reset();
    }

    void apply();

    void startTimer() {
        if (g_timer || !g_pEventLoopManager)
            return;
        g_timer = makeShared<CEventLoopTimer>(
            untilNextMinute(),
            [](SP<CEventLoopTimer> self, void*) {
                guarded(apply);
                if (self == g_timer) // timers fire once; re-arm unless stopped meanwhile
                    self->updateTimeout(untilNextMinute());
            },
            nullptr);
        g_pEventLoopManager->addTimer(g_timer);
    }

    // Works out what the splash should be and shows it. With no text at all,
    // Hyprland's own splash comes back.
    void apply() {
        const std::string text = g_override.value_or(g_configText ? g_configText->value() : "");

        if (text.empty() || text.size() > MAX_TEXT_BYTES) {
            stopTimer();
            if (g_original)
                showSplash(*g_original);
            g_original.reset();
            return;
        }

        bool              timeDependent = false;
        const std::string rendered      = hcs::renderTemplate(text, [&](std::string_view name) {
            timeDependent |= hcs::isTimeDependent(name);
            return hcs::systemValue(name);
        });

        if (!g_original && g_pCompositor)
            g_original = g_pCompositor->m_currentSplash;
        showSplash(rendered);
        if (timeDependent)
            startTimer();
        else
            stopTimer();
    }

    // Lua functions, hl.plugin.hypr_custom_splash.*: on bad input they return
    // nil, message. They never call lua_error or luaL_check*, which longjmp
    // over C++ destructors.
    template <typename Fn> int luaGuarded(lua_State* L, Fn&& fn) noexcept {
        try {
            return fn();
        } catch (const std::exception& e) {
            lua_pushnil(L);
            lua_pushstring(L, e.what());
        } catch (...) {
            lua_pushnil(L);
            lua_pushstring(L, "unknown error");
        }
        return 2;
    }

    int luaSet(lua_State* L) {
        return luaGuarded(L, [L] {
            std::size_t length = 0;
            const char* data   = lua_type(L, 1) == LUA_TSTRING ? lua_tolstring(L, 1, &length) : nullptr;
            if (!data || length == 0 || length > MAX_TEXT_BYTES)
                throw std::invalid_argument(std::format("set(text): text must be a string of 1 to {} bytes", MAX_TEXT_BYTES));
            g_override.emplace(data, length);
            apply();
            lua_pushboolean(L, 1);
            return 1;
        });
    }

    int luaReset(lua_State* L) {
        return luaGuarded(L, [L] {
            g_override.reset();
            apply();
            lua_pushboolean(L, 1);
            return 1;
        });
    }

    int luaGet(lua_State* L) {
        return luaGuarded(L, [L] {
            const std::string text = g_pCompositor ? g_pCompositor->m_currentSplash : std::string{};
            lua_pushlstring(L, text.data(), text.size());
            return 1;
        });
    }

    constexpr std::pair<const char*, PLUGIN_LUA_FN> LUA_FUNCTIONS[] = {{"set", luaSet}, {"reset", luaReset}, {"get", luaGet}};

    // Undoes everything. Safe to call at any point, also more than once. The
    // steps are guarded separately, so one failing doesn't skip the rest.
    void cleanup() noexcept {
        guarded([] { g_onReload.reset(); });
        guarded(stopTimer);
        for (const auto& [name, fn] : LUA_FUNCTIONS)
            guarded([name] { HyprlandAPI::removeLuaFunction(g_handle, LUA_NAMESPACE, name); });
        guarded([] {
            g_override.reset();
            g_configText.reset(); // Hyprland drops the registered value itself on unload
            apply();              // no text left: puts Hyprland's splash back
        });
    }

} // namespace

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    g_handle = handle;

    if (std::string{__hyprland_api_get_hash()} != __hyprland_api_get_client_hash()) {
        notify("built for a different Hyprland version. Rebuild it against the one you are running.");
        throw std::runtime_error("[hypr-custom-splash] version mismatch");
    }

    // PLUGIN_EXIT is not called when init fails, so undo our own work first.
    try {
        g_configText = makeShared<Config::Values::CStringValue>(
            "plugin:hypr-custom-splash:text", "Text to show as the splash. Supports {user} {hostname} {kernel} {uptime} {time} {date}.", "",
            Config::Values::SStringValueOptions{.validator = [](const Config::STRING& text) -> std::expected<void, std::string> {
                if (text.size() > MAX_TEXT_BYTES)
                    return std::unexpected(std::format("longer than {} bytes", MAX_TEXT_BYTES));
                return {};
            }});
        if (!HyprlandAPI::addConfigValueV2(handle, g_configText))
            throw std::runtime_error("could not register plugin:hypr-custom-splash:text");

        for (const auto& [name, fn] : LUA_FUNCTIONS)
            if (!HyprlandAPI::addLuaFunction(handle, LUA_NAMESPACE, name, fn))
                throw std::runtime_error(std::string{"could not register Lua function "} + name + " (this plugin needs the Lua config)");

        g_onReload = Event::bus()->m_events.config.reloaded.listen([] { guarded(apply); });
        apply();
    } catch (const std::exception& e) {
        cleanup();
        notify(std::string{"failed to load: "} + e.what());
        throw;
    } catch (...) {
        cleanup();
        throw;
    }

    return {"hypr-custom-splash", "Show your own text as the Hyprland splash", "Sangam Adhikari", HCS_VERSION};
}

APICALL EXPORT void PLUGIN_EXIT() {
    cleanup();
}
