// The program's icon with the title screen's Mario and the others, and its shortcut (shortcut.h).
//
// That picture is MP3's, so no release has it, nor an icon made from it: this makes one on the player's PC, from their own
// ROM, once it is stored. It is the title as the program shows it: MP3's file 0x10/0, its picture, with src/logos.cpp's
// logo over it. The smallest sizes, where that is a blur, have Mario's and Luigi's faces alone.
//
// The window gets it as it opens. On Windows the .exe then gets it too, over icons/app.ico's. An ELF has no icon, so on
// Linux a .desktop file beside the program has it, and one among the desktop's applications, which is where the taskbar,
// and a Wayland window, find their icon.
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
            const mainfs::Reader read = mainfs::stored(rom);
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

    // One word of a shell's.
    std::string in_shell(std::string_view s) {
        std::string out = "'";
        for (char c : s) {
            out += c == '\'' ? std::string("'\\''") : std::string(1, c);
        }
        return out + "'";
    }

    // KDE's file manager starts the shortcut and leaves out what a folder's .hidden names, so there the folder shows one
    // way in. GNOME's opens a .desktop file as text: there the program stays in sight.
    void hide_program(const fs::path& dir) {
        std::error_code ec;
        const char* desktop = std::getenv("XDG_CURRENT_DESKTOP");
        const fs::path list = dir / ".hidden";
        if (desktop && std::strstr(desktop, "KDE") && !fs::exists(list, ec)) {
            write(list, program_file.filename().string() + "\n", false);
        }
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
        // The program where it was, or else beside the shortcut: the folder may have been moved, and the program be hidden
        // in it (below).
        const std::string script = "p=$0; [ -x \"$p\" ] || p=$(dirname \"$1\")/" + in_shell(program_file.filename().string()) +
            "; cd \"$(dirname \"$p\")\" && exec \"$p\"";
        const std::string entry = std::string("[Desktop Entry]\nType=Application\nName=") + NAME +
            "\nExec=sh -c " + value(in_quotes(script) + " " + in_quotes(at)) + " %k\nIcon=" + value(picture) +
            "\nTerminal=false\nCategories=Game;\nStartupWMClass=" MP_PROGRAM_ID "\n";
        const fs::path beside = dir / (std::string(NAME) + ".desktop");
        if (read(beside) == entry) {
            hide_program(dir);
            return;
        }
        if (!write(beside, entry, true)) {
            return;
        }
        hide_program(dir);
        const fs::path menu = applications();
        if (!menu.empty() && !fs::exists(dir / "portable.txt", ec)) {
            fs::create_directories(menu, ec);
            write(menu / MP_PROGRAM_ID ".desktop", entry, true);
        }
    }
