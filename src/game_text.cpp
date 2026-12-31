// The games' texts in Portuguese (game_text.h). Each game tells of a letter as it writes it (combined_letter, from
// mp3-patches/boards.c, mp2-patches/letters.c and mp1-patches/letters.c), with its box and the picture it goes on. From
// the box, the page it is on is read and looked for in src/game_portuguese.h; where it is there, the picture kept here
// gets the Portuguese page's letters, as many of them as the English one has of its own, and otherwise the same letter.
// The renderer asks for that picture in place of the game's (src/key_icons.cpp's edit_picture).
//
// Nothing here writes to a game's memory.

#include "game_text.h"
#include "game_text_layout.h"
#include "game_portuguese.h"
#include "language.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>

#include "recomp.h"

namespace {
    using namespace game_text;

    constexpr int LETTER_W = 10, LETTER_H = 12, LAYERS = 10;
    constexpr uint32_t RAM = 0x20000000; // the games' 8 MB, and past them the patches' own texts

    // Where a game keeps what is read here: its box's fields, and its own.
    struct Fields {
        int text, saved, insert, inserts, block, by_number;
        int left, top, width, height, x, y;            // 16 bits each
        int line, gap, between, tab;                   // a byte each
        int picture_width, picture_height;             // 16 bits each
        int flags;                                     // 32 bits; MP1's a byte
        uint32_t widths, font;
    };
    constexpr Fields fields[4] = {
        {},
        { 0xB0, 0xBC, 0x7A, 0x88, 0xB4, 0xB8, 0x24, 0x26, 0x28, 0x2A, 0x2C, 0x2E, 0x08, 0x09, 0x0A, 0, 0x1C, 0x1E, 0x06,
          0x800C5E34, 0x800F37D4 },
        { 0xCC, 0xD8, 0xAC, 0xB8, 0xD0, 0xD4, 0x4C, 0x4E, 0x50, 0x52, 0x54, 0x56, 0x28, 0x29, 0x2A, 0x35, 0x44, 0x46, 0x38,
          0x800CD888, 0x800FD8C4 },
        { 0xCC, 0xD8, 0xAC, 0xB8, 0xD0, 0xD4, 0x4C, 0x4E, 0x50, 0x52, 0x54, 0x56, 0x28, 0x29, 0x2A, 0x35, 0x44, 0x46, 0x38,
          0x800A2194, 0x800D1FE4 },
    };

    struct Memory {
        const uint8_t* rdram;
        int u8(uint32_t a) const { return (a & 0x1FFFFFFF) < RAM ? rdram[(a & 0x1FFFFFFF) ^ 3] : 0; }
        int s8(uint32_t a) const { return int8_t(u8(a)); }
        int u16(uint32_t a) const { return u8(a) << 8 | u8(a + 1); }
        int s16(uint32_t a) const { return int16_t(u16(a)); }
        uint32_t u32(uint32_t a) const { return uint32_t(u16(a)) << 16 | uint32_t(u16(a + 2)); }
        bool there(uint32_t a) const { return a >= 0x80000000 && a < 0x80000000 + RAM; }
        Bytes string(uint32_t a, size_t most) const {
            Bytes out;
            while (there(a) && out.size() < most && u8(a) != 0) out += uint8_t(u8(a++));
            return out;
        }
    };

    // A game's letters, from its font as it is loaded: 4 bits a pixel, and MP1's coloured ones, 8.
    struct Letters {
        uint32_t from = 0;
        std::array<uint8_t, 256> widths{};
        std::vector<uint8_t> file;
        uint32_t plain = 0, coloured = 0;

        using Drawn = std::array<uint8_t, LETTER_W * LETTER_H>;
        std::unordered_map<int, Drawn> made;

        Drawn plain_letter(int character) const {
            Drawn out{};
            const int64_t at = int64_t(plain) + (character - 0x30) * 60;
            for (int i = 0; i < LETTER_W * LETTER_H; i++) {
                const int64_t b = at + i / 2;
                if (b >= 0 && b < int64_t(file.size())) out[i] = i & 1 ? file[b] & 0xF : file[b] >> 4;
            }
            return out;
        }

