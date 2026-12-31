// The program's icon with the title screen's Mario and the others, and its shortcut (shortcut.h).
//
// That picture is MP3's, so no release has it, nor an icon made from it: this makes one on the player's PC, from their own
// ROM, once it is stored. It is the title as the program shows it: MP3's file 0x10/0, its picture, with src/logos.cpp's
// logo over it. The smallest sizes, where that is a blur, have Mario's and Luigi's faces alone.
//
// The window gets it as it opens. A program's own file can't: an ELF has no icon, and the .exe's is icons/app.ico, the
// same in every copy. So a shortcut has it, beside the program: a .desktop file on Linux, a .lnk on Windows. On Linux
// one also goes among the desktop's applications, which is where the taskbar, and a Wayland window, find their icon.
//
// On Linux the shortcut is made where the folder has none, or one for another place (the folder was moved), and
// otherwise left alone: an entry taken out of the applications stays out. With portable.txt nothing is written outside
// the folder.
#include "shortcut.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <SDL.h>

#include "librecomp/game.hpp"
#include "mainfs.h"
#include "miniz.h"
#include "roms.h"

#define STB_IMAGE_RESIZE_STATIC
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb/stb_image_resize2.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#endif

#ifndef MP_PROGRAM_ID
#define MP_PROGRAM_ID "MarioPartyTrinityOnline"
#endif

namespace fs = std::filesystem;

// src/logos.cpp's: the title's logo, RGBA, from MP3's ROM. Empty if it can't be read.
std::vector<uint8_t> combined_title_logo_of(const mainfs::Reader& mp3, int& w, int& h);

namespace {
    constexpr const char* NAME = "Mario Party Trinity Online";
    fs::path program_file;

    struct Picture {
        int w = 0, h = 0;
        std::vector<uint8_t> rgba;
    };

    // Part of `from`, `w` x `h` at (x, y), as a picture of `to_w` x `to_h`.
    Picture resized(const Picture& from, int x, int y, int w, int h, int to_w, int to_h) {
        Picture out{ to_w, to_h, std::vector<uint8_t>((size_t)to_w * to_h * 4) };
        if (!stbir_resize_uint8_linear(&from.rgba[((size_t)y * from.w + x) * 4], w, h, from.w * 4, out.rgba.data(), to_w, to_h,
                to_w * 4, STBIR_RGBA)) {
            return {};
        }
        return out;
    }

    // The title's picture and its logo, cut to what shows.
    struct Art {
        Picture title, logo;

        explicit Art(const fs::path& rom) {
            const mainfs::Reader read = [&rom](size_t at, size_t n) {
                std::vector<uint8_t> out(n);
                std::ifstream in(rom, std::ios::binary);
                in.seekg(std::streamoff(at));
                in.read(reinterpret_cast<char*>(out.data()), std::streamsize(n));
                out.resize(size_t(std::max<std::streamsize>(in.gcount(), 0)));
                return out;
            };
            constexpr uint32_t MP3_FS = 0x557E20;
            constexpr int W = 320, H = 240;
            const std::vector<uint8_t> file = mainfs::file(read, MP3_FS, 0x10, 0);
            const size_t at = mainfs::be32(file, 0x20);
            // A sprite file's one image (src/logos.cpp's sprite_image), 320x240 in RGBA5551.
            if (file.size() < 0x24 || mainfs::be32(file, 0x14) != (W << 16 | H) || (mainfs::be32(file, 0x18) >> 16) != 0x10 ||
                at + (size_t)W * H * 2 > file.size()) {
                return;
            }
            Picture whole;
            whole.rgba = combined_title_logo_of(read, whole.w, whole.h);
            int x0 = whole.w, y0 = whole.h, x1 = -1, y1 = -1;
            for (int y = 0; y < whole.h; y++) {
                for (int x = 0; x < whole.w; x++) {
                    if (whole.rgba[((size_t)y * whole.w + x) * 4 + 3] >= 16) {
                        x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
                    }
                }
            }
            if (x1 < 0) {
                return;
            }
            logo = resized(whole, x0, y0, x1 - x0 + 1, y1 - y0 + 1, x1 - x0 + 1, y1 - y0 + 1);
            title = { W, H, std::vector<uint8_t>((size_t)W * H * 4, 0xFF) };
            for (size_t i = 0; i < (size_t)W * H; i++) {
                const int v = file[at + i * 2] << 8 | file[at + i * 2 + 1];
                for (int c = 0; c < 3; c++) {
                    const int five = (v >> (11 - c * 5)) & 0x1F;
                    title.rgba[i * 4 + c] = (uint8_t)(five << 3 | five >> 2);
                }
            }
        }

