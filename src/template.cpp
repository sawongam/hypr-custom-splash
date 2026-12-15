#include "template.hpp"

namespace hcs::tmpl {

    namespace {
        bool isNameChar(char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        }

        // If text[pos] starts a placeholder "{name}", return the length of
        // name. Otherwise return 0.
        std::size_t placeholderNameLength(std::string_view text, std::size_t pos) {
            if (text[pos] != '{')
                return 0;

            std::size_t end = pos + 1;
            while (end < text.size() && isNameChar(text[end]))
                ++end;

            const std::size_t length = end - (pos + 1);
            if (length == 0 || end >= text.size() || text[end] != '}')
                return 0;

            return length;
        }

        // Walk `text` once. Calls onLiteral for plain text and onPlaceholder
        // for each {name}. Both render() and placeholders() use it, so they
        // can't disagree about what counts as a placeholder.
        template <typename OnLiteral, typename OnPlaceholder>
        void walk(std::string_view text, OnLiteral onLiteral, OnPlaceholder onPlaceholder) {
            std::size_t pos = 0;
            while (pos < text.size()) {
                const char c = text[pos];

                if ((c == '{' || c == '}') && pos + 1 < text.size() && text[pos + 1] == c) {
                    onLiteral(std::string_view{&text[pos], 1}); // "{{" -> "{", "}}" -> "}"
                    pos += 2;
                    continue;
                }

                if (const std::size_t length = placeholderNameLength(text, pos); length > 0) {
                    onPlaceholder(text.substr(pos + 1, length), text.substr(pos, length + 2));
                    pos += length + 2;
                    continue;
                }

                onLiteral(std::string_view{&text[pos], 1});
                ++pos;
            }
        }
    } // namespace

    std::string render(std::string_view text, const Resolver& resolve) {
        std::string out;
        out.reserve(text.size());

        walk(
            text, [&](std::string_view literal) { out += literal; },
            [&](std::string_view name, std::string_view original) {
                std::optional<std::string> value;
                if (resolve)
                    value = resolve(name);
                out += value ? std::string_view{*value} : original;
            });

        return out;
    }

    std::vector<std::string> placeholders(std::string_view text) {
        std::vector<std::string> names;
        walk(text, [](std::string_view) {}, [&](std::string_view name, std::string_view) { names.emplace_back(name); });
        return names;
    }

} // namespace hcs::tmpl
