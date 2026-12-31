// The launcher's background: the three games together (launcher_art.h).
//
// The pictures are the games', so no release has them: each is read from the player's own ROM as the launcher opens.
//   MP2: its title's park, file 0xE/0x12, over the whole window, softened, and darker in the middle, behind the menu.
//   MP1: file 0xA/0x182, its players and Toad on white, at the bottom left. The white is what is reached from its edges
//        through white alone; for two pixels past it a colour is part white, and is parted from it.
//   MP3: file 0x10/0, its title's players, at the bottom right, cut from the sky, which is one colour a row.
// All are 320x240 in RGBA5551, so they are made larger with a cubic filter and sharpened.
#include "launcher_art.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>

#define STB_IMAGE_RESIZE_STATIC
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb/stb_image_resize2.h"

namespace {
    constexpr int SW = 320, SH = 240, W = 1920, H = 1080;

    // Pixels of `n` floats each.
    struct Plane {
        int w = 0, h = 0, n = 0;
        std::vector<float> v;
        Plane(int w, int h, int n, float fill = 0) : w(w), h(h), n(n), v((size_t)w * h * n, fill) {}
        float* at(int x, int y) { return &v[((size_t)y * w + x) * n]; }
        const float* at(int x, int y) const { return &v[((size_t)y * w + x) * n]; }
    };
    using Mask = std::vector<uint8_t>; // SW x SH

    // A sprite file's 320x240 RGBA5551 image, 0 to 255.
    bool picture(const mainfs::Reader& rom, uint32_t fs, uint32_t dir, uint32_t f, Plane& out) {
        const std::vector<uint8_t> file = mainfs::file(rom, fs, dir, f);
        const size_t at = mainfs::be32(file, 0x20);
        if (file.size() < 0x24 || mainfs::be32(file, 0x14) != (SW << 16 | SH) || (mainfs::be32(file, 0x18) >> 16) != 0x10 ||
            at + (size_t)SW * SH * 2 > file.size()) {
            return false;
        }
        for (size_t i = 0; i < (size_t)SW * SH; i++) {
            const int v = file[at + i * 2] << 8 | file[at + i * 2 + 1];
            for (int c = 0; c < 3; c++) {
                const int five = (v >> (11 - c * 5)) & 0x1F;
                out.v[i * 3 + c] = float(five << 3 | five >> 2);
            }
        }
        return true;
    }

    // `mask` with every pixel within `n` steps of it.
    Mask grown(Mask mask, int n) {
        for (; n > 0; n--) {
            Mask out = mask;
            for (int y = 0; y < SH; y++) {
                for (int x = 0; x < SW; x++) {
                    const size_t i = (size_t)y * SW + x;
                    out[i] |= (x > 0 && mask[i - 1]) || (x < SW - 1 && mask[i + 1]) || (y > 0 && mask[i - SW]) ||
                        (y < SH - 1 && mask[i + SW]);
                }
            }
            mask = std::move(out);
        }
        return mask;
    }
    Mask inverse(Mask mask) {
        for (uint8_t& m : mask) {
            m = !m;
        }
        return mask;
    }

    // What is reached from `seeds` through `free`.
    Mask reached(const Mask& free, std::vector<int> seeds) {
        Mask out((size_t)SW * SH);
        while (!seeds.empty()) {
            const int i = seeds.back(), x = i % SW, y = i / SW;
            seeds.pop_back();
            if (out[i] || !free[i]) {
                continue;
            }
            out[i] = 1;
            if (x > 0) seeds.push_back(i - 1);
            if (x < SW - 1) seeds.push_back(i + 1);
            if (y > 0) seeds.push_back(i - SW);
            if (y < SH - 1) seeds.push_back(i + SW);
        }
        return out;
    }
    std::vector<int> edges(bool bottom) {
        std::vector<int> out;
        for (int x = 0; x < SW; x++) {
            out.push_back(x);
            if (bottom) out.push_back((SH - 1) * SW + x);
        }
        for (int y = 0; y < SH; y++) {
            out.push_back(y * SW);
            out.push_back(y * SW + SW - 1);
        }
        return out;
    }

    // Specks of fewer than 60 pixels off.
    void without_specks(Mask& mask) {
        Mask seen((size_t)SW * SH);
        for (int i = 0; i < SW * SH; i++) {
            if (!mask[i] || seen[i]) {
                continue;
            }
            const Mask piece = reached(mask, { i });
            const bool speck = std::count(piece.begin(), piece.end(), 1) < 60;
            for (size_t k = 0; k < piece.size(); k++) {
                if (piece[k]) {
                    seen[k] = 1;
                    mask[k] = !speck;
                }
            }
        }
    }

