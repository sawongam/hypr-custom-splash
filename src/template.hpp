// Splash text templates. Pure C++ with no Hyprland dependency, so it can be
// unit tested on its own (tests/test_main.cpp).
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace hcs {

    using Resolver = std::function<std::optional<std::string>(std::string_view name)>;

    // Replaces every {name} (name is [a-z0-9_]+) with resolve(name). A name
    // that resolves to nothing stays as written. "{{" and "}}" are literal
    // braces. Anything else, including a lone brace, is copied unchanged.
    std::string renderTemplate(std::string_view text, const Resolver& resolve);

    // The built-in placeholders, read from the system now: user, hostname,
    // kernel, uptime, time, date. Other names give nothing.
    std::optional<std::string> systemValue(std::string_view name);

    // True for placeholders whose value changes while Hyprland runs.
    bool isTimeDependent(std::string_view name);

    // "2d 3h 4m", "3h 4m" or "4m".
    std::string formatUptime(long long seconds);

} // namespace hcs
