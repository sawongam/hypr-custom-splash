// Unit tests for the template code. No framework on purpose: `make test`.

#include "../src/template.hpp"

#include <cstdio>
#include <map>

namespace {
    int g_checks = 0, g_failures = 0;

    void checkEq(const std::string& actual, const std::string& expected, int line) {
        ++g_checks;
        if (actual != expected) {
            ++g_failures;
            std::fprintf(stderr, "FAIL line %d: expected \"%s\", got \"%s\"\n", line, expected.c_str(), actual.c_str());
        }
    }

    void check(bool ok, const char* expr, int line) {
        ++g_checks;
        if (!ok) {
            ++g_failures;
            std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
        }
    }

    hcs::Resolver fixed(std::map<std::string, std::string, std::less<>> values) {
        return [values = std::move(values)](std::string_view name) -> std::optional<std::string> {
            if (const auto it = values.find(name); it != values.end())
                return it->second;
            return std::nullopt;
        };
    }

    std::string render(std::string_view text) {
        return hcs::renderTemplate(text, fixed({{"user", "sangam"}, {"hostname", "archbox"}, {"time", "09:05"}, {"empty", ""}}));
    }
} // namespace

#define EQ(actual, expected) checkEq((actual), (expected), __LINE__)
#define CHECK(expr) check((expr), #expr, __LINE__)

int main() {
    // plain text and placeholders
    EQ(render(""), "");
    EQ(render("hello"), "hello");
    EQ(render("{user}"), "sangam");
    EQ(render("hi {user}@{hostname}"), "hi sangam@archbox");
    EQ(render("{user}{user}"), "sangamsangam");
    EQ(render("it is {time}."), "it is 09:05.");
    EQ(render("[{empty}]"), "[]");

    // unknown placeholders stay as written
    EQ(render("{nope}"), "{nope}");
    EQ(render("a {nope} b {user}"), "a {nope} b sangam");

    // escapes
    EQ(render("{{"), "{");
    EQ(render("}}"), "}");
    EQ(render("{{user}}"), "{user}");
    EQ(render("{{{user}}}"), "{sangam}");
    EQ(render("a {{ b }} c"), "a { b } c");
    EQ(render("{{}"), "{}");

    // not placeholders: copied unchanged
    EQ(render("{"), "{");
    EQ(render("}"), "}");
    EQ(render("{user"), "{user");
    EQ(render("user}"), "user}");
    EQ(render("{}"), "{}");
    EQ(render("{User}"), "{User}");
    EQ(render("{ user }"), "{ user }");
    EQ(render("{x{user}"), "{xsangam");
    EQ(render("trailing {"), "trailing {");

    // UTF-8 passes through; values are never expanded again
    EQ(render("नमस्ते {user} ✨"), "नमस्ते sangam ✨");
    EQ(hcs::renderTemplate("{a}", fixed({{"a", "{user}"}})), "{user}");
    EQ(hcs::renderTemplate("{user}", nullptr), "{user}");

    // uptime formatting
    EQ(hcs::formatUptime(-5), "0m");
    EQ(hcs::formatUptime(59), "0m");
    EQ(hcs::formatUptime(60), "1m");
    EQ(hcs::formatUptime(3600), "1h 0m");
    EQ(hcs::formatUptime(3 * 3600 + 12 * 60 + 5), "3h 12m");
    EQ(hcs::formatUptime(86400), "1d 0h 0m");
    EQ(hcs::formatUptime(2 * 86400 + 3 * 3600 + 4 * 60), "2d 3h 4m");

    // system values: machine dependent, so only check they exist
    for (const char* name : {"user", "hostname", "kernel", "uptime", "time", "date"}) {
        const auto value = hcs::systemValue(name);
        CHECK(value && !value->empty());
    }
    CHECK(hcs::systemValue("time")->size() == 5);  // HH:MM
    CHECK(hcs::systemValue("date")->size() == 10); // YYYY-MM-DD
    CHECK(!hcs::systemValue("nope"));
    CHECK(!hcs::systemValue(""));
    CHECK(hcs::isTimeDependent("time") && hcs::isTimeDependent("date") && hcs::isTimeDependent("uptime"));
    CHECK(!hcs::isTimeDependent("user") && !hcs::isTimeDependent("kernel"));

    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
