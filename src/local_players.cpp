// Who plays on this PC (local_players.h).
#include "local_players.h"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

#include "SDL.h"

#include "librecomp/game.hpp"
#include "recompinput/input_state.h"
#include "recompinput/players.h"
#include "recompinput/profiles.h"
#include "recompui/recompui.h"

#include "online_theme.h"

namespace {
    using namespace recompui;
    using online_theme::Colour;
    using online_theme::Picture;

    constexpr size_t MOST = 4;
    // A press that joins someone also reaches the button in focus, as any press in a menu does, before or after it is
    // seen here. So a button waits this long, and does nothing if somebody joined meanwhile.
    constexpr uint32_t SETTLE_MS = 250;

    struct Person {
        bool keyboard = false;
        SDL_JoystickID controller = -1;
        bool operator==(const Person& other) const {
            return keyboard == other.keyboard && (keyboard || controller == other.controller);
        }
    };

    // Whoever has joined: from SDL's events, on the thread that has them, and read by the page's.
    std::mutex mutex;
    std::vector<Person> joined;
    uint32_t joined_at = 0;
    std::atomic<bool> open = false;

    enum class Press { None, Done, Again, Back };
    struct {
        Element* cards = nullptr;
        Button* done = nullptr;
        size_t shown = SIZE_MAX; // how many the cards show
        Press press = Press::None;
        uint32_t pressed_at = 0;
        // When the green button takes the focus, 0 for no more: after a press that joined someone has moved it about, and
        // never while the button is off, which can't have it.
        uint32_t focus_at = 0;
    } page;
    bool from_page = false; // the players now assigned are this page's

    void join(Person person) {
        std::lock_guard lock(mutex);
        if (joined.size() < MOST && std::find(joined.begin(), joined.end(), person) == joined.end()) {
            joined.push_back(person);
            joined_at = SDL_GetTicks();
        }
    }

    int watch(void*, SDL_Event* event) {
        if (!open.load(std::memory_order_relaxed)) {
            return 1;
        }
        switch (event->type) {
        case SDL_KEYDOWN:
            if (event->key.repeat != 0) {
                break; // held since before, as the Enter that pressed Start over
            }
            switch (event->key.keysym.scancode) {
            // The menu's own keys, and those that are the system's.
            case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_F11: case SDL_SCANCODE_TAB:
            case SDL_SCANCODE_UP: case SDL_SCANCODE_DOWN: case SDL_SCANCODE_LEFT: case SDL_SCANCODE_RIGHT:
            case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: case SDL_SCANCODE_LGUI: case SDL_SCANCODE_RGUI:
            case SDL_SCANCODE_PRINTSCREEN: case SDL_SCANCODE_MUTE: case SDL_SCANCODE_VOLUMEUP: case SDL_SCANCODE_VOLUMEDOWN:
                break;
            default:
                if ((event->key.keysym.mod & (KMOD_ALT | KMOD_GUI)) == 0) {
                    join({ .keyboard = true });
                }
            }
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            join({ .controller = event->cbutton.which });
            break;
        case SDL_CONTROLLERDEVICEREMOVED: {
            std::lock_guard lock(mutex);
            std::erase(joined, Person{ .controller = event->cdevice.which });
            break;
        }
        }
        return 1;
    }

    // recompinput makes an assignment out of the presses it sees while it is on, so it is shown these.
    void assign(const std::vector<Person>& people) {
        namespace assignment = recompinput::playerassignment;
        SDL_Event nothing{};
        nothing.type = SDL_USEREVENT;
        assignment::process_sdl_event(&nothing); // it lets one event go by after an assignment before
        assignment::start();
        for (const Person& person : people) {
            if (person.keyboard) {
                assignment::add_keyboard_player();
            } else if (recompinput::get_controller_from_joystick_id(person.controller) != nullptr) {
                SDL_Event button{};
                button.type = SDL_CONTROLLERBUTTONDOWN;
                button.cbutton.which = person.controller;
                assignment::process_sdl_event(&button);
            }
        }
        assignment::commit_player_assignment();
    }

    void show(const std::vector<Person>& people) {
        static constexpr Colour colours[MOST] = { Colour::Red, Colour::Blue, Colour::Green, Colour::Yellow };
        page.shown = people.size();
        page.cards->clear_children();
        for (size_t i = 0; i < MOST; i++) {
            const std::string name = "Player " + std::to_string(i + 1);
            if (i < people.size()) {
                const bool keyboard = people[i].keyboard;
                online_theme::set_state(online_theme::card(page.cards, colours[i],
                    keyboard ? Picture::Keyboard : Picture::Controller, name, keyboard ? "Keyboard" : "Controller", ""),
                    "Ready!", true);
            } else {
                online_theme::card(page.cards, Colour::Grey, Picture::QuestionBlock, name, "",
                    i == people.size() ? "Press a key or a button" : "");
            }
        }
        page.done->set_enabled(!people.empty());
        page.focus_at = people.empty() ? 0 : SDL_GetTicks() + 100;
    }