        // The letter with its accent, drawn over it in the font's own dots.
        const Drawn& letter(int l) {
            const auto found = made.find(l);
            if (found != made.end()) return found->second;
            const int character = l & 0xFF, accent = l >> 8;
            Drawn d = plain_letter(character);
            if (accent != NoAccent) {
                const auto row_used = [&](int y) {
                    for (int x = 0; x < LETTER_W; x++) if (d[y * LETTER_W + x] >= 8) return true;
                    return false;
                };
                const auto drop_row = [&](int y) { // the rows over it one down
                    for (int k = y; k > 0; k--) std::copy_n(&d[(k - 1) * LETTER_W], LETTER_W, &d[k * LETTER_W]);
                    std::fill_n(&d[0], LETTER_W, uint8_t(0));
                };
                if (character == 'i') { // its dot makes room
                    int stem = LETTER_H - 1;
                    while (stem > 0 && !row_used(stem)) stem--;
                    while (stem > 0 && row_used(stem)) stem--;
                    for (int y = 0; y <= stem; y++) std::fill_n(&d[y * LETTER_W], LETTER_W, uint8_t(0));
                }
                int top = 0, bottom = LETTER_H - 1;
                while (top < LETTER_H - 1 && !row_used(top)) top++;
                while (bottom > 0 && !row_used(bottom)) bottom--;
                int first = LETTER_W, last = 0;
                for (int i = 0; i < LETTER_W * LETTER_H; i++) {
                    if (d[i] >= 8) { first = std::min(first, i % LETTER_W); last = std::max(last, i % LETTER_W); }
                }
                static const char* const shapes[][3] = { {}, { "..#", ".#." }, { "#..", ".#." }, { ".#.", "#.#" },
                    { ".#.#", "#.#." }, { "#.#" }, { ".#.", "#.." } };
                const auto& shape = shapes[accent];
                const int rows = accent == Dieresis ? 1 : 2, wide = int(std::strlen(shape[0]));
                int y = bottom + 1;
                if (accent == Cedilla) {
                    y = std::min(y, LETTER_H - 2);
                } else {
                    // A capital has no room over it: of two rows alike, one goes, as in the fonts' own accented capitals.
                    while (top < rows + 1) {
                        int same = -1;
                        for (int k = bottom - 1; k > top + 1 && same < 0; k--) {
                            if (std::equal(&d[k * LETTER_W], &d[k * LETTER_W + LETTER_W], &d[(k - 1) * LETTER_W])) same = k;
                        }
                        if (same < 0) break;
                        drop_row(same);
                        top++;
                    }
                    y = std::max(0, top - rows - 1);
                }
                const int x = std::clamp((first + last + 1 - wide + 1) / 2, 0, LETTER_W - wide);
                for (int r = 0; r < rows; r++) {
                    for (int c = 0; c < wide; c++) {
                        if (shape[r][c] == '#') d[(y + r) * LETTER_W + x + c] = 0xF;
                    }
                }
            }
            return made.emplace(l, d).first->second;
        }
    };

    struct Stamp { int dx, dy, colour; };
    using Style = std::vector<Stamp>; // how the game writes one letter: its shadow, its outline, itself
    struct Arrow { int layer, x, y; Style style; };

