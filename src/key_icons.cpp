// The keyboard's keys, or a PlayStation controller's buttons, in place of the games' button pictures. All three games
// draw a button in a text, a minigame's instructions or a few minigames as a small picture of its own ("press (A)!"),
// which tells someone at a keyboard nothing, and someone with a DualShock 4 to guess. While either is played with, the
// renderer draws a picture of the key or button bound to that one instead, made here from the bindings on the Controls
// tab, so one bound to something else shows as that. Any other controller has the games' own pictures.
//
// It is done in the renderer alone, as a texture pack is: a folder of pictures and an rt64.json that says which of the
// games' textures each replaces, by RT64's hash of it (recompui's set_button_pack, runtime-patches/renderer.patch).
// Nothing in the games' memory changes, so an online match's copies stay alike whatever each player plays with.
//
// Where several people play on one PC, each with their own keyboard or controller, the pictures are those of whoever's turn
// it is on a board, and everywhere else, where all of them play, each one's in turn. The pictures of each are loaded
// under hashes of their own (a pack's own number over the textures'), and the renderer asks here which to go by
// (rt64_set_picture_chooser), so that one's give way to another's with nothing loaded.
//
// Mario Party's own texts are one picture, letters and buttons together, so there the renderer hands each piece of such a
// picture over as it is drawn (rt64_set_picture_editor, runtime-patches/written-buttons.patch), and the buttons in it are
// found by the pixels of the game's own font and changed in the renderer's copy.
//
// Some minigames have a button painted on something: the wall over a door, a log, a drum, a speech balloon (`scenes`).
// Those pictures are read from the player's own ROM and drawn again with the key over the button, so all the rest of the
// thing stays as it was, and are replaced the same way.
//
// The hashes are of the pictures as the games draw them, taken with COMBINED_DUMP_TEXTURES=<folder>, which has the
// renderer write each texture it draws there. The pictures themselves are drawn here, from shapes and the program's own
// font: none is the games'.
#include "key_icons.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <set>
#include <cstring>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#include "SDL.h"

#include "recompinput/recompinput.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompui/renderer.h"
#include "util/file.h"
#define XXH_INLINE_ALL
#include "xxHash/xxhash.h"

#include "game_text.h"
#include "mainfs.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/netplay.h"
#include "roms.h"

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb/stb_truetype.h"

// runtime-patches/written-buttons.patch's
extern "C" void rt64_set_picture_editor(uint64_t (*editor)(const uint8_t* TMEM, const uint8_t* RDRAM, uint32_t address,
    uint32_t pitch, uint32_t tmem, uint32_t line, uint32_t width, uint32_t height, uint32_t size, uint8_t* edited));

extern "C" void rt64_set_picture_chooser(uint64_t (*chooser)(uint64_t hash));

namespace {
    using recompinput::GameInput;

    // What a picture shows besides its key.
    enum class On {
        Nothing, // the key alone
        Stick,   // the four keys of the stick
        Pill,    // the button of MP3's instructions that turns between its name and the button
        Practice, Quit, Next, // MP2's, with the name beside the key
        Press,   // MP2's big Start button, over its key's name
        Arrow,   // MP1's sign with the Start button
        Paper, Lit, // MP2's flags of paper, plain and lit up
    };

    struct Art {
        uint64_t hash;
        uint8_t w, h; // of the games' picture
        GameInput input;
        On on = On::Nothing;
    };

    constexpr GameInput A = GameInput::A, B = GameInput::B, Z = GameInput::Z, L = GameInput::L, R = GameInput::R, START = GameInput::START,
        UP = GameInput::C_UP, DOWN = GameInput::C_DOWN, LEFT = GameInput::C_LEFT, RIGHT = GameInput::C_RIGHT;

    const Art arts[] = {
        // The texts' buttons: Mario Party's, whose A and B the other two have too.
        { 0x25651685b10f27a0ULL, 10, 12, A },
        { 0xb27bc7aeb27cb4ccULL, 10, 12, B },
        { 0x722f198a68dedda7ULL, 10, 12, UP },
        { 0x2e78f0f707cd3cd9ULL, 10, 12, RIGHT },
        { 0x26fcc5c8132c09feULL, 10, 12, LEFT },
        { 0xca63591a6626f4e3ULL, 10, 12, DOWN },
        { 0x4fb4022eff61695eULL, 10, 12, Z },
        { 0xe4b6b3b9b58c61bbULL, 10, 12, Z, On::Stick },
        { 0x1e4f9904e6603136ULL, 10, 12, START },
        { 0x4dcf1c31f4897c99ULL, 10, 12, R },
        // Mario Party's instructions.
        { 0x1f13f6c74894705fULL, 64, 32, START, On::Arrow },
        { 0x840631bef369e674ULL, 12, 12, LEFT },
        { 0xc71296551bb3bc4fULL, 12, 12, RIGHT },
        // Mario Party 2's and 3's.
        { 0x1576c6274b7d7965ULL, 10, 12, UP },
        { 0xaa82d0813721fb6bULL, 10, 12, RIGHT },
        { 0x3b532d37fb5ec739ULL, 10, 12, LEFT },
        { 0xa71b60a596c2f702ULL, 10, 12, DOWN },
        { 0x8121325bcf04302aULL, 10, 12, Z },
        { 0x9c46608aba211797ULL, 10, 12, Z, On::Stick },
        { 0x9e843d05cae0d5c7ULL, 10, 12, START },
        { 0x3ddc88248bb71959ULL, 10, 12, R },
        // Mario Party 2's instructions and minigames.
        { 0x2d655940ac5e75fbULL, 12, 14, A },
        { 0x2960bb125b9f1ba5ULL, 12, 14, B },
        { 0xd90e416c4c29a85aULL, 12, 14, Z },
        { 0xb627ff5dfa8836c9ULL, 20, 20, A },
        { 0x8ec11a70741f8fb0ULL, 20, 20, B },
        { 0x2d88f9b08f26a8d0ULL, 20, 20, Z },
        { 0xf15e6a5d7bb45c4eULL, 36, 32, START, On::Press },
        { 0x6258ff1854cee10dULL, 12, 12, RIGHT },
        { 0x0d9d03049725a647ULL, 12, 12, UP },
        { 0x287fa89088a051feULL, 12, 12, DOWN },
        { 0x5bd463928f3df2eaULL, 52, 20, RIGHT, On::Next },
        { 0xc4c91e92da5a687aULL, 64, 20, R, On::Practice },
        { 0x4c919dd17cdd2f79ULL, 64, 20, R, On::Quit },
        { 0xbe3fc78d781310ddULL, 32, 32, A, On::Paper },
        { 0x68baa0f5614a59e2ULL, 32, 32, A, On::Paper },
        { 0x29c77912c3d4bd57ULL, 32, 32, B, On::Paper },
        { 0x7445c119604ce6f3ULL, 32, 32, B, On::Paper },
        { 0x83f4f236008f4ec7ULL, 32, 32, A, On::Paper },
        { 0x06f8515b547d7c65ULL, 32, 32, A, On::Paper },
        { 0xb48bd367afdb4f10ULL, 32, 32, B, On::Paper },
        { 0x5e6b4950e15d0ef5ULL, 32, 32, B, On::Paper },
        { 0x6952a0580f6d9afdULL, 32, 32, A, On::Lit },
        { 0x4686eccef4403fa2ULL, 32, 32, A, On::Lit },
        { 0xd57dac8c50e69851ULL, 32, 32, B, On::Lit },
        { 0x970b27a72d54332eULL, 32, 32, B, On::Lit },
        { 0x5b9bdecb4bb497d6ULL, 32, 32, A, On::Lit },
        { 0x3a328b82a31fbd81ULL, 32, 32, A, On::Lit },
        { 0x0e4612159ee1f051ULL, 32, 32, B, On::Lit },
        { 0x5dd07f526a84bf5dULL, 32, 32, B, On::Lit },
        // Mario Party 3's.
        { 0xa8991b7088286070ULL, 50, 22, START, On::Pill },
        { 0x95bc8a6a84aec5deULL, 56, 18, R, On::Pill },
        { 0x83a3541d4c8def3fULL, 56, 18, R, On::Pill },
        { 0x71bd469a3cc22191ULL, 20, 22, A },
        { 0xc520cbc82467b2d5ULL, 18, 18, A },
        { 0x74587dab71a1ac98ULL, 18, 18, B },
        { 0x65f9c3424b00b649ULL, 18, 18, Z },
        { 0x8388152b5f471b41ULL, 36, 36, A },
        { 0xfdb877035c1026e5ULL, 36, 36, B },
        { 0x2034e1182284cb10ULL, 36, 36, Z },
        { 0x054bae91db9fcb1bULL, 18, 18, A },
        { 0xb140ee0616da5d5cULL, 18, 18, A },
        // The L and R at the ends of the pages' tabs, which are this program's own (src/logos.cpp, page_tab).
        { 0xe43edc4595ffb010ULL, 32, 30, L },
        { 0xe4e3bc70f089ebf6ULL, 32, 30, R },
    };

    // ---- buttons painted on things ----

    // What is done to the old button before the key is drawn, so that none of it shows past a round one.
    enum class Under {
        Across, // painted over with what is at its two sides, row by row
        Down,   // with what is above and below it (a log's grain)
        White,  // a white disc
        Plate,  // a dark plate
        Flat,   // the colour of the picture's corner
    };

    struct Spot { // in the picture's pixels
        GameInput input;
        int16_t x0, y0, x1, y1;     // the key's place
        int16_t ox0, oy0, ox1, oy1; // the old button's
        Under under = Under::Across;
        bool round = false; // the old button is a disc
    };

    struct Scene {
        combined_roms::Game game;
        uint16_t dir, file, image; // in the game's data files: a sprite file's picture, or a model's texture
        std::vector<Spot> spots;
        uint8_t step = 0;      // drawn by its minigame in strips this many rows apart, each a column wider
        bool mirrored = false; // drawn turned left to right
        uint8_t over = 1;      // the rows more of each of those strips
        bool narrow = false;   // drawn without its last column too, by some of its model's triangles
    };

    constexpr GameInput PUSH_UP = GameInput::Y_AXIS_POS, PUSH_DOWN = GameInput::Y_AXIS_NEG;