    std::vector<Person> now_joined() {
        std::lock_guard lock(mutex);
        return joined;
    }

    void pressed(Press which) {
        page.press = which;
        page.pressed_at = SDL_GetTicks();
    }

    void start_over() {
        std::lock_guard lock(mutex);
        joined.clear();
    }

    std::filesystem::path saved_path() {
        return recomp::get_config_path() / "local_players.txt";
    }

    uint64_t kind_of(SDL_GameController* controller) {
        return recompinput::profiles::get_guid_from_sdl_controller(controller).hash;
    }
}

void local_players::build(Element* body, const std::string& done) {
    static bool watching = false;
    if (!std::exchange(watching, true)) {
        SDL_AddEventWatch(watch, nullptr);
    }
    start_over();
    page = {};
    online_theme::title(body, "Who plays here?");
    Element* window = online_theme::window(body);
    const auto line = [window](const std::string& text) {
        get_current_context().create_element<Label>(window, text, theme::Typography::Body)->set_text_align(TextAlign::Center);
    };
    line("Each person on this PC presses a key, or a button on their controller. The first to press is player 1.");
    page.cards = online_theme::cards(window);
    line("The keyboard is for one person. Everyone else needs a controller.");
    Element* buttons = online_theme::cards(window);
    page.done = online_theme::button(buttons, done, Colour::Green, Picture::Star, [] { pressed(Press::Done); });
    online_theme::button(buttons, "Start over", Colour::Blue, Picture::None, [] { pressed(Press::Again); });
    online_theme::button(buttons, "Back", Colour::Red, Picture::None, [] { pressed(Press::Back); });
    show({});
    get_current_context().set_autofocus_element(page.done);
    open = true;
}

local_players::Answer local_players::tick() {
    const std::vector<Person> people = now_joined();
    if (people.size() != page.shown) {
        show(people);
    }
    if (page.focus_at != 0 && int32_t(SDL_GetTicks() - page.focus_at) >= 0) {
        page.focus_at = 0;
        page.done->focus();
    }
    if (page.press == Press::None || SDL_GetTicks() - page.pressed_at < SETTLE_MS) {
        return Answer::None;
    }
    const Press press = std::exchange(page.press, Press::None);
    {
        std::lock_guard lock(mutex);
        // Joined around the press: it was that person's, not the button's.
        if (!joined.empty() && int32_t(joined_at + SETTLE_MS - page.pressed_at) > 0) {
            return Answer::None;
        }
    }
    switch (press) {
    case Press::Again:
        start_over();
        return Answer::None;
    case Press::Done:
        if (people.empty()) {
            return Answer::None;
        }
        leave();
        assign(people);
        from_page = true;
        return Answer::Done;
    default:
        leave();
        return Answer::Back;
    }
}

void local_players::leave() {
    open = false;
}

int local_players::count() {
    return std::max(1, int(recompinput::players::get_number_of_assigned_players()));
}

void local_players::forget_page() {
    if (std::exchange(from_page, false)) {
        assign({});
    }
}

void local_players::save() {
    std::ofstream file(saved_path(), std::ios::trunc);
    for (size_t i = 0; i < recompinput::players::get_number_of_assigned_players(); i++) {
        const recompinput::Player& player = recompinput::players::get_player(int(i));
        if (player.controller != nullptr) {
            file << "controller " << kind_of(player.controller) << "\n";
        } else {
            file << "keyboard\n";
        }
    }
}

bool local_players::restore() {
    std::ifstream file(saved_path());
    std::vector<Person> people;
    for (std::string word; people.size() < MOST && file >> word;) {
        if (word == "keyboard") {
            people.push_back({ .keyboard = true });
            continue;
        }
        uint64_t kind = 0;
        file >> kind;
        std::optional<Person> found;
        for (int i = 0; i < SDL_NumJoysticks() && !found; i++) {
            const Person person{ .controller = SDL_JoystickGetDeviceInstanceID(i) };
            SDL_GameController* controller = recompinput::get_controller_from_joystick_id(person.controller);
            if (controller != nullptr && kind_of(controller) == kind &&
                std::find(people.begin(), people.end(), person) == people.end()) {
                found = person;
            }
        }
        if (!found) {
            return false;
        }
        people.push_back(*found);
    }
    if (!people.empty()) {
        assign(people);
        from_page = true;
    }
    return true;
}
