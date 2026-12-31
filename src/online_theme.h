// The look of Multiplayer Online's pages (the engine's src/netplay/menu.cpp, runtime-patches/netplay.patch): a party
// game's, over the launcher's picture. Every picture is drawn here by code; none is a game's own.
#pragma once

#include <functional>
#include <string>

#include "elements/ui_button.h"
#include "elements/ui_container.h"
#include "elements/ui_label.h"
#include "elements/ui_text_input.h"

namespace online_theme {
    // The other menus (the settings, the questions asked) in these pages' colours. From main(), before they are made.
    void colour_menus();
    enum class Picture { None, QuestionBlock, Pipe, Star, OneUp, Brick, Coin, Bot, Player1, Player2, Player3, Player4,
        Keyboard, Controller };
    enum class Colour { Red, Green, Blue, Yellow, Grey };

    // The launcher's picture behind the page, and black outlines on the page's texts.
    void dress(recompui::Element* page);
    // A title whose letters go through the four colours, each a little out of line.
    void title(recompui::Element* parent, const std::string& text);
    // A room's code, in plain letters: a U and a V must not be taken for one another.
    void code(recompui::Element* parent, const std::string& text);
    // The window the rest of a page is in.
    recompui::Element* window(recompui::Element* parent);
    recompui::Element* picture(recompui::Element* parent, Picture which, float size);
    recompui::Button* button(recompui::Element* parent, const std::string& text, Colour colour, Picture which,
                             std::function<void()> pressed);
    recompui::TextInput* input(recompui::Element* parent, const std::string& value, float width);

    // One player's card in a room: a mushroom in the player's colour (a bot's is a robot), the name, a tag under it
    // ("HOST"), and what goes on with the player, which the page changes.
    struct Card {
        recompui::Element* box = nullptr;
        recompui::Label* state = nullptr;
    };
    recompui::Element* cards(recompui::Element* parent);
    Card card(recompui::Element* cards, int seat, bool bot, const std::string& name, const std::string& tag,
              const std::string& state);
    // Any other card: its colour (grey for a place nobody has), picture and texts, as they are given.
    Card card(recompui::Element* cards, Colour colour, Picture which, const std::string& name, const std::string& tag,
              const std::string& state);
    // The state's colour: good is green, else yellow.
    void set_state(const Card& card, const std::string& state, bool good);
}
