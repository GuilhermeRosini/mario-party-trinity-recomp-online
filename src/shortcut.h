// The program's shortcut on Linux, where a program's own file can't show an icon (src/shortcut.cpp).
#pragma once

#include <filesystem>

namespace shortcut {
    // For a release's own folder, with the program in it. Does nothing on Windows, whose .exe has the icon.
    void make(const std::filesystem::path& program);
}
