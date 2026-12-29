// Yoshi in another colour, bought at the coin bank (docs/decisions.md, 89). Every file the three games read from their
// ROMs is unpacked by one function of theirs, and their patches (mp1-patches/yoshi.c and its fellows) hand each to
// combined_yoshi_file once it is: what is Yoshi's in it is recoloured where it lies, before the game has seen it. So a
// colour is on his models, his icons and portraits, in every scene and with any costume of MP2's, and no scene has to
// know. A board outfit (src/costumes.cpp's combined_outfit) has a colour of its own for him and is left as it is.
//
// Only colours change, in palettes, in a model's own colours and in pixels, never a size, a name or an attribute (MP3
// looks up every texture a model's attributes name, and hangs on one that isn't there). His models are known by their
// textures' names; pictures, and the models without his name, by their contents (yoshi_files.h).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

#include "recomp.h"

#include "bank.h"
#include "same_math.h"
#include "yoshi.h"
#include "yoshi_files.h"

namespace {
    struct Colour { uint8_t skin[3], shoes[3]; float lift; };
    // The skin, the shoes (with the saddle and the spines, which share their red in his textures), and how much a light
    // skin's shades are lifted: a white one's as dark as the green's would be dirt.
    constexpr Colour COLOURS[COMBINED_YOSHIS] = {
        { { 225, 30, 30 }, { 40, 80, 230 }, 1.0f },     // Red, blue
        { { 90, 200, 250 }, { 140, 60, 200 }, 0.8f },   // Light Blue, purple
        { { 255, 130, 185 }, { 255, 210, 30 }, 0.8f },  // Pink, yellow
        { { 35, 75, 220 }, { 255, 120, 180 }, 1.0f },   // Blue, pink
        { { 250, 210, 30 }, { 30, 165, 50 }, 0.8f },    // Yellow, green
        { { 140, 85, 40 }, { 245, 225, 185 }, 1.0f },   // Brown, creamy beige
        { { 250, 130, 25 }, { 30, 45, 140 }, 0.9f },    // Orange, dark blue
        { { 130, 60, 190 }, { 230, 40, 160 }, 1.0f },   // Purple, magenta
        { { 50, 50, 58 }, { 235, 235, 235 }, 1.0f },    // Black, white
        { { 226, 228, 236 }, { 110, 200, 250 }, 0.6f }, // White, light blue
    };

    struct Rgb {
        float c[3];
        bool operator==(const Rgb&) const = default;
    };

    // 0 at `from`, 1 at `to` and past it.
    float ramp(float v, float from, float to) { return std::clamp((v - from) / (to - from), 0.0f, 1.0f); }

    // What is taken for his: the skin's greens, or all of the greens of a thing that is his (a car, a shell); the reds.
    enum Greens { SKIN, THING };

    // A colour of his in `to`. Each is taken as a grey with a colour over it: the grey stays and the colour becomes the
    // new one, as strong as it was, so a shade stays a shade, a shine a shine, and an edge that fades into white fades.
    Rgb turned(const Rgb& was, const Colour& to, Greens greens, bool reds) {
        const auto [r, g, b] = was.c;
        const float hi = std::max({ r, g, b }), lo = std::min({ r, g, b }), chroma = hi - lo;
        if (chroma < 8) {
            return was;
        }
        const float hue = hi == g ? 120 + 60 * (b - r) / chroma : hi == r ? 60 * (g - b) / chroma : 240 + 60 * (r - g) / chroma;
        const float solid = ramp(chroma / hi, 0.12f, 0.3f);
        const float skin = solid * (greens == SKIN ? ramp(hue, 62, 76) * ramp(hue, 160, 148) : ramp(hue, 62, 76) * ramp(hue, 178, 168));
        const float shoe = reds ? solid * ramp(hue, -30, -20) * ramp(hue, 17, 13) : 0;
        const float part = std::max(skin, shoe);
        if (part <= 0) {
            return was;
        }
        const uint8_t* new_colour = shoe > skin ? to.shoes : to.skin;
        // His flat skin is (0, 155, 0), in some models (0, 180, 0), his shoes (251, 0, 0).
        const float strength = shoe > skin ? chroma / 251 : same_math::pow(chroma / 160, to.lift);
        Rgb out;
        for (int i = 0; i < 3; i++) {
            const float c = std::min(255.0f, lo + new_colour[i] * strength);
            out.c[i] = was.c[i] + (c - was.c[i]) * part;
        }
        return out;
    }

