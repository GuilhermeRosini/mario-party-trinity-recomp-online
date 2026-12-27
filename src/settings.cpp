// The program's own options on MP3's Graphics tab, for what a guest draws or the program adds that MP3 has no setting
// of: runtime-patches/config.patch calls combined_graphics_options from MP3's init_config, after Input Lag, where
// cmake/inject.cmake defines COMBINED_SETTINGS. A guest's own init_config, which adds its options, never runs here, so
// its switch is answered from here instead (tools/guest_settings.txt names it).
//
// See-Through Models: how Mario Party 2 draws a model it draws see-through (src/game/faded_models.cpp and
// src/game/crane_game_wash.cpp in lib/mario-party-2-recomp), with MP2's own wording, values and default. Smooth draws
// each pixel once, at the model's nearest surface; Original blends a surface over the one behind it, so overlaps, seams
// and edges show as light and dark lines (Crane Game's pipe under the beam's light). MP2 asks its switch,
// mp2_see_through_smooth, for each part it draws, so it is kept in an atomic the option's callback sets.
//
// Mini-Game Room Pictures: whether src/room_books.cpp takes and keeps the pictures in the Mini-Game Room's Mario Party 1
// and 2 books (On), and whether it shows those there are (On, Show Only). cmake/inject.cmake has it for the launchers
// too, in the same words.
//
// Costumes in Minigames: whether a party on a board with costumes keeps them on in its minigames (party_costumes in
// src/combined.cpp). Off, as the games themselves have it. Also in cmake/inject.cmake, and a setting an online match's
// players must share (src/online.cpp), as the models are in the game's memory.
//
// Costumes on MP1's Boards: whether a party on one of the six MP1 boards with a costume wears it (board_costume in
// src/boards.cpp). Off, nobody has one there, in the minigames neither. In the same places as Costumes in Minigames.
#include <atomic>
#include <string>
#include <vector>

#include "recompui/config.h"

namespace {
    enum class SeeThroughModels : uint32_t {
        Smooth,
        Original,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> see_through_models_options = {
        {SeeThroughModels::Smooth, "Smooth", "Smooth"},
        {SeeThroughModels::Original, "Original", "Original"},
    };
    const std::string see_through_models_option = "see_through_models";
    // MP2's default (its src/game/config.cpp). A first start has no graphics.json and calls no callback: it stands.
    constexpr SeeThroughModels see_through_models_default = SeeThroughModels::Smooth;
    std::atomic<bool> see_through_smooth{see_through_models_default == SeeThroughModels::Smooth};

    enum class RoomPictures : uint32_t {
        Off,
        ShowOnly,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> room_pictures_options = {
        {RoomPictures::Off, "Off", "Off"},
        {RoomPictures::ShowOnly, "ShowOnly", "Show Only"},
        {RoomPictures::On, "On", "On"},
    };
    const std::string room_pictures_option = "room_pictures";
    constexpr RoomPictures room_pictures_default = RoomPictures::On;
    std::atomic<RoomPictures> room_pictures{room_pictures_default};

    enum class MinigameCostumes : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> minigame_costumes_options = {
        {MinigameCostumes::Off, "Off", "Off"},
        {MinigameCostumes::On, "On", "On"},
    };
    const std::string minigame_costumes_option = "minigame_costumes";
    constexpr MinigameCostumes minigame_costumes_default = MinigameCostumes::Off;
    std::atomic<bool> minigame_costumes{minigame_costumes_default == MinigameCostumes::On};