    struct Window {
        int game = 0;
        uint32_t base = 0;
        int width = 0, height = 0; // its picture's
        std::array<std::vector<uint8_t>, LAYERS> layers; // MP3's and MP2's is the first; MP1's one a colour
        std::array<std::shared_ptr<const Picture>, LAYERS> shown;
        std::array<std::vector<uint8_t>, LAYERS> before; // what was there before this page
        bool translated = false;
        // The page there now.
        uint32_t start = 0, end = 0, at = 0, sub = 0;
        bool begun = false, known = false;
        Page page;
        Layout layout;
        Box box{};
        int seen = 0;       // the English letters written
        size_t written = 0; // the Portuguese ones
        std::map<int, Style> styles; // by span, from its first letter in the English page
        std::map<int, int> styled;   // which letter that is
        Style now;
        int now_span = -1;
        // What the game's own pictures held as it wrote its last letter there, by address: one that holds something else
        // now is no longer the box's (theirs()).
        std::map<uint32_t, std::vector<uint8_t>> own;
        // MP1's arrow at a page's end, which blinks: where the game has it, and where it goes.
        int arrow_x = -1, arrow_y = -1;
    };

    std::mutex mutex;
    std::map<std::pair<const uint8_t*, uint32_t>, Window> windows;
    std::map<std::pair<const uint8_t*, int>, Letters> fonts;

    uint64_t hash(std::string_view s) {
        uint64_t h = 0xCBF29CE484222325ULL;
        for (const char c : s) h = (h ^ uint8_t(c)) * 0x100000001B3ULL;
        return h;
    }

    const char* translation(const std::string& key) {
        const uint64_t h = hash(key);
        const auto* end = std::end(portuguese_pages);
        const auto* found = std::lower_bound(std::begin(portuguese_pages), end, h, [](const auto& p, uint64_t v) { return p.key < v; });
        return found != end && found->key == h ? found->text : nullptr;
    }

