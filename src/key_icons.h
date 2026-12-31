// The keyboard's keys, or a PlayStation controller's buttons, in place of the games' button pictures (key_icons.cpp).

#pragma once

#include <cstdint>

namespace key_icons {
    // Which pictures are shown (Button Icons on the General tab, settings.cpp).
    enum class Show {
        Auto,        // by what is played with: the keyboard, a PlayStation controller, or another, with the games' own
        Keyboard,    // always the keys
        Buttons,     // always the games' own pictures
        PlayStation, // always a PlayStation controller's
    };
    void set(Show show);

    // Starts what follows what is played with and its bindings. Once, as the program's options are made.
    void begin();

    // Each frame of a game: whose turn it is on a board, whose pictures are then shown where several play on this PC.
    // Reads the games' memory only.
    void frame(const uint8_t* rdram, int slot);
}
