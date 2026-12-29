// The keyboard's keys in place of the games' button pictures (key_icons.cpp).

#pragma once

namespace key_icons {
    // When the keys are shown (Button Icons on the General tab, settings.cpp).
    enum class Show {
        Auto,     // while the keyboard is what is played with
        Keyboard, // always
        Buttons,  // never: the games' own pictures
    };
    void set(Show show);

    // Starts what follows the keyboard and its bindings. Once, as the program's options are made.
    void begin();
}
