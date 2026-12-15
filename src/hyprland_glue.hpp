// The only part of the plugin that touches Hyprland internals.
//
// Everything declared here is implemented in hyprland_glue.cpp, which is the
// only file that includes Compositor, Monitor, Renderer and state headers.
// Those are not a stable API: when a Hyprland update breaks the build, this is
// the file to fix.
#pragma once

#include <functional>
#include <string>

namespace hcs::glue {

    // The splash text Hyprland is showing right now.
    std::string currentSplash();

    // Show `text` as the splash on every monitor. The first call remembers the
    // splash Hyprland had before, so restoreOriginalSplash() can put it back.
    // Does nothing if `text` is already the current splash.
    void setSplash(const std::string& text);

    // Put back the splash Hyprland had before the first setSplash() call.
    // Does nothing if setSplash() was never called.
    void restoreOriginalSplash();

    // Ask Hyprland for a new random splash from its built-in list, and forget
    // the remembered original (the random one is now "Hyprland's own").
    void setRandomSplash();

    // Call `onTick` just after the start of every minute, on Hyprland's main
    // thread, until stopMinuteTimer(). Starting it again only swaps the
    // callback. Used to refresh {time}, {date} and {uptime}.
    void startMinuteTimer(std::function<void()> onTick);
    void stopMinuteTimer();

} // namespace hcs::glue
