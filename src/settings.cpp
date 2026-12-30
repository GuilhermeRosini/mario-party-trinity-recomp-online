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
// Costumes on Boards: whether a party on one of the MP1 or MP3 boards with a costume wears it (board_costume and
// own_board_costume in src/boards.cpp). Off, nobody has one there, in the minigames neither. In the same places as
// Costumes in Minigames.
//
// Check for Updates, on the General tab (combined_general_options, called there as the Graphics tab's are): whether the
// launcher looks for a newer version as the program starts (src/update_page.cpp). Not there when another launcher
// started the program, which updates it itself.
//
// Button Icons, there too: whether the games' button pictures are the keyboard's keys or a PlayStation controller's
// buttons (src/key_icons.cpp). Also in
// cmake/inject.cmake.
//
// Language, there too, first of the program's own: the menus' (src/language.h). The launcher has a button for it as well
// (src/language_button.cpp). Also in cmake/inject.cmake.
#include <atomic>
#include <cstdlib>
#include <string>
#include <vector>

#include "recompinput/recompinput.h"
#include "recompinput/input_mapping.h"
#include "recompui/config.h"

#include "key_icons.h"
#include "language.h"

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

    enum class BoardCostumes : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> board_costumes_options = {
        {BoardCostumes::Off, "Off", "Off"},
        {BoardCostumes::On, "On", "On"},
    };
    const std::string board_costumes_option = "board_costumes";
    constexpr BoardCostumes board_costumes_default = BoardCostumes::On;
    std::atomic<bool> board_costumes{board_costumes_default == BoardCostumes::On};

    enum class CheckForUpdates : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> check_for_updates_options = {
        {CheckForUpdates::Off, "Off", "Off"},
        {CheckForUpdates::On, "On", "On"},
    };
    const std::string check_for_updates_option = "check_for_updates";
    constexpr CheckForUpdates check_for_updates_default = CheckForUpdates::On;
    std::atomic<bool> check_for_updates{check_for_updates_default == CheckForUpdates::On};

    const std::vector<recomp::config::ConfigOptionEnumOption> button_icons_options = {
        {key_icons::Show::Auto, "Auto", "Auto"},
        {key_icons::Show::Keyboard, "Keyboard", "Keyboard"},
        {key_icons::Show::PlayStation, "PlayStation", "PlayStation"},
        {key_icons::Show::Buttons, "N64", "N64"},
    };
    const std::string button_icons_option = "button_icons";

    // Each in its own language, whichever the menus are in. In capitals, as an option's value is shown (portuguese.h).
    const std::vector<recomp::config::ConfigOptionEnumOption> language_options = {
        {language::Tongue::English, "English", "English"},
        {language::Tongue::Portuguese, "Portuguese", "PORTUGUÊS (BRASIL)"},
    };
    const std::string language_option = "language";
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

bool combined_board_costumes_on() {
    return board_costumes.load(std::memory_order_relaxed);
}

bool combined_check_for_updates() {
    return check_for_updates.load(std::memory_order_relaxed);
}

void combined_general_options(recomp::config::Config& general) {
    general.add_enum_option(
        language_option,
        "Language",
        "The language of this program's menus and of what the three games say in their message boxes."
        "<br/>"
        "Names (characters, items, boards, minigames) and what is drawn as a picture stay in English. In an online room, "
        "each player may have their own language.",
        language_options,
        language::Tongue::English
    );
    language::set(language::Tongue::English); // a first start loads no file, and calls no callback
    general.add_option_change_callback(language_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                language::set(static_cast<language::Tongue>(std::get<uint32_t>(cur_value)));
            }
        });
    const char* launcher = std::getenv("RECOMPLAUNCHER_DATA");
    general.add_enum_option(
        check_for_updates_option,
        "Check for Updates",
        "Whether the program looks for a newer version of itself on GitHub each time it starts."
        "<br/>"
        "<b>On:</b> it looks, and the launcher says so when there is one. Nothing is downloaded until you choose to "
        "update. "
        "<b>Off:</b> it only looks when you open What's New in the launcher.",
        check_for_updates_options,
        check_for_updates_default,
        launcher && *launcher
    );
    general.add_option_change_callback(check_for_updates_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                check_for_updates.store(
                    static_cast<CheckForUpdates>(std::get<uint32_t>(cur_value)) == CheckForUpdates::On,
                    std::memory_order_relaxed);
            }
        });
    general.add_enum_option(
        button_icons_option,
        "Button Icons",
        "The small pictures of buttons in the games' texts and instructions."
        "<br/>"
        "<b>Auto:</b> what you play with, as the Controls tab has it: your keyboard's keys, a PlayStation controller's "
        "buttons, or the Nintendo 64's buttons with any other controller. "
        "<b>Keyboard:</b> always the keys. "
        "<b>PlayStation:</b> always a PlayStation controller's buttons, for one that Steam or another program shows the "
        "game as an Xbox one. "
        "<b>N64:</b> always the Nintendo 64's buttons.",
        button_icons_options,
        key_icons::Show::Auto
    );
    general.add_option_change_callback(button_icons_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                key_icons::set(static_cast<key_icons::Show>(std::get<uint32_t>(cur_value)));
            }
        });
    key_icons::begin();
    // The left face button (a PlayStation controller's Square) is the games' B too, beside the engine's right one: it is
    // where B sits on the Nintendo 64's own controller, left of A, and where emulators put it. It was a second C Right,
    // which the right stick has, as it has the other three. After the engine's own (default_controls.cpp), before the
    // profiles load with them.
    using recompinput::GameInput;
    using recompinput::InputField;
    recompinput::set_default_mapping_for_controller(GameInput::B,
        { InputField::controller_digital(SDL_CONTROLLER_BUTTON_X), InputField::controller_digital(SDL_CONTROLLER_BUTTON_B) });
    recompinput::set_default_mapping_for_controller(GameInput::C_RIGHT,
        { InputField::controller_analog(SDL_CONTROLLER_AXIS_RIGHTX, true) });
    // R is the right shoulder button (R1), as L is the left one (L1): the pages' tabs are gone through with the two. The
    // right trigger, the engine's own R, still is one.
    recompinput::set_default_mapping_for_controller(GameInput::R,
        { InputField::controller_digital(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER),
          InputField::controller_analog(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, true) });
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
        board_costumes_option,
        "Costumes on Boards",
        "What the players wear in a party on Mario Party 1's and 3's boards."
        "<br/>"
        "<b>On:</b> a costume from Mario Party 2 on the boards that one fits, such as pirates on Yoshi's Tropical "
        "Island and Deep Bloober Sea. "
        "<b>Off:</b> their usual clothes, as in those games, in the minigames too. "
        "It changes the next time the board loads, such as after a minigame. Mario Party 2's own boards with costumes "
        "always have them.",
        board_costumes_options,
        board_costumes_default
    );
    graphics.add_option_change_callback(board_costumes_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                board_costumes.store(
                    static_cast<BoardCostumes>(std::get<uint32_t>(cur_value)) == BoardCostumes::On,
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        minigame_costumes_option,
        "Costumes in Minigames",
        "What the players wear in the minigames of a party, where they wear an outfit from the coin bank or the "
        "board has costumes: five of Mario Party 2's, and those of Mario Party 1's and 3's that Costumes on "
        "Boards dresses."
        "<br/>"
        "<b>Off:</b> their usual clothes, as in Mario Party 2. "
        "<b>On:</b> what they wear on the board, in every game's minigames. A minigame that dresses the players itself still "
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
