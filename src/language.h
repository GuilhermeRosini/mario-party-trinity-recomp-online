// The menus' language: English, as they are written, or Brazilian Portuguese (src/portuguese.h). Every text of the
// program's own menus is shown through recompui's set_text, which asks of() for it (runtime-patches/language.patch), so
// no menu knows about languages and a change shows at once, in a menu that is open too.
//
// Only what is drawn changes: what the menus hold, save, compare and send stays in English, and so do the games' own
// texts in their memory, whose pictures are translated on their way to the screen (src/game_text.cpp). So players in one online room may each have their own language.
#pragma once

#include <string>
#include <string_view>

namespace language {
    enum class Tongue {
        English,
        Portuguese,
        OptionCount
    };
    // From the setting (src/settings.cpp), as it is loaded and as it changes.
    void set(Tongue tongue);
    Tongue now();
    // A menu's text in the language now chosen; the text itself where there is no translation of it.
    std::string of(std::string_view english);
    // A text of a player's (their name), which of() gives back as it is, whatever word it is.
    std::string as_is(const std::string& text);
    // An online page's button's text: "Start" there starts the match, and elsewhere is the controller's button's name.
    std::string to_do(const std::string& text);
}
