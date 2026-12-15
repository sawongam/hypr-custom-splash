// Unit tests for the parts with no Hyprland dependency.
// A tiny runner on purpose: no test framework to install. Run with `make test`.

#include "../src/sysinfo.hpp"
#include "../src/template.hpp"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace {
    int g_failures = 0;
    int g_checks   = 0;

    void check(bool ok, const char* expr, const char* file, int line) {
        ++g_checks;
        if (!ok) {
            ++g_failures;
            std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, expr);
        }
    }

    void checkEqual(const std::string& actual, const std::string& expected, const char* expr, const char* file, int line) {
        ++g_checks;
        if (actual != expected) {
            ++g_failures;
            std::fprintf(stderr, "FAIL %s:%d: %s\n  expected: \"%s\"\n  actual:   \"%s\"\n", file, line, expr, expected.c_str(), actual.c_str());
        }
    }
} // namespace

#define CHECK(expr)          check((expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(actual, exp) checkEqual((actual), (exp), #actual, __FILE__, __LINE__)

namespace {
    // A resolver with fixed values, so tests don't depend on the machine.
    hcs::tmpl::Resolver fixed(std::map<std::string, std::string> values) {
        return [values = std::move(values)](std::string_view name) -> std::optional<std::string> {
            if (const auto it = values.find(std::string{name}); it != values.end())
                return it->second;
            return std::nullopt;
        };
    }

    std::string render(std::string_view text) {
        return hcs::tmpl::render(text, fixed({{"user", "sangam"}, {"hostname", "archbox"}, {"time", "09:05"}, {"empty", ""}}));
    }

    void testTemplate() {
        // plain text
        CHECK_EQ(render(""), "");
        CHECK_EQ(render("hello"), "hello");

        // placeholders
        CHECK_EQ(render("{user}"), "sangam");
        CHECK_EQ(render("hi {user}@{hostname}"), "hi sangam@archbox");
        CHECK_EQ(render("{user}{user}"), "sangamsangam");
        CHECK_EQ(render("it is {time}."), "it is 09:05.");
        CHECK_EQ(render("[{empty}]"), "[]");

        // unknown placeholders stay as written
        CHECK_EQ(render("{nope}"), "{nope}");
        CHECK_EQ(render("a {nope} b {user}"), "a {nope} b sangam");

        // escapes
        CHECK_EQ(render("{{"), "{");
        CHECK_EQ(render("}}"), "}");
        CHECK_EQ(render("{{user}}"), "{user}");
        CHECK_EQ(render("{{{user}}}"), "{sangam}");
        CHECK_EQ(render("a {{ b }} c"), "a { b } c");

        // things that are not placeholders are copied
        CHECK_EQ(render("{"), "{");
        CHECK_EQ(render("}"), "}");
        CHECK_EQ(render("{user"), "{user");
        CHECK_EQ(render("user}"), "user}");
        CHECK_EQ(render("{}"), "{}");
        CHECK_EQ(render("{User}"), "{User}");     // names are lower case
        CHECK_EQ(render("{us er}"), "{us er}");   // no spaces
        CHECK_EQ(render("{ user }"), "{ user }");
        CHECK_EQ(render("{{}"), "{}");
        CHECK_EQ(render("{x{user}"), "{xsangam"); // the first "{" is not a placeholder

        // non-ASCII text passes through untouched
        CHECK_EQ(render("नमस्ते {user} ✨"), "नमस्ते sangam ✨");

        // a resolver that returns the braces must not be expanded again
        CHECK_EQ(hcs::tmpl::render("{a}", fixed({{"a", "{user}"}})), "{user}");

        // no resolver at all
        CHECK_EQ(hcs::tmpl::render("{user}", nullptr), "{user}");
    }

    void testPlaceholders() {
        using V = std::vector<std::string>;
        CHECK(hcs::tmpl::placeholders("") == V{});
        CHECK(hcs::tmpl::placeholders("hello") == V{});
        CHECK(hcs::tmpl::placeholders("{user} at {time}") == (V{"user", "time"}));
        CHECK(hcs::tmpl::placeholders("{{time}}") == V{});
        CHECK(hcs::tmpl::placeholders("{time}{time}") == (V{"time", "time"}));
        CHECK(hcs::tmpl::placeholders("{nope}") == V{"nope"});
    }

    void testFormatting() {
        using hcs::sysinfo::formatUptime;
        CHECK_EQ(formatUptime(0), "0m");
        CHECK_EQ(formatUptime(59), "0m");
        CHECK_EQ(formatUptime(60), "1m");
        CHECK_EQ(formatUptime(3599), "59m");
        CHECK_EQ(formatUptime(3600), "1h 0m");
        CHECK_EQ(formatUptime(3 * 3600 + 12 * 60 + 5), "3h 12m");
        CHECK_EQ(formatUptime(86400), "1d 0h 0m");
        CHECK_EQ(formatUptime(2 * 86400 + 3 * 3600 + 4 * 60), "2d 3h 4m");
        CHECK_EQ(formatUptime(-5), "0m");

        std::tm t{};
        t.tm_year = 2026 - 1900;
        t.tm_mon  = 0; // January
        t.tm_mday = 5;
        t.tm_hour = 9;
        t.tm_min  = 7;
        CHECK_EQ(hcs::sysinfo::formatTime(t), "09:07");
        CHECK_EQ(hcs::sysinfo::formatDate(t), "2026-01-05");

        t.tm_mon  = 11;
        t.tm_mday = 31;
        t.tm_hour = 23;
        t.tm_min  = 59;
        CHECK_EQ(hcs::sysinfo::formatTime(t), "23:59");
        CHECK_EQ(hcs::sysinfo::formatDate(t), "2026-12-31");
    }

    void testSystemLookup() {
        using hcs::sysinfo::lookup;
        // Values depend on the machine; check that each known name gives
        // something non-empty and unknown names give nothing.
        for (const char* name : {"user", "hostname", "kernel", "uptime", "time", "date"}) {
            const auto value = lookup(name);
            CHECK(value.has_value());
            CHECK(value && !value->empty());
        }
        CHECK(!lookup("nope").has_value());
        CHECK(!lookup("").has_value());

        CHECK(hcs::sysinfo::changesOverTime("time"));
        CHECK(hcs::sysinfo::changesOverTime("date"));
        CHECK(hcs::sysinfo::changesOverTime("uptime"));
        CHECK(!hcs::sysinfo::changesOverTime("user"));
        CHECK(!hcs::sysinfo::changesOverTime("kernel"));
    }
} // namespace

int main() {
    testTemplate();
    testPlaceholders();
    testFormatting();
    testSystemLookup();

    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
