// Who plays on this PC: a page where each person presses a key, or a button of their controller, to join, the first
// player 1. The Multiplayer Online page (the engine's src/netplay/menu.cpp, runtime-patches/netplay.patch) shows it, for
// a room and for a party on one PC alike. What it gives is recompinput's own player assignment, the one the Controls
// tab's Assign players makes.
#pragma once

#include <string>

namespace recompui {
    class Element;
}

namespace local_players {
    enum class Answer { None, Done, Back };

    // The page, into the online page's body: nobody has joined yet. `done` is its green button's text.
    void build(recompui::Element* body, const std::string& done);
    // Once a UI frame while it shows. Done: whoever joined are the PC's players now.
    Answer tick();
    // The page goes without an answer (its room closed): the players stay who they were.
    void leave();

    // How many people play on this PC: 1 until players are assigned, as the keyboard and a controller are both player 1.
    int count();
    // Back to that, for one person alone, unless the players were assigned in the Controls tab.
    void forget_page();

    // The players, kept for a match that is come back to in a new run of the program: a file in the settings folder.
    void save();
    // False while one of their devices isn't there (yet), which leaves everything as it was.
    bool restore();
}