    // The colours inside `solid` taken outwards over what isn't, so that a scaled edge has none of the old background.
    void bleed(Plane& rgb, Mask solid) {
        for (int pass = 0; pass < 8; pass++) {
            const Mask was = solid;
            const Plane from = rgb;
            for (int y = 0; y < SH; y++) {
                for (int x = 0; x < SW; x++) {
                    if (was[(size_t)y * SW + x]) {
                        continue;
                    }
                    float sum[3]{}, count = 0;
                    for (int dy = -1; dy <= 1; dy++) {
                        for (int dx = -1; dx <= 1; dx++) {
                            const int nx = x + dx, ny = y + dy;
                            if (nx >= 0 && nx < SW && ny >= 0 && ny < SH && was[(size_t)ny * SW + nx]) {
                                for (int c = 0; c < 3; c++) sum[c] += from.at(nx, ny)[c];
                                count++;
                            }
                        }
                    }
                    if (count > 0) {
                        for (int c = 0; c < 3; c++) rgb.at(x, y)[c] = sum[c] / count;
                        solid[(size_t)y * SW + x] = 1;
                    }
                }
            }
        }
    }

    // MP1's players: how much of each pixel is theirs, and their colours without the white.
    Plane cut_from_white(Plane& rgb) {
        Mask white((size_t)SW * SH);
        for (size_t i = 0; i < white.size(); i++) {
            white[i] = std::min({ rgb.v[i * 3], rgb.v[i * 3 + 1], rgb.v[i * 3 + 2] }) >= 247;
        }
        // Two gloves' outlines have holes, which the white would come in by: Luigi's thumb's and Wario's fingers'.
        constexpr int CLOSED[][4] = { { 280, 123, 284, 125 }, { 284, 125, 283, 135 }, { 122, 82, 125, 79 },
            { 125, 79, 131, 79 }, { 131, 79, 134, 83 }, { 134, 83, 133, 93 } };
        Mask open = white;
        for (const auto& [x0, y0, x1, y1] : CLOSED) {
            const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
            for (int i = 0; i <= steps; i++) {
                open[(size_t)(y0 + (y1 - y0) * i / steps) * SW + x0 + (x1 - x0) * i / steps] = 0;
            }
        }
        // And some of the white is shut in among them: between legs, and by Yoshi's head and Luigi's neck.
        std::vector<int> from_here = edges(true);
        constexpr int SHUT[][2] = { { 49, 132 }, { 243, 133 }, { 85, 177 }, { 72, 212 }, { 116, 207 }, { 140, 207 } };
        for (const auto& [x, y] : SHUT) {
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) from_here.push_back((y + dy) * SW + x + dx);
            }
        }
        const Mask out = reached(open, from_here);
        Mask players = inverse(out);
        without_specks(players);
        const Mask inside = inverse(grown(inverse(players), 2));
        Plane alpha(SW, SH, 1);
        const Plane from = rgb;
        Mask solid = players;
        for (int y = 0; y < SH; y++) {
            for (int x = 0; x < SW; x++) {
                const size_t i = (size_t)y * SW + x;
                if (!players[i]) {
                    continue;
                }
                alpha.v[i] = 1;
                if (inside[i]) {
                    continue;
                }
                // The nearest colours further in: this pixel is one of them with some white.
                float sum[3]{}, weight = 0;
                for (int dy = -4; dy <= 4; dy++) {
                    for (int dx = -4; dx <= 4; dx++) {
                        const int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && nx < SW && ny >= 0 && ny < SH && inside[(size_t)ny * SW + nx]) {
                            const float w = 1.0f / std::pow(float(dx * dx + dy * dy), 2.0f);
                            for (int c = 0; c < 3; c++) sum[c] += w * from.at(nx, ny)[c];
                            weight += w;
                        }
                    }
                }
                if (weight <= 0) {
                    continue;
                }
                float dot = 0, far = 0;
                for (int c = 0; c < 3; c++) {
                    const float ref = 255 - sum[c] / weight;
                    dot += (255 - from.at(x, y)[c]) * ref;
                    far += ref * ref;
                }
                if (far < 90 * 90) { // white clothes: nothing to tell the two apart by
                    continue;
                }
                const float share = std::clamp(dot / far, 0.0f, 1.0f);
                if (share < 0.85f) {
                    alpha.v[i] = share;
                    solid[i] = 0;
                }
            }
        }
        bleed(rgb, solid);
        return alpha;
    }

    // MP3's players.
    Plane cut_from_sky(Plane& rgb) {
        Mask sky((size_t)SW * SH);
        for (int y = 0; y < SH; y++) {
            float row[3]{};
            for (int c = 0; c < 3; c++) {
                for (int x = 0; x < 4; x++) row[c] += (rgb.at(x, y)[c] + rgb.at(SW - 1 - x, y)[c]) / 8;
            }
            for (int x = 0; x < SW; x++) {
                float off = 0;
                for (int c = 0; c < 3; c++) off = std::max(off, std::abs(rgb.at(x, y)[c] - row[c]));
                sky[(size_t)y * SW + x] = off < 26;
            }
        }
        Mask players = inverse(reached(sky, edges(false)));
        for (int y = 0; y < SH; y++) {
            for (int x = 0; x < SW; x++) {
                const float* p = rgb.at(x, y);
                // Not the line with the names of the makers, nor the board's green edge by Daisy.
                if (y >= 204 || (x > 242 && y > 55 && y < 118 && p[1] > p[0] + 12 && p[2] < p[1] + 40 &&
                                    std::max({ p[0], p[1], p[2] }) < 130)) {
                    players[(size_t)y * SW + x] = 0;
                }
            }
        }
        without_specks(players);
        Plane alpha(SW, SH, 1);
        for (size_t i = 0; i < players.size(); i++) alpha.v[i] = players[i];
        bleed(rgb, players);
        return alpha;
    }

    Plane blurred(const Plane& from, float sigma) {
        const int r = std::max(1, (int)std::ceil(sigma * 2.5f));
        std::vector<float> k(r + 1);
        float all = 0;
        for (int i = 0; i <= r; i++) {
            k[i] = std::exp(-0.5f * i * i / (sigma * sigma));
            all += i ? 2 * k[i] : k[i];
        }
        for (float& f : k) f /= all;
        const int n = from.n;
        Plane across(from.w, from.h, n), out(from.w, from.h, n);
        for (int y = 0; y < from.h; y++) {
            for (int i = -r; i <= r; i++) {
                const float f = k[std::abs(i)];
                for (int x = 0; x < from.w; x++) {
                    const float* p = from.at(std::clamp(x + i, 0, from.w - 1), y);
                    float* q = across.at(x, y);
                    for (int c = 0; c < n; c++) q[c] += f * p[c];
                }
            }
        }
        for (int y = 0; y < from.h; y++) {
            float* q = out.at(0, y);
            for (int i = -r; i <= r; i++) {
                const float f = k[std::abs(i)];
                const float* p = across.at(0, std::clamp(y + i, 0, from.h - 1));
                for (int x = 0; x < from.w * n; x++) q[x] += f * p[x];
            }
        }
        return out;
    }

    // `h` rows of `from` from `y` on, `w` pixels of each from `x` on, scaled.
    Plane scaled(const Plane& from, int x, int y, int w, int h, int to_w, int to_h) {
        Plane out(to_w, to_h, from.n);
        stbir_resize(from.at(x, y), w, h, from.w * from.n * (int)sizeof(float), out.v.data(), to_w, to_h, 0,
            from.n == 1 ? STBIR_1CHANNEL : STBIR_RGB, STBIR_TYPE_FLOAT, STBIR_EDGE_CLAMP, STBIR_FILTER_CATMULLROM);
        return out;
    }

    // The players on `out`, `scale` times as large, their shadow under them; at the window's bottom, by its left edge or
    // its right one, `past` pixels over it and `below` over the bottom.
    void put(Plane& out, const Plane& rgb, const Plane& alpha, float scale, bool left, int past, int below, int fade) {
        int x0 = SW, y0 = SH, x1 = -1, y1 = -1;
        for (int y = 0; y < SH; y++) {
            for (int x = 0; x < SW; x++) {
                if (*alpha.at(x, y) > 0) {
                    x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
                }
            }
        }
        if (x1 < 0) {
            return;
        }
        x0 = std::max(x0 - 3, 0), y0 = std::max(y0 - 3, 0), x1 = std::min(x1 + 3, SW - 1);
        const int w = x1 - x0 + 1, h = y1 - y0 + 1, tw = int(w * scale), th = int(h * scale);
        Plane big = blurred(scaled(rgb, x0, y0, w, h, tw, th), 1.0f);
        const Plane soft = blurred(big, 2.2f);
        const Plane cover = blurred(scaled(alpha, x0, y0, w, h, tw, th), 1.3f);
        const int px = left ? -past : W - tw + past, py = H - th + below;
        // The shadow, at a quarter of the size.
        constexpr int Q = 4;
        Plane small(W / Q, H / Q, 1);
        for (int y = 0; y < small.h; y++) {
            for (int x = 0; x < small.w; x++) {
                const int fx = x * Q + 2 - px - (left ? 8 : -8), fy = y * Q + 2 - py - 6;
                if (fx >= 0 && fx < tw && fy >= 0 && fy < th) *small.at(x, y) = *cover.at(fx, fy);
            }
        }
        const Plane shadow = scaled(blurred(small, 14.0f / Q), 0, 0, small.w, small.h, W, H);
        for (size_t i = 0; i < shadow.v.size(); i++) {
            const float s = 1 - 0.55f * std::clamp(shadow.v[i], 0.0f, 1.0f);
            for (int c = 0; c < 3; c++) out.v[i * 3 + c] *= s;
        }
        for (int y = std::max(0, -py); y < th && py + y < H; y++) {
            for (int x = std::max(0, -px); x < tw && px + x < W; x++) {
                float a = std::clamp((*cover.at(x, y) - 0.5f) * 2.6f + 0.5f, 0.0f, 1.0f);
                if (fade > 0) { // its picture ends there, and Bowser's horns with it
                    a *= std::clamp((y - 8) / float(fade), 0.0f, 1.0f);
                }
                const float *p = big.at(x, y), *q = soft.at(x, y);
                float* o = out.at(px + x, py + y);
                for (int c = 0; c < 3; c++) o[c] += (std::clamp(p[c] + 0.9f * (p[c] - q[c]), 0.0f, 255.0f) - o[c]) * a;
            }
        }
    }
}

