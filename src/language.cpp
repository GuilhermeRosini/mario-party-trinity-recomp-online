// The menus' language (src/language.h). COMBINED_LANGUAGE_LOG=1 writes each text shown in Portuguese that has no
// translation to stderr, once.
#include "language.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "recompui/recompui.h"

#include "portuguese.h"

namespace {
    using language::Tongue;

    constexpr char AS_IS = '\x01', TO_DO = '\x02';

    std::atomic<Tongue> tongue{ Tongue::English };

    // A text with parts that change: `{}` in the English is any text. In the Portuguese `{1}` is
    // the first of them as it is (a name, a number), and `{1!}` the first of them translated too.
    struct Pattern {
        std::vector<std::string_view> pieces; // around the parts: one more than there are parts
        std::string_view to;
        size_t fixed = 0; // how much of the English is not a part
    };

    struct Table {
        std::unordered_map<std::string_view, std::string_view> whole;
        std::vector<Pattern> patterns; // the one that says most first
    };

    const Table& table() {
        static const Table made = [] {
            Table t;
            for (const auto& [from, to] : portuguese::texts) {
                if (from.find("{}") == std::string_view::npos) {
                    t.whole.emplace(from, to);
                    continue;
                }
                Pattern p;
                p.to = to;
                size_t at = 0;
                for (size_t part; (part = from.find("{}", at)) != std::string_view::npos; at = part + 2) {
                    p.pieces.push_back(from.substr(at, part - at));
                }
                p.pieces.push_back(from.substr(at));
                p.fixed = from.size() - 2 * (p.pieces.size() - 1);
                t.patterns.push_back(std::move(p));
            }
            std::stable_sort(t.patterns.begin(), t.patterns.end(),
                [](const Pattern& a, const Pattern& b) { return a.fixed > b.fixed; });
            return t;
        }();
        return made;
    }

    // The parts of text, where the pattern is what it says. A piece between two parts is taken where it first stands.
    bool match(const Pattern& p, std::string_view text, std::vector<std::string_view>& parts) {
        parts.clear();
        const std::string_view first = p.pieces.front(), last = p.pieces.back();
        if (text.size() < p.fixed || !text.starts_with(first) || !text.ends_with(last)) {
            return false;
        }
        std::string_view rest = text.substr(first.size(), text.size() - first.size() - last.size());
        for (size_t i = 1; i + 1 < p.pieces.size(); i++) {
            const size_t at = rest.find(p.pieces[i]);
            if (at == std::string_view::npos) {
                return false;
            }
            parts.push_back(rest.substr(0, at));
            rest.remove_prefix(at + p.pieces[i].size());
        }
        parts.push_back(rest);
        return true;
    }

    bool translate(std::string_view text, std::string& out, int depth) {
        const Table& t = table();
        if (const auto it = t.whole.find(text); it != t.whole.end()) {
            out += it->second;
            return true;
        }
        // Several lines, each a text of its own.
        if (text.find('\n') != std::string_view::npos) {
            bool any = false;
            for (size_t at = 0; at <= text.size();) {
                const size_t end = std::min(text.find('\n', at), text.size());
                const std::string_view line = text.substr(at, end - at);
                if (!line.empty() && translate(line, out, depth + 1)) {
                    any = true;
                } else {
                    out += line;
                }
                if (end < text.size()) {
                    out += '\n';
                }
                at = end + 1;
            }
            return any;
        }
        std::vector<std::string_view> parts;
        for (const Pattern& p : t.patterns) {
            if (!match(p, text, parts)) {
                continue;
            }
            for (size_t at = 0; at < p.to.size(); at++) {
                const size_t which = p.to[at] == '{' && at + 2 < p.to.size() ? size_t(p.to[at + 1] - '1') : parts.size();
                if (which >= parts.size()) {
                    out += p.to[at];
                    continue;
                }
                const bool too = p.to[at + 2] == '!';
                if (!too || depth >= 4 || !translate(parts[which], out, depth + 1)) {
                    out += parts[which];
                }
                at += too ? 3 : 2;
            }
            return true;
        }
        return false;
    }

    void log_missing(std::string_view text) {
        static const bool on = std::getenv("COMBINED_LANGUAGE_LOG") != nullptr;
        if (!on || text.size() < 2) {
            return;
        }
        static std::mutex m;
        static std::unordered_set<std::string> said;
        std::lock_guard lock(m);
        if (said.emplace(text).second) {
            std::fprintf(stderr, "[language] no translation: %.*s\n", int(text.size()), text.data());
        }
    }
}

void language::set(Tongue to) {
    static std::once_flag once;
    std::call_once(once, [] { recompui::set_text_translator(&language::of); });
    if (tongue.exchange(to, std::memory_order_relaxed) != to) {
        recompui::translate_texts_again();
    }
}

language::Tongue language::now() {
    return tongue.load(std::memory_order_relaxed);
}

std::string language::of(std::string_view english) {
    if (!english.empty() && english.front() == AS_IS) {
        return std::string(english.substr(1));
    }
    if (!english.empty() && english.front() == TO_DO) {
        english.remove_prefix(1);
        if (english == "Start" && now() == Tongue::Portuguese) {
            return "Começar";
        }
    }
    if (english.empty() || now() != Tongue::Portuguese) {
        return std::string(english);
    }
    std::string out;
    if (!translate(english, out, 0)) {
        log_missing(english);
        return std::string(english);
    }
    return out;
}

std::string language::as_is(const std::string& text) {
    return AS_IS + text;
}

std::string language::to_do(const std::string& text) {
    return TO_DO + text;
}