#elif defined(_WIN32)
    // The picture's bytes in an .ico as tools/icon.py writes them: a header, the pixels from the bottom up, and an empty
    // mask. The same number of them for the same size.
    std::string icon_bytes(const Picture& p) {
        BITMAPINFOHEADER head{};
        head.biSize = sizeof(head);
        head.biWidth = p.w;
        head.biHeight = p.h * 2;
        head.biPlanes = 1;
        head.biBitCount = 32;
        std::string out(reinterpret_cast<const char*>(&head), sizeof(head));
        for (int y = p.h - 1; y >= 0; y--) {
            for (int x = 0; x < p.w; x++) {
                const uint8_t* q = &p.rgba[((size_t)y * p.w + x) * 4];
                for (int c : { 2, 1, 0, 3 }) {
                    out += char(q[c]);
                }
            }
        }
        out.append((size_t)(p.w + 31) / 32 * 4 * p.h, '\0');
        return out;
    }

    struct Change {
        size_t at; // in the file
        std::string was, now;
    };

    // Where in the program's file each size of its icon is, and what goes there. Empty if any isn't as tools/icon.py's.
    std::vector<Change> icon_changes(const Art& art) {
        HMODULE module = GetModuleHandleW(nullptr);
        std::vector<HRSRC> icons;
        EnumResourceNamesW(module, MAKEINTRESOURCEW(3), [](HMODULE m, LPCWSTR type, LPWSTR name, LONG_PTR to) -> BOOL { // RT_ICON
            reinterpret_cast<std::vector<HRSRC>*>(to)->push_back(FindResourceW(m, name, type));
            return TRUE;
        }, reinterpret_cast<LONG_PTR>(&icons));
        const char* base = reinterpret_cast<const char*>(module);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        std::vector<Change> out;
        for (HRSRC icon : icons) {
            const char* data = icon ? static_cast<const char*>(LockResource(LoadResource(module, icon))) : nullptr;
            const size_t size = icon ? SizeofResource(module, icon) : 0;
            BITMAPINFOHEADER head{};
            if (!data || size < sizeof(head)) {
                return {};
            }
            std::memcpy(&head, data, sizeof(head));
            if (head.biSize != sizeof(head) || head.biBitCount != 32 || head.biWidth < 16 || head.biWidth > 256 ||
                head.biHeight != head.biWidth * 2) {
                return {};
            }
            const Picture picture = art.icon(head.biWidth, head.biWidth <= 48);
            std::string now = picture.rgba.empty() ? std::string() : icon_bytes(picture);
            if (now.size() != size) {
                return {};
            }
            const size_t rva = size_t(data - base);
            const IMAGE_SECTION_HEADER* section = IMAGE_FIRST_SECTION(nt);
            size_t at = 0;
            for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
                if (rva >= section->VirtualAddress && rva + size <= (size_t)section->VirtualAddress + section->SizeOfRawData) {
                    at = rva - section->VirtualAddress + section->PointerToRawData;
                }
            }
            if (at == 0) {
                return {};
            }
            out.push_back({ at, std::string(data, size), std::move(now) });
        }
        return out;
    }

    // The .exe's own icon. A running program's file can't be written, but it can be renamed: a copy with the icon takes
    // its place, and the one that runs is deleted at the next start. The icon's bytes alone differ, one for one.
    void make_shortcut() {
        std::error_code ec;
        fs::path aside = program_file, old = program_file;
        aside += ".icon";
        old += ".old-icon";
        fs::remove(old, ec);
        const Art art(rom_file());
        const std::vector<Change> changes = art.empty() ? std::vector<Change>{} : icon_changes(art);
        if (changes.empty()) {
            return;
        }
        if (std::any_of(changes.begin(), changes.end(), [](const Change& c) { return c.was != c.now; })) {
            // Fails where the folder can't be written, or another copy of the program is at it.
            if (!CopyFileW(program_file.c_str(), aside.c_str(), TRUE)) {
                return;
            }
            bool good = true;
            {
                std::fstream file(aside, std::ios::binary | std::ios::in | std::ios::out);
                for (const Change& c : changes) {
                    std::string there(c.was.size(), '\0');
                    file.seekg(std::streamoff(c.at));
                    file.read(there.data(), std::streamsize(there.size()));
                    if (!file || there != c.was) { // the file isn't the one that runs, or has the icon already
                        good = false;
                        break;
                    }
                    file.seekp(std::streamoff(c.at));
                    file.write(c.now.data(), std::streamsize(c.now.size()));
                }
                file.close();
                good = good && !file.fail();
            }
            if (!good || !MoveFileExW(program_file.c_str(), old.c_str(), 0)) {
                fs::remove(aside, ec);
                return;
            }
            if (!MoveFileExW(aside.c_str(), program_file.c_str(), 0)) {
                MoveFileExW(old.c_str(), program_file.c_str(), 0);
                fs::remove(aside, ec);
                return;
            }
            SetFileAttributesW(old.c_str(), FILE_ATTRIBUTE_HIDDEN);
            SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATHW, program_file.c_str(), nullptr);
            SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); // Explorer keeps an icon it has seen
        }
        // v0.9.10's shortcut, which had the icon before the program did.
        fs::remove(program_file.parent_path() / (std::string(NAME) + ".lnk"), ec);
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
