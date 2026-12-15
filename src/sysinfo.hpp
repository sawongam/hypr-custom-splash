// Values for the template placeholders: {user}, {hostname}, {kernel},
// {uptime}, {time}, {date}.
//
// No Hyprland here. Only cheap system calls (getenv, gethostname, uname,
// sysinfo, localtime_r); nothing runs a program or blocks.
#pragma once

#include <ctime>
#include <optional>
#include <string>
#include <string_view>

namespace hcs::sysinfo {

    // Value for a placeholder name, read from the system now.
    // Unknown names give std::nullopt, so the template keeps "{name}".
    std::optional<std::string> lookup(std::string_view name);

    // True for placeholders whose value changes while Hyprland runs
    // ({time}, {date}, {uptime}). Only those need a refresh timer.
    bool changesOverTime(std::string_view name);

    // Formatting, split out so it can be unit tested.
    std::string formatUptime(long long seconds); // "2d 3h 4m", "3h 4m", "4m"
    std::string formatTime(const std::tm& t);    // "14:05"
    std::string formatDate(const std::tm& t);    // "2026-12-15"

} // namespace hcs::sysinfo
