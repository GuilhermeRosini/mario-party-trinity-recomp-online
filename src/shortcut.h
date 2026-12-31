// The program's icon with the title screen's Mario and the others, and its shortcut (src/shortcut.cpp).
#pragma once

#include <filesystem>

namespace shortcut {
    // Where a shortcut goes to: a release's own program, in its folder (src/updater.cpp tells). None is made otherwise.
    void program(const std::filesystem::path& file);
    // Makes the icon and the shortcut, once MP3's ROM is stored: as the window opens, and as the ROM is loaded.
    void make();
}
