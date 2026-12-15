// All use of Hyprland internals lives in this file. See hyprland_glue.hpp.
//
// Why this is fragile: g_pCompositor->m_currentSplash, CMonitor::m_splash,
// State::monitorState(), IHyprRenderer::damageMonitor and CEventLoopTimer are
// internal Hyprland members, not plugin API. They can be renamed or moved in any release.
// Checked against Hyprland 0.57.2 (see docs/RESEARCH_NOTES.md, section 5).
//
// How the splash works in 0.57.2:
//   - CCompositor::m_currentSplash holds the text. Hyprland sets it once, at
//     startup, and never again.
//   - Each CMonitor caches a texture of it in m_splash. renderBackground()
//     creates that texture from m_currentSplash when m_splash is empty.
//   - So to change the text we write m_currentSplash, empty every m_splash and
//     ask for a redraw. Hyprland draws the new text with its own font, colour
//     and size. New monitors and resolution or scale changes empty m_splash
//     themselves, and get our text for free.

#include "hyprland_glue.hpp"

#include <chrono>
#include <optional>

#include <hyprland/src/Compositor.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/state/MonitorState.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopTimer.hpp>

namespace hcs::glue {

    namespace {
        // The splash Hyprland showed before we changed it. Empty while we have
        // not changed anything.
        std::optional<std::string> s_originalSplash;

        // The minute timer. Hyprland only fires a timer while someone else
        // still holds a reference to it, so we keep one here.
        SP<CEventLoopTimer>   s_timer;
        std::function<void()> s_onTick;

        // Time until just after the next full minute. The small margin makes
        // sure localtime has already rolled over when we read it.
        std::chrono::milliseconds untilNextMinute() {
            using namespace std::chrono;
            const auto now  = system_clock::now();
            const auto next = floor<minutes>(now) + minutes{1} + milliseconds{250};
            return duration_cast<milliseconds>(next - now);
        }

        void onTimer(SP<CEventLoopTimer> self, void* /*data*/) {
            try {
                // Copy first: the callback may call stopMinuteTimer(), which
                // clears s_onTick while it is running.
                const auto callback = s_onTick;
                if (callback)
                    callback();
            } catch (...) {
                // Never let an exception reach Hyprland's event loop.
            }

            // Timers fire once; schedule the next minute unless stopped.
            if (self && !self->cancelled())
                self->updateTimeout(untilNextMinute());
        }

        // Drop every monitor's cached splash texture and request a frame, so
        // the next background draw renders m_currentSplash again.
        void invalidateSplashTextures() {
            if (!State::monitorState())
                return;

            for (const auto& monitor : State::monitorState()->monitors()) {
                if (!monitor)
                    continue;

                monitor->m_splash.reset();

                if (g_pHyprRenderer)
                    g_pHyprRenderer->damageMonitor(monitor);
            }
        }
    } // namespace

    std::string currentSplash() {
        if (!g_pCompositor)
            return {};

        return g_pCompositor->m_currentSplash;
    }

    void setSplash(const std::string& text) {
        if (!g_pCompositor)
            return;

        if (!s_originalSplash)
            s_originalSplash = g_pCompositor->m_currentSplash;

        if (g_pCompositor->m_currentSplash == text)
            return; // nothing changed, don't redraw

        g_pCompositor->m_currentSplash = text;
        invalidateSplashTextures();
    }

    void restoreOriginalSplash() {
        if (!g_pCompositor || !s_originalSplash)
            return;

        g_pCompositor->m_currentSplash = *s_originalSplash;
        s_originalSplash.reset();
        invalidateSplashTextures();
    }

    void startMinuteTimer(std::function<void()> onTick) {
        s_onTick = std::move(onTick);

        if (s_timer || !g_pEventLoopManager)
            return;

        s_timer = makeShared<CEventLoopTimer>(untilNextMinute(), onTimer, nullptr);
        g_pEventLoopManager->addTimer(s_timer);
    }

    void stopMinuteTimer() {
        s_onTick = nullptr;

        if (!s_timer)
            return;

        s_timer->cancel();
        if (g_pEventLoopManager)
            g_pEventLoopManager->removeTimer(s_timer);
        s_timer.reset();
    }

    void setRandomSplash() {
        if (!g_pCompositor)
            return;

        g_pCompositor->setRandomSplash();
        s_originalSplash.reset();
        invalidateSplashTextures();
    }

} // namespace hcs::glue
