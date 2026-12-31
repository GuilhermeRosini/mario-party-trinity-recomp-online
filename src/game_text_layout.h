// Where the letters of a translated page go: the games' own page read as they lay it out, and the Portuguese one put in
// the room it leaves. Apart from src/game_text.cpp so that tools/check_game_text.cpp can try every translation without
// the program.
//
// A page is what a message box shows at once. A translation (src/game_portuguese.h) is written with:
//   /        a new line (a line too long for the box also goes on to the next by itself)
//   [ ]      words in the first colour that the English page has words in
//   [2: ]    in its second one, and so on
//   {1}      what the game puts there itself: a name, a number
//   #        the page's next number; #2 its second
//   @        the page's next button. MP3 and MP2 draw it themselves, where it is in the English page: the words go around
//            it. MP1's is a letter as the others are
//   |        between a question and each of its answers, which stay where the game's cursor finds them
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <numeric>
#include <string>
#include <string_view>
#include <vector>

namespace game_text {

    using Bytes = std::basic_string<uint8_t>;

    // ---- letters ----

    // An accent over (or, the cedilla, under) a letter of the game's font.
    enum Accent : int { NoAccent, Acute, Grave, Circumflex, Tilde, Dieresis, Cedilla };

    // A letter's number: the game's character, and its accent from the 9th bit on.
    constexpr int with(int character, Accent accent) { return character | accent << 8; }

