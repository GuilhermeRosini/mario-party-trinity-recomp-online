// The three games' own texts in Brazilian Portuguese, while the language is Portuguese (src/language.h): what a message
// box shows is a picture the game writes letter by letter, and only as that picture is drawn is it another one, written
// here in the game's own letters. The games' memory keeps the English text, its picture and its pace, so online every
// copy stays the same whatever language each player has.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace game_text {
    // A message box's picture in Portuguese, as it is in a game's memory from `address` on.
    struct Picture {
        uint32_t address = 0;
        uint32_t pitch = 0;  // a row's bytes
        bool byte_a_pixel = false; // or half of one
        std::vector<uint8_t> pixels;
    };
    // The one that has `address` in it, null for none: what a game's memory has there is drawn as it is.
    std::shared_ptr<const Picture> picture(const uint8_t* rdram, uint32_t address);
}