        bool empty() const { return title.rgba.empty() || logo.rgba.empty(); }

        // The icon, `size` pixels a side, a tile with round corners and a dark edge. `faces`: Mario's and Luigi's alone.
        Picture icon(int size, bool faces) const {
            Picture out = faces ? resized(title, 118, 103, 100, 100, size, size) : resized(title, 72, 32, 176, 176, size, size);
            if (out.rgba.empty()) {
                return {};
            }
            if (!faces) {
                const int w = size * 9 / 10, h = std::max(1, w * logo.h / logo.w), left = (size - w) / 2, top = size * 5 / 100;
                const Picture over = resized(logo, 0, 0, logo.w, logo.h, w, h);
                for (int y = 0; y < over.h && top + y < size; y++) {
                    for (int x = 0; x < w; x++) {
                        const uint8_t* p = &over.rgba[((size_t)y * w + x) * 4];
                        blend(&out.rgba[((size_t)(top + y) * size + left + x) * 4], p, p[3] / 255.0f);
                    }
                }
            }
            const uint8_t edge[3] = { 11, 22, 64 };
            const float half = size / 2.0f, margin = size * 0.01f, round = size * 0.18f, line = std::max(size * 0.03f, 1.0f);
            for (int y = 0; y < size; y++) {
                for (int x = 0; x < size; x++) {
                    // How far past the tile's edge the pixel's middle is.
                    const float dx = std::abs(x + 0.5f - half) - (half - margin - round);
                    const float dy = std::abs(y + 0.5f - half) - (half - margin - round);
                    const float past = std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - round;
                    uint8_t* p = &out.rgba[((size_t)y * size + x) * 4];
                    blend(p, edge, std::clamp(0.5f + past + line, 0.0f, 1.0f));
                    p[3] = (uint8_t)std::lround(std::clamp(0.5f - past, 0.0f, 1.0f) * 255);
                }
            }
            return out;
        }

        static void blend(uint8_t* under, const uint8_t* over, float cover) {
            for (int c = 0; c < 3; c++) {
                under[c] = (uint8_t)std::lround(under[c] + (over[c] - under[c]) * cover);
            }
        }
    };

    std::string png(const Picture& picture) {
        size_t size = 0;
        void* data = picture.rgba.empty() ? nullptr :
            tdefl_write_image_to_png_file_in_memory(picture.rgba.data(), picture.w, picture.h, 4, &size);
        std::string out(static_cast<const char*>(data), data ? size : 0);
        mz_free(data);
        return out;
    }

    std::string read(const fs::path& file) {
        std::ifstream in(file, std::ios::binary);
        return { std::istreambuf_iterator<char>(in), {} };
    }

    // Written aside and then renamed, so that a half-written one is never read.
    bool write(const fs::path& file, std::string_view bytes, bool runs) {
        std::error_code ec;
        fs::path aside = file;
        aside += ".new";
        {
            std::ofstream out(aside, std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), std::streamsize(bytes.size()));
            out.close();
            if (!out) {
                fs::remove(aside, ec);
                return false;
            }
        }
        if (runs) { // KDE and GNOME ask about one that isn't, or don't start it
            fs::permissions(aside, fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec,
                fs::perm_options::add, ec);
        }
        fs::rename(aside, file, ec);
        if (ec) {
            std::error_code gone;
            fs::remove(aside, gone);
            return false;
        }
        return true;
    }

    fs::path rom_file() {
        return combined_roms::stored_path(combined_roms::MP3);
    }

