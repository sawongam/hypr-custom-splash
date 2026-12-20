#include "template.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <ctime>
#include <format>

#include <pwd.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>

namespace hcs {

    namespace {
        bool isNameChar(char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        }

        std::optional<std::string> userName() {
            if (const char* user = std::getenv("USER"); user && *user)
                return user;
            std::array<char, 1024> buffer{};
            passwd                 entry{};
            passwd*                result = nullptr;
            if (getpwuid_r(geteuid(), &entry, buffer.data(), buffer.size(), &result) == 0 && result)
                return result->pw_name;
            return std::nullopt;
        }

        std::optional<std::string> localTime(const char* format) {
            const std::time_t    now = std::time(nullptr);
            std::tm              local{};
            std::array<char, 32> buffer{};
            if (!localtime_r(&now, &local) || std::strftime(buffer.data(), buffer.size(), format, &local) == 0)
                return std::nullopt;
            return buffer.data();
        }
    } // namespace

    std::string renderTemplate(std::string_view text, const Resolver& resolve) {
        std::string out;
        out.reserve(text.size());

        for (std::size_t i = 0; i < text.size();) {
            const char c = text[i];

            if ((c == '{' || c == '}') && i + 1 < text.size() && text[i + 1] == c) {
                out += c; // escaped brace
                i += 2;
                continue;
            }

            if (c == '{') {
                std::size_t end = i + 1;
                while (end < text.size() && isNameChar(text[end]))
                    ++end;

                if (end > i + 1 && end < text.size() && text[end] == '}') {
                    const auto value = resolve ? resolve(text.substr(i + 1, end - i - 1)) : std::nullopt;
                    out += value ? std::string_view{*value} : text.substr(i, end - i + 1);
                    i = end + 1;
                    continue;
                }
            }

            out += c;
            ++i;
        }

        return out;
    }

    std::optional<std::string> systemValue(std::string_view name) {
        if (name == "user")
            return userName();
        if (name == "hostname") {
            std::array<char, 256> buffer{};
            if (gethostname(buffer.data(), buffer.size() - 1) == 0)
                return buffer.data();
        } else if (name == "kernel") {
            utsname info{};
            if (uname(&info) == 0)
                return info.release;
        } else if (name == "uptime") {
            struct sysinfo info{};
            if (::sysinfo(&info) == 0)
                return formatUptime(info.uptime);
        } else if (name == "time")
            return localTime("%H:%M");
        else if (name == "date")
            return localTime("%Y-%m-%d");
        return std::nullopt;
    }

    bool isTimeDependent(std::string_view name) {
        return name == "time" || name == "date" || name == "uptime";
    }

    std::string formatUptime(long long seconds) {
        seconds              = std::max(seconds, 0LL);
        const long long days = seconds / 86400, hours = seconds % 86400 / 3600, minutes = seconds % 3600 / 60;
        if (days > 0)
            return std::format("{}d {}h {}m", days, hours, minutes);
        if (hours > 0)
            return std::format("{}h {}m", hours, minutes);
        return std::format("{}m", minutes);
    }

} // namespace hcs