    uint16_t u16(std::span<const uint8_t> d, size_t at) { return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]); }
    uint32_t u32(std::span<const uint8_t> d, size_t at) { return (uint32_t)u16(d, at) << 16 | u16(d, at + 2); }

    // Colours as the files have them: RGBA5551 in pictures, RGBA8888 in models.
    struct Rgba16 {
        static constexpr size_t SIZE = 2;
        static Rgb read(const uint8_t* p) {
            const int v = p[0] << 8 | p[1];
            return { { (v >> 11) * 255 / 31.0f, (v >> 6 & 31) * 255 / 31.0f, (v >> 1 & 31) * 255 / 31.0f } };
        }
        static void write(uint8_t* p, const Rgb& c) {
            auto five = [&](int i) { return (int)std::lround(std::clamp(c.c[i], 0.0f, 255.0f) * 31 / 255); };
            const int v = five(0) << 11 | five(1) << 6 | five(2) << 1 | (p[1] & 1);
            p[0] = (uint8_t)(v >> 8);
            p[1] = (uint8_t)v;
        }
    };
    struct Rgba32 {
        static constexpr size_t SIZE = 4;
        static Rgb read(const uint8_t* p) { return { { (float)p[0], (float)p[1], (float)p[2] } }; }
        static void write(uint8_t* p, const Rgb& c) {
            for (int i = 0; i < 3; i++) {
                p[i] = (uint8_t)std::lround(std::clamp(c.c[i], 0.0f, 255.0f));
            }
        }
    };

    // Pixels of 4 or 8 bits, each an entry of a palette.
    struct Pixels {
        std::span<uint8_t> data;
        int bits;
        size_t count() const { return data.size() * 8 / bits; }
        int get(size_t i) const { return bits == 8 ? data[i] : data[i / 2] >> (i % 2 ? 0 : 4) & 15; }
        void set(size_t i, int v) {
            uint8_t& at = data[bits == 8 ? i : i / 2];
            at = bits == 8 ? (uint8_t)v : i % 2 ? (uint8_t)((at & 0xF0) | v) : (uint8_t)((at & 0x0F) | v << 4);
        }
    };

    // The pixels of `parts`, all in one palette, in the colour `turn` (of a pixel's colour, part and number) gives each,
    // in the `colours` entries `palette` has. An entry whose pixels all turn alike turns itself; where some do and
    // others don't (a mouth's red and a shoe's, another character's green) both need one, and if there are too few, the
    // two colours it shows least on become one.
    template <typename Format, typename Turn>
    bool recolour_pixels(std::span<Pixels> parts, std::span<uint8_t> palette, int colours, Turn&& turn) {
        struct Ink { Rgb colour; int from; size_t count; int into; };
        colours = std::min({ colours, (int)(palette.size() / Format::SIZE), 256 });
        for (const Pixels& p : parts) {
            colours = std::min(colours, 1 << p.bits);
        }
        std::vector<Ink> inks;
        std::vector<std::vector<int>> of(colours); // the inks each entry's pixels have become
        std::vector<std::vector<int>> ink(parts.size()); // each part's pixels'
        bool changed = false;
        for (size_t part = 0; part < parts.size(); part++) {
            ink[part].assign(parts[part].count(), -1);
            for (size_t i = 0; i < ink[part].size(); i++) {
                const int entry = parts[part].get(i);
                if (entry >= colours) {
                    continue;
                }
                const Rgb was = Format::read(&palette[entry * Format::SIZE]), now = turn(was, part, i);
                changed = changed || !(now == was);
                int& mine = ink[part][i];
                for (int k : of[entry]) {
                    if (inks[k].colour == now) {
                        mine = k;
                    }
                }
                if (mine < 0) {
                    mine = (int)inks.size();
                    of[entry].push_back(mine);
                    inks.push_back({ now, entry, 0, -1 });
                }
                inks[mine].count++;
            }
        }
        if (!changed) {
            return false;
        }
        const auto seen = [&](int entry) { return (palette[entry * Format::SIZE + Format::SIZE - 1] & (Format::SIZE == 2 ? 1 : 255)) != 0; };
        for (size_t left = inks.size(); left > (size_t)colours; left--) {
            float least = 1e30f;
            size_t a = 0, b = 0;
            for (size_t i = 0; i < inks.size(); i++) {
                for (size_t j = i + 1; j < inks.size() && inks[i].into < 0; j++) {
                    if (inks[j].into >= 0 || seen(inks[i].from) != seen(inks[j].from)) {
                        continue;
                    }
                    float d = 0;
                    for (int c = 0; c < 3; c++) {
                        d += (inks[i].colour.c[c] - inks[j].colour.c[c]) * (inks[i].colour.c[c] - inks[j].colour.c[c]);
                    }
                    d *= (float)std::min(inks[i].count, inks[j].count);
                    if (d < least) {
                        least = d, a = i, b = j;
                    }
                }
            }
            if (b == 0) {
                return false; // no two alike in what is seen of them: as it was
            }
            if (inks[a].count < inks[b].count) {
                std::swap(a, b);
            }
            inks[a].count += inks[b].count;
            inks[b].into = (int)a;
        }
        // Each ink's entry: its own where it is free, else one no ink has.
        std::vector<int> entry(inks.size(), -1);
        std::vector<bool> taken(colours);
        for (size_t i = 0; i < inks.size(); i++) {
            if (inks[i].into < 0 && !taken[inks[i].from]) {
                entry[i] = inks[i].from;
                taken[inks[i].from] = true;
            }
        }
        const std::vector<uint8_t> was(palette.begin(), palette.end());
        for (size_t i = 0; i < inks.size(); i++) {
            if (inks[i].into >= 0) {
                continue;
            }
            if (entry[i] < 0) {
                entry[i] = (int)(std::find(taken.begin(), taken.end(), false) - taken.begin());
                taken[entry[i]] = true;
            }
            uint8_t* to = &palette[entry[i] * Format::SIZE];
            std::copy_n(&was[inks[i].from * Format::SIZE], Format::SIZE, to); // its alpha
            Format::write(to, inks[i].colour);
        }
        for (size_t part = 0; part < parts.size(); part++) {
            for (size_t i = 0; i < ink[part].size(); i++) {
                int k = ink[part][i];
                while (k >= 0 && inks[k].into >= 0) {
                    k = inks[k].into;
                }
                if (k >= 0) {
                    parts[part].set(i, entry[k]);
                }
            }
        }
        return true;
    }

    // Whether a texture is his, by its name.
    bool his_texture(std::string_view name) {
        if (name.starts_with("c003t004") || name.starts_with("c003t005") || name.starts_with("c003t006")
            || name.starts_with("c003t007") || name.starts_with("c003_sita") || name.starts_with("kao_")) {
            return false; // MP1's blue and pink Yoshis and the one of its tongue minigame, who are others, a face of stone
        }
        for (std::string_view his : { "c003", "yo05", "yo_pin", "yosi_", "Y_me", "143y2_shell", "c321n_0", "m235_boat004" }) {
            if (name.starts_with(his)) {
                return true;
            }
        }
        return name.find("yoshi") != name.npos;
    }
    // Whether one of those is a car's or a boat's, whose green goes further than his skin's.
    bool vehicle_texture(std::string_view name) { return name.find("car_") != name.npos || name.find("boat") != name.npos; }
    // Whether a texture is another character's face, in a model with all of theirs.
    bool others_texture(std::string_view name) { return name.starts_with("mario") || name.starts_with("wario"); }

    // Which reds of a texture of his are shoes, saddle and spines: those from this row on and left of this column, as parts
    // of its size, the others being his mouth and what a costume has red.
    struct Reds { float top, right; };
    constexpr Reds ALL = { 0, 1 }, NONE = { 1, 0 };
    Reds reds_of(std::string_view name) {
        if (name.starts_with("c003n41") || name.starts_with("yosi_")) {
            return NONE;
        }
        for (std::string_view all : { "c003_400", "c003l_", "c003m_" }) {
            if (name.starts_with(all)) {
                return ALL;
            }
        }
        // The cowboy's, whose neckerchief is beside his shoes.
        return { 0.58f, name.starts_with("c003n11") ? 0.125f : 1 };
    }

    bool model(std::span<uint8_t> form, const Colour& to, const yoshi_files::Model* known) {
        struct Chunk { uint32_t tag; std::span<uint8_t> data; };
        std::vector<Chunk> chunks;
        for (size_t at = 12; at + 8 <= form.size();) {
            const size_t size = u32(form, at + 4), data = at + 8;
            if (size > form.size() - data) {
                break;
            }
            chunks.push_back({ u32(form, at), form.subspan(data, size) });
            at = data + size + (size & 1);
        }
        constexpr uint32_t STRG = 0x53545247, BMP1 = 0x424D5031, PAL1 = 0x50414C31, COL1 = 0x434F4C31;
        std::vector<std::string_view> names;
        for (const Chunk& c : chunks) {
            const size_t count = c.tag == STRG ? u16(c.data, 0) : 0;
            for (size_t i = 0, p = 2 + count; i < count && 2 + i < c.data.size() && p + c.data[2 + i] <= c.data.size(); i++) {
                names.emplace_back((const char*)c.data.data() + p, c.data[2 + i]);
                p += c.data[2 + i];
            }
        }
        // One in a board outfit, whose textures combined_outfit names "o" and its number.
        if (std::any_of(names.begin(), names.end(), [](std::string_view n) {
                return n.size() > 3 && n[0] == 'o' && n[1] >= '0' && n[1] <= '9' && n.substr(3).find("c003") != n.npos; })) {
            return false;
        }
        // MP2's stand-ins (src/combined.cpp's slot_dirs) have their face named as his in his slot: not green, not his.
        for (const Chunk& t : chunks) {
            const uint16_t id = u16(t.data, 0);
            if (t.tag != BMP1 || id >= names.size() || (names[id] != "c003l_0_DEF" && names[id] != "c003n_0_DEF")) {
                continue;
            }
            for (const Chunk& c : chunks) {
                if (c.tag != PAL1 || u16(c.data, 0) != u16(t.data, 9)) {
                    continue;
                }
                bool green = false;
                for (size_t at = 4; at + 4 <= c.data.size() && !green; at += 4) {
                    const Rgb was = Rgba32::read(&c.data[at]);
                    green = was.c[1] - std::max(was.c[0], was.c[2]) > 60;
                }
                if (!green) {
                    return false;
                }
            }
        }
        const Greens greens = known || std::any_of(names.begin(), names.end(), [](std::string_view n) {
            return his_texture(n) && vehicle_texture(n);
        }) ? THING : SKIN;
        bool changed = false, his = known != nullptr, others = false;
        // His textures by their palettes, as two can share one.
        struct Texture { size_t w, h; Reds reds; };
        struct Palette { std::span<uint8_t> data; std::vector<Pixels> pixels; std::vector<Texture> textures; };
        std::vector<Palette> palettes;
        for (const Chunk& t : chunks) {
            const uint16_t id = u16(t.data, 0);
            if (t.tag != BMP1 || t.data.size() <= 17 || id >= names.size()) {
                continue;
            }
            others = others || others_texture(names[id]);
            if (!known && !his_texture(names[id])) {
                continue;
            }
            his = true;
            const size_t w = u16(t.data, 5), h = u16(t.data, 7), bytes = std::min<size_t>(u32(t.data, 13), t.data.size() - 17);
            const auto colours = std::find_if(chunks.begin(), chunks.end(), [&](const Chunk& c) {
                return c.tag == PAL1 && c.data.size() > 4 && u16(c.data, 0) == u16(t.data, 9);
            });
            const int bits = w * h == 0 ? 0 : (int)(bytes * 8 / (w * h));
            if (t.data[3] != 0x28 || colours == chunks.end() || (bits != 4 && bits != 8)) {
                continue;
            }
            auto palette = std::find_if(palettes.begin(), palettes.end(), [&](const Palette& p) {
                return p.data.data() == colours->data.data();
            });
            if (palette == palettes.end()) {
                palette = palettes.insert(palettes.end(), { colours->data, {}, {} });
            }
            palette->pixels.push_back({ t.data.subspan(17, bytes), bits });
            palette->textures.push_back({ w, h, !known ? reds_of(names[id]) : known->reds ? ALL : NONE });
        }
        for (Palette& p : palettes) {
            changed = recolour_pixels<Rgba32>(p.pixels, p.data.subspan(4), u16(p.data, 2),
                [&](const Rgb& c, size_t part, size_t i) {
                    const Texture& t = p.textures[part];
                    return turned(c, to, greens, i / t.w >= t.reds.top * t.h && i % t.w < t.reds.right * t.w);
                }) || changed;
        }
        // Its own colours, of a model in part or in whole without textures. Its reds are his only beside his green: else
        // they are something he holds.
        for (const Chunk& c : chunks) {
            const size_t count = c.tag == COL1 && his && !others ? std::min<size_t>(u16(c.data, 0), (c.data.size() - 2) / 4) : 0;
            bool green = false;
            for (int pass = 0; pass < 2; pass++) {
                for (size_t i = 0; i < count; i++) {
                    uint8_t* at = &c.data[2 + 4 * i];
                    const Rgb was = Rgba32::read(at), now = turned(was, to, greens, pass == 1 && green && !known);
                    if (pass == 0) {
                        green = green || !(now == was);
                    } else if (!(now == was)) {
                        Rgba32::write(at, now);
                        changed = true;
                    }
                }
            }
        }
        return changed;
    }

    uint32_t hash(std::span<const uint8_t> d) { // FNV-1a
        uint32_t h = 0x811C9DC5;
        for (uint8_t b : d) {
            h = (h ^ b) * 0x01000193;
        }
        return h;
    }

    // Pictures: 0x20, then at 8 the pixels' place, 0xC the palette's, 0x10 the frames' count, 0x14 the size, 0x19 the bits
    // a pixel, 0x1A the palette's colours. One of several frames has a table of them at 0x20: a place and a size each.
    bool picture(std::span<uint8_t> f, const Colour& to) {
        const int frames = u16(f, 0x10), bits = f[0x19], colours = f[0x1A];
        const size_t palette = u32(f, 0xC);
        const auto known = std::find_if(std::begin(yoshi_files::PICTURES), std::end(yoshi_files::PICTURES),
            [&, h = uint32_t(0), done = false](const yoshi_files::Picture& p) mutable {
                if (p.size != f.size()) {
                    return false;
                }
                h = done ? h : hash(f);
                done = true;
                return p.hash == h;
            });
        if (known != std::end(yoshi_files::PICTURES)) {
            const size_t at = u32(f, 8), w = u16(f, 0x14), h = u16(f, 0x16);
            const auto his = [&](size_t i) {
                const size_t x = i % w, y = i / w;
                return known->right == 0 || (x >= known->left && x < known->right && y >= known->top && y < known->bottom);
            };
            const auto turn = [&](const Rgb& c, size_t i) {
                return his(i) ? turned(c, to, known->thing ? THING : SKIN, i / w >= known->reds_from) : c;
            };
            if (w * h == 0 || at + w * h * bits / 8 > f.size()) {
                return false;
            }
            if (bits == 16) {
                for (size_t i = 0; i < w * h; i++) {
                    uint8_t* p = &f[at + 2 * i];
                    Rgba16::write(p, turn(Rgba16::read(p), i));
                }
                return true;
            }
            Pixels pixels[] = { { f.subspan(at, w * h * bits / 8), bits } };
            return palette < f.size() && (bits == 4 || bits == 8) && recolour_pixels<Rgba16>(pixels, f.subspan(palette),
                colours, [&](const Rgb& c, size_t, size_t i) { return turn(c, i); });
        }
        // A picture with a frame of each character, known by his alone: the program makes some of these again, with
        // Waluigi's and Daisy's in others' places, or in his.
        for (const yoshi_files::Strip& s : yoshi_files::STRIPS) {
            const size_t entry = 0x20 + 12 * (size_t)s.first, size = (size_t)s.width * s.height * bits / 8;
            if (frames != s.frames || f.size() < 0x20 + 12 * (size_t)frames || u16(f, entry + 4) != s.width
                || u16(f, entry + 6) != s.height || (bits != 4 && bits != 8) || palette >= f.size()) {
                continue;
            }
            const size_t at = u32(f, entry);
            if (at + size > palette || hash(f.subspan(at, size)) != s.hash) {
                continue;
            }
            // All the frames' pixels, from the first's to the palette.
            size_t start = palette;
            for (int i = 0; i < frames; i++) {
                start = std::min<size_t>(start, u32(f, 0x20 + 12 * i));
            }
            std::vector<bool> his((palette - start) * 8 / bits);
            for (int i = s.first; i < s.first + s.count; i++) {
                const size_t from = (u32(f, 0x20 + 12 * i) - start) * 8 / bits;
                for (size_t p = from; p < from + (size_t)s.width * s.height && p < his.size(); p++) {
                    his[p] = true;
                }
            }
            Pixels pixels[] = { { f.subspan(start, palette - start), bits } };
            return recolour_pixels<Rgba16>(pixels, f.subspan(palette), colours, [&](const Rgb& c, size_t, size_t i) {
                return his[i] ? turned(c, to, SKIN, s.reds) : c;
            });
        }
        return false;
    }
}

