// Tries every Portuguese page (src/game_portuguese.h) in the place of the games' own, without the program: that the page
// it is for is in a ROM, and that it fits in the room the English one takes. The box is taken to be no larger than the
// English message, which is how most of the games' are made; one with room to spare shows more than is said here.
//
//   g++ -std=c++20 -O1 -I src tools/check_game_text.cpp -o check_game_text
//   ./check_game_text <MP1's ROM> <MP2's ROM> <MP3's ROM> [all]
//
// Prints a page that does not fit as its number, how it went (over: it does not fit; dense: its
// letters touch; or how far it was tightened, with `all`) and the translation. Needs the ROMs as .z64 files; writes nothing.

#include "game_text_layout.h"
#include "game_portuguese.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>

using namespace game_text;

namespace {
    using Rom = std::vector<uint8_t>;
    uint32_t be(const Rom& d, size_t a) { return a + 4 <= d.size() ? uint32_t(d[a] << 24 | d[a + 1] << 16 | d[a + 2] << 8 | d[a + 3]) : 0; }

    // A table of texts: how many, where each is, and each with its length before it.
    void table(const Rom& d, size_t at, std::vector<Bytes>& out) {
        const uint32_t n = be(d, at);
        for (uint32_t i = 0; i < n && i < 10000; i++) {
            const size_t q = at + be(d, at + 4 + 4 * i);
            if (q + 2 > d.size()) continue;
            const size_t length = size_t(d[q] << 8 | d[q + 1]);
            Bytes text;
            for (size_t k = 0; k < length && q + 2 + k < d.size() && d[q + 2 + k]; k++) text += d[q + 2 + k];
            out.push_back(text);
        }
    }

    // MP3's tables are packed.
    Rom unpack(const Rom& d, size_t i, size_t size) {
        Rom out;
        std::array<uint8_t, 1024> window{};
        size_t at = 958;
        unsigned flags = 0;
        const auto put = [&](uint8_t c) { out.push_back(c); window[at] = c; at = (at + 1) & 1023; };
        while (out.size() < size && i + 1 < d.size()) {
            flags >>= 1;
            if (!(flags & 0x100)) flags = d[i++] | 0xFF00u;
            if (flags & 1) { put(d[i++]); continue; }
            const size_t from = d[i] | (d[i + 1] & 0xC0) << 2, n = (d[i + 1] & 0x3F) + 3;
            i += 2;
            for (size_t k = 0; k < n; k++) put(window[(from + k) & 1023]);
        }
        out.resize(size);
        return out;
    }

    uint64_t hash(const std::string& s) {
        uint64_t h = 0xCBF29CE484222325ULL;
        for (const char c : s) h = (h ^ uint8_t(c)) * 0x100000001B3ULL;
        return h;
    }
}

int main(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "check_game_text <MP1's ROM> <MP2's ROM> <MP3's ROM> [all]\n"); return 2; }
    std::map<uint64_t, const char*> pages;
    for (const PortuguesePage& p : portuguese_pages) pages[p.key] = p.text;
    struct Worst { int how, number, width, height; };
    std::map<uint64_t, Worst> worst; // of all the places a page is in
    constexpr uint32_t widths_at[4] = { 0, 0x800C5E34, 0x800CD888, 0x800A2194 };
    for (int number = 1; number <= 3; number++) {
        std::ifstream in(argv[number], std::ios::binary);
        const Rom rom((std::istreambuf_iterator<char>(in)), {});
        std::vector<Bytes> texts;
        if (number == 1) table(rom, 0xFCB860, texts);
        if (number == 2) table(rom, 0x1142DD0, texts);
        if (number == 3) {
            constexpr size_t at = 0x121CAA0;
            for (uint32_t k = 0; k < be(rom, at) && k < 256; k++) {
                const size_t a = at + be(rom, at + 4 + 4 * k);
                table(unpack(rom, a + 8, be(rom, a)), 0, texts);
            }
        }
        const size_t widths = widths_at[number] - 0x80000400 + 0x1000;
        if (rom.size() < widths + 256 || texts.empty()) { std::fprintf(stderr, "%s: not MP%d's ROM\n", argv[number], number); return 2; }
        const Game game{ number, &rom[widths] };
        const Bytes name{ 'L', 'u', 'i', 'g', 'i' };
        const auto inserts = [&](int) { return name; };
        const auto try_page = [&](Box box, const Bytes& one) {
            const Page page = read(game, box, one, inserts);
            const uint64_t key = hash(page.key);
            const auto found = pages.find(key);
            if (found == pages.end()) return;
            const Layout l = lay(game, box, page, found->second, inserts);
            const int how = l.overflows ? 8 : l.dense ? 7 : l.tightened;
            if (const auto was = worst.find(key); was != worst.end() && was->second.how >= how) return;
            worst[key] = { how, number, box.width, box.height };
        };
        for (const Bytes& text : texts) {
            // A box holds the largest of its message's pages.
            Box box{ 0, 0, 1000, 1000, 12, 2, 0, 12, 0, 0, false, 0, 0, false };
            std::vector<Bytes> parts;
            int right = 0, bottom = 0;
            for (size_t i = 0; i < text.size();) {
                size_t end = i;
                while (end < text.size() && text[end] != 0x0B && text[end] != 0xFF) end++;
                parts.push_back(text.substr(i, end - i));
                i = end + 1;
                for (const Cell& c : read(game, box, parts.back(), inserts).cells) {
                    right = std::max(right, c.x + c.width);
                    bottom = std::max(bottom, c.y);
                }
            }
            box.width = right + 2; // as MP3's func_80060394 has it
            box.picture_width = box.width + 8;
            box.height = bottom + box.line;
            for (const Bytes& one : parts) try_page(box, one);
        }
    }
    int tight[9] = {};
    for (const auto& [key, w] : worst) {
        tight[w.how]++;
        if (w.how >= 7 || (argc > 4 && w.how > 0)) {
            std::printf("0x%016llX MP%d %s %d %dx%d %s\n", (unsigned long long)key, w.number, w.how == 8 ? "over" : w.how == 7 ? "dense" : "tight", w.how, w.width, w.height, pages[key]);
        }
    }
    for (const auto& [key, text] : pages) if (!worst.contains(key)) std::printf("0x%016llX is no page of the games': %s\n", (unsigned long long)key, text);
    std::printf("%zu pages, %zu met, %d over, %d dense; tightened by 0 to 6: %d, %d, %d, %d, %d, %d, %d\n", pages.size(), worst.size(), tight[8], tight[7], tight[0], tight[1], tight[2], tight[3], tight[4], tight[5], tight[6]);
    return tight[8] != 0;
}