    // The font's character for one of a translation's (UTF-8, taken off its front), -1 for a space, 0 for none.
    inline int letter(std::string_view& text) {
        const uint8_t c = uint8_t(text.front());
        text.remove_prefix(1);
        if (c == ' ') return -1;
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) return c;
        switch (c) {
            case ',': return 0x82;
            case '.': return 0x85;
            case '!': return 0xC2;
            case '?': return 0xC3;
            case '\'': return 0x5C;
            case '"': return 0x5B;
            case '(': return 0x5D;
            case ')': return 0x5E;
            case '%': return 0x7C;
            case '&': return 0x7E;
            case '+': return 0x3C;
            case '-': return 0x3D;
            case '*': return 0x3E; // a times sign
            case '>': return 0x3F; // an arrow
            case ':': return 0x7B;
            case '\\': return 0x5F; // a slash
        }
        if (c == 0xC3 && !text.empty()) {
            const uint8_t d = uint8_t(text.front());
            text.remove_prefix(1);
            const int small = d & 0x20;
            switch (d & ~0x20) {
                case 0x80: return with('A' | small, Grave);
                case 0x81: return with('A' | small, Acute);
                case 0x82: return with('A' | small, Circumflex);
                case 0x83: return with('A' | small, Tilde);
                case 0x87: return with('C' | small, Cedilla);
                case 0x89: return with('E' | small, Acute);
                case 0x8A: return with('E' | small, Circumflex);
                case 0x8D: return with('I' | small, Acute);
                case 0x93: return with('O' | small, Acute);
                case 0x94: return with('O' | small, Circumflex);
                case 0x95: return with('O' | small, Tilde);
                case 0x9A: return with('U' | small, Acute);
                case 0x9C: return with('U' | small, Dieresis);
            }
        }
        return 0;
    }

    // ---- the game's page ----

    struct Game {
        int number; // 1, 2 or 3
        const uint8_t* widths; // by character, 256
    };
    // The box as its text finds it: its margins in the picture, a line's height and the room between two, the room
    // between two letters, the tab.
    struct Box {
        int left, top, width, height, line, between, gap, tab;
        int picture_width, picture_height;
        bool wide; // every letter 10 across
        int x, y;  // where the text starts
        bool centred; // by the game, by its width
    };
    struct Cell {
        int x, y, width;
        int character;  // 0 for a button's picture
        int button;     // and which
        int span;       // which of the page's colours it has, -1 for its plain one
        int answer;     // the answer it is of, -1 for none
        int line;
    };
    struct Page {
        std::string key;             // what the translations are found by
        std::vector<Cell> cells;     // its letters and buttons, in order
        std::vector<int> colours;    // those it has words in, in order
        std::vector<std::string> numbers;
        struct Answer { int x, y; };
        std::vector<Answer> answers;
        int letters = 0;             // those of its cells that are not buttons
        int lines = 1;
    };

    using Inserts = std::function<Bytes(int)>;

    inline bool is_space(int c) { return c == 0x10 || c == 0x20 || c == 0x40 || c == 0x60; }

    // A page as the game lays it out from the box's corner, `text` being what it says up to its end.
    inline Page read(const Game& game, const Box& box, const Bytes& text, const Inserts& inserts) {
        Page page;
        const bool first = game.number == 1;
        int x = box.x, y = box.y, span = -1, answer = -1;
        bool number = false;
        const auto newline = [&](int step) { x = box.left; y += step; page.lines++; };
        const auto width = [&](int c) { return box.wide ? 10 : int(game.widths[c & 0xFF]); };
        // One character of the text or of what is put in it; the next one decides whether the line ends.
        const auto put = [&](int c, int next, bool inserted) {
            int w = 0;
            if (c == 0x10 || c == 0x20) w = box.wide ? 10 : 4;
            else if (c == 0x1A) w = 10;
            else if (is_space(c)) w = width(c);
            else if (c >= 0x21 && c <= 0x2F) {
                w = 10;
                page.cells.push_back({ x, y, w, 0, c, span, answer, page.lines - 1 });
                if (!inserted) page.key += '@';
            } else if (c >= 0x30) {
                w = width(c);
                page.cells.push_back({ x, y, w, c, 0, span, answer, page.lines - 1 });
                page.letters++;
            } else {
                return;
            }
            x += w + box.gap;
            if (next >= 0x20 && x + width(next) > box.left + box.width) newline(box.line + box.between);
        };
        const auto colour = [&](int c) {
            if (c == 8 || c == 9) { span = -1; return; } // the text's own
            const auto known = std::find(page.colours.begin(), page.colours.end(), c - 1);
            span = int(known - page.colours.begin());
            if (known == page.colours.end()) page.colours.push_back(c - 1);
        };
        for (size_t i = 0; i < text.size(); i++) {
            const int c = text[i], next = i + 1 < text.size() ? text[i + 1] : 0;
            const bool digit = (c >= '0' && c <= '9') || (game.number == 3 && c >= 0xA0 && c <= 0xA9);
            if (digit) {
                if (!number) {
                    page.key += '#';
                    page.numbers.emplace_back();
                }
                page.numbers.back() += char(c >= 0xA0 ? c - 0x70 : c);
                number = true;
                put(c, next, false);
                continue;
            }
            number = false;
            if (c >= 1 && c <= 9) {
                colour(c);
            } else if (c == 0x0A) {
                newline(box.line + box.between);
            } else if (c == 0x17 && !first) {
                newline(box.line / 4 + box.between);
            } else if (c == 0x0C) {
                answer = int(page.answers.size());
                page.answers.push_back({ x, y });
            } else if (c == 0x0D) {
                answer = -1;
            } else if (c == 0x0E) {
                const int tab = std::max(1, box.tab);
                const int to = (x - box.left + tab) / tab * tab;
                if (to < box.width) x = box.left + to;
            } else if (c >= 0x11 && c <= (first ? 0x1A : 0x15)) {
                page.key += '{';
                page.key += c - 0x10 == 10 ? "10" : std::string(1, char('0' + c - 0x10));
                page.key += '}';
                const Bytes in = inserts(c - 0x11);
                for (size_t k = 0; k < in.size(); k++) {
                    if (in[k] >= 1 && in[k] <= 9) colour(in[k]);
                    else put(in[k], k + 1 < in.size() ? in[k + 1] : next, true);
                }
            } else if (c == 0x18 && !first) {
                if (game.number == 2) put(0x21, 0, false);
                i++;
            } else if (c == 0x19 && !first) {
                span = -1;
            } else {
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) page.key += char(c);
                put(c, next, false);
            }
        }
        return page;
    }

    // ---- the translated one ----

    constexpr bool is_button(int letter) { return letter >= 0x21 && letter <= 0x2F; }

    struct Placed {
        int x, y;
        int letter; // letter()'s number, or an MP1 button's (is_button)
        int span;
    };
    struct Layout {
        std::vector<Placed> letters;
        int tightened = 0;      // 1: its lines run on, 2: they are closer too, 3: the spaces narrower, 4 and 5: the letters too;
                                // 6: a list of buttons, its lines run on
        bool dense = false;     // more than one letter in three gave up a dot
        bool overflows = false; // and it does not fit even so
    };

    namespace detail {
        struct Glyph { int letter, span; }; // letter -1: a space, -2: a button
        using Word = std::vector<Glyph>;
        struct Metrics {
            const Game& game;
            const Box& box;
            int space, squeeze; // a space's width; what each letter gives up, in thirds of a dot
            int of(const Glyph& g) const {
                if (g.letter == -2 || is_button(g.letter)) return 10 + box.gap;
                if (g.letter == -1) return space + box.gap;
                return (box.wide ? 10 : int(game.widths[g.letter & 0xFF])) + box.gap;
            }
            int of(const Word& w) const {
                int sum = 0, letters = 0;
                for (const Glyph& g : w) {
                    sum += of(g);
                    letters += g.letter >= 0;
                }
                return sum - letters * squeeze / 3;
            }
        };
        inline std::vector<Word> split(const Word& text, int at) {
            std::vector<Word> out(1);
            for (const Glyph& g : text) {
                if (g.letter == at) out.emplace_back();
                else out.back().push_back(g);
            }
            return out;
        }
    }

    // `translation` in the place of `page`, whose box is `box`.
    inline Layout lay(const Game& game, const Box& box, const Page& page, std::string_view translation, const Inserts& inserts) {
        using namespace detail;
        constexpr int NEW_LINE = -3, NEXT_ANSWER = -4, PICTURE = 36;
        // Read into letters.
        Word all;
        int span = -1;
        size_t number = 0, own_button = 0;
        while (!translation.empty()) {
            const char c = translation.front();
            const auto rest = [&](size_t n) { translation.remove_prefix(std::min(n, translation.size())); };
            const auto bytes = [&](const Bytes& in) {
                for (const uint8_t b : in) {
                    if (is_space(b) || b == 0x1A) all.push_back({ -1, span });
                    else if (b >= 0x30) all.push_back({ b, span });
                }
            };
            if (c == '/') { all.push_back({ NEW_LINE, 0 }); rest(1); }
            else if (c == '|') { all.push_back({ NEXT_ANSWER, 0 }); rest(1); }
            else if (c == '@') {
                int glyph = -2;
                if (game.number == 1) { // as a letter
                    size_t which = own_button++;
                    glyph = 0x21;
                    for (const Cell& cell : page.cells) {
                        if (cell.character == 0 && which-- == 0) { glyph = cell.button; break; }
                    }
                }
                all.push_back({ glyph, 0 });
                rest(1);
            }
            else if (c == '[') {
                rest(1);
                if (translation.size() > 1 && translation[0] >= '1' && translation[0] <= '9' && translation[1] == ':') {
                    span = translation[0] - '1';
                    rest(2);
                } else {
                    span = 0;
                }
                if (span >= int(page.colours.size())) span = -1;
            }
            else if (c == ']') { span = -1; rest(1); }
            else if (c == '{') {
                const int which = std::atoi(std::string(translation.substr(1, 2)).c_str());
                rest(translation.find('}') + 1);
                bytes(inserts(which - 1));
            }
            else if (c == '#') {
                rest(1);
                size_t which = number++;
                if (!translation.empty() && translation[0] >= '1' && translation[0] <= '9') {
                    which = size_t(translation[0] - '1');
                    rest(1);
                }
                if (which < page.numbers.size()) {
                    for (const char d : page.numbers[which]) all.push_back({ d, span });
                }
            }
            else {
                const int l = letter(translation);
                if (l != 0) all.push_back({ l, span });
            }
        }

        // The room: from the leftmost letter's column (a portrait may stand left of it) to the box's right side.
        const int step = box.line + box.between;
        int left = box.left + box.width, first_y = box.top + box.height, last_y = 0;
        std::vector<std::pair<int, int>> ends(size_t(page.lines), { 1 << 20, -1 });
        std::vector<const Cell*> buttons;
        for (const Cell& cell : page.cells) {
            first_y = std::min(first_y, cell.y);
            last_y = std::max(last_y, cell.y);
            auto& end = ends[size_t(cell.line)];
            end = { std::min(end.first, cell.x), std::max(end.second, cell.x + cell.width) };
            left = std::min(left, cell.x);
            if (cell.character == 0) buttons.push_back(&cell);
        }
        int edge = box.left + box.width;
        for (const auto& end : ends) edge = std::max(edge, end.second);
        if (box.picture_width > 0) edge = std::min(edge, box.picture_width);
        // Lines each put in the middle by the English page's own spaces are put there in the Portuguese one too.
        const int middle = (box.left * 2 + box.width) / 2;
        bool centred = page.answers.empty();
        int widest_margin = 0;
        for (const auto& end : ends) {
            if (end.second < 0) continue;
            centred &= std::abs((end.first + end.second) / 2 - middle) <= 7;
            widest_margin = std::max(widest_margin, end.first - box.left);
        }
        centred &= box.centred || (widest_margin >= 14 && left > box.left + 3);
        if (centred) left = box.left;
        // A portrait or an item beside the first lines only: those start right of it, and what comes under it at the left.
        int beside = 0, beside_to = 0;
        if (!centred && ends[0].second >= 0 && ends[0].first - left >= PICTURE) {
            for (const Cell& cell : page.cells) {
                if (ends[size_t(cell.line)].first - left < PICTURE) break;
                beside = beside ? std::min(beside, ends[size_t(cell.line)].first - left) : ends[size_t(cell.line)].first - left;
                beside_to = cell.y + box.line;
            }
        }
        const auto indent = [&](int y) { return y < beside_to ? beside : 0; };
        int bottom = std::max(box.top + box.height, last_y + box.line);
        if (box.picture_height > 0) bottom = std::min(bottom, box.picture_height);

        // A list of buttons and what each does keeps its lines; a text with sentences in it need not.
        bool list = false;
        for (size_t i = 0; i < all.size(); i++) list |= is_button(all[i].letter) && (i == 0 || all[i - 1].letter == NEW_LINE);
        for (size_t i = 4; i < all.size() && list; i++) {
            const int c = all[i].letter;
            list = !((c == 0x85 || c == 0xC2 || c == 0xC3) && std::all_of(all.begin() + std::ptrdiff_t(i) - 4, all.begin() + std::ptrdiff_t(i),
                [](const Glyph& g) { return (g.letter & 0xFF) >= 'A' && (g.letter & 0xFF) <= 'z' && g.letter >= 0; }));
        }

        Layout best;
        // Up to the box's side first, then, before the letters touch, over a little of the margin past it too: a box with a
        // colour behind it ends there, and its arrow is there.
        constexpr std::array<std::pair<int, bool>, 10> ways{ { { 0, false }, { 1, false }, { 2, false }, { 3, false }, { 4, false },
            { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true } } };
        for (const auto& [tight, over_margin] : ways) {
            if (tight == 6 && !list) break;
            Layout out;
            out.tightened = tight;
            const Metrics loose{ game, box, box.wide ? 10 : 4, 0 };
            Metrics metrics{ game, box, box.wide ? 10 : tight >= 3 ? 3 : 4, tight >= 5 ? 3 : tight >= 4 ? 1 : 0 };
            const int right = over_margin || !buttons.empty() ? std::max(edge, box.picture_width > 0 ? std::min(edge + 3, box.picture_width - 2) : edge) : edge;
            // A row in the room there is: what it is too wide by comes off its spaces first, then off as few of its
            // letters as it takes, evenly.
            const auto draw = [&](const Word& row, int x, int y, int room) {
                int over = loose.of(row) - room, spaces = 0, letters = 0;
                for (const Glyph& g : row) (g.letter == -1 ? spaces : letters)++;
                int from_spaces = std::clamp(over, 0, box.wide ? 0 : spaces);
                over -= from_spaces;
                if (over * 3 > letters && !box.wide) { // more off the spaces before the letters touch
                    const int more = std::min(spaces, over - letters / 3);
                    from_spaces += more;
                    over -= more;
                }
                over = std::clamp(over, 0, letters);
                out.dense |= over * 3 > letters;
                int space = 0, letter = 0;
                for (const Glyph& g : row) {
                    if (g.letter >= 0) out.letters.push_back({ x, y, g.letter, g.span });
                    x += loose.of(g);
                    if (g.letter == -1) {
                        x -= from_spaces * (space + 1) / spaces - from_spaces * space / spaces;
                        space++;
                    } else {
                        x -= over * (letter + 1) / letters - over * letter / letters;
                        letter++;
                    }
                }
            };
            // Words from `from` to `to` across, from y on, down to `floor`.
            const auto flow = [&](const Word& text, int from, int to, int y, int floor) {
                std::vector<Word> rows;
                Word run = text;
                if (tight >= (list ? 6 : 1)) { // its own line ends given up, but for those a blank line is made of
                    size_t from_here = 1;
                    if (beside) { // an item's name keeps its line
                        while (from_here < run.size() && run[from_here - 1].span >= 0 && run[from_here].letter != NEW_LINE) from_here++;
                        from_here = from_here < run.size() && run[from_here].letter == NEW_LINE && run[from_here - 1].span >= 0 ? from_here + 1 : 1;
                    }
                    for (size_t i = from_here; i + 1 < run.size(); i++) {
                        const int before = run[i - 1].letter, after = run[i + 1].letter;
                        if (run[i].letter == NEW_LINE && before != NEW_LINE && after != NEW_LINE && after != -1) run[i] = { -1, run[i + 1].span };
                    }
                }
                int by = step;
                const auto wrap = [&] {
                rows.clear();
                for (const Word& line : split(run, NEW_LINE)) {
                    Word row;
                    bool any = false;
                    for (const Word& word : split(line, -1)) {
                        if (word.empty()) { if (!any) row.push_back({ -1, -1 }); continue; }
                        Word longer = row;
                        if (any) longer.push_back({ -1, word.front().span });
                        longer.insert(longer.end(), word.begin(), word.end());
                        if (any && metrics.of(longer) > to - from - indent(y + int(rows.size()) * by)) {
                            rows.push_back(row);
                            row = word;
                        } else {
                            row = longer;
                        }
                        any = true;
                    }
                    rows.push_back(row);
                }
                while (!rows.empty() && rows.back().empty()) rows.pop_back();
                };
                wrap();
                if (tight >= 2 && rows.size() > 1) {
                    by = std::clamp((floor - box.line - y) / int(rows.size() - 1), 10, step);
                    if (beside && by != step) wrap(); // closer lines: more of them beside the picture
                }
                for (const Word& row : rows) {
                    const int w = metrics.of(row);
                    int x = from + indent(y);
                    out.overflows |= w > to - x + 2;
                    if (centred) x = std::max(from, (from + to - w) / 2);
                    draw(row, x, y, to - x);
                    y += by;
                }
                if (!rows.empty()) out.overflows |= y - by + std::min(box.line, 11) > floor;
            };
            // A piece of a line that must keep to its place, its letters as close as it takes.
            const auto fit = [&](const Word& text, int from, int to, int y, bool to_right) {
                Word piece = text;
                while (!piece.empty() && piece.back().letter == -1) piece.pop_back();
                const int spaces = loose.of(text) - loose.of(piece), w = loose.of(piece);
                const int least = w - std::accumulate(piece.begin(), piece.end(), 0, [](int n, const Glyph& g) { return n + (g.letter == -1 ? 2 : 1); });
                out.overflows |= least > to - from + 2;
                draw(piece, to_right ? std::max(from, to - w - spaces) : from, y, to - from);
            };
            // The words before a button, spread to end at it.
            const auto up_to = [&](const Word& text, int from, int to, int y) {
                Word piece = text;
                while (!piece.empty() && piece.front().letter == -1) piece.erase(piece.begin());
                while (!piece.empty() && piece.back().letter == -1) piece.pop_back();
                const int spaces = int(std::count_if(piece.begin(), piece.end(), [](const Glyph& g) { return g.letter == -1; }));
                const int spare = to - loose.space - from - loose.of(piece);
                if (spare <= 0) { fit(text, from, to, y, true); return; }
                const int more = spaces ? std::min(4, spare / spaces) : 0;
                int left_over = spaces && more < 4 ? spare - more * spaces : 0;
                int x = from;
                for (const Glyph& g : piece) {
                    if (g.letter >= 0) out.letters.push_back({ x, y, g.letter, g.span });
                    x += loose.of(g);
                    if (g.letter == -1) x += more + (left_over-- > 0 ? 1 : 0);
                }
            };
            // Lines before a button's, and its own up to it, their words moved between them so that the last ends at the
            // button. False where they can't be, as they are left then.
            const auto lead = [&](const std::vector<Word>& lines, int from, int to, int y, int rows) {
                std::vector<Word> words;
                for (const Word& line : lines) {
                    for (const Word& w : split(line, -1)) if (!w.empty()) words.push_back(w);
                }
                const auto row_of = [&](size_t begin, size_t end) {
                    Word row;
                    for (size_t i = begin; i < end; i++) {
                        if (i > begin) row.push_back({ -1, words[i].front().span });
                        row.insert(row.end(), words[i].begin(), words[i].end());
                    }
                    return row;
                };
                size_t last = words.size();
                while (last > 0 && loose.of(row_of(last - 1, words.size())) + loose.space <= to - from) last--;
                if (last == words.size()) return false;
                std::vector<Word> before;
                for (size_t i = 0; i < last;) {
                    size_t end = i + 1;
                    while (end < last && loose.of(row_of(i, end + 1)) <= right - from) end++;
                    if (loose.of(row_of(i, end)) > right - from) return false;
                    before.push_back(row_of(i, end));
                    i = end;
                }
                if (int(before.size()) != rows) return false;
                for (const Word& row : before) { draw(row, from, y, right - from); y += step; }
                up_to(row_of(last, words.size()), from, to, y);
                return true;
            };
            // Lines with buttons in them: each button stays, and the words go around it.
            size_t button = 0;
            const auto around = [&](const Word& text, int from, int to, int y) {
                int over = y - 1; // the line written last
                const std::vector<Word> lines = split(text, NEW_LINE);
                const auto heading = [&](const Word& line) { // a line all in a colour, or none
                    return std::all_of(line.begin(), line.end(), [](const Glyph& g) { return g.span >= 0 || g.letter == -1; });
                };
                for (size_t n = 0; n < lines.size(); n++) {
                    // From here to the next button, where there are lines before it.
                    size_t with = n;
                    while (with < lines.size() && !heading(lines[with]) && std::none_of(lines[with].begin(), lines[with].end(), [](const Glyph& g) { return g.letter == -2; })) with++;
                    std::vector<Word> pieces = split(lines[n], -2);
                    bool led = false;
                    if (with > n && with < lines.size() && button < buttons.size() && buttons[button]->x > from + 14) {
                        const std::vector<Word> there = split(lines[with], -2);
                        const int rows = (buttons[button]->y - y) / step;
                        if (there.size() > 1 && !there[0].empty() && !heading(there[0]) && rows > 0) {
                            std::vector<Word> all_lines(lines.begin() + std::ptrdiff_t(n), lines.begin() + std::ptrdiff_t(with));
                            all_lines.push_back(there[0]);
                            if (y > over && lead(all_lines, from, buttons[button]->x, y, rows)) {
                                led = true;
                                n = with;
                                pieces = there;
                                y = buttons[button]->y;
                            }
                        }
                    }
                    if (pieces.size() > 1 && button < buttons.size()) y = buttons[button]->y;
                    if (!lines[n].empty()) {
                        out.overflows |= y <= over || y > last_y;
                        over = y;
                    }
                    int at = from;
                    for (size_t i = 0; i < pieces.size(); i++) {
                        const Cell* next = i + 1 < pieces.size() && button < buttons.size() ? buttons[button++] : nullptr;
                        const bool blank = std::all_of(pieces[i].begin(), pieces[i].end(), [](const Glyph& g) { return g.letter == -1; });
                        if (i == 0 && led) {
                            // written already
                        } else if (next && next->y != y) { // on the game's next line: the words after go there with it
                            if (!blank) fit(pieces[i], at, to, y, false);
                            y = over = next->y;
                        } else if (!blank) {
                            if (next && i == 0) up_to(pieces[i], at, next->x, y);
                            else fit(pieces[i], at, next ? next->x : to, y, false);
                        }
                        if (next) at = next->x + next->width + box.gap;
                    }
                    y += step;
                }
            };
            const auto has_button = [](const Word& w) { return std::any_of(w.begin(), w.end(), [](const Glyph& g) { return g.letter == -2; }); };

            const std::vector<Word> parts = split(all, NEXT_ANSWER);
            const bool answers = parts.size() > 1 && !page.answers.empty();
            {
                int floor = bottom;
                if (answers) {
                    floor = box.top + box.height;
                    for (const auto& a : page.answers) floor = std::min(floor, a.y);
                }
                if (has_button(parts[0])) around(parts[0], left, right, first_y);
                else flow(parts[0], left, right, first_y, std::max(floor, first_y + box.line));
            }
            for (size_t i = 1; answers && i < parts.size(); i++) {
                if (i > page.answers.size()) { // what is said after them
                    flow(parts[i], left, right, last_y, bottom);
                    break;
                }
                const auto& a = page.answers[i - 1];
                int to = right;
                for (const auto& other : page.answers) {
                    if (other.y == a.y && other.x > a.x) to = std::min(to, other.x - 6);
                }
                // An answer's text starts where the English one's does: spaces there make room for a hand.
                int x = a.x;
                for (const Cell& cell : page.cells) {
                    if (cell.answer == int(i) - 1) { x = std::max(a.x, cell.character == 0 ? a.x : cell.x); break; }
                }
                if (has_button(parts[i])) around(parts[i], x, to, a.y);
                else {
                    const std::vector<Word> lines = split(parts[i], NEW_LINE);
                    for (size_t k = 0; k < lines.size(); k++) fit(lines[k], x, to, a.y + int(k) * step, false);
                }
            }
            best = std::move(out);
            if (!best.overflows && (over_margin || !best.dense)) break;
        }
        return best;
    }
}