#if defined(__linux__)
    // A value of a .desktop file: its backslashes are doubled.
    std::string value(std::string_view s) {
        std::string out;
        for (char c : s) {
            out += c;
            if (c == '\\') {
                out += c;
            }
        }
        return out;
    }

    // One argument of Exec, in quotes, before value().
    std::string in_quotes(std::string_view s) {
        std::string out = "\"";
        for (char c : s) {
            if (c == '"' || c == '`' || c == '$' || c == '\\') {
                out += '\\';
            } else if (c == '%') {
                out += '%';
            }
            out += c;
        }
        return out + '"';
    }

    fs::path applications() {
        const char* data = std::getenv("XDG_DATA_HOME");
        if (data && data[0] == '/') {
            return fs::path(data) / "applications";
        }
        const char* home = std::getenv("HOME");
        return home && home[0] == '/' ? fs::path(home) / ".local/share/applications" : fs::path();
    }

    void make_shortcut() {
        std::error_code ec;
        const fs::path dir = program_file.parent_path(), icon = fs::absolute(recomp::get_config_path() / "icon.png", ec);
        const std::string at = program_file.string(), picture = icon.string();
        for (char c : at + picture) {
            if ((unsigned char)c < 0x20) { // a .desktop file has no way to write it
                return;
            }
        }
        if (!fs::exists(icon, ec)) {
            const Art art(rom_file());
            if (art.empty() || !write(icon, png(art.icon(512, false)), false)) {
                return;
            }
        }
        const std::string entry = std::string("[Desktop Entry]\nType=Application\nName=") + NAME +
            "\nExec=" + value(in_quotes(at)) + "\nPath=" + value(dir.string()) + "\nIcon=" + value(picture) +
            "\nTerminal=false\nCategories=Game;\nStartupWMClass=" MP_PROGRAM_ID "\n";
        const fs::path beside = dir / (std::string(NAME) + ".desktop");
        if (read(beside) == entry || !write(beside, entry, true)) {
            return;
        }
        const fs::path menu = applications();
        if (!menu.empty() && !fs::exists(dir / "portable.txt", ec)) {
            fs::create_directories(menu, ec);
            write(menu / MP_PROGRAM_ID ".desktop", entry, true);
        }
    }
#elif defined(_WIN32)
    // An .ico of every size Explorer asks for, each a PNG.
    std::string ico(const Art& art) {
        constexpr int SIZES[] = { 16, 24, 32, 48, 64, 128, 256 };
        std::string head, body;
        const auto number = [&head](uint32_t v, int bytes) {
            for (int i = 0; i < bytes; i++) {
                head += char(v >> (8 * i));
            }
        };
        number(0, 2), number(1, 2), number((uint32_t)std::size(SIZES), 2);
        for (int size : SIZES) {
            const std::string image = png(art.icon(size, size <= 48));
            if (image.empty()) {
                return {};
            }
            number(size & 0xFF, 1), number(size & 0xFF, 1), number(0, 2), number(1, 2), number(32, 2);
            number((uint32_t)image.size(), 4), number(uint32_t(6 + 16 * std::size(SIZES) + body.size()), 4);
            body += image;
        }
        return head + body;
    }

    void make_shortcut() {
        std::error_code ec;
        const fs::path dir = program_file.parent_path(), icon = fs::absolute(recomp::get_config_path() / "icon.ico", ec);
        if (!fs::exists(icon, ec)) {
            const Art art(rom_file());
            const std::string bytes = art.empty() ? std::string() : ico(art);
            if (bytes.empty() || !write(icon, bytes, false)) {
                return;
            }
        }
        const fs::path beside = dir / (std::string(NAME) + ".lnk");
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        IShellLinkW* link = nullptr;
        if (SUCCEEDED(CoCreateInstance(__uuidof(ShellLink), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IShellLinkW),
                reinterpret_cast<void**>(&link)))) {
            IPersistFile* file = nullptr;
            if (SUCCEEDED(link->QueryInterface(__uuidof(IPersistFile), reinterpret_cast<void**>(&file)))) {
                link->SetPath(program_file.c_str());
                link->SetWorkingDirectory(dir.c_str());
                link->SetIconLocation(icon.c_str(), 0);
                file->Save(beside.c_str(), TRUE);
                file->Release();
            }
            link->Release();
        }
        if (SUCCEEDED(com)) {
            CoUninitialize();
        }
    }
#else
    void make_shortcut() {}
#endif
}

void shortcut::program(const fs::path& file) {
    program_file = file;
}

void shortcut::make() {
    std::error_code ec;
    if (!program_file.empty() && fs::exists(rom_file(), ec)) {
        make_shortcut();
    }
}

// The window, just opened (runtime-patches/launcher.patch). Without the ROM it keeps the icon it has.
void combined_window_icon(SDL_Window* window) {
    std::error_code ec;
    if (!fs::exists(rom_file(), ec)) {
        return;
    }
    const Art art(rom_file());
    Picture icon = art.empty() ? Picture{} : art.icon(128, true);
    if (!icon.rgba.empty()) {
        if (SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(icon.rgba.data(), icon.w, icon.h, 32, icon.w * 4,
                SDL_PIXELFORMAT_RGBA32)) {
            SDL_SetWindowIcon(window, surface);
            SDL_FreeSurface(surface);
        }
    }
    shortcut::make();
}
