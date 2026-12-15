// Splash text templates: "hi {user}, it's {time}".
//
// Pure C++, no Hyprland. Unit tested in tests/test_main.cpp.
//
// Rules:
//   {name}   replaced by resolve(name). name is [a-z0-9_]+.
//            If resolve() returns nothing, "{name}" stays as written.
//   {{  }}   a literal "{" or "}".
//   anything else, including a lone "{" or "}", is copied as is.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hcs::tmpl {

    using Resolver = std::function<std::optional<std::string>(std::string_view name)>;

    // Fill in every placeholder in `text`.
    std::string render(std::string_view text, const Resolver& resolve);

    // The placeholder names used in `text`, in order, with repeats.
    // Escaped braces don't count: "{{user}}" has none.
    std::vector<std::string> placeholders(std::string_view text);

} // namespace hcs::tmpl