    // The Mini-Game Room's guest books (src/room_books.cpp): a minigame's name, in its colour, and under it its rules,
    // which are found without the name, for it to stay as the game has it. Empty for any other page.
    std::string book(const Game& game, const Box& box, const Page& page, const Bytes& text, const Inserts& inserts) {
        const size_t end = text.find(uint8_t(0x0A));
        if (game.number != 3 || end == Bytes::npos || page.colours.empty() || page.cells.empty() || page.cells.front().span != 0) return {};
        const Page rules = read(game, box, text.substr(end), inserts);
        const char* portuguese = translation(rules.key);
        if (!portuguese) return {};
        std::string out = "[";
        int numbers = 0;
        for (size_t i = 0; i < end; i++) {
            const int c = text[i];
            if (c >= '0' && c <= '9') {
                if (i == 0 || text[i - 1] < '0' || text[i - 1] > '9') out += '#', numbers++;
            } else if (is_space(c)) {
                out += ' ';
            } else if (c == 0x16) {
                out += ']';
            } else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                out += char(c);
            } else {
                for (const char mark : std::string_view(",.!?'\"()%&+-*>:\\")) {
                    std::string_view one(&mark, 1);
                    if (letter(one) == c) out += mark;
                }
            }
        }
        out += "]/";
        for (const char* p = portuguese; *p; p++) { // the rules' own colours and numbers come after the name's
            if (*p != '[' && *p != '#') { out += *p; continue; }
            const bool said = p[1] >= '1' && p[1] <= '9' && (*p == '#' || p[2] == ':');
            size_t which = said ? size_t(p[1] - '1') : 0;
            if (*p == '#') {
                out += said ? "#" + std::to_string(which + 1 + size_t(numbers)) : "#";
                p += said;
                continue;
            }
            if (which < rules.colours.size()) {
                which = size_t(std::find(page.colours.begin(), page.colours.end(), rules.colours[which]) - page.colours.begin());
            }
            out += "[" + std::to_string(which + 1) + ":";
            p += said ? 2 : 0;
        }
        return out;
    }

    // COMBINED_LANGUAGE_LOG=1: the games' pages with no translation, each once, to complete src/game_portuguese.h with.
    void missed(int game, const std::string& key) {
        static const bool log = std::getenv("COMBINED_LANGUAGE_LOG") != nullptr;
        static std::set<std::string> told;
        if (log && std::any_of(key.begin(), key.end(), [](char c) { return c >= 'a' && c <= 'z'; }) && told.insert(key).second) {
            std::fprintf(stderr, "[language] MP%d has no Portuguese for: %s\n", game, key.c_str());
        }
    }

    Letters& font_of(const Memory& m, int game) {
        Letters& out = fonts[{ m.rdram, game }];
        const uint32_t from = m.u32(fields[game].font);
        if (out.file.empty() || out.from != from) {
            out = {};
            out.from = from;
            if (m.there(from)) {
                constexpr uint32_t LETTERS = 0x100 - 0x30;
                out.coloured = m.u32(from + 4);
                out.plain = m.u32(from + 8);
                if (out.plain < 0x4000) {
                    out.file.resize(out.plain + LETTERS * 60);
                    for (size_t i = 0; i < out.file.size(); i++) out.file[i] = uint8_t(m.u8(from + uint32_t(i)));
                }
            }
            for (int i = 0; i < 256; i++) out.widths[size_t(i)] = uint8_t(m.u8(fields[game].widths + uint32_t(i)));
        }
        return out;
    }

    // One letter in one colour on a window's picture, as the game writes it.
    void stamp(Window& w, Letters& font, int l, int colour, int x, int y, int outline) {
        const bool colours = w.game == 1 && colour == 9;
        const int layer = w.game == 1 ? std::clamp(colour, 0, LAYERS - 1) : 0;
        std::vector<uint8_t>& to = w.layers[size_t(layer)];
        if (to.empty()) to.assign(size_t(w.width) * w.height, 0);
        x = std::max(x, 0);
        y = std::max(y, 0);
        if (colours) {
            const int64_t from = int64_t(font.coloured) + ((l & 0xFF) - 0x20) * (LETTER_W * LETTER_H);
            for (int i = 0; i < LETTER_W * LETTER_H; i++) {
                const int px = x + i % LETTER_W, py = y + i / LETTER_W;
                if (px < w.width && py < w.height && from >= 0 && from + i < int64_t(font.file.size())) {
                    to[size_t(py) * w.width + px] |= font.file[size_t(from + i)];
                }
            }
            return;
        }
        const Letters::Drawn& d = font.letter(l);
        const int across = std::min(LETTER_W, int(font.widths[size_t(l & 0xFF)]) & ~1);
        for (int i = 0; i < LETTER_W * LETTER_H; i++) {
            const int px = x + i % LETTER_W, py = y + i / LETTER_W, v = d[size_t(i)];
            if (i % LETTER_W >= across || px >= w.width || py >= w.height || v == 0) continue;
            uint8_t& p = to[size_t(py) * w.width + px];
            if (w.game == 1) p |= uint8_t(v);
            else if (v == 0xF) p = uint8_t(colour + 1);
            else if (w.game == 3 && colour != 0 && p != 1 && p != uint8_t(outline + 1)) p = uint8_t(colour + 8);
        }
    }

    void clear(Window& w) {
        for (auto& layer : w.layers) std::fill(layer.begin(), layer.end(), uint8_t(0));
        w.translated = false;
    }

    // The addresses of a window's pictures: MP3's and MP2's three, shown in turn, and MP1's, one a colour.
    std::vector<std::pair<uint32_t, int>> pictures(const Memory& m, const Window& w) {
        std::vector<std::pair<uint32_t, int>> out;
        if (w.game == 1) {
            for (int i = 1; i <= LAYERS; i++) out.push_back({ m.u32(w.base + (i == 10 ? 0xE8 : 0xC0 + 4 * i)), i - 1 });
        } else {
            for (int i = 0; i < 3; i++) out.push_back({ m.u32(w.base + 0xE0 + 4 * i), 0 });
        }
        return out;
    }

    size_t bytes_of(const Window& w, int layer) {
        return w.game == 1 && layer == 9 ? size_t(w.width) * w.height : size_t(w.width) * w.height / 2;
    }

    bool blank(const Memory& m, uint32_t address, size_t bytes) {
        for (uint32_t a = address & ~3u; a < address + bytes; a += 4) {
            uint32_t v;
            std::memcpy(&v, m.rdram + (a & 0x1FFFFFFC), 4);
            if (v != 0) return false;
        }
        return true;
    }

    // The game's own picture taken over, for what was on it before.
    void copy(const Memory& m, Window& w, uint32_t pixels) {
        for (const auto& [address, layer] : pictures(m, w)) {
            if (!m.there(address) || (w.game != 1 && address != pixels)) continue;
            const size_t bytes = bytes_of(w, layer);
            std::vector<uint8_t>& to = w.layers[size_t(layer)];
            to.assign(size_t(w.width) * w.height, 0);
            for (size_t i = 0; i < to.size(); i++) {
                const int b = m.u8(address + uint32_t(bytes == to.size() ? i : i / 2));
                to[i] = uint8_t(bytes == to.size() ? b : i & 1 ? b & 0xF : b >> 4);
            }
        }
    }

    // A closed box leaves its fields as they were, and its picture's memory to whatever the game loads next, a sign or a
    // face, which the box's text was then drawn over. So the picture has to hold still what the game last wrote on it, or
    // half of that at least, as it may have wiped a part or put an arrow there.
    bool theirs(const Memory& m, const Window& w, uint32_t start, size_t bytes) {
        std::vector<uint8_t> now(bytes);
        size_t ink = 0;
        for (size_t i = 0; i < bytes; i++) ink += (now[i] = uint8_t(m.u8(start + uint32_t(i)))) != 0;
        for (const auto& [address, was] : w.own) {
            if (was.size() != bytes) continue;
            size_t had = 0, same = 0;
            for (size_t i = 0; i < bytes; i++) {
                if (was[i] == 0) continue;
                had++;
                same += now[i] == was[i];
            }
            // A letter more than what is kept: it is told of before it is written.
            if (same * 2 >= had && ink <= had * 2 + size_t(LETTER_W * LETTER_H)) return true;
        }
        return false;
    }

    void keep_own(const Memory& m, Window& w, uint32_t pixels) {
        if (w.own.size() > LAYERS) w.own.clear(); // of pictures the box had before
        for (const auto& [address, layer] : pictures(m, w)) {
            if (!m.there(address) || (w.game != 1 && address != pixels)) continue;
            std::vector<uint8_t>& to = w.own[address];
            to.resize(bytes_of(w, layer));
            for (size_t i = 0; i < to.size(); i++) to[i] = uint8_t(m.u8(address + uint32_t(i)));
        }
    }

    // The page that a letter at `at` begins, read from the box.
    void begin(const Memory& m, Window& w, uint32_t at, uint32_t pixels, int pen_x, int pen_y) {
        const Fields& f = fields[w.game];
        Letters& font = font_of(m, w.game);
        const Game game{ w.game, font.widths.data() };
        const uint32_t flags = w.game == 1 ? uint32_t(m.u8(w.base + 6)) : m.u32(w.base + f.flags);
        const int width = m.s16(w.base + f.picture_width), height = m.s16(w.base + f.picture_height);
        if (width != w.width || height != w.height) {
            w.width = std::clamp(width, 0, 1024) & ~1;
            w.height = std::clamp(height, 0, 1024);
            for (auto& layer : w.layers) layer.clear();
            w.translated = false;
        }
        bool empty = true;
        if (w.game == 1) {
            for (const auto& [address, layer] : pictures(m, w)) empty &= !m.there(address) || blank(m, address, bytes_of(w, layer));
        } else {
            empty = blank(m, pixels, bytes_of(w, 0));
        }
        if (empty) {
            clear(w);
        } else if (!w.translated) {
            for (auto& layer : w.layers) layer.clear();
            copy(m, w, pixels);
        } else if (flags & 4) { // the page there written over
            clear(w);
        }

        // The letter's text from here to the page's end, and what there may be before it that writes nothing.
        w.end = at;
        while (m.there(w.end) && w.end - at < 1024) {
            const int c = m.u8(w.end);
            if (c == 0 || c == 0xFF || c == 0x0B) break;
            if (c == 0x18 && w.game != 1) w.end++;
            w.end++;
        }
        const uint32_t block = m.u8(w.base + f.by_number) ? m.u32(w.base + f.block) : 0;
        std::vector<uint32_t> starts{ at };
        for (uint32_t s = at; at - s < 200 && s > 0x80000000 && (block == 0 || s > block || block > at);) {
            const int c = m.u8(s - 1);
            if (w.game == 2 && m.u8(s - 2) == 0x18 && c != 0) {
                s -= 2;
            } else if (c != 0 && c != 0x0B && (c < 0x30 || c == 0x40 || c == 0x60)) {
                s -= 1;
            } else {
                break;
            }
            starts.push_back(s);
        }
        const auto inserts = [&](int which) {
            return m.string(m.u32(w.base + f.inserts + uint32_t(which) * 4), 64);
        };
        w.box = { m.s16(w.base + f.left), m.s16(w.base + f.top), m.s16(w.base + f.width), m.s16(w.base + f.height),
            m.u8(w.base + f.line), m.u8(w.base + f.between), m.u8(w.base + f.gap), f.tab ? m.u8(w.base + f.tab) : 12,
            w.width, w.height, w.game == 3 && (flags & 0x80000) != 0, 0, 0, w.game != 1 && (flags & 0x800) != 0 };
        w.known = false;
        const char* portuguese = nullptr;
        std::string key, found;
        for (size_t i = starts.size(); i-- > 0 && !portuguese;) {
            Bytes text;
            for (uint32_t a = starts[i]; a < w.end; a++) text += uint8_t(m.u8(a));
            w.box.x = w.box.left;
            w.box.y = w.box.top;
            w.page = read(game, w.box, text, inserts);
            // Where the text starts is known by its first letter.
            const auto first = std::find_if(w.page.cells.begin(), w.page.cells.end(),
                [&](const Cell& c) { return c.character != 0 || w.game == 1; }); // MP1 writes its buttons as letters
            if (first != w.page.cells.end() && (first->x != pen_x || first->y != pen_y)) {
                w.box.x += pen_x - first->x;
                w.box.y += pen_y - first->y;
                w.page = read(game, w.box, text, inserts);
            }
            if (i == starts.size() - 1) key = w.page.key;
            portuguese = translation(w.page.key);
            if (!portuguese && !(found = book(game, w.box, w.page, text, inserts)).empty()) portuguese = found.c_str();
        }
        if (portuguese) {
            w.layout = lay(game, w.box, w.page, portuguese, inserts);
            w.known = true;
        } else {
            missed(w.game, key);
        }
        w.before = w.layers;
        w.begun = true;
        w.start = at;
        w.seen = 0;
        w.written = 0;
        w.styles.clear();
        w.styled.clear();
        w.now.clear();
        w.arrow_x = w.arrow_y = -1;
    }

    void show(Window& w) {
        for (int layer = 0; layer < LAYERS; layer++) {
            const std::vector<uint8_t>& from = w.layers[size_t(layer)];
            if (from.empty()) { w.shown[size_t(layer)] = nullptr; continue; }
            auto out = std::make_shared<Picture>();
            out->byte_a_pixel = w.game == 1 && layer == 9;
            out->pitch = uint32_t(out->byte_a_pixel ? w.width : w.width / 2);
            if (out->byte_a_pixel) {
                out->pixels = from;
            } else {
                out->pixels.resize(from.size() / 2);
                for (size_t i = 0; i + 1 < from.size(); i += 2) out->pixels[i / 2] = uint8_t(from[i] << 4 | from[i + 1]);
            }
            w.shown[size_t(layer)] = std::move(out);
        }
    }

    void letter_written(const Memory& m, int game, uint32_t base, uint32_t pixels, int character, int colour, int x, int y) {
        Window& w = windows[{ m.rdram, base }];
        w.game = game;
        w.base = base;
        const Fields& f = fields[game];
        Letters& font = font_of(m, game);
        const int outline = game == 3 ? m.u8(base + 0x33) : 0;
        if (font.file.empty() || (game == 1 && m.u8(base + 5) != 0)) return;

        if (character == 0xFF) { // MP1's arrow, over and over as it blinks: picture() puts it on
            w.arrow_x = x;
            w.arrow_y = y;
            return;
        }
        const bool inside = m.s8(base + f.insert) >= 0;
        const uint32_t text = m.u32(base + f.text), at = inside ? m.u32(base + f.saved) - 1 : text, sub = inside ? text : 0;
        const int pen_x = m.s16(base + f.x), pen_y = m.s16(base + f.y);
        const bool same = w.begun && at == w.at && sub == w.sub;
        const bool goes_on = same || (w.begun && at >= w.start && at < w.end && (at > w.at || (at == w.at && sub > w.sub)));
        if (!goes_on || w.width != (m.s16(base + f.picture_width) & ~1) || w.height != m.s16(base + f.picture_height)) {
            begin(m, w, at, pixels, pen_x, pen_y);
        }
        keep_own(m, w, pixels);
        if (character < 0x30) { // a button among MP1's letters, written with them where the page is known
            w.at = at;
            w.sub = sub;
            w.translated |= w.known;
            if (w.translated) {
                if (!w.known) stamp(w, font, character, colour, x, y, outline);
                show(w);
            }
            return;
        }
        if (!same || w.seen == 0) {
            // Which of the page's letters this is, for its colour's sake.
            int k = 0;
            w.now_span = -1;
            for (const Cell& cell : w.page.cells) {
                if (cell.character == 0) continue;
                if (k++ == w.seen) { w.now_span = cell.span; break; }
            }
            w.seen++;
            w.now.clear();
        }
        w.at = at;
        w.sub = sub;
        w.now.push_back({ x - pen_x, y - pen_y, colour });
        if (!w.known) {
            if (w.translated) {
                stamp(w, font, character, colour, x, y, outline);
                show(w);
            }
            return;
        }
        Style& style = w.styles[w.now_span];
        const bool more_known = w.styled.emplace(w.now_span, w.seen).first->second == w.seen && style.size() < w.now.size();
        if (more_known) style = w.now;
        w.translated = true;
        // Written as far as the English page is, the letter this may be only the shadow of left for its last stamp.
        const size_t all = w.layout.letters.size();
        const size_t to = w.seen >= w.page.letters ? all : all * size_t(w.seen) / size_t(std::max(1, w.page.letters));
        const auto draw = [&](size_t i) {
            const Placed& p = w.layout.letters[i];
            if (is_button(p.letter)) { stamp(w, font, p.letter, 9, p.x, p.y, outline); return; }
            const auto own = w.styles.find(p.span);
            Style as = own != w.styles.end() ? own->second : w.styles.begin()->second;
            if (own == w.styles.end()) { // not written yet: the page's look, in the colour it will have
                const int main = p.span >= 0 ? w.page.colours[size_t(p.span)] : game == 1 ? 7 : m.u8(base + 0x23);
                const int old = as.back().colour;
                for (Stamp& s : as) if (s.colour == old) s.colour = main;
            }
            for (const Stamp& s : as) stamp(w, font, p.letter, s.colour, p.x + s.dx, p.y + s.dy, outline);
        };
        // A look seen first now may be that of letters written without it: all again. Otherwise the last letters drawn are
        // drawn again by each stamp of the same one: what it adds is over them.
        if (more_known) {
            w.layers = w.before;
            for (size_t i = 0; i < to; i++) draw(i);
        } else if (same) {
            const size_t from = w.seen > 1 ? all * size_t(w.seen - 1) / size_t(std::max(1, w.page.letters)) : 0;
            for (size_t i = std::min(from, to); i < to; i++) draw(i);
        } else {
            for (size_t i = w.written; i < to; i++) draw(i);
        }
        w.written = std::max(w.written, to);
        show(w);
    }
}

