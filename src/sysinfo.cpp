#include "sysinfo.hpp"

#include <array>
#include <cstdlib>
#include <format>

#include <pwd.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>

namespace hcs::sysinfo {

    namespace {
        std::optional<std::string> userName() {
            if (const char* user = std::getenv("USER"); user && *user)
                return std::string{user};

            // No $USER: ask the password database.
            std::array<char, 1024> buffer{};
            passwd                 entry{};
            passwd*                result = nullptr;
            if (getpwuid_r(geteuid(), &entry, buffer.data(), buffer.size(), &result) == 0 && result && result->pw_name)
                return std::string{result->pw_name};

            return std::nullopt;
        }

        std::optional<std::string> hostName() {
            std::array<char, 256> buffer{};
            if (gethostname(buffer.data(), buffer.size() - 1) != 0)
                return std::nullopt;
            return std::string{buffer.data()};
        }

        std::optional<std::string> kernelRelease() {
            utsname info{};
            if (uname(&info) != 0)
                return std::nullopt;
            return std::string{info.release};
        }

        std::optional<std::string> uptime() {
            struct sysinfo info {};
            if (::sysinfo(&info) != 0)
                return std::nullopt;
            return formatUptime(info.uptime);
        }

        std::optional<std::tm> localNow() {
            const std::time_t now = std::time(nullptr);
            std::tm           local{};
            if (!localtime_r(&now, &local))
                return std::nullopt;
            return local;
        }
    } // namespace

    std::optional<std::string> lookup(std::string_view name) {
        if (name == "user")
            return userName();
        if (name == "hostname")
            return hostName();
        if (name == "kernel")
            return kernelRelease();
        if (name == "uptime")
            return uptime();
        if (name == "time") {
            if (const auto now = localNow())
                return formatTime(*now);
            return std::nullopt;
        }
        if (name == "date") {
            if (const auto now = localNow())
                return formatDate(*now);
            return std::nullopt;
        }
        return std::nullopt;
    }

    bool changesOverTime(std::string_view name) {
        return name == "time" || name == "date" || name == "uptime";
    }

    std::string formatUptime(long long seconds) {
        if (seconds < 0)
            seconds = 0;

        const long long days    = seconds / 86400;
        const long long hours   = (seconds % 86400) / 3600;
        const long long minutes = (seconds % 3600) / 60;

        if (days > 0)
            return std::format("{}d {}h {}m", days, hours, minutes);
        if (hours > 0)
            return std::format("{}h {}m", hours, minutes);
        return std::format("{}m", minutes);
    }

    std::string formatTime(const std::tm& t) {
        return std::format("{:02}:{:02}", t.tm_hour, t.tm_min);
    }

    std::string formatDate(const std::tm& t) {
        return std::format("{:04}-{:02}-{:02}", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    }

} // namespace hcs::sysinfo