    enum class Mp1BoardCostumes : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> mp1_board_costumes_options = {
        {Mp1BoardCostumes::Off, "Off", "Off"},
        {Mp1BoardCostumes::On, "On", "On"},
    };
    const std::string mp1_board_costumes_option = "mp1_board_costumes";
    constexpr Mp1BoardCostumes mp1_board_costumes_default = Mp1BoardCostumes::On;
    std::atomic<bool> mp1_board_costumes{mp1_board_costumes_default == Mp1BoardCostumes::On};
}

// MP2's switch (tools/guest_settings.txt): 1 when See-Through Models is Smooth.
extern "C" int mp2_see_through_smooth(void) {
    return see_through_smooth.load(std::memory_order_relaxed);
}

bool combined_room_pictures_taken() {
    return room_pictures.load(std::memory_order_relaxed) == RoomPictures::On;
}

bool combined_room_pictures_shown() {
    return room_pictures.load(std::memory_order_relaxed) != RoomPictures::Off;
}

bool combined_minigame_costumes_on() {
    return minigame_costumes.load(std::memory_order_relaxed);
}

bool combined_mp1_board_costumes_on() {
    return mp1_board_costumes.load(std::memory_order_relaxed);
}

void combined_graphics_options(recomp::config::Config& graphics) {
    graphics.add_enum_option(
        see_through_models_option,
        "See-Through Models",
        "How a model Mario Party 2 draws see-through is drawn, such as what stands under Crane Game's beam, and the "
        "light the beam casts on the pipe."
        "<br/>"
        "<b>Smooth:</b> each pixel shows the model's nearest surface, blended once. "
        "<b>Original:</b> as on the console, where its surfaces overlap, at its seams and edges, it is blended twice, "
        "which draws light and dark lines over it, at a higher resolution as wide as at the console's.",
        see_through_models_options,
        see_through_models_default
    );
    // Called on load too. The Graphics tab also calls it for a change it only previews, which is left out: the setting
    // acts on load and on Apply, as the stock options do.
    graphics.add_option_change_callback(see_through_models_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                see_through_smooth.store(
                    static_cast<SeeThroughModels>(std::get<uint32_t>(cur_value)) == SeeThroughModels::Smooth,
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        room_pictures_option,
        "Mini-Game Room Pictures",
        "The pictures in the Mini-Game Room's Mario Party 1 and Mario Party 2 books, which the game takes on this PC as "
        "you play each minigame."
        "<br/>"
        "<b>On:</b> pictures are taken, kept on this PC and shown, each play's in place of the last one's. "
        "<b>Show Only:</b> the pictures you already have are shown and stay as they are, and no new one is taken. "
        "<b>Off:</b> none is taken, saved or shown, and those books have only words. Pictures you already have are kept.",
        room_pictures_options,
        room_pictures_default
    );
    graphics.add_option_change_callback(room_pictures_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                room_pictures.store(static_cast<RoomPictures>(std::get<uint32_t>(cur_value)),
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        mp1_board_costumes_option,
        "Costumes on MP1's Boards",
        "What the players wear in a party on one of Mario Party 1's boards that has a costume: DK's Jungle Adventure, "
        "Yoshi's Tropical Island, Mario's Rainbow Castle, Wario's Battle Canyon, Eternal Star and Bowser's Magma "
        "Mountain."
        "<br/>"
        "<b>On:</b> a costume from Mario Party 2 that fits the board. "
        "<b>Off:</b> their usual clothes, as in Mario Party 1, in the minigames too. "
        "It changes the next time the board loads, such as after a minigame.",
        mp1_board_costumes_options,
        mp1_board_costumes_default
    );
    graphics.add_option_change_callback(mp1_board_costumes_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                mp1_board_costumes.store(
                    static_cast<Mp1BoardCostumes>(std::get<uint32_t>(cur_value)) == Mp1BoardCostumes::On,
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        minigame_costumes_option,
        "Costumes in Minigames",
        "What the players wear in the minigames of a party on one of Mario Party 2's boards with costumes: Western, "
        "Pirate, Horror, Space and Mystery Land."
        "<br/>"
        "<b>Off:</b> their usual clothes, as in Mario Party 2. "
        "<b>On:</b> the board's costume, in every game's minigames. A minigame that dresses the players itself still "
        "does. It changes from the next minigame on.",
        minigame_costumes_options,
        minigame_costumes_default
    );
    graphics.add_option_change_callback(minigame_costumes_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                minigame_costumes.store(
                    static_cast<MinigameCostumes>(std::get<uint32_t>(cur_value)) == MinigameCostumes::On,
                    std::memory_order_relaxed);
            }
        });
}
