// The mouse in the games' own menus (src/menu_mouse.cpp).
#pragma once

#include <cstdint>

namespace menu_mouse {
    // Once, before a game runs: the mouse's events are listened to from then on.
    void begin();
    // From a game's pad flush, once a frame: what the mouse does in the menu on the screen.
    void frame(const uint8_t* rdram, int slot);
}
