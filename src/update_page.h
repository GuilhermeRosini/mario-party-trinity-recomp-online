// The launcher's button for a newer version and for what is new in each, and the page it opens (src/update_page.cpp).
#pragma once

#include "recompui/recompui.h" // before the next, which includes it and is included by it
#include "base/ui_launcher.h"

namespace update_page {
    // As the launcher is made.
    void add(recompui::LauncherMenu* menu);
    // From the launcher's frame callback.
    void tick();
}