launcher_art::Picture launcher_art::title(const std::vector<uint8_t>& logo, int w, int h, int scale) {
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (logo[((size_t)y * w + x) * 4 + 3] >= 16) {
                x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
            }
        }
    }
    if (x1 < 0) {
        return {};
    }
    const int cw = x1 - x0 + 1, ch = y1 - y0 + 1;
    Picture out{ cw * scale, ch * scale, std::vector<uint8_t>((size_t)cw * ch * scale * scale * 4) };
    stbir_resize_uint8_linear(&logo[((size_t)y0 * w + x0) * 4], cw, ch, w * 4, out.rgba.data(), out.w, out.h, 0, STBIR_RGBA);
    return out;
}

launcher_art::Picture launcher_art::background(const mainfs::Reader& mp1, const mainfs::Reader& mp2, const mainfs::Reader& mp3) {
    Plane left(SW, SH, 3), park(SW, SH, 3), right(SW, SH, 3);
    if (!picture(mp1, 0x31C7E0, 0xA, 0x182, left) || !picture(mp2, 0x41DD30, 0xE, 0x12, park) ||
        !picture(mp3, 0x557E20, 0x10, 0, right)) {
        return {};
    }
    // The park, 16:9 of it, softened before it is made larger, which is the same for less work.
    Plane out = scaled(blurred(park, 0.75f), 0, 14, SW, 180, W, H);
    const float night[3] = { 10, 22, 70 };
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float dark = 0.74f * std::clamp(1.4f - std::hypot((x - W / 2) / 560.0f, (y - 590) / 520.0f), 0.0f, 1.0f);
            float* p = out.at(x, y);
            for (int c = 0; c < 3; c++) p[c] += (night[c] - p[c]) * dark;
        }
    }
    const Plane left_alpha = cut_from_white(left), right_alpha = cut_from_sky(right);
    put(out, left, left_alpha, 3.0f, true, 6, 10, 0);
    put(out, right, right_alpha, 2.95f, false, 34, 4, 26);
    Picture made{ W, H, std::vector<uint8_t>((size_t)W * H * 4, 0xFF) };
    for (size_t i = 0; i < (size_t)W * H; i++) {
        for (int c = 0; c < 3; c++) made.rgba[i * 4 + c] = (uint8_t)std::clamp(out.v[i * 3 + c] + 0.5f, 0.0f, 255.0f);
    }
    return made;
}
