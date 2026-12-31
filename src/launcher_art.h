// The launcher's background and title, made on the player's PC from the three ROMs (src/launcher_art.cpp).
#pragma once

#include <cstdint>
#include <vector>

#include "mainfs.h"

namespace recompui {
    class LauncherMenu;
}

namespace launcher_art {
    struct Picture {
        int w = 0, h = 0;
        std::vector<uint8_t> rgba;
        bool empty() const { return rgba.empty(); }
    };

    // The background, 1920x1080, from each game's ROM. Empty if one isn't as expected.
    Picture background(const mainfs::Reader& mp1, const mainfs::Reader& mp2, const mainfs::Reader& mp3);

    // The title's logo, RGBA `w` x `h` as src/logos.cpp makes it, cut to what shows of it and `scale` times as large.
    Picture title(const std::vector<uint8_t>& logo, int w, int h, int scale);

    // Both on the launcher (src/launcher.cpp): the background, and the title's logo in place of the program's name, on the launcher once all three ROMs are stored: as
    // it opens, and as they are loaded. Until then the launcher keeps MP3's own.
    void show(recompui::LauncherMenu* menu);
    // The background's image, for a page over the launcher (src/online_theme.cpp).
    const char* background_name();
}