    const std::vector<Scene>& scenes() {
        using combined_roms::MP1, combined_roms::MP2, combined_roms::MP3;
        static const std::vector<Scene> all = [] {
            std::vector<Scene> out = {
                // Mario Party 1's and 2's flags of Shy Guy Says.
                { MP1, 0x3C, 6, 0, { { A, 3, 4, 29, 28, 0, 0, 32, 32, Under::Flat } }, 0, true, 1, true },
                { MP1, 0x3C, 6, 1, { { B, 3, 4, 29, 28, 0, 0, 32, 32, Under::Flat } }, 0, true },
                { MP2, 0x41, 26, 1, { { B, 3, 4, 29, 28, 0, 0, 32, 32, Under::Flat } } },
                // Mario Party 2's: "QUIT PRACTICE", the bursts with A and B, the panel of three and the three mushrooms.
                { MP2, 0x09, 251, 0, { { R, 143, 0, 164, 16, 142, 0, 164, 16 } } },
                { MP2, 0x0A, 504, 0, { { A, 12, 18, 52, 47, 15, 15, 48, 49, Under::Across, true } } },
                { MP2, 0x0A, 505, 0, { { B, 12, 18, 52, 47, 15, 15, 48, 49, Under::Across, true } } },
                { MP2, 0x0A, 545, 0, { { B, 7, 21, 27, 39, 9, 22, 26, 39, Under::Plate },
                    { Z, 74, 21, 94, 39, 75, 22, 93, 39, Under::Plate }, { A, 40, 61, 61, 79, 42, 61, 60, 79, Under::Plate } } },
                { MP2, 0x0A, 569, 0, { { A, 12, 36, 38, 57, 14, 35, 37, 57, Under::Across, true } } },
                { MP2, 0x0A, 570, 0, { { B, 12, 36, 38, 57, 14, 35, 37, 57, Under::Across, true } } },
                { MP2, 0x0A, 571, 0, { { Z, 12, 36, 38, 57, 15, 36, 35, 56, Under::Across } } },
                // Mario Party 3's: "QUIT PRACTICE", Ridiculous Relay, Thwomp Pull, Log Jam, The Beat Goes On.
                { MP3, 0x11, 17, 0, { { R, 143, 0, 164, 16, 142, 0, 164, 16 } } },
                { MP3, 0x28, 19, 0, { { A, 11, 14, 38, 36, 14, 14, 36, 36, Under::White } } },
                { MP3, 0x28, 20, 0, { { B, 11, 13, 38, 35, 14, 13, 37, 36, Under::White } } },
                { MP3, 0x28, 21, 0, { { PUSH_UP, 16, 13, 39, 36, 16, 11, 39, 38, Under::White }, { A, 49, 14, 73, 36, 49, 13, 73, 37, Under::White } }, 17, false, 3 },
                { MP3, 0x28, 22, 0, { { PUSH_DOWN, 8, 15, 31, 38, 8, 13, 31, 40, Under::White }, { A, 41, 15, 65, 37, 42, 15, 64, 37, Under::White } }, 17, false, 3 },
                { MP3, 0x28, 23, 0, { { PUSH_UP, 16, 13, 39, 36, 16, 11, 39, 38, Under::White }, { B, 49, 14, 73, 37, 50, 14, 73, 37, Under::White } }, 17, false, 3 },
                { MP3, 0x28, 24, 0, { { PUSH_DOWN, 8, 15, 31, 38, 8, 13, 31, 40, Under::White }, { B, 41, 15, 64, 38, 41, 15, 64, 38, Under::White } }, 17, false, 3 },
                { MP3, 0x29, 11, 0, { { A, 6, 6, 28, 26, 6, 5, 28, 27, Under::White } } },
                { MP3, 0x29, 12, 0, { { B, 6, 6, 28, 26, 6, 5, 28, 27, Under::White } } },
                { MP3, 0x29, 13, 0, { { Z, 6, 6, 28, 26, 6, 5, 28, 27, Under::White } } },
                { MP3, 0x34, 3, 0, { { A, 8, 11, 56, 54, 9, 9, 55, 56, Under::Down, true } } },
                { MP3, 0x34, 6, 0, { { B, 8, 11, 56, 54, 9, 9, 55, 56, Under::Down, true } } },
                { MP3, 0x34, 9, 1, { { Z, 8, 11, 56, 54, 13, 8, 53, 56, Under::Down } } },
                { MP3, 0x41, 7, 1, { { Z, 4, 6, 28, 27, 4, 4, 29, 29, Under::White } }, 0, true },
                { MP3, 0x41, 8, 1, { { B, 4, 6, 28, 27, 4, 4, 29, 29, Under::White } }, 0, true },
                { MP3, 0x41, 9, 1, { { A, 4, 6, 28, 27, 3, 4, 28, 29, Under::White } }, 0, true },
                // Three Door Monty's wall, Silly Screws, Crowd Cover's answers.
                { MP3, 0x4C, 4, 0, { { Z, 66, 27, 93, 47, 70, 26, 91, 48 }, { B, 147, 27, 174, 47, 148, 26, 174, 48 },
                    { A, 227, 27, 254, 47, 228, 26, 254, 48 } }, 4 },
                { MP3, 0x4C, 7, 0, { { A, 1, 2, 15, 14, 0, 0, 16, 16, Under::Flat } }, 0, true }, // the sign each player holds up
                { MP3, 0x4C, 8, 0, { { B, 1, 2, 15, 14, 0, 0, 16, 16, Under::Flat } }, 0, true },
                { MP3, 0x4C, 9, 0, { { Z, 1, 2, 15, 14, 0, 0, 16, 16, Under::Flat } } },
                { MP3, 0x58, 14, 0, { { A, 6, 6, 28, 26, 6, 5, 28, 27, Under::White } } },
                { MP3, 0x59, 10, 0, { { Z, 13, 0, 33, 14, 16, 0, 30, 14 }, { B, 55, 0, 75, 14, 57, 0, 73, 14 },
                    { A, 99, 0, 119, 14, 101, 0, 117, 14 } } },
            };
            // Pipe Cleaners' four views, the stick and a button at each corner of each.
            Scene pipes{ MP3, 0x48, 10, 0, {} };
            for (const int16_t x : { 0, 145 }) {
                for (const auto& [stick, button, key, down] : { std::array<int16_t, 4>{ 18, 21, 18, 0 }, { 95, 92, 92, 1 }, { 133, 136, 133, 0 }, { 210, 207, 207, 1 } }) {
                    for (const int16_t side : { 0, 87 }) {
                        const int16_t at = int16_t(x + side);
                        pipes.spots.push_back({ down ? PUSH_DOWN : PUSH_UP, int16_t(at + 29), key, int16_t(at + 43), int16_t(key + 14),
                            int16_t(at + 33), stick, int16_t(at + 44), int16_t(stick + 12) });
                        pipes.spots.push_back({ side ? A : B, int16_t(at + 44), key, int16_t(at + 62), int16_t(key + 14),
                            int16_t(at + 44), button, int16_t(at + 55), int16_t(button + 12) });
                    }
                }
            }
            out.push_back(std::move(pipes));
            return out;
        }();
        return all;
    }

    std::atomic<key_icons::Show> wanted{ key_icons::Show::Auto };
    constexpr int64_t KEYBOARD = -1;
    std::atomic<int64_t> used_last{ KEYBOARD }; // the keyboard or a controller's SDL instance id

    // ---- drawing ----

    struct Colour {
        float r, g, b;
    };
    constexpr Colour white{ 1, 1, 1 }, ink{ .07f, .07f, .16f };

    Colour mix(Colour a, Colour b, float t) {
        return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
    }

    // Pixels a game's pixel gets on each side: enough for a 4K screen, with smaller copies for the others. A painted
    // thing has fewer: it is large, and all but its keys is the games' own picture.
    constexpr int SCALE = 12, SCENE_SCALE = 8;

    struct Point {
        float x, y;
    };

    // A picture, drawn in the games' pixels.
    struct Picture {
        int w, h, scale;
        std::vector<float> rgba;

        Picture(int gw, int gh, int by = SCALE) : w(gw * by), h(gh * by), scale(by), rgba(size_t(w) * h * 4, 0.0f) {
            // What is clear has the outline's colour too, or a filtered edge would have a fringe.
            for (size_t i = 0; i < rgba.size(); i += 4) {
                rgba[i] = ink.r, rgba[i + 1] = ink.g, rgba[i + 2] = ink.b;
            }
        }

        void dot(int x, int y, Colour c, float cover) {
            if (x < 0 || y < 0 || x >= w || y >= h || cover <= 0) {
                return;
            }
            float* p = &rgba[(size_t(y) * w + x) * 4];
            const float a = cover + p[3] * (1 - cover);
            const float t = cover / a;
            p[0] += (c.r - p[0]) * t, p[1] += (c.g - p[1]) * t, p[2] += (c.b - p[2]) * t, p[3] = a;
        }

        // Every pixel by its distance to a shape's edge, below 0 inside.
        template <typename Distance, typename Paint>
        void shape(Distance distance, Paint paint) {
            for (int y = 0; y < h; y++) {
                for (int x = 0; x < w; x++) {
                    const Point p{ (x + .5f) / float(scale), (y + .5f) / float(scale) };
                    const float cover = std::clamp(.5f - distance(p) * float(scale), 0.0f, 1.0f);
                    if (cover > 0) {
                        dot(x, y, paint(p), cover);
                    }
                }
            }
        }

        void box(float x0, float y0, float x1, float y1, float round, Colour top, Colour bottom) {
            shape([&](Point p) {
                const float dx = std::fabs(p.x - (x0 + x1) / 2) - (x1 - x0) / 2 + round;
                const float dy = std::fabs(p.y - (y0 + y1) / 2) - (y1 - y0) / 2 + round;
                return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - round;
            }, [&](Point p) { return mix(top, bottom, std::clamp((p.y - y0) / (y1 - y0), 0.0f, 1.0f)); });
        }

        // A polygon, grown by `grow` with round corners.
        void polygon(const std::vector<Point>& at, float grow, Colour c) {
            shape([&](Point p) {
                float nearest = 1e9f;
                bool inside = false;
                for (size_t i = 0, j = at.size() - 1; i < at.size(); j = i++) {
                    const Point a = at[j], b = at[i];
                    const float ex = b.x - a.x, ey = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
                    const float t = std::clamp((px * ex + py * ey) / (ex * ex + ey * ey), 0.0f, 1.0f);
                    nearest = std::min(nearest, std::hypot(px - ex * t, py - ey * t));
                    if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) {
                        inside = !inside;
                    }
                }
                return (inside ? -nearest : nearest) - grow;
            }, [&](Point) { return c; });
        }

