// The program's shortcut on Linux (shortcut.h).
//
// A file manager shows an ELF program as a plain sheet, whatever is in it: the icon comes from a .desktop file, and that
// needs whole paths, which a release's archive can't know. So the program makes it as it starts, twice: beside itself,
// and among the desktop's applications, which is also where a Wayland desktop finds the window's icon.
//
// It is made where the folder has none, or one for another place (the folder was moved), and otherwise left alone: an
// entry taken out of the applications stays out. With portable.txt nothing is written outside the folder.
#include "shortcut.h"

#if defined(__linux__)
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

#include "icon_bytes.h"

#ifndef MP_PROGRAM_ID
#define MP_PROGRAM_ID "MarioPartyTrinityOnline"
#endif

namespace fs = std::filesystem;

namespace {
    constexpr const char* NAME = "Mario Party Trinity Online";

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

    fs::path applications() {
        const char* data = std::getenv("XDG_DATA_HOME");
        if (data && data[0] == '/') {
            return fs::path(data) / "applications";
        }
        const char* home = std::getenv("HOME");
        return home && home[0] == '/' ? fs::path(home) / ".local/share/applications" : fs::path();
    }
}

void shortcut::make(const fs::path& program) {
    const fs::path dir = program.parent_path();
    const std::string at = program.string();
    for (char c : at) {
        if ((unsigned char)c < 0x20) { // a .desktop file has no way to write it
            return;
        }
    }
    const fs::path icon = dir / "assets" / "icon.png";
    const std::string_view picture(reinterpret_cast<const char*>(icon_bytes), icon_bytes_size);
    if (read(icon) != picture && !write(icon, picture, false)) {
        return; // a folder that can't be written to
    }
    const std::string entry = std::string("[Desktop Entry]\nType=Application\nName=") + NAME +
        "\nExec=" + value(in_quotes(at)) + "\nPath=" + value(dir.string()) + "\nIcon=" + value(icon.string()) +
        "\nTerminal=false\nCategories=Game;\nStartupWMClass=" MP_PROGRAM_ID "\n";
    const fs::path beside = dir / (std::string(NAME) + ".desktop");
    if (read(beside) == entry || !write(beside, entry, true)) {
        return;
    }
    std::error_code ec;
    const fs::path menu = applications();
    if (!menu.empty() && !fs::exists(dir / "portable.txt", ec)) {
        fs::create_directories(menu, ec);
        write(menu / MP_PROGRAM_ID ".desktop", entry, true);
    }
}
#else
void shortcut::make(const std::filesystem::path&) {}
#endif
