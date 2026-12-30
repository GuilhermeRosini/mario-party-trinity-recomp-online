// The launcher's button that changes the menus' language (src/language_button.cpp).
#pragma once

#include "recompui/recompui.h" // before the next, which includes it and is included by it
#include "base/ui_launcher.h"

namespace language_button {
    // As the launcher is made, after update_page::add, which makes its container one the pad goes through.
    void add(recompui::LauncherMenu* menu);
}