        void line(const std::vector<Point>& at, float thick, Colour c) {
            shape([&](Point p) {
                float nearest = 1e9f;
                for (size_t i = 1; i < at.size(); i++) {
                    const Point a = at[i - 1], b = at[i];
                    const float ex = b.x - a.x, ey = b.y - a.y, px = p.x - a.x, py = p.y - a.y;
                    const float t = std::clamp((px * ex + py * ey) / (ex * ex + ey * ey), 0.0f, 1.0f);
                    nearest = std::min(nearest, std::hypot(px - ex * t, py - ey * t));
                }
                return nearest - thick / 2;
            }, [&](Point) { return c; });
        }
    };

    // ---- text ----

    struct Font {
        std::vector<uint8_t> bytes;
        stbtt_fontinfo info{};
        bool good = false;

        Font() {
            std::ifstream file(recompui::file::get_asset_path("ChiaroBold.otf"), std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            good = !bytes.empty() && stbtt_InitFont(&info, bytes.data(), stbtt_GetFontOffsetForIndex(bytes.data(), 0)) != 0;
        }
    };

    std::vector<int> letters(const std::string& text) { // of UTF-8
        std::vector<int> out;
        for (size_t i = 0; i < text.size();) {
            const uint8_t c = uint8_t(text[i++]);
            const int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            int code = more == 0 ? c : c & (0x3F >> more);
            for (int k = 0; k < more && i < text.size(); k++) {
                code = code << 6 | (uint8_t(text[i++]) & 0x3F);
            }
            out.push_back(code);
        }
        return out;
    }

    // Text in the middle of a box, as large as goes in; a long word gets taller letters than wide ones, up to a point.
    void write(Picture& to, const Font& font, const std::string& text, float x0, float y0, float x1, float y1, Colour c) {
        const std::vector<int> codes = letters(text);
        if (!font.good || codes.empty()) {
            return;
        }
        float width = 0, high = 0, low = 0;
        for (size_t i = 0; i < codes.size(); i++) {
            int advance, side, l, b, r, t;
            stbtt_GetCodepointHMetrics(&font.info, codes[i], &advance, &side);
            width += float(advance);
            if (stbtt_GetCodepointBox(&font.info, codes[i], &l, &b, &r, &t)) {
                high = std::max(high, float(t)), low = std::min(low, float(b));
            }
        }
        if (width <= 0 || high <= low) {
            return;
        }
        float sy = (y1 - y0) / (high - low), sx = std::min(sy, (x1 - x0) / width);
        sy = std::min(sy, sx * 1.6f);
        float x = ((x0 + x1) / 2 - width * sx / 2) * to.scale;
        const float line = ((y0 + y1) / 2 + (high + low) * sy / 2) * to.scale;
        for (const int code : codes) {
            int advance, side, w, h, dx, dy;
            stbtt_GetCodepointHMetrics(&font.info, code, &advance, &side);
            const float ix = std::floor(x), iy = std::floor(line);
            if (uint8_t* bits = stbtt_GetCodepointBitmapSubpixel(&font.info, sx * to.scale, sy * to.scale, x - ix, line - iy, code,
                                                                 &w, &h, &dx, &dy)) {
                for (int row = 0; row < h; row++) {
                    for (int col = 0; col < w; col++) {
                        to.dot(int(ix) + dx + col, int(iy) + dy + row, c, bits[row * w + col] / 255.0f);
                    }
                }
                stbtt_FreeBitmap(bits, nullptr);
            }
            x += float(advance) * sx * to.scale;
        }
    }

    // ---- keys ----

    enum class Sign { None, Up, Down, Left, Right, Shift, Enter, Space };

    struct Label {
        Sign sign = Sign::None;
        std::string first, second; // a line each
    };

    Label label_of(int32_t scancode) {
        switch (scancode) {
        case SDL_SCANCODE_UNKNOWN: return { Sign::None, "-", "" };
        case SDL_SCANCODE_UP: return { Sign::Up, "", "" };
        case SDL_SCANCODE_DOWN: return { Sign::Down, "", "" };
        case SDL_SCANCODE_LEFT: return { Sign::Left, "", "" };
        case SDL_SCANCODE_RIGHT: return { Sign::Right, "", "" };
        case SDL_SCANCODE_SPACE: return { Sign::Space, "SPACE", "" };
        case SDL_SCANCODE_LSHIFT: return { Sign::Shift, "SHIFT", "" };
        case SDL_SCANCODE_RSHIFT: return { Sign::None, "RIGHT", "SHIFT" };
        case SDL_SCANCODE_RETURN: return { Sign::Enter, "ENTER", "" };
        case SDL_SCANCODE_KP_ENTER: return { Sign::None, "NUM", "ENTER" };
        case SDL_SCANCODE_LCTRL: return { Sign::None, "CTRL", "" };
        case SDL_SCANCODE_RCTRL: return { Sign::None, "RIGHT", "CTRL" };
        case SDL_SCANCODE_LALT: return { Sign::None, "ALT", "" };
        case SDL_SCANCODE_RALT: return { Sign::None, "RIGHT", "ALT" };
        case SDL_SCANCODE_ESCAPE: return { Sign::None, "ESC", "" };
        case SDL_SCANCODE_TAB: return { Sign::None, "TAB", "" };
        case SDL_SCANCODE_BACKSPACE: return { Sign::None, "BACK", "SPACE" };
        case SDL_SCANCODE_CAPSLOCK: return { Sign::None, "CAPS", "LOCK" };
        case SDL_SCANCODE_PAGEUP: return { Sign::None, "PAGE", "UP" };
        case SDL_SCANCODE_PAGEDOWN: return { Sign::None, "PAGE", "DOWN" };
        case SDL_SCANCODE_INSERT: return { Sign::None, "INS", "" };
        case SDL_SCANCODE_DELETE: return { Sign::None, "DEL", "" };
        default: break;
        }
        // As the keyboard's layout has it, not where the key is on an American one.
        std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(SDL_Scancode(scancode)));
        if (name.empty()) {
            name = SDL_GetScancodeName(SDL_Scancode(scancode));
        }
        if (name.rfind("Keypad ", 0) == 0) {
            return { Sign::None, "NUM", name.substr(7) };
        }
        std::transform(name.begin(), name.end(), name.begin(), [](char c) { return c >= 'a' && c <= 'z' ? char(c - 32) : c; });
        const size_t space = name.find(' ');
        if (space != std::string::npos && space > 0 && space + 1 < name.size()) {
            return { Sign::None, name.substr(0, space), name.substr(space + 1) };
        }
        return { Sign::None, name.empty() ? "?" : name, "" };
    }

    void draw_sign(Picture& to, Sign sign, float x0, float y0, float x1, float y1, Colour c) {
        const float mx = (x0 + x1) / 2, my = (y0 + y1) / 2, r = std::min(x1 - x0, y1 - y0) / 2, stem = r * .34f;
        const auto arrow = [&](float dx, float dy) { // from the middle towards dx, dy
            const auto at = [&](float along, float aside) {
                return Point{ mx + dx * along - dy * aside, my + dy * along + dx * aside };
            };
            to.polygon({ at(r * .95f, 0), at(0, r * .85f), at(0, stem), at(-r * .9f, stem), at(-r * .9f, -stem), at(0, -stem),
                         at(0, -r * .85f) }, r * .06f, c);
        };
        switch (sign) {
        case Sign::Up: arrow(0, -1); break;
        case Sign::Down: arrow(0, 1); break;
        case Sign::Left: arrow(-1, 0); break;
        case Sign::Right: arrow(1, 0); break;
        case Sign::Shift: arrow(0, -1); break;
        case Sign::Enter: {
            const float w = std::min((x1 - x0) / 2, r * 1.5f), t = r * .42f, y = my + r * .3f;
            to.line({ { mx + w * .85f, my - r * .75f }, { mx + w * .85f, y }, { mx - w * .4f, y } }, t, c);
            to.polygon({ { mx - w * .95f, y }, { mx - w * .3f, y - r * .6f }, { mx - w * .3f, y + r * .6f } }, r * .06f, c);
            break;
        }
        case Sign::Space: {
            const float w = (x1 - x0) / 2 * .85f, t = std::min(r * .5f, .8f);
            to.line({ { mx - w, my - r * .6f }, { mx - w, my + r * .5f }, { mx + w, my + r * .5f }, { mx + w, my - r * .6f } }, t, c);
            break;
        }
        case Sign::None: break;
        }
    }

    struct Cap {
        Colour face, text;
    };

    // A button's key has the button's own colour, as the texts say "the blue button" of none but a player may think so.
    Cap cap_of(GameInput input) {
        switch (input) {
        case GameInput::A: return { { .16f, .36f, .93f }, white };
        case GameInput::B: return { { .06f, .55f, .20f }, white };
        case GameInput::START: return { { .82f, .16f, .18f }, white };
        case GameInput::C_UP:
        case GameInput::C_DOWN:
        case GameInput::C_LEFT:
        case GameInput::C_RIGHT: return { { 1.0f, .78f, .18f }, ink };
        default: return { { .38f, .40f, .50f }, white };
        }
    }

    // A key: its side below, its face above, lit from the top.
    void draw_key(Picture& to, const Font& font, const Label& label, Cap cap, float x0, float y0, float x1, float y1) {
        const float w = x1 - x0, h = y1 - y0, unit = std::min(w, h) / 10, edge = unit * .75f;
        to.box(x0, y0, x1, y1, unit * 2.2f, ink, ink);
        to.box(x0 + edge, y0 + edge, x1 - edge, y1 - edge, unit * 1.6f, mix(cap.face, ink, .45f), mix(cap.face, ink, .55f));
        const float bottom = y1 - edge - unit * 1.5f;
        to.box(x0 + edge, y0 + edge, x1 - edge, bottom, unit * 1.6f, mix(cap.face, white, .28f), cap.face);
        const float l = x0 + edge + unit * .55f, r = x1 - edge - unit * .55f, t = y0 + edge + unit * .7f, b = bottom - unit * .7f;
        const float height = b - t;
        if (label.first.empty()) {
            draw_sign(to, label.sign, l, t, r, b, cap.text);
        } else if (label.sign == Sign::Space) {
            write(to, font, label.first, l, t, r, t + height * .62f, cap.text);
            draw_sign(to, label.sign, l, t + height * .68f, r, b, cap.text);
        } else if (label.sign != Sign::None && w < h * 1.5f) {
            draw_sign(to, label.sign, l, t - height * .02f, r, t + height * .5f, cap.text);
            write(to, font, label.first, l, t + height * .54f, r, b, cap.text);
        } else if (!label.second.empty()) {
            write(to, font, label.first, l, t, r, t + height * .47f, cap.text);
            write(to, font, label.second, l, t + height * .53f, r, b, cap.text);
        } else {
            const float in = height * (letters(label.first).size() <= 1 ? .08f : .0f);
            write(to, font, label.first, l, t + in, r, b - in, cap.text);
        }
    }

    // What each of the games' inputs is bound to: a key's scancode, or a controller's button or axis, as below.
    using Keys = std::array<int32_t, size_t(GameInput::COUNT)>;

    // ---- a PlayStation controller's buttons ----

    constexpr int32_t PAD = 0x10000, PAD_AXIS = 0x100, PAD_BACK = 0x80; // PAD_BACK: up or left on that axis

    bool on_pad(int32_t key) {
        return (key & PAD) != 0;
    }

    constexpr Colour pad_dark{ .15f, .16f, .21f }, pad_light{ .34f, .36f, .44f }, pad_arrow{ 1.0f, .80f, .20f };

    void disc(Picture& to, float x, float y, float r, Colour top, Colour bottom) {
        to.box(x - r, y - r, x + r, y + r, r, top, bottom);
    }

    // A small triangle whose tip points to dx, dy.
    void draw_tip(Picture& to, float x, float y, float dx, float dy, float size, Colour c, float grow) {
        to.polygon({ { x + dx * size, y + dy * size }, { x - dx * size * .45f - dy * size, y - dy * size * .45f + dx * size },
                     { x - dx * size * .45f + dy * size, y - dy * size * .45f - dx * size } }, grow, c);
    }

    // A stick from above, with its letter, and an arrow where it is pushed (0, 0: every way).
    void draw_pad_stick(Picture& to, const Font& font, const char* letter, float dx, float dy, float x0, float y0, float x1, float y1) {
        const float r = std::min(x1 - x0, y1 - y0) / 2;
        const float mx = (x0 + x1) / 2 - dx * r * .30f, my = (y0 + y1) / 2 - dy * r * .30f;
        const bool all = dx == 0 && dy == 0;
        const float ring = r * (all ? .60f : .66f);
        const auto tip = [&](float tx, float ty) {
            const float away = all ? r * .80f : r * 1.0f, size = all ? r * .26f : r * .42f;
            draw_tip(to, mx + tx * away, my + ty * away, tx, ty, size, ink, r * .10f);
            draw_tip(to, mx + tx * away, my + ty * away, tx, ty, size, pad_arrow, r * .01f);
        };
        disc(to, mx, my, ring, ink, ink);
        disc(to, mx, my, ring * .86f, pad_light, pad_light);
        disc(to, mx, my, ring * .70f, mix(pad_dark, white, .12f), pad_dark);
        write(to, font, letter, mx - ring * .48f, my - ring * .48f, mx + ring * .48f, my + ring * .48f, white);
        if (all) {
            tip(0, -1), tip(0, 1), tip(-1, 0), tip(1, 0);
        } else {
            tip(dx, dy);
        }
    }

    // `letter_sized`: too small for a word.
    void draw_pad(Picture& to, const Font& font, int32_t key, float x0, float y0, float x1, float y1, bool letter_sized = false) {
        const float mx = (x0 + x1) / 2, my = (y0 + y1) / 2, r = std::min(x1 - x0, y1 - y0) / 2;
        const auto named = [&](const char* name) {
            draw_key(to, font, Label{ Sign::None, name, "" }, Cap{ pad_dark, white }, x0, y0, x1, y1);
        };
        if (key & PAD_AXIS) {
            const float way = key & PAD_BACK ? -1.0f : 1.0f;
            switch (key & 0x7F) {
            case SDL_CONTROLLER_AXIS_LEFTX: draw_pad_stick(to, font, "L", way, 0, x0, y0, x1, y1); break;
            case SDL_CONTROLLER_AXIS_LEFTY: draw_pad_stick(to, font, "L", 0, way, x0, y0, x1, y1); break;
            case SDL_CONTROLLER_AXIS_RIGHTX: draw_pad_stick(to, font, "R", way, 0, x0, y0, x1, y1); break;
            case SDL_CONTROLLER_AXIS_RIGHTY: draw_pad_stick(to, font, "R", 0, way, x0, y0, x1, y1); break;
            case SDL_CONTROLLER_AXIS_TRIGGERLEFT: named("L2"); break;
            case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: named("R2"); break;
            default: named("?"); break;
            }
            return;
        }
        const auto face = [&] {
            disc(to, mx, my, r, ink, ink);
            disc(to, mx, my, r * .90f, mix(pad_dark, white, .22f), pad_dark);
        };
        const float s = r * .46f, thick = r * .21f;
        const auto cross_pad = [&](float dx, float dy) { // the directional buttons, one of them lit
            const float arm = r * .32f;
            const auto plus = [&](float grow, Colour c) {
                to.box(mx - r + .1f - grow, my - arm - grow, mx + r - .1f + grow, my + arm + grow, r * .12f, c, c);
                to.box(mx - arm - grow, my - r + .1f - grow, mx + arm + grow, my + r - .1f + grow, r * .12f, c, c);
            };
            plus(0, ink), plus(-r * .10f, pad_light);
            draw_tip(to, mx + dx * r * .58f, my + dy * r * .58f, dx, dy, r * .24f, white, r * .02f);
        };
        switch (key & 0x7F) {
        case SDL_CONTROLLER_BUTTON_A: {
            const Colour c{ .55f, .76f, 1.0f };
            face();
            to.line({ { mx - s, my - s }, { mx + s, my + s } }, thick, c);
            to.line({ { mx - s, my + s }, { mx + s, my - s } }, thick, c);
            break;
        }
        case SDL_CONTROLLER_BUTTON_B:
            face();
            to.shape([&](Point p) { return std::fabs(std::hypot(p.x - mx, p.y - my) - s * 1.12f) - thick / 2; },
                     [&](Point) { return Colour{ 1.0f, .42f, .40f }; });
            break;
        case SDL_CONTROLLER_BUTTON_X:
            face();
            to.line({ { mx - s, my - s }, { mx + s, my - s }, { mx + s, my + s }, { mx - s, my + s }, { mx - s, my - s } }, thick,
                    { 1.0f, .56f, .84f });
            break;
        case SDL_CONTROLLER_BUTTON_Y: {
            const float up = my - s * 1.18f, low = my + s * .74f, wide = s * 1.12f;
            face();
            to.line({ { mx, up }, { mx + wide, low }, { mx - wide, low }, { mx, up } }, thick, { .30f, .90f, .66f });
            break;
        }
        case SDL_CONTROLLER_BUTTON_START:
        case SDL_CONTROLLER_BUTTON_BACK: {
            // Its three lines, and its word where there is room for one.
            const bool start = (key & 0x7F) == SDL_CONTROLLER_BUTTON_START;
            draw_key(to, font, Label{ Sign::None, "", "" }, Cap{ pad_dark, white }, x0, y0, x1, y1);
            const float unit = std::min(x1 - x0, y1 - y0) / 10, l = x0 + unit * 1.3f, e = x1 - unit * 1.3f;
            const float t = y0 + unit * 1.45f, b = y1 - unit * 2.95f, high = b - t;
            const float lines = letter_sized ? high : high * .40f, half = std::min((e - l) / 2, unit * (letter_sized ? 2.8f : 2.2f));
            for (int i = 0; i < 3; i++) {
                const float y = t + lines * (.16f + .34f * i);
                to.line({ { mx - half, y }, { mx + half, y } }, lines * .17f, white);
            }
            if (!letter_sized) {
                write(to, font, start ? "OPTIONS" : "SHARE", l, t + high * .52f, e, b, white);
            }
            break;
        }
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: named("L1"); break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: named("R1"); break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: named("L3"); break;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: named("R3"); break;
        case SDL_CONTROLLER_BUTTON_GUIDE: named("PS"); break;
        case SDL_CONTROLLER_BUTTON_TOUCHPAD: named("PAD"); break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: cross_pad(0, -1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: cross_pad(0, 1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: cross_pad(-1, 0); break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: cross_pad(1, 0); break;
        default: named("?"); break;
        }
    }

    // What the stick is on, a controller's own or anything else there.
    void draw_pad_moves(Picture& to, const Font& font, const Keys& keys, float x0, float y0, float x1, float y1) {
        const int32_t right = keys[size_t(GameInput::X_AXIS_POS)];
        if (!(right & PAD_AXIS)) {
            draw_pad(to, font, right, x0, y0, x1, y1);
            return;
        }
        draw_pad_stick(to, font, (right & 0x7F) == SDL_CONTROLLER_AXIS_RIGHTX ? "R" : "L", 0, 0, x0, y0, x1, y1);
    }

    // The four keys of the stick, as they lie on a keyboard.
    void draw_stick(Picture& to, const Font& font, const Keys& keys, float x0, float y0, float x1, float y1) {
        const float w = (x1 - x0) / 3, top = (y0 + y1) / 2 - w * 1.12f, gap = w * .02f;
        const Cap cap{ { .93f, .94f, .98f }, ink };
        const auto key = [&](GameInput input, float x, float y) {
            Label label = label_of(keys[size_t(input)]);
            const float edge = w * .09f, unit = w / 10;
            to.box(x + gap, y + gap, x + w - gap, y + w * 1.12f - gap, unit * 2.2f, ink, ink);
            to.box(x + edge, y + edge, x + w - edge, y + w * 1.12f - edge, unit * 1.6f, white, cap.face);
            if (label.sign >= Sign::Up && label.sign <= Sign::Right) {
                draw_sign(to, label.sign, x + edge * 1.8f, y + edge * 1.8f, x + w - edge * 1.8f, y + w * 1.12f - edge * 1.8f, ink);
            } else {
                write(to, font, label.first, x + edge * 1.7f, y + edge * 2.2f, x + w - edge * 1.7f, y + w * 1.12f - edge * 2.2f, ink);
            }
        };
        key(GameInput::Y_AXIS_POS, x0 + w, top);
        key(GameInput::X_AXIS_NEG, x0, top + w * 1.12f);
        key(GameInput::Y_AXIS_NEG, x0 + w, top + w * 1.12f);
        key(GameInput::X_AXIS_POS, x0 + 2 * w, top + w * 1.12f);
    }

    Picture draw(const Art& art, const Font& font, const Keys& keys) {
        Picture to(art.w, art.h);
        const float w = art.w, h = art.h;
        const int32_t bound = keys[size_t(art.input)];
        const auto put = [&](float x0, float y0, float x1, float y1) {
            if (on_pad(bound)) {
                draw_pad(to, font, bound, x0, y0, x1, y1);
            } else {
                draw_key(to, font, label_of(bound), cap_of(art.input), x0, y0, x1, y1);
            }
        };
        const auto named = [&](const char* name, Colour edge, Colour text) {
            const float wide = 17;
            to.box(0, 0, w, h, h / 2.6f, edge, mix(edge, ink, .12f));
            to.box(2, 2.5f, w - 2, h - 2.5f, h / 3.4f, { .99f, .98f, .90f }, { .95f, .93f, .82f });
            write(to, font, name, 5, 6, w - wide - 3.5f, h - 6, text);
            put(w - wide - 2.5f, 3.2f, w - 3.2f, h - 3.2f);
        };
        switch (art.on) {
        case On::Nothing: put(0, 0, w, h); break;
        case On::Stick:
            if (on_pad(keys[size_t(GameInput::X_AXIS_POS)])) {
                draw_pad_moves(to, font, keys, 0, 0, w, h);
            } else {
                draw_stick(to, font, keys, 0, 0, w, h);
            }
            break;
        case On::Pill: {
            const Colour around = art.input == START ? Colour{ .03f, .44f, .50f } : Colour{ .58f, .39f, .12f };
            const Colour rim = art.input == START ? Colour{ .35f, .75f, .22f } : Colour{ .30f, .66f, .80f };
            to.box(0, 0, w, h, h / 2.4f, ink, ink);
            to.box(.8f, .8f, w - .8f, h - .8f, h / 2.6f, rim, rim);
            to.box(2, 2, w - 2, h - 2, h / 3, around, mix(around, ink, .2f));
            put(w / 2 - 13, 1.2f, w / 2 + 13, h - 1.2f);
            break;
        }
        case On::Practice: named("PRACTICE", { .92f, .38f, .50f }, { .05f, .40f, .16f }); break;
        case On::Quit: named("QUIT", { .92f, .38f, .50f }, { .05f, .40f, .16f }); break;
        case On::Next: named("NEXT", { .50f, .38f, .96f }, { .72f, .06f, .24f }); break;
        case On::Press:
            to.box(0, 0, w, h, 5, { .13f, .18f, .44f }, { .10f, .13f, .34f });
            put(2, 2, w - 2, h - 2);
            break;
        case On::Arrow:
            to.polygon({ { 9, 1.5f }, { 40, 1.5f }, { 46, 9 }, { 46, 13 }, { 51, 13 }, { 51, 6 }, { 62.5f, 16 }, { 51, 26 },
                         { 51, 19 }, { 46, 19 }, { 46, 23 }, { 40, 30.5f }, { 9, 30.5f }, { 1.5f, 16 } }, .8f, { .96f, .05f, .05f });
            to.polygon({ { 10.5f, 4 }, { 38.5f, 4 }, { 44, 10.5f }, { 44, 21.5f }, { 38.5f, 28 }, { 10.5f, 28 }, { 4.5f, 16 } }, .5f,
                       { .98f, .96f, .86f });
            put(9.5f, 5.5f, 40, 26.5f);
            break;
        case On::Paper:
        case On::Lit: {
            const Colour paper = art.on == On::Lit ? Colour{ .96f, .45f, .12f } : Colour{ .95f, .93f, .82f };
            to.box(.5f, .5f, w - .5f, h - .5f, 6, mix(paper, ink, .35f), mix(paper, ink, .5f));
            to.box(1.5f, 1.5f, w - 1.5f, h - 2.5f, 5.2f, mix(paper, white, .3f), paper);
            put(6, 4.5f, w - 6, h - 5.5f);
            break;
        }
        }
        return to;
    }

    // ---- Mario Party's written buttons ----

    constexpr int WRITTEN_W = 10, WRITTEN_H = 12;

    // The buttons among the letters of Mario Party's font (its file 0/122: the palette's and the letters' offsets, then
    // 256 colours at most and 10x12 letters from the space on, a byte a pixel): the first twelve after the space, but
    // for the coin and the star.
    struct Font8 {
        struct Button {
            GameInput input;
            On on;
            std::array<uint8_t, WRITTEN_W * WRITTEN_H> pixels;
        };
        std::vector<uint8_t> palette; // big-endian RGBA5551
        std::vector<Button> buttons;
    };

    Font8 read_font() {
        constexpr uint32_t MP1_FS = 0x31C7E0;
        constexpr std::pair<GameInput, On> order[] = { { A, On::Nothing }, { B, On::Nothing }, { UP, On::Nothing },
            { RIGHT, On::Nothing }, { LEFT, On::Nothing }, { DOWN, On::Nothing }, { Z, On::Nothing }, { Z, On::Stick },
            { GameInput::COUNT, On::Nothing }, { GameInput::COUNT, On::Nothing }, { START, On::Nothing }, { R, On::Nothing } };
        Font8 out;
        std::vector<uint8_t> rom = combined_roms::read_guest(combined_roms::MP1);
        if (rom.empty()) {
            return out;
        }
        const std::vector<uint8_t> file = mainfs::file(mainfs::held(std::move(rom)), MP1_FS, 0, 122);
        const size_t palette = mainfs::be32(file, 0), letters = mainfs::be32(file, 4), one = WRITTEN_W * WRITTEN_H;
        if (palette >= letters || letters - palette > 512 || letters + 13 * one > file.size()) {
            return out;
        }
        out.palette.assign(file.begin() + palette, file.begin() + letters);
        for (size_t i = 0; i < std::size(order); i++) {
            if (order[i].first != GameInput::COUNT) {
                Font8::Button button{ order[i].first, order[i].second, {} };
                std::copy_n(file.begin() + letters + (i + 1) * one, one, button.pixels.begin());
                out.buttons.push_back(button);
            }
        }
        return out;
    }

    // What the renderer's calls go by: each button's pixels and its key's, RGBA5551, 0 where it is clear.
    struct Written {
        struct Button {
            std::array<uint8_t, WRITTEN_W * WRITTEN_H> pixels;
            std::array<uint16_t, WRITTEN_W * WRITTEN_H> key;
        };
        std::vector<uint8_t> palette;
        std::vector<Button> buttons;
        uint64_t code = 0; // of the keys: another after a change of them
    };
    // One player's pictures: the number of their pack, 0 for the games' own, and what the texts have.
    struct Set {
        uint64_t code = 0;
        std::shared_ptr<const Written> written;
    };
    std::mutex shown_mutex;
    std::shared_ptr<const Set> shown_set; // now
    std::shared_ptr<const std::unordered_set<uint64_t>> replaced; // the textures a pack has a picture for

    uint64_t choose_picture(uint64_t hash) {
        std::lock_guard lock(shown_mutex);
        return shown_set && shown_set->code != 0 && replaced && replaced->contains(hash) ? hash ^ shown_set->code : hash;
    }

    // As small as a letter, a key says it with a sign or three letters at most.
    Label small(Label label) {
        if (label.sign != Sign::None) {
            return { label.sign, "", "" };
        }
        return { Sign::None, label.first.size() > 3 && label.first.size() == letters(label.first).size()
            ? label.first.substr(0, 3) : label.first, "" };
    }

    std::shared_ptr<const Written> write_keys(const Font8& from, const Keys& keys, uint64_t code) {
        auto out = std::make_shared<Written>();
        out->palette = from.palette;
        out->code = code;
        const Font font;
        for (const Font8::Button& button : from.buttons) {
            Picture big(WRITTEN_W, WRITTEN_H);
            if (button.on == On::Stick && on_pad(keys[size_t(GameInput::X_AXIS_POS)])) {
                draw_pad_moves(big, font, keys, 0, 0, 10, 12);
            } else if (button.on != On::Stick && on_pad(keys[size_t(button.input)])) {
                draw_pad(big, font, keys[size_t(button.input)], 0, 0, 10, 12, true);
            } else if (button.on == On::Stick) {
                // Four keys as they lie, too small for names.
                for (const auto& [x, y] : { Point{ 3.5f, 2 }, { .25f, 6 }, { 3.5f, 6 }, { 6.75f, 6 } }) {
                    big.box(x, y, x + 3, y + 4, .7f, ink, ink);
                    big.box(x + .45f, y + .45f, x + 2.55f, y + 3.0f, .5f, white, { .80f, .84f, .95f });
                }
            } else {
                const Cap cap = cap_of(button.input);
                big.box(0, 0, 10, 12, 2, ink, ink);
                big.box(.8f, .8f, 9.2f, 11.2f, 1.4f, mix(cap.face, ink, .5f), mix(cap.face, ink, .5f));
                big.box(.8f, .8f, 9.2f, 10, 1.4f, mix(cap.face, white, .2f), cap.face);
                const Label label = small(label_of(keys[size_t(button.input)]));
                if (label.sign != Sign::None) {
                    draw_sign(big, label.sign, 1.6f, 1.8f, 8.4f, 9.2f, cap.text);
                } else {
                    write(big, font, label.first, 1.6f, 2, 8.4f, 8.8f, cap.text);
                }
            }
            Written::Button made{ button.pixels, {} };
            for (int y = 0; y < WRITTEN_H; y++) {
                for (int x = 0; x < WRITTEN_W; x++) {
                    float sum[4] = {};
                    for (int sy = 0; sy < SCALE; sy++) {
                        for (int sx = 0; sx < SCALE; sx++) {
                            const float* p = &big.rgba[(size_t(y * SCALE + sy) * big.w + x * SCALE + sx) * 4];
                            for (int c = 0; c < 3; c++) {
                                sum[c] += p[c] * p[3];
                            }
                            sum[3] += p[3];
                        }
                    }
                    if (sum[3] >= SCALE * SCALE * .5f) {
                        const auto five = [&](int c) { return uint16_t(std::lround(std::clamp(sum[c] / sum[3], 0.0f, 1.0f) * 31)); };
                        made.key[y * WRITTEN_W + x] = uint16_t(five(0) << 11 | five(1) << 6 | five(2) << 1 | 1);
                    }
                }
            }
            out->buttons.push_back(made);
        }
        return out;
    }

    // The renderer's call: `width` x `height` colour indices at `tmem` in rows of `line` (both in 8 bytes), loaded from
    // `address` on, in rows of `pitch` bytes there. A text goes in as strips of a few rows, so a button cut by a strip's
    // edge is looked for in RDRAM, on both sides of the strip.
    uint64_t edit_picture(const uint8_t* TMEM, const uint8_t* RDRAM, uint32_t address, uint32_t pitch, uint32_t tmem,
                          uint32_t line, uint32_t width, uint32_t height, uint32_t size, uint8_t* edited) {
        constexpr int TMEM_BYTES = 4096, HALF = 2048;
        // A message box's picture in Portuguese first (src/game_text.cpp), the buttons then in it.
        uint64_t translated = 0;
        const std::shared_ptr<const game_text::Picture> text = game_text::picture(RDRAM, address);
        if (text && text->byte_a_pixel == (size == 8) && line * 8 >= width * size / 8 && line != 0) {
            const uint32_t from = (address & 0x1FFFFFFF) - text->address, row = from / text->pitch, column = from % text->pitch;
            const uint32_t across = std::min(line * 8, (width * size + 7) / 8);
            std::memcpy(edited, TMEM, TMEM_BYTES);
            translated = 0xCBF29CE484222325ULL;
            for (uint32_t y = 0; y < height; y++) {
                const size_t in = size_t(row + y * std::max(1u, pitch / text->pitch)) * text->pitch + column;
                for (uint32_t x = 0; x < across && column + x < text->pitch && in + x < text->pixels.size(); x++) {
                    const uint32_t to = tmem * 8 + y * line * 8 + (x ^ (y & 1 ? 4 : 0));
                    if (to >= uint32_t(TMEM_BYTES)) break;
                    edited[to] = text->pixels[in + x];
                    translated = (translated ^ text->pixels[in + x]) * 0x100000001B3ULL;
                }
            }
            translated |= 1;
            TMEM = edited;
        }
        if (size != 8) {
            return translated;
        }
        std::shared_ptr<const Written> now;
        {
            std::lock_guard lock(shown_mutex);
            now = shown_set ? shown_set->written : nullptr;
        }
        const int stride = int(line) * 8, first = int(tmem) * 8;
        if (!now || width < WRITTEN_W || int(width) > stride || height == 0 || first + stride * int(height) > HALF) {
            return translated;
        }
        const int colours = int(now->palette.size() / 2);
        for (int i = 0; i < colours; i++) { // the palette, each colour in its own 8 bytes
            if (std::memcmp(&TMEM[HALF + i * 8], &now->palette[size_t(i) * 2], 2) != 0) {
                return translated;
            }
        }
        // The program's memory: words turned around, so a byte is at its address ^ 3.
        const auto at = [&](int x, int y) -> int {
            const int64_t from = int64_t(address) + int64_t(y) * pitch + x;
            if (translated && from >= text->address && from < int64_t(text->address) + int64_t(text->pixels.size())) {
                return text->pixels[size_t(from - text->address)];
            }
            return from < 0 ? -1 : RDRAM[from ^ 3];
        };
        const auto inside = [&](int x, int y) { return first + y * stride + (x ^ (y & 1 ? 4 : 0)); };
        uint64_t found = 0;
        int next = colours;
        std::array<uint16_t, 256> made{};
        for (int y = 1 - WRITTEN_H; y < int(height); y++) {
            for (int x = 0; x + WRITTEN_W <= int(width); x++) {
                const int middle = at(x + 5, y + 6);
                for (const Written::Button& button : now->buttons) {
                    if (button.pixels[6 * WRITTEN_W + 5] != middle || middle <= 0) {
                        continue;
                    }
                    bool same = true;
                    for (int i = 0; same && i < WRITTEN_W * WRITTEN_H; i++) {
                        same = button.pixels[i] == 0 || at(x + i % WRITTEN_W, y + i / WRITTEN_W) == button.pixels[i];
                    }
                    if (!same) {
                        continue;
                    }
                    if (found == 0 && !translated) {
                        std::memcpy(edited, TMEM, TMEM_BYTES);
                    }
                    // Which button and where: a strip can have a row that looks the same for two of them.
                    found = (found ^ uint64_t((&button - now->buttons.data()) << 16 | (y + WRITTEN_H) << 8 | x)) * 0x100000001B3ULL | 1;
                    for (int i = 0; i < WRITTEN_W * WRITTEN_H; i++) {
                        const int px = x + i % WRITTEN_W, py = y + i / WRITTEN_W;
                        if (py < 0 || py >= int(height)) {
                            continue;
                        }
                        const uint16_t colour = button.key[i];
                        int index = 0;
                        if (colour != 0) {
                            for (index = colours; index < next && made[index] != colour; index++) {}
                            if (index == next && next < 256) {
                                made[next] = colour;
                                for (int k = 0; k < 4; k++) { // as a palette is loaded: each colour four times
                                    edited[HALF + next * 8 + k * 2] = uint8_t(colour >> 8);
                                    edited[HALF + next * 8 + k * 2 + 1] = uint8_t(colour);
                                }
                                next++;
                            } else if (index == next) {
                                index = colours;
                            }
                        } else if (button.pixels[i] == 0) {
                            continue; // what is behind the text there
                        }
                        edited[inside(px, py)] = uint8_t(index);
                    }
                    break;
                }
            }
        }
        return found ? (now->code ^ found ^ translated) | 1 : translated;
    }

    // ---- the pack ----

    // An uncompressed DDS with each half-size copy down to a pixel, so that a small one on screen is still smooth.
    bool save(const Picture& picture, const std::filesystem::path& path) {
        std::vector<uint8_t> out;
        const auto put = [&](uint32_t v) {
            for (int i = 0; i < 4; i++) {
                out.push_back(uint8_t(v >> (8 * i)));
            }
        };
        int levels = 1;
        for (int side = std::max(picture.w, picture.h); side > 1; side /= 2) {
            levels++;
        }
        put(0x20534444); // "DDS "
        put(124), put(0x2100F), put(picture.h), put(picture.w), put(picture.w * 4), put(1), put(levels);
        for (int i = 0; i < 11; i++) {
            put(0);
        }
        put(32), put(4), put(0x30315844), put(0), put(0), put(0), put(0), put(0); // "DX10"
        put(0x401008), put(0), put(0), put(0), put(0);
        put(28), put(3), put(0), put(1), put(0); // R8G8B8A8_UNORM, a 2D texture
        std::vector<float> now = picture.rgba;
        int w = picture.w, h = picture.h;
        for (int level = 0; level < levels; level++) {
            for (const float v : now) {
                out.push_back(uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255)));
            }
            const int nw = std::max(w / 2, 1), nh = std::max(h / 2, 1);
            std::vector<float> next(size_t(nw) * nh * 4, 0.0f);
            for (int y = 0; y < nh; y++) {
                for (int x = 0; x < nw; x++) {
                    float* to = &next[(size_t(y) * nw + x) * 4];
                    float a = 0, plain[3] = {}, over[3] = {};
                    for (int k = 0; k < 4; k++) {
                        const float* from = &now[(size_t(std::min(y * 2 + k / 2, h - 1)) * w + std::min(x * 2 + k % 2, w - 1)) * 4];
                        a += from[3];
                        for (int c = 0; c < 3; c++) {
                            plain[c] += from[c] / 4, over[c] += from[c] * from[3];
                        }
                    }
                    for (int c = 0; c < 3; c++) {
                        to[c] = a > 0 ? over[c] / a : plain[c];
                    }
                    to[3] = a / 4;
                }
            }
            now = std::move(next);
            w = nw, h = nh;
        }
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
        return file.good();
    }

    // ---- the painted things ----

    // A picture of a game's as its file has it: rows of colour indices or colours, and the colours as RGBA5551.
    struct Original {
        int w = 0, h = 0, bits = 0; // a pixel: 4 or 8 of an index, 16 of a colour
        size_t row = 0;             // bytes
        std::vector<uint8_t> pixels;
        std::vector<uint16_t> palette;
    };

    uint16_t be16(const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0 : uint16_t(d[at] << 8 | d[at + 1]);
    }

    // The picture `image` of a sprite file, or the texture `image` of a model (a FORM: its BMP1 and that one's PAL1).
    Original original_of(const std::vector<uint8_t>& file, int image) {
        Original out;
        size_t pixels = 0;
        if (file.size() > 12 && std::memcmp(file.data(), "FORM", 4) == 0) {
            const auto chunks = [&](const char* tag, const auto& each) {
                for (size_t at = 12; at + 8 <= file.size();) {
                    const uint32_t size = mainfs::be32(file, at + 4);
                    if (size > file.size() - at - 8) {
                        return;
                    }
                    if (std::memcmp(&file[at], tag, 4) == 0) {
                        each(at + 8);
                    }
                    at += 8 + size + (size & 1);
                }
            };
            int id = -1, n = 0;
            chunks("BMP1", [&](size_t at) {
                if (n++ == image && at + 17 <= file.size() && file[at + 3] == 0x28) {
                    out.w = be16(file, at + 5), out.h = be16(file, at + 7), id = be16(file, at + 9);
                    out.bits = out.w * out.h == 0 ? 0 : int(mainfs::be32(file, at + 13) * 8 / uint32_t(out.w * out.h));
                    pixels = at + 17;
                }
            });
            chunks("PAL1", [&](size_t at) {
                for (int i = 0; id >= 0 && be16(file, at) == id && i < be16(file, at + 2) && at + 8 + 4 * i <= file.size(); i++) {
                    const uint8_t* c = &file[at + 4 + 4 * i];
                    out.palette.push_back(uint16_t((c[0] >> 3) << 11 | (c[1] >> 3) << 6 | (c[2] >> 3) << 1 | c[3] >> 7));
                }
            });
        } else {
            const size_t images = mainfs::be32(file, 0), colours = mainfs::be32(file, 12), at = images + 12 * size_t(image);
            out.bits = be16(file, 0x18) & 0xFF ? be16(file, 0x18) & 0xFF : be16(file, 0x1A);
            pixels = mainfs::be32(file, at), out.w = be16(file, at + 4), out.h = be16(file, at + 6);
            for (int i = 0; out.bits <= 8 && i < 1 << out.bits && colours + 2 * i + 2 <= file.size(); i++) {
                out.palette.push_back(be16(file, colours + 2 * i));
            }
        }
        out.row = out.bits == 4 ? size_t(out.w + 1) / 2 : size_t(out.w) * out.bits / 8;
        if ((out.bits != 4 && out.bits != 8 && out.bits != 16) || out.w <= 0 || out.h <= 0 || out.w > 320 || out.h > 240 ||
            pixels + out.row * out.h > file.size() || (out.bits <= 8 && out.palette.empty())) {
            return {};
        }
        out.pixels.assign(file.begin() + pixels, file.begin() + pixels + out.row * out.h);
        return out;
    }

    // RT64's hash (its fifth) of w x h of a picture's pixels from the row y on, loaded with nothing else: what
    // COMBINED_DUMP_TEXTURES names a texture by. A column past the picture's last is the next row's first.
    uint64_t rt64_hash(const Original& from, int y, int w, int h) {
        const size_t row = size_t(w * from.bits) / 8, line = (row + 7) / 8;
        std::vector<uint8_t> loaded(line * 8 * h, 0);
        std::array<bool, 256> used{};
        for (int i = 0; i < h; i++) {
            for (size_t x = 0; x < line * 8; x++) {
                const size_t at = size_t(y + i) * from.row + x;
                const uint8_t v = at < from.pixels.size() ? from.pixels[at] : 0;
                loaded[i * line * 8 + (i & 1 ? x ^ 4 : x)] = v; // an odd row's words are swapped
            }
        }
        std::unique_ptr<XXH3_state_t, decltype(&XXH3_freeState)> state(XXH3_createState(), XXH3_freeState);
        XXH3_64bits_reset(state.get());
        const auto add = [&](const void* bytes, size_t n) { XXH3_64bits_update(state.get(), bytes, n); };
        const bool indices = from.bits <= 8;
        const auto pixels = [&](size_t at, size_t n) {
            add(&loaded[at], n);
            for (size_t i = at; indices && i < at + n; i++) {
                if (from.bits == 4) {
                    used[loaded[i] & 15] = used[loaded[i] >> 4] = true;
                } else {
                    used[loaded[i]] = true;
                }
            }
        };
        if (line * 8 > row) { // each row alone, without what is loaded past its end
            for (int i = 0; i < h; i++) {
                const size_t at = i * line * 8, whole = i & 1 ? row / 8 * 8 : row, rest = row - whole;
                if (whole > 0) {
                    pixels(at, whole);
                }
                if (rest > 4) {
                    pixels(at + whole, rest - 4), pixels(at + whole + 4, 4);
                } else if (rest > 0) {
                    pixels(at + whole + 4, rest);
                }
            }
        } else {
            pixels(0, loaded.size());
        }
        for (size_t i = 0; indices && i < used.size(); i++) {
            if (used[i]) {
                const uint16_t c = i < from.palette.size() ? from.palette[i] : 0;
                const uint8_t four[8] = { uint8_t(c >> 8), uint8_t(c), uint8_t(c >> 8), uint8_t(c), uint8_t(c >> 8), uint8_t(c), uint8_t(c >> 8), uint8_t(c) };
                add(four, 8);
            }
        }
        const uint16_t wide = uint16_t(w), high = uint16_t(h), lines = uint16_t(line);
        const uint32_t tlut = indices ? 0x8000 : 0; // G_TT_RGBA16
        const uint8_t size = from.bits == 4 ? 0 : from.bits == 8 ? 1 : 2, format = indices ? 2 : 0;
        add(&wide, 2), add(&high, 2), add(&tlut, 4), add(&lines, 2), add(&size, 1), add(&format, 1);
        return XXH3_64bits_digest(state.get());
    }

    struct Pixel {
        float r = 0, g = 0, b = 0, a = 0; // the colours times a
    };

    // The picture's pixels with the old buttons gone.
    std::vector<Pixel> cleaned(const Original& from, const Scene& scene) {
        std::vector<Pixel> out(size_t(from.w) * from.h);
        for (int y = 0; y < from.h; y++) {
            for (int x = 0; x < from.w; x++) {
                const size_t row = y * from.row;
                uint16_t c;
                if (from.bits == 16) {
                    c = be16(from.pixels, row + 2 * x);
                } else {
                    const size_t i = from.bits == 8 ? from.pixels[row + x] : from.pixels[row + x / 2] >> (x & 1 ? 0 : 4) & 15;
                    c = i < from.palette.size() ? from.palette[i] : 0;
                }
                if (c & 1) {
                    out[size_t(y) * from.w + x] = { (c >> 11) / 31.0f, (c >> 6 & 31) / 31.0f, (c >> 1 & 31) / 31.0f, 1 };
                }
            }
        }
        for (const Spot& s : scene.spots) {
            if (s.under == Under::Flat) {
                std::fill(out.begin(), out.end(), Pixel(out[0]));
                continue;
            }
            if (s.under != Under::Across && s.under != Under::Down) {
                continue;
            }
            const bool down = s.under == Under::Down;
            const int lines = down ? s.ox1 - s.ox0 : s.oy1 - s.oy0, along = down ? s.oy1 - s.oy0 : s.ox1 - s.ox0;
            for (int i = 0; i < lines; i++) {
                int first = 0, last = along;
                if (s.round) {
                    const float off = (i + .5f) / lines * 2 - 1, half = std::sqrt(std::max(1 - off * off, 0.0f)) * along / 2;
                    first = std::max(int(std::floor(along / 2.0f - half)) - 1, 0), last = std::min(int(std::ceil(along / 2.0f + half)) + 1, along);
                }
                const auto at = [&](int k) -> Pixel* {
                    const int x = down ? s.ox0 + i : s.ox0 + k, y = down ? s.oy0 + k : s.oy0 + i;
                    return x < 0 || y < 0 || x >= from.w || y >= from.h ? nullptr : &out[size_t(y) * from.w + x];
                };
                const Pixel* before = at(first - 1);
                const Pixel* after = at(last);
                const Pixel l = before ? *before : after ? *after : Pixel{}, r = after ? *after : l;
                for (int k = first; k < last; k++) {
                    if (Pixel* p = at(k)) {
                        const float t = (k - first + 1.0f) / (last - first + 1.0f);
                        *p = { l.r + (r.r - l.r) * t, l.g + (r.g - l.g) * t, l.b + (r.b - l.b) * t, l.a + (r.a - l.a) * t };
                    }
                }
            }
        }
        return out;
    }

    // w x h of the scene from the row top on, `keys` its spots' pictures.
    Picture draw_scene(const Original& from, const std::vector<Pixel>& pixels, const Scene& scene, const std::vector<Picture>& keys,
                       int top, int w, int h) {
        Picture to(w, h, SCENE_SCALE);
        for (int y = 0; y < to.h; y++) {
            for (int x = 0; x < to.w; x++) {
                // As the games' filter has it, between the four pixels around.
                const float px = (x + .5f) / to.scale - .5f, py = top + (y + .5f) / to.scale - .5f;
                const int x0 = int(std::floor(px)), y0 = int(std::floor(py));
                Pixel c;
                for (int k = 0; k < 4; k++) {
                    const float part = (k & 1 ? px - x0 : 1 - px + x0) * (k & 2 ? py - y0 : 1 - py + y0);
                    const Pixel& p = pixels[size_t(std::clamp(y0 + k / 2, 0, from.h - 1)) * from.w + std::clamp(x0 + k % 2, 0, from.w - 1)];
                    c.r += p.r * part, c.g += p.g * part, c.b += p.b * part, c.a += p.a * part;
                }
                if (c.a > 0) {
                    to.dot(x, y, { c.r / c.a, c.g / c.a, c.b / c.a }, c.a);
                }
            }
        }
        for (size_t i = 0; i < keys.size(); i++) {
            const Picture& key = keys[i];
            const int left = std::min(scene.spots[i].x0, scene.spots[i].ox0) * to.scale;
            const int up = (std::min(scene.spots[i].y0, scene.spots[i].oy0) - top) * to.scale;
            for (int y = std::max(-up, 0); y < key.h && y + up < to.h; y++) {
                for (int x = 0; x < key.w; x++) {
                    const float* p = &key.rgba[(size_t(y) * key.w + (scene.mirrored ? key.w - 1 - x : x)) * 4];
                    to.dot(left + x, up + y, { p[0], p[1], p[2] }, p[3]);
                }
            }
        }
        return to;
    }

    // A spot's key, with what is under it, as large as the two together.
    Picture draw_spot(const Spot& s, const Font& font, const Keys& keys) {
        const int left = std::min(s.x0, s.ox0), top = std::min(s.y0, s.oy0);
        Picture to(std::max(s.x1, s.ox1) - left, std::max(s.y1, s.oy1) - top, SCENE_SCALE);
        const float ox0 = float(s.ox0 - left), oy0 = float(s.oy0 - top), ox1 = float(s.ox1 - left), oy1 = float(s.oy1 - top);
        if (s.under == Under::White) {
            to.box(ox0, oy0, ox1, oy1, std::min(ox1 - ox0, oy1 - oy0) / 2, white, white);
        } else if (s.under == Under::Plate) {
            to.box(ox0, oy0, ox1, oy1, 3, mix(pad_dark, white, .75f), mix(pad_dark, white, .6f));
        }
        const int32_t bound = keys[size_t(s.input)];
        const float x0 = float(s.x0 - left), y0 = float(s.y0 - top), x1 = float(s.x1 - left), y1 = float(s.y1 - top);
        if (on_pad(bound)) {
            draw_pad(to, font, bound, x0, y0, x1, y1);
        } else {
            draw_key(to, font, label_of(bound), cap_of(s.input), x0, y0, x1, y1);
        }
        return to;
    }

    // Which of the games with painted buttons are there to read from: a game's ROM may be given only later.
    int games_here() {
        std::error_code error;
        return (std::filesystem::exists(combined_roms::stored_path(combined_roms::MP2), error) ? 1 : 0)
            | (std::filesystem::exists(combined_roms::stored_path(combined_roms::MP3), error) ? 2 : 0)
            | (std::filesystem::exists(combined_roms::stored_path(combined_roms::MP1), error) ? 4 : 0);
    }

    // Each piece the games draw of a painted thing that has a bit of a button, made again: `each` its hash and picture.
    template <typename Each>
    bool draw_scenes(const Font& font, const Keys& keys, const Each& each) {
        for (const combined_roms::Game game : { combined_roms::MP1, combined_roms::MP2, combined_roms::MP3 }) {
            const uint32_t fs = game == combined_roms::MP1 ? 0x31C7E0 : game == combined_roms::MP2 ? 0x41DD30 : 0x557E20;
            auto rom = std::make_shared<std::ifstream>(combined_roms::stored_path(game), std::ios::binary);
            if (!*rom) {
                continue;
            }
            const mainfs::Reader read = [rom](size_t at, size_t n) {
                std::vector<uint8_t> out(n);
                rom->clear();
                rom->seekg(std::streamoff(at));
                rom->read(reinterpret_cast<char*>(out.data()), std::streamsize(n));
                out.resize(size_t(std::max<std::streamsize>(rom->gcount(), 0)));
                return out;
            };
            for (const Scene& scene : scenes()) {
                if (scene.game != game) {
                    continue;
                }
                const Original from = original_of(mainfs::file(read, fs, scene.dir, scene.file), scene.image);
                if (from.w == 0) {
                    continue; // not the game's ROM
                }
                const std::vector<Pixel> pixels = cleaned(from, scene);
                std::vector<Picture> spots;
                for (const Spot& s : scene.spots) {
                    spots.push_back(draw_spot(s, font, keys));
                }
                const auto piece = [&](int y, int w, int h) {
                    for (const Spot& s : scene.spots) {
                        if (std::min(s.y0, s.oy0) < y + h && std::max(s.y1, s.oy1) > y) {
                            return each(rt64_hash(from, y, w, h), draw_scene(from, pixels, scene, spots, y, w, h));
                        }
                    }
                    return true;
                };
                // A picture larger than the N64's texture memory is drawn in strips of what goes in, with five rows more
                // over each seam.
                const int line = int(from.row + 7) / 8 * 8, fit = (from.bits == 16 ? 4096 : 2048) / line;
                const int step = scene.step ? scene.step : fit;
                if (scene.narrow && !piece(0, from.w - 1, from.h)) {
                    return false;
                }
                for (int y = 0; y < from.h; y += step) {
                    if (scene.step ? !piece(y, from.w + 1, std::min(step + scene.over, from.h - y))
                                   : !piece(y, from.w, std::min(step, from.h - y)) || (y > 0 && !piece(y - 2, from.w, std::min(5, from.h - y + 2)))) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    // Keys, as the keyboard's layout names them.
    uint64_t code_of(const Keys& keys) {
        uint64_t code = 0xCBF29CE484222325ULL;
        const auto add = [&](const std::string& text) {
            for (const char c : text + "\n") {
                code = (code ^ uint8_t(c)) * 0x100000001B3ULL;
            }
        };
        add("3"); // of the drawing: another when it changes
        for (const Art& art : arts) { // and of what is drawn, so an update that draws more doesn't go by the old folder
            add(std::to_string(art.hash));
        }
        add(std::to_string(games_here()));
        for (const int32_t key : keys) {
            if (on_pad(key)) {
                add("pad" + std::to_string(key));
                continue;
            }
            const Label label = label_of(key);
            add(std::to_string(int(label.sign)) + label.first + " " + label.second);
        }
        return code;
    }

    // The folder of the pictures for these keys, made if it isn't there yet; empty when it can't be.
    std::filesystem::path pack_for(const Keys& keys) {
        char name[17];
        std::snprintf(name, sizeof name, "%016llx", (unsigned long long)code_of(keys));
        const std::filesystem::path all = recompui::file::get_app_folder_path() / "key_icons", folder = all / name;
        std::error_code error;
        static bool tidied = false;
        if (!tidied) { // those of keys bound before, but the last few made, while the renderer has none of them
            tidied = true;
            std::vector<std::pair<std::filesystem::file_time_type, std::filesystem::path>> old;
            for (std::filesystem::directory_iterator at(all, error), end; !error && at != end; at.increment(error)) {
                std::error_code ignored;
                if (at->path().filename() != name) {
                    old.push_back({ std::filesystem::last_write_time(at->path(), ignored), at->path() });
                }
            }
            std::sort(old.rbegin(), old.rend());
            for (size_t i = 3; i < old.size(); i++) {
                std::error_code ignored;
                std::filesystem::remove_all(old[i].second, ignored);
            }
        }
        if (std::filesystem::exists(folder / "rt64.json", error)) {
            return folder;
        }
        std::filesystem::create_directories(folder, error);
        const Font font;
        const uint64_t code = code_of(keys);
        std::string list;
        std::set<uint64_t> had;
        const auto add = [&](uint64_t of, const Picture& picture) {
            char hash[17];
            std::snprintf(hash, sizeof hash, "%016llx", (unsigned long long)of);
            if (!had.insert(of).second) {
                return true;
            }
            if (!save(picture, folder / (std::string(hash) + ".dds"))) {
                return false;
            }
            char own[17]; // among the other players' packs (choose_picture)
            std::snprintf(own, sizeof own, "%016llx", (unsigned long long)(of ^ code));
            list += std::string(list.empty() ? "" : ",\n") + "    { \"path\": \"" + hash + "\", \"hashes\": { \"rt64\": \"" + own + "\" } }";
            return true;
        };
        for (const Art& art : arts) {
            if (!add(art.hash, draw(art, font, keys))) {
                return {};
            }
        }
        if (!draw_scenes(font, keys, add)) {
            return {};
        }
        // Last: a folder has it only once it is whole.
        std::ofstream file(folder / "rt64.json");
        file << "{\n  \"configuration\": { \"configurationVersion\": 3, \"autoPath\": \"rt64\", \"defaultOperation\": \"preload\", "
                "\"defaultShift\": \"none\", \"hashVersion\": 5 },\n  \"textures\": [\n" << list << "\n  ]\n}\n";
        return file.good() ? folder : std::filesystem::path{};
    }

    // ---- following the player ----

    bool of_playstation(SDL_GameController* pad) {
        const SDL_GameControllerType type = SDL_GameControllerGetType(pad);
        return type == SDL_CONTROLLER_TYPE_PS3 || type == SDL_CONTROLLER_TYPE_PS4 || type == SDL_CONTROLLER_TYPE_PS5;
    }

    // Only notes what was used. SDL calls it with its joysticks locked, and the game's threads read a controller with
    // recompinput's lock and then SDL's: asking recompinput for anything here can stop both for good.
    int SDLCALL watch(void*, SDL_Event* event) {
        switch (event->type) {
        case SDL_KEYDOWN: used_last.store(KEYBOARD, std::memory_order_relaxed); break;
        case SDL_CONTROLLERBUTTONDOWN: used_last.store(event->cbutton.which, std::memory_order_relaxed); break;
        case SDL_CONTROLLERAXISMOTION:
            if (event->caxis.value > 16000 || event->caxis.value < -16000) {
                used_last.store(event->caxis.which, std::memory_order_relaxed);
            }
            break;
        default: break;
        }
        return 1;
    }

    // Whose pictures the buttons have.
    enum class Pictures { Games, Keys, PlayStation };

    Pictures pictures_of(SDL_GameController* pad) {
        return of_playstation(pad) ? Pictures::PlayStation : Pictures::Games;
    }

    // By what was used last; the follower's thread alone asks.
    Pictures pictures_of_last() {
        static Pictures last = Pictures::Keys;
        const int64_t used = used_last.load(std::memory_order_relaxed);
        if (used == KEYBOARD) {
            last = Pictures::Keys;
        } else if (SDL_GameController* pad = recompinput::get_controller_from_joystick_id(SDL_JoystickID(used))) {
            // Until players are assigned a second controller is player 2's: player 1's pictures don't follow it.
            if (recompinput::get_controller_state(SDL_JoystickID(used)).port <= 0) {
                last = pictures_of(pad);
            }
        }
        return last;
    }

    Pictures pictures_shown(int player) {
        switch (wanted.load(std::memory_order_relaxed)) {
        case key_icons::Show::Keyboard: return Pictures::Keys;
        case key_icons::Show::Buttons: return Pictures::Games;
        case key_icons::Show::PlayStation: return Pictures::PlayStation;
        default: break;
        }
        // With players assigned, that player's: two people at one PC, one at the keyboard, would turn them at each press.
        if (!recompinput::players::is_single_player_mode()) {
            switch (recompinput::players::get_player_input_device(player)) {
            case recompinput::InputDevice::Keyboard: return Pictures::Keys;
            case recompinput::InputDevice::Controller: return pictures_of(recompinput::players::get_player(player).controller);
            default: break;
            }
        }
        return pictures_of_last();
    }

    Keys bound_keys(int player, bool controller) {
        namespace profiles = recompinput::profiles;
        const recompinput::InputDevice device = controller ? recompinput::InputDevice::Controller : recompinput::InputDevice::Keyboard;
        int profile = controller ? profiles::get_sp_controller_profile_index() : profiles::get_sp_keyboard_profile_index();
        if (!recompinput::players::is_single_player_mode() && recompinput::players::get_player_input_device(player) == device) {
            const int own = profiles::get_input_profile_for_player(player, device);
            profile = own >= 0 ? own : profile;
        }
        Keys keys{};
        for (size_t input = 0; profile >= 0 && input <= size_t(GameInput::DPAD_RIGHT); input++) {
            for (size_t i = 0; i < recompinput::num_bindings_per_input && keys[input] == 0; i++) {
                const recompinput::InputField field = profiles::get_input_binding(profile, GameInput(input), i);
                if (!controller && field.input_type == recompinput::InputType::Keyboard) {
                    keys[input] = field.input_id;
                } else if (controller && field.input_type == recompinput::InputType::ControllerDigital) {
                    keys[input] = PAD | field.input_id;
                } else if (controller && field.input_type == recompinput::InputType::ControllerAnalog && field.input_id != 0) {
                    keys[input] = PAD | PAD_AXIS | (std::abs(field.input_id) - 1) | (field.input_id < 0 ? PAD_BACK : 0);
                }
            }
        }
        return keys;
    }

    // Whose pictures a frame asks for: a player of this PC, from 0, or one of these.
    constexpr int ALL = -1;  // where all play at once: each one's, a few seconds each
    constexpr int SAME = -2; // whoever's they were: the computer's turn, or that of someone on another PC
    std::atomic<int> turn{ ALL };
    constexpr auto EACH = std::chrono::milliseconds(2500);

    // What a player of this PC has.
    struct Look {
        Pictures pictures = Pictures::Games;
        Keys keys{};
        bool operator==(const Look&) const = default;
    };

    std::vector<Look> looks_now() {
        size_t players = 1;
        if (wanted.load(std::memory_order_relaxed) == key_icons::Show::Auto && !recompinput::players::is_single_player_mode()) {
            players = std::clamp<size_t>(recompinput::players::get_number_of_assigned_players(), 1, 4);
        }
        std::vector<Look> looks(players);
        for (size_t i = 0; i < players; i++) {
            looks[i].pictures = pictures_shown(int(i));
            if (looks[i].pictures != Pictures::Games) {
                looks[i].keys = bound_keys(int(i), looks[i].pictures == Pictures::PlayStation);
            }
        }
        return looks;
    }

    struct Follower {
        std::mutex mutex;
        std::condition_variable changed;
        bool over = false;
        std::thread thread;

        void run() {
            bool watching = false;
            std::vector<Look> looks, last;
            std::vector<std::shared_ptr<const Set>> sets;
            size_t whose = 0;
            int games = 0;
            Font8 font8;
            const auto start = std::chrono::steady_clock::now();
            auto next_look = start;
            std::unique_lock lock(mutex);
            while (!changed.wait_for(lock, std::chrono::milliseconds(100), [this] { return over; })) {
                if (!watching) {
                    if (SDL_WasInit(SDL_INIT_VIDEO) == 0) {
                        continue;
                    }
                    SDL_AddEventWatch(watch, nullptr);
                    watching = true;
                    continue;
                }
                const auto time = std::chrono::steady_clock::now();
                if (time >= next_look) {
                    next_look = time + std::chrono::milliseconds(250);
                    // Twice the same before it is done: a press of the other device in passing changes nothing.
                    std::vector<Look> now = looks_now();
                    const int now_games = games == 7 ? games : games_here();
                    // Mario Party's ROM may be given to the program only later.
                    std::error_code error;
                    const bool letters = font8.buttons.empty() && std::filesystem::exists(combined_roms::stored_path(combined_roms::MP1), error);
                    if (now == last && (now != looks || now_games != games || letters)) {
                        if (letters) {
                            font8 = read_font();
                            if (font8.buttons.empty()) {
                                font8.buttons.emplace_back(); // not the game's: not again
                            }
                        }
                        looks = now, games = now_games;
                        sets = load(looks, font8);
                        whose = 0;
                    }
                    last = std::move(now);
                }
                if (sets.empty()) {
                    continue;
                }
                const int asked = turn.load(std::memory_order_relaxed);
                if (asked == ALL) {
                    whose = size_t((time - start) / EACH) % sets.size();
                } else if (asked >= 0 && size_t(asked) < sets.size()) {
                    whose = size_t(asked);
                }
                std::lock_guard shown(shown_mutex);
                shown_set = sets[whose];
            }
        }

        // The pictures of each player, all of them given to the renderer.
        static std::vector<std::shared_ptr<const Set>> load(const std::vector<Look>& looks, const Font8& font8) {
            std::vector<std::shared_ptr<const Set>> sets;
            std::vector<std::filesystem::path> folders;
            auto textures = std::make_shared<std::unordered_set<uint64_t>>();
            for (const Look& look : looks) {
                auto set = std::make_shared<Set>();
                if (look.pictures != Pictures::Games) {
                    const std::filesystem::path folder = pack_for(look.keys);
                    if (!folder.empty()) {
                        set->code = code_of(look.keys);
                        if (std::find(folders.begin(), folders.end(), folder) == folders.end()) {
                            folders.push_back(folder);
                        }
                        std::error_code error;
                        for (std::filesystem::directory_iterator at(folder, error), end; !error && at != end; at.increment(error)) {
                            if (at->path().extension() == ".dds") {
                                textures->insert(std::strtoull(at->path().stem().string().c_str(), nullptr, 16));
                            }
                        }
                    }
                    if (!font8.palette.empty()) {
                        set->written = write_keys(font8, look.keys, code_of(look.keys));
                    }
                }
                sets.push_back(std::move(set));
            }
            {
                std::lock_guard lock(shown_mutex);
                replaced = std::move(textures);
            }
            recompui::renderer::set_button_packs(folders);
            return sets;
        }

        ~Follower() {
            {
                std::lock_guard lock(mutex);
                over = true;
            }
            changed.notify_all();
            if (thread.joinable()) {
                thread.join();
            }
        }
    };
}

void key_icons::set(Show show) {
    wanted.store(show, std::memory_order_relaxed);
}

void key_icons::begin() {
    rt64_set_picture_editor(edit_picture);
    rt64_set_picture_chooser(choose_picture);
    static Follower follower;
    if (!follower.thread.joinable()) {
        follower.thread = std::thread([] { follower.run(); });
    }
}

void key_icons::frame(const uint8_t* rdram, int slot) {
    // MP3's memory, as src/combined.cpp's mp3 has it: every board is played in it.
    constexpr uint32_t OMOVL = 0x0CE200, PLAYERS = 0x0D1108, PLAYER_SIZE = 0x38, PORT = 0x02, STAT = 0x04, CURRENT = 0x0CD067;
    // Its overlays where one player has the turn: the boards, the Duel Maps, and the bank and the lamp of a board. Not the
    // opening, where all of them roll for the turn order, nor the party's end.
    const auto a_turn = [](int32_t overlay) {
        return (overlay >= 0x48 && overlay <= 0x4E) || (overlay >= 0x5B && overlay <= 0x61) || overlay == 0x50 || overlay == 0x52;
    };
    int now = ALL;
    int32_t overlay;
    std::memcpy(&overlay, rdram + OMOVL, sizeof overlay);
    if (slot == 0 && a_turn(overlay)) {
        const uint8_t whose = rdram[CURRENT ^ 3];
        if (whose < 4) {
            const uint32_t player = PLAYERS + whose * PLAYER_SIZE;
            const int port = rdram[(player + PORT) ^ 3];
            const bool computer = rdram[(player + STAT) ^ 3] & 1;
            netplay::Session* match = mp_netplay::playing() ? mp_netplay::session() : nullptr;
            now = computer || (match && match->port_seat(port) != match->seat()) ? SAME : match ? match->port_controller(port) : port;
        }
    }
    turn.store(now, std::memory_order_relaxed);
}
