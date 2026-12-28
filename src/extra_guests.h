#ifndef __EXTRA_GUESTS_H__
#define __EXTRA_GUESTS_H__

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// Party Extras' characters (Toad, Baby Bowser and Game Guy, MP3's src/game/extra_characters.h) for MP1 and MP2: their
// bodies and faces from MP3's ROM, and the movements either game has for Mario made over for them. combined.cpp puts the
// files after each game's ROM as it is loaded (extra_dirs, mp1_extra_dirs). Everything here is a file's data, decoded.
namespace extra_guests {
    using Bytes = std::vector<uint8_t>;
    constexpr int LOOKS = 6;  // mp3_extra::Extra
    constexpr int BODIES = 3; // those of one body in other colours share their movements
    enum class Game { MP1, MP2 };

    // What is needed of MP3's ROM: on MP3's thread, while its ROM is the one in place. The first call does it.
    void take(std::span<const uint8_t> mp3_rom);
    bool taken();

    int body_of(int look);
    const char* name(int look);

    // Movements of Mario's in `game` made over for the body, whose model there `mario` is. One that can't be is empty.
    std::vector<Bytes> movements(Game game, const Bytes& mario, const std::vector<Bytes>& motions, int body);

    // The model, with the names a game finds a part or a texture by: the head's and the body's meshes, and the face's
    // texture. An empty one stays the look's own. Textures' own names say the look: a game keeps one of each name, and
    // two colours of one body have the same in MP3.
    Bytes model(int look, const std::string& head, const std::string& body, const std::string& face);
    // The pictures of the face the games put on that texture: eyes that blink, or a mouth that speaks.
    const Bytes& face(int look, bool speaks);
}

#endif