bool combined_yoshi_recolour(std::span<uint8_t> file, int colour) {
    if (colour < 0 || colour >= COMBINED_YOSHIS || file.size() < 0x20) {
        return false;
    }
    const Colour& to = COLOURS[colour];
    if (memcmp(file.data(), "FORM", 4) == 0) {
        const yoshi_files::Model* known = nullptr;
        for (const yoshi_files::Model& m : yoshi_files::MODELS) {
            if (m.size == file.size() && m.hash == hash(file)) {
                known = &m;
            }
        }
        return model(file, to, known);
    }
    return u32(file, 0) == 0x20 && picture(file, to);
}

// combined_yoshi_file(file, size): a file a game has just unpacked, in its RDRAM.
extern "C" void combined_yoshi_file(uint8_t* rdram, recomp_context* ctx) {
    const int colour = combined_bank::yoshi();
    const uint32_t at = (uint32_t)ctx->r4 & 0x1FFFFFFF, size = (uint32_t)ctx->r5;
    constexpr uint32_t RDRAM = 0x800000;
    if (colour < 0 || at >= RDRAM || size < 0x20 || size > RDRAM - at) {
        return;
    }
    const auto byte = [&](uint32_t i) -> uint8_t& { return rdram[(at + i) ^ 3]; };
    const uint32_t kind = (uint32_t)byte(0) << 24 | byte(1) << 16 | byte(2) << 8 | byte(3);
    if (kind != 0x464F524D && kind != 0x20) { // "FORM", a picture
        return;
    }
    std::vector<uint8_t> file(size);
    for (uint32_t i = 0; i < size; i++) {
        file[i] = byte(i);
    }
    const std::vector<uint8_t> was = file;
    if (!combined_yoshi_recolour(file, colour)) {
        return;
    }
    for (uint32_t i = 0; i < size; i++) {
        if (file[i] != was[i]) {
            byte(i) = file[i];
        }
    }
}