std::shared_ptr<const Picture> game_text::picture(const uint8_t* rdram, uint32_t address) {
    std::lock_guard lock(mutex);
    if (windows.empty()) return nullptr;
    address = (address & 0x1FFFFFFF) | 0x80000000;
    const Memory m{ rdram };
    for (auto& [at, w] : windows) {
        if (at.first != rdram || !w.translated) continue;
        for (const auto& [start, layer] : pictures(m, w)) {
            const size_t bytes = bytes_of(w, layer);
            if (address < start || address >= start + bytes) continue;
            const Fields& f = fields[w.game];
            if (m.s16(w.base + f.picture_width) != w.width || m.s16(w.base + f.picture_height) != w.height) continue;
            const auto& shown = w.shown[size_t(layer)];
            if (!shown && w.game == 1) { // a colour only the English page has
                auto none = std::make_shared<Picture>();
                none->byte_a_pixel = layer == 9;
                none->pitch = uint32_t(layer == 9 ? w.width : w.width / 2);
                none->pixels.assign(bytes, 0);
                none->address = start & 0x1FFFFFFF;
                return none;
            }
            if (!shown || (w.game != 1 && blank(m, start, bytes))) continue; // wiped by the game
            if (!theirs(m, w, start, bytes)) continue;
            if (w.game == 1) {
                bool wiped = true;
                for (const auto& [other, l] : pictures(m, w)) wiped &= !m.there(other) || blank(m, other, bytes_of(w, l));
                if (wiped) return nullptr;
            }
            auto out = std::make_shared<Picture>(*shown);
            out->address = start & 0x1FFFFFFF;
            if (w.game == 1 && w.arrow_x >= 0 && layer != 9) {
                // The arrow, while the game has it there: after the last word.
                const auto dot = [&](int x, int y) {
                    if (x < 0 || y < 0 || x >= w.width || y >= w.height) return 0;
                    const int b = m.u8(start + uint32_t(y) * out->pitch + uint32_t(x / 2));
                    return x & 1 ? b & 0xF : b >> 4;
                };
                const Letters::Drawn& d = fonts[{ rdram, 1 }].letter(0xFF);
                bool there = true;
                int ink = 0;
                for (int i = 0; i < LETTER_W * LETTER_H; i++) {
                    if (d[size_t(i)] == 0xF) { ink++; there &= dot(w.arrow_x + i % LETTER_W, w.arrow_y + i / LETTER_W) != 0; }
                }
                if (there && ink > 0) {
                    int x = w.arrow_x, y = w.arrow_y;
                    if (!w.layout.letters.empty() && w.known) {
                        const Placed& last = w.layout.letters.back();
                        x = std::min(last.x + 8, w.width - LETTER_W);
                        y = last.y;
                    }
                    for (int i = 0; i < LETTER_W * LETTER_H; i++) {
                        const int px = x + i % LETTER_W, py = y + i / LETTER_W;
                        if (px < w.width && py < w.height) {
                            out->pixels[size_t(py) * out->pitch + size_t(px / 2)] |= uint8_t(px & 1 ? d[size_t(i)] : d[size_t(i)] << 4);
                        }
                    }
                }
            }
            return out;
        }
    }
    return nullptr;
}

// combined_letter(window, picture, character | colour << 8 | game << 16, x << 16 | y): a game's code is about to write
// that letter there. A native at 0x8F001018 of each game's patches.
extern "C" void combined_letter(uint8_t* rdram, recomp_context* ctx) {
    std::lock_guard lock(mutex);
    if (language::now() != language::Tongue::Portuguese) {
        if (!windows.empty()) windows.clear();
        return;
    }
    const uint32_t what = uint32_t(ctx->r6), where = uint32_t(ctx->r7);
    letter_written(Memory{ rdram }, int(what >> 16 & 3), uint32_t(ctx->r4), uint32_t(ctx->r5), int(what & 0xFF),
        int(what >> 8 & 0xFF), int16_t(where >> 16), int16_t(where));
}
