// The mouse in the games' own menus: pointing at an option chooses it and a click takes it.
//
// RecompFrontend gives the mouse to the program's own pages alone (the launcher, the settings, the Online room). A
// game's menus know only a pad, so here the mouse plays the pad: each frame, at the game's pad flush, this reads where
// the menu's cursor and options are in the game's memory, and holds down the buttons that take the cursor to the mouse,
// which the next readings of the player's own pad have with its own (combined_get_input). Nothing in the game's memory
// is written, and in a match the buttons go to the other players as any others do, so the games stay the same on every
// PC.
//
// The left button is A (Start on the title screen), the right one B, and the wheel up and down. By what is on the
// screen, the first of these that is there:
// - the rules before a minigame, one page a game: Start, Practice and the pages, by their places;
// - a window waiting for a choice (Yes and No, a list): its options' places are in its struct;
// - the glove: a sprite whose place is its fingertip. Where a direction takes it is learned as it moves, so that it
//   goes to the option nearest the mouse in as few presses as the menu allows;
// - the mode select, whose glove moves the camera too: by its five places;
// - a choice between two arrows: the arrows, and A between them;
// - anything else: the button alone, which is how a message is read on.
//
// A match is not played with the mouse: a minigame takes nothing from it, and a board only its windows and its pause.

#include "menu_mouse.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <tuple>
#include <vector>

#include "SDL.h"

#include "recompinput/profiles.h"
#include "recompinput/recompinput.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/netplay.h"

namespace {
    constexpr uint16_t A = 0x8000, B = 0x4000, START = 0x1000, UP = 0x0800, DOWN = 0x0400, LEFT = 0x0200,
        RIGHT = 0x0100, L_TAB = 0x0020, R_TAB = 0x0010, C_LEFT = 0x0002, C_RIGHT = 0x0001;

    // MP3's memory (lib/marioparty3: src/window.c, src/sprman.c, src/objmain.c).
    constexpr uint32_t OMOVL = 0x800CE200;        // the overlay running
    constexpr uint32_t OMOVL_2 = 0x800FA63C, OMOVL_1 = 0x800F09F4; // MP2's and MP1's, in their own memory
    constexpr uint32_t WINDOWS = 0x800CC69C;      // its 16 text windows
    constexpr uint32_t WINDOW_SIZE = 0x27C;
    constexpr uint32_t SPRITE_GROUPS = 0x800CDD70; // HuSprGrpData[256]
    constexpr int MINIGAMES = 0x46;               // overlays 1 to this
    constexpr int BOARD_FIRST = 0x47, BOARD_LAST = 0x5D; // the boards and their scenes
    constexpr int MODE_SELECT = 0x77, PARTY_SETUP = 0x78, FILE_SELECT = 0x79, TITLE = 0x7A, CASTLE = 0x7B, MINIGAME_ROOM = 0x69;
    constexpr int PARTY_END = 0x4F;

    struct Point {
        float x = 0.0f, y = 0.0f;
    };
    float distance(Point a, Point b) {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    // What the mouse did since the last frame, from the thread that takes the window's events.
    struct Events {
        Point at;            // on the game's 320x240 picture
        bool moved = false;
        int left = 0, right = 0, wheel = 0;
    };
    std::mutex events_mutex;
    Events events;
    std::atomic<uint16_t> down = 0; // the buttons the mouse holds down now

    bool trace() {
        static const bool on = std::getenv("COMBINED_MOUSE_TRACE") != nullptr;
        return on;
    }

    // A place in the window as the game's own 320x240, whose picture is in its middle, as high as it (or as wide, in a
    // window narrower than 4:3).
    Point on_picture(uint32_t window_id, int x, int y) {
        int w = 0, h = 0;
        if (SDL_Window* window = SDL_GetWindowFromID(window_id)) {
            SDL_GetWindowSize(window, &w, &h);
        }
        if (w <= 0 || h <= 0) {
            return { -1000.0f, -1000.0f };
        }
        const float scale = std::min(w / 320.0f, h / 240.0f);
        return { (x - w / 2.0f) / scale + 160.0f, (y - h / 2.0f) / scale + 120.0f };
    }

    int SDLCALL watch(void*, SDL_Event* e) {
        switch (e->type) {
        case SDL_MOUSEMOTION: {
            const Point at = on_picture(e->motion.windowID, e->motion.x, e->motion.y);
            std::lock_guard lock{ events_mutex };
            events.at = at;
            events.moved = true;
            break;
        }
        case SDL_MOUSEBUTTONDOWN: {
            const Point at = on_picture(e->button.windowID, e->button.x, e->button.y);
            std::lock_guard lock{ events_mutex };
            events.at = at;
            events.left += e->button.button == SDL_BUTTON_LEFT;
            events.right += e->button.button == SDL_BUTTON_RIGHT;
            break;
        }
        case SDL_MOUSEWHEEL: {
            std::lock_guard lock{ events_mutex };
            events.wheel += e->wheel.y;
            break;
        }
        }
        return 0;
    }

    // The game's memory, read as its CPU would. An address outside it reads 0.
    struct Memory {
        const uint8_t* rdram;
        static bool in(uint32_t a, uint32_t size = 4) {
            return a >= 0x80000000u && a + size <= 0x80800000u;
        }
        uint8_t u8(uint32_t a) const { return in(a, 1) ? rdram[(a ^ 3) - 0x80000000u] : 0; }
        uint16_t u16(uint32_t a) const { return uint16_t(u8(a) << 8 | u8(a + 1)); }
        int16_t s16(uint32_t a) const { return int16_t(u16(a)); }
        uint32_t u32(uint32_t a) const { return uint32_t(u16(a)) << 16 | u16(a + 2); }
        float f32(uint32_t a) const {
            const uint32_t v = u32(a);
            float f;
            std::memcpy(&f, &v, 4);
            return f;
        }
    };

    struct Option {
        Point at;       // its text's top left corner
        bool on = true; // off for one that can't be taken
    };
    struct Choice {
        int window = -1, selected = -1;
        std::vector<Option> options;
    };
    struct Arrow {
        Point at;
        uint16_t button;
    };
    constexpr int COMPUTER = 4;
    struct Glove {
        Point at;
        enum Kind { Finger, Hand, Letter } kind = Finger;
        int player = -1; // whose it is, by the number on it, or COMPUTER; -1 for a plain one
    };
    struct Screen {
        int overlay = 0;
        bool message = false; // a window's text waits to be read on
        std::optional<Choice> choice;
        std::vector<Glove> gloves;
        std::vector<Arrow> arrows;
        struct Logo {
            Point at;
            float size;
        };
        enum Pause { None, Front, Settings } pause = None; // a board's pause, which has a page of settings behind it
        std::vector<Logo> logos; // the games', in party setup's choice of minigames
    };

    void read_windows(const Memory& m, Screen& s) {
        const uint32_t windows = m.u32(WINDOWS);
        if (!Memory::in(windows, WINDOW_SIZE * 16)) {
            return;
        }
        for (int i = 0; i < 16; i++) {
            const uint32_t w = windows + i * WINDOW_SIZE;
            const int state = m.u8(w + 0x20);
            s.message |= state == 2;
            const int count = m.u8(w + 0x30);
            if (state != 5 || count == 0 || count > 24) {
                continue;
            }
            Choice c;
            c.window = i;
            c.selected = int8_t(m.u8(w + 0x31));
            const Point at{ float(m.s16(w + 0x3C)), float(m.s16(w + 0x3E)) };
            for (int k = 0; k < count; k++) {
                const uint32_t o = w + 0xF4 + k * 0x10;
                c.options.push_back({ { at.x + m.s16(o + 2), at.y + m.s16(o + 4) }, m.u8(o) != 2 });
            }
            s.choice = std::move(c);
        }
    }

    bool on_board(int overlay) {
        return overlay >= BOARD_FIRST && overlay <= BOARD_LAST && overlay != PARTY_END;
    }

    void read_sprites(const Memory& m, Screen& s) {
        struct Mark {
            Point at;
            int w, h;
        };
        std::vector<Mark> arrows;
        std::optional<Point> hand; // the settings', which points from the left and above
        int icons = 0;
        for (int i = 0; i < 256; i++) {
            const uint32_t group = m.u32(SPRITE_GROUPS + i * 4);
            if (!Memory::in(group, 0x10)) {
                continue;
            }
            const int members = std::min<int>(m.u16(group + 0x0A), 64);
            for (int j = 0; j < members; j++) {
                const uint32_t sprite = m.u32(group + 0x10 + j * 4);
                if (!Memory::in(sprite, 0x90) || (m.u32(sprite + 0x5C) & 0x8000)) { // not made, or hidden
                    continue;
                }
                const uint32_t picture = m.u32(sprite + 0x84);
                if (!Memory::in(picture, 0x1C)) {
                    continue;
                }
                const int w = m.s16(picture + 0x14), h = m.s16(picture + 0x16);
                const Point at{ m.f32(sprite + 0x48), m.f32(sprite + 0x4C) };
                const uint32_t first = m.u32(picture);
                const int cx = m.s16(first + 8), cy = m.s16(first + 10);
                // the glove, held by its fingertip, alone or a strip of it moving
                if (w == 32 && ((h == 32 && cx == 5 && cy == 30) || (h == 128 && cx == 4 && cy == 32))) {
                    s.gloves.push_back({ at, Glove::Finger });
                } else if (w == 32 && h == 160 && cx == 0 && cy == 32) { // one of the players' own, numbered: a strip of them
                    s.gloves.push_back({ at, Glove::Finger, m.s16(sprite + 0x0C) });
                } else if (w == 24 && h == 24 && !s.choice && members == 1) { // a hand beside an option
                    s.gloves.push_back({ at, Glove::Hand });
                } else if (s.overlay == FILE_SELECT &&
                    ((w == 16 && h == 48) || (w == 20 && h == 60) || (w == 32 && h == 60))) { // the frame round a letter
                    s.gloves.push_back({ at, Glove::Letter });
                } else if (on_board(s.overlay) && w == 150 && h == 22 && cx == 75) { // the pause's name of the game's length
                    s.pause = Screen::Front;
                } else if (on_board(s.overlay) && w == 48 && h == 48 && cx == 24) {
                    icons++;
                } else if (on_board(s.overlay) && w == 32 && h == 32 && cx == 16 && members == 1) {
                    hand = at;
                } else if (s.overlay == PARTY_SETUP && w == 144 && h == 54 && at.x < 60) {
                    s.logos.push_back({ at, m.f32(sprite + 0x50) });
                } else if (w == 18 && h == 34) {
                    arrows.push_back({ at, w, h });
                }
            }
        }
        if (hand && icons >= 8) {
            s.pause = Screen::Settings;
            s.gloves = { { { hand->x + 35, hand->y + 22 }, Glove::Finger } }; // as if at the corner a fingertip goes to
        }
        // Arrows come in pairs, one across from the other.
        for (size_t a = 0; a < arrows.size(); a++) {
            for (size_t b = 0; b < arrows.size(); b++) {
                if (a == b) {
                    continue;
                }
                const Point p = arrows[a].at, q = arrows[b].at;
                if (std::abs(p.y - q.y) < 3 && p.x < q.x) {
                    s.arrows.push_back({ p, LEFT });
                    s.arrows.push_back({ q, RIGHT });
                } else if (std::abs(p.x - q.x) < 3 && p.y < q.y) {
                    s.arrows.push_back({ p, UP });
                    s.arrows.push_back({ q, DOWN });
                }
            }
        }
    }

    Screen read_screen(const uint8_t* rdram) {
        const Memory m{ rdram };
        Screen s;
        s.overlay = int(m.u32(OMOVL));
        read_windows(m, s);
        read_sprites(m, s);
        return s;
    }

    // The mode select's places: where each is on the screen with the camera on the middle, where the glove's tip is
    // when it is chosen, and how far the camera's turn moves the picture then.
    enum Place { Middle, Blue, Red, Yellow, Castle, PLACES };
    struct {
        Point at, tip;
        float turn;
    } constexpr places[PLACES] = {
        { { 161, 172 }, { 172, 167 }, 0 },
        { { 97, 174 }, { 144, 167 }, 50 },
        { { 225, 173 }, { 175, 167 }, -50 },
        { { 161, 144 }, { 160, 143 }, 0 },
        { { 161, 100 }, { 160, 110 }, 0 },
    };
    // The direction from one place towards another.
    uint16_t place_step(Place from, Place to) {
        switch (from) {
        case Middle: return to == Blue ? LEFT : to == Red ? RIGHT : UP;
        case Blue: return RIGHT;
        case Red: return LEFT;
        case Yellow: return to == Castle ? UP : DOWN;
        default: return DOWN;
        }
    }

    // What the mouse is on its way to.
    struct Goal {
        bool on = false, click = false;
        Point at;
        int place = -1; // the mode select's, once known
        int tries = 0;  // presses that changed nothing, one after another
        int steps = 0;
        int waited = 0; // frames for the castle's hall to turn
    };

    struct Player {
        Goal goal;
        uint16_t held = 0;
        int hold = 0;       // frames `held` is still down
        int wait = 0;       // frames left for the press to show
        int still = 0;      // frames the cursor has been still since it moved
        uint16_t tried = 0; // the direction whose outcome is waited for
        Point tried_at;
        int tried_selected = -1;
        int overlay = -1;
        int idle = 1000;    // frames since the mouse did anything
        int shown = 0;      // frames a cursor has been on the screen
        // Where a direction took the glove, from where, on the overlay: the same place for none.
        std::map<std::tuple<int, int, int, uint16_t>, Point> learned;

        void press(uint16_t button) {
            held = button;
            hold = 2;
        }
        void step(uint16_t direction, Point from, int selected) {
            press(direction);
            tried = direction;
            tried_at = from;
            tried_selected = selected;
            wait = 14;
            still = 0;
            goal.steps++;
        }
    };
    Player player;

    std::tuple<int, int, int, uint16_t> edge(int overlay, Point from, uint16_t direction) {
        return { overlay, int(std::lround(from.x / 4)), int(std::lround(from.y / 4)), direction };
    }

    // Screens whose options are known: where each is, and where the glove's tip is on it. A screen's are those of one
    // number, and the screen shown is the one with an option under the glove.
    struct Spot {
        int overlay, screen;
        Point tip;
        float left, top, right, bottom;
    };
    constexpr Spot spots[] = {
        // the three files, their names, Copy and Erase
        { FILE_SELECT, 0, { 76, 97 }, 33, 82, 106, 168 },
        { FILE_SELECT, 0, { 166, 97 }, 124, 82, 198, 168 },
        { FILE_SELECT, 0, { 257, 97 }, 214, 82, 290, 168 },
        { FILE_SELECT, 0, { 100, 168 }, 38, 168, 102, 189 },
        { FILE_SELECT, 0, { 191, 168 }, 129, 168, 193, 189 },
        { FILE_SELECT, 0, { 281, 168 }, 219, 168, 283, 189 },
        { FILE_SELECT, 0, { 210, 36 }, 180, 18, 226, 62 },
        { FILE_SELECT, 0, { 258, 36 }, 228, 18, 274, 62 },
        // Story Mode and Party Mode
        { FILE_SELECT, 1, { 80, 48 }, 38, 40, 122, 168 },
        { FILE_SELECT, 1, { 240, 48 }, 197, 40, 283, 168 },
        // a name's page: back and Done, the letters below
        { FILE_SELECT, 2, { 214, 191 }, 203, 180, 225, 202 },
        { FILE_SELECT, 2, { 254, 191 }, 238, 180, 270, 202 },
        // the Mini-Game Room's shelves, three above four
        { MINIGAME_ROOM, 0, { 45, 64 }, 18, 42, 82, 94 },
        { MINIGAME_ROOM, 0, { 158, 68 }, 96, 48, 226, 94 },
        { MINIGAME_ROOM, 0, { 271, 64 }, 246, 42, 300, 94 },
        { MINIGAME_ROOM, 0, { 45, 121 }, 18, 100, 82, 148 },
        { MINIGAME_ROOM, 0, { 123, 120 }, 96, 100, 156, 144 },
        { MINIGAME_ROOM, 0, { 194, 120 }, 167, 100, 226, 144 },
        { MINIGAME_ROOM, 0, { 271, 121 }, 246, 100, 300, 148 },
    };
    // The letters: 13 across, 5 down.
    constexpr Point LETTER{ 89, 115 };
    constexpr float LETTER_W = 12, LETTER_H = 13;
    constexpr int LETTERS_ACROSS = 13, LETTERS_DOWN = 5;
    constexpr Point letter(int column, int row) {
        return { LETTER.x + column * LETTER_W, LETTER.y + row * LETTER_H };
    }

    // The option the mouse is on, for a screen known: its tip into `aim`, or false for the mouse on none of them.
    std::optional<bool> spot_at(int overlay, Point glove, Point mouse, Point& aim) {
        int screen = -1;
        for (const Spot& s : spots) {
            if (s.overlay == overlay && distance(s.tip, glove) < 3) {
                screen = s.screen;
            }
        }
        const Point grid{ (mouse.x - LETTER.x) / LETTER_W, (mouse.y - LETTER.y) / LETTER_H };
        const int column = int(std::lround(grid.x)), row = int(std::lround(grid.y));
        if (screen < 0 && overlay == FILE_SELECT && glove.y >= LETTER.y - 2 && glove.y <= letter(0, LETTERS_DOWN - 1).y + 2 &&
            std::abs(std::remainder(glove.y - LETTER.y, LETTER_H)) < 1 && std::abs(std::remainder(glove.x - LETTER.x, LETTER_W)) < 1) {
            screen = 2;
        }
        if (screen < 0) {
            return std::nullopt;
        }
        if (screen == 2 && column >= 0 && column < LETTERS_ACROSS && row >= 0 && row < LETTERS_DOWN) {
            aim = letter(column, row);
            return true;
        }
        for (const Spot& s : spots) {
            if (s.overlay == overlay && s.screen == screen && mouse.x >= s.left && mouse.x < s.right && mouse.y >= s.top && mouse.y < s.bottom) {
                aim = s.tip;
                return true;
            }
        }
        return false;
    }

    // The shelves' moves: along each row, and between the rows at their ends only.
    void shelves() {
        constexpr Point above[] = { { 45, 64 }, { 158, 68 }, { 271, 64 } };
        constexpr Point below[] = { { 45, 121 }, { 123, 120 }, { 194, 120 }, { 271, 121 } };
        const auto both = [](Point a, uint16_t to, Point b, uint16_t back) {
            player.learned.try_emplace(edge(MINIGAME_ROOM, a, to), b);
            player.learned.try_emplace(edge(MINIGAME_ROOM, b, back), a);
        };
        for (int i = 0; i < 2; i++) {
            both(above[i], RIGHT, above[i + 1], LEFT);
        }
        for (int i = 0; i < 3; i++) {
            both(below[i], RIGHT, below[i + 1], LEFT);
        }
        both(above[0], DOWN, below[0], UP);
        both(above[2], DOWN, below[3], UP);
    }

    // The name page's moves among its letters, known from the start: a row goes round.
    void name_page() {
        for (int r = 0; r < LETTERS_DOWN; r++) {
            for (int c = 0; c < LETTERS_ACROSS; c++) {
                const Point at = letter(c, r);
                player.learned.try_emplace(edge(FILE_SELECT, at, LEFT), letter((c + LETTERS_ACROSS - 1) % LETTERS_ACROSS, r));
                player.learned.try_emplace(edge(FILE_SELECT, at, RIGHT), letter((c + 1) % LETTERS_ACROSS, r));
                if (r > 0) {
                    player.learned.try_emplace(edge(FILE_SELECT, at, UP), letter(c, r - 1));
                }
                if (r + 1 < LETTERS_DOWN) {
                    player.learned.try_emplace(edge(FILE_SELECT, at, DOWN), letter(c, r + 1));
                }
            }
        }
    }

    // The first press of the way from `from` to `aim`, 0 for there already: over the moves known, to the place among them
    // nearest the mouse, or by a move not tried yet that may lead nearer.
    uint16_t way(int overlay, Point from, Point aim, float reach) {
        struct Node {
            Point at;
            int presses;
            uint16_t first;
        };
        std::vector<Node> nodes{ { from, 0, 0 } };
        std::set<std::pair<int, int>> seen;
        const auto key = [](Point p) { return std::pair{ int(std::lround(p.x / 4)), int(std::lround(p.y / 4)) }; };
        constexpr uint16_t directions[] = { LEFT, RIGHT, UP, DOWN };
        seen.insert(key(from));
        size_t nearest = 0;
        for (size_t n = 0; n < nodes.size(); n++) {
            const Node node = nodes[n];
            if (distance(node.at, aim) < distance(nodes[nearest].at, aim) - 1) {
                nearest = n;
            }
            for (const uint16_t d : directions) {
                const auto known = player.learned.find(edge(overlay, node.at, d));
                if (known != player.learned.end() && seen.insert(key(known->second)).second) {
                    nodes.push_back({ known->second, node.presses + 1, node.first ? node.first : d });
                }
            }
        }
        const float left = distance(nodes[nearest].at, aim);
        if (left <= reach) {
            return nodes[nearest].first;
        }
        float best = 1e9f;
        uint16_t explore = 0;
        for (size_t n = 0; n < nodes.size(); n++) {
            const Node& node = nodes[n];
            if (n != nearest && left < 40) { // on the mouse's option, or beside it: no looking for ways round
                continue;
            }
            const float dx = aim.x - node.at.x, dy = aim.y - node.at.y;
            for (const uint16_t d : directions) {
                const float along = d == LEFT ? -dx : d == RIGHT ? dx : d == UP ? -dy : dy;
                const float across = d == LEFT || d == RIGHT ? std::abs(dy) : std::abs(dx);
                if (along <= reach || player.learned.contains(edge(overlay, node.at, d))) {
                    continue;
                }
                const float cost = node.presses + (distance(node.at, aim) + across * 0.5f) / 20.0f;
                if (cost < best) {
                    best = cost;
                    explore = node.first ? node.first : d;
                }
            }
        }
        return explore ? explore : nodes[nearest].first;
    }

    // The glove this player moves, where each has one: theirs by its number, or the computer players', which they choose
    // for. Without numbers, by the order they are in.
    const Glove* own(const Screen& s, int seat) {
        const Glove* computer = nullptr;
        bool numbered = false;
        for (const Glove& g : s.gloves) {
            if (g.player == seat) {
                return &g;
            }
            numbered = numbered || g.player >= 0;
            if (g.player == COMPUTER) {
                computer = &g;
            }
        }
        if (numbered || s.gloves.empty()) {
            return computer;
        }
        return &s.gloves[std::min<size_t>(seat, s.gloves.size() - 1)];
    }

    // The option under the mouse, -1 for none. Each reaches from its text's start to the next option's on its line and
    // the next line below.
    int option_at(const Choice& c, Point at) {
        int best = -1;
        float best_x = 0;
        for (int i = 0; i < int(c.options.size()); i++) {
            const Point o = c.options[i].at;
            if (!c.options[i].on || at.y < o.y - 1 || at.y > o.y + 15 || at.x < o.x - 14 || at.x > o.x + 170) {
                continue;
            }
            // of a line's, the last that starts before the mouse; of two lines', the nearer
            if (best < 0 || o.x > best_x || (o.x == best_x && std::abs(at.y - o.y - 7) < std::abs(at.y - c.options[best].at.y - 7))) {
                best = i;
                best_x = o.x;
            }
        }
        return best;
    }

    // The button for a game's tab along the top, 0 for the one in front.
    uint16_t tab_at(Point at) {
        return at.x < 108 ? L_TAB : at.x > 212 ? R_TAB : 0;
    }

    // One step of the goal on this screen. True while there is more to do.
    bool advance(const Screen& s, int seat) {
        Goal& g = player.goal;
        if (g.steps > 40 || g.tries > 3) {
            return false;
        }

        if (s.choice) {
            const Choice& c = *s.choice;
            int hit = option_at(c, g.at);
            if (hit < 0 && c.selected >= 0 && c.selected < int(c.options.size())) { // on the glove: what it points at
                const Point o = c.options[c.selected].at;
                if (g.at.x > o.x - 34 && g.at.x < o.x && g.at.y > o.y - 4 && g.at.y < o.y + 18) {
                    hit = c.selected;
                }
            }
            if (hit < 0) {
                return false;
            }
            if (hit == c.selected) {
                if (g.click) {
                    player.press(A);
                }
                return false;
            }
            if (c.selected < 0 || c.selected >= int(c.options.size())) {
                return false;
            }
            const Point from = c.options[c.selected].at, to = c.options[hit].at;
            const uint16_t direction = std::abs(to.y - from.y) > 4 ? (to.y < from.y ? UP : DOWN) : (to.x < from.x ? LEFT : RIGHT);
            player.step(direction, {}, c.selected);
            return true;
        }

        // The pause's lines, each with its button: Control Settings and Continue, then Decide and Back.
        if (s.pause == Screen::Front) {
            if (g.click && g.at.y > 180 && g.at.y < 208 && std::abs(g.at.x - 160) < 60) {
                player.press(g.at.y < 194 ? A : START);
            }
            return false;
        }
        if (s.pause == Screen::Settings && g.at.y > 149) {
            if (g.click && g.at.y < 166 && g.at.x > 120 && g.at.x < 285) {
                player.press(g.at.x < 225 ? A : B);
            }
            return false;
        }

        if (const Glove* mine = own(s, seat)) {
            const Glove& glove = *mine;

            if (s.overlay == MODE_SELECT) {
                if (!g.click) {
                    return false; // the camera turns to what is chosen: only for a click
                }
                Place now = Middle;
                for (int p = 0; p < PLACES; p++) {
                    if (distance(glove.at, places[p].tip) < distance(glove.at, places[now].tip)) {
                        now = Place(p);
                    }
                }
                if (distance(glove.at, places[now].tip) > 1.5f) {
                    return g.tries++ < 3; // on its way
                }
                if (g.place < 0) {
                    float best = 1000.0f;
                    for (int p = 0; p < PLACES; p++) {
                        const Point at{ places[p].at.x + places[now].turn, places[p].at.y };
                        // the castle is wide and high, a lift flat
                        const float dx = (g.at.x - at.x) / (p == Castle ? 50.0f : 28.0f);
                        const float dy = (g.at.y - at.y) / (p == Castle ? 32.0f : 15.0f);
                        const float d = std::hypot(dx, dy);
                        if (d < best) {
                            best = d;
                            g.place = p;
                        }
                    }
                    if (best > 1.4f) {
                        return false;
                    }
                }
                if (g.place == now) {
                    player.press(A);
                    return false;
                }
                player.step(place_step(now, Place(g.place)), glove.at, -1);
                return true;
            }

            // The castle's hall and rooms turn to the door or thing that is chosen, so it is a click that turns them: to
            // the side the mouse is on, and into what is clicked where that is the next one.
            const bool speakers = distance(glove.at, { 224, 56 }) < 4; // the sound room's: wide, with the glove at an end
            // The Mini-Game Room turns round to Toad and three doors, one of them seen at a time: what is in the middle is
            // clicked, and the picture's sides turn to the next.
            if (s.overlay == MINIGAME_ROOM && glove.kind == Glove::Finger && std::abs(glove.at.x - 160) < 8 && glove.at.y > 90 && glove.at.y < 125) {
                const float middle = glove.at.y < 102 ? 118 : 92; // Toad's desk, wider than a door
                if (g.click) {
                    player.press(g.at.x < 160 - middle ? LEFT : g.at.x > 160 + middle ? RIGHT : A);
                }
                return false;
            }
            if (s.overlay == CASTLE && glove.kind == Glove::Finger) {
                const bool records = !speakers && std::abs(glove.at.x - 160) > 4; // the computers', side by side
                const float dx = g.at.x - (records ? glove.at.x : 160), dy = g.at.y - glove.at.y;
                if (!g.click || g.place == 0) {
                    return false;
                }
                if (g.place > 0 || std::abs(dx) < 45 || (speakers && g.at.y < 105 && std::abs(dx) < 80)) {
                    if (g.place > 0 || g.at.y < 170) {
                        player.press(A);
                    }
                    return false;
                }
                // where the next one is, seen from the one before
                const float side = std::abs(dx) - (records ? 147 : 106), down = std::abs(dy) - (records ? 0 : 66);
                g.place = std::abs(side) < 26 && std::abs(down) < 28 ? 1 : 0;
                player.step(dx < 0 ? LEFT : RIGHT, glove.at, -1);
                return true;
            }

            // The castle's lists: the games' tabs over them, turned with L and R, and their pages, to turn at their foot.
            if (s.overlay == CASTLE && glove.kind == Glove::Hand && g.click && (g.at.y < 34 || g.at.y > 180)) {
                if (g.at.y > 180) {
                    if (g.at.y < 196) {
                        player.press(RIGHT);
                    }
                } else if (const uint16_t tab = tab_at(g.at)) {
                    player.press(tab);
                }
                return false;
            }

            // Where the glove is to be: at the option the mouse is on, where this screen's are known, or else as near
            // the mouse as it goes. The options reach left of the fingertip and below it; a hand's are to its right,
            // one above the other.
            Point aim{ g.at.x + 7.0f, g.at.y - 6.0f };
            float reach = 16.0f;
            // A shelf's books, a minigame each, side by side: with the one chosen's words above them, and the games' tabs
            // below.
            const bool books = s.overlay == MINIGAME_ROOM && glove.kind == Glove::Finger && glove.at.y > 140;
            if (books && (g.at.y < 125 || g.at.y > 203)) {
                if (g.click) {
                    player.press(g.at.y < 125 ? A : tab_at(g.at));
                }
                return false;
            }
            if (books) {
                aim = { g.at.x, glove.at.y };
                reach = 7.0f;
            } else if (const std::optional<bool> on = spot_at(s.overlay, glove.at, g.at, aim)) {
                if (!*on) {
                    return false;
                }
                reach = 3.0f;
            } else if (glove.kind == Glove::Hand) {
                aim = { glove.at.x, g.at.y };
                reach = 10.0f; // its options are as near as 25 to each other
            }
            if (glove.kind == Glove::Letter) {
                name_page();
            }
            if (s.overlay == MINIGAME_ROOM) {
                shelves();
            }
            if (const uint16_t direction = way(s.overlay, glove.at, aim, reach)) {
                player.step(direction, glove.at, -1);
                return true;
            }
            // No nearer to be had: a click takes the option, unless it is nowhere near.
            if (g.click && std::abs(aim.x - glove.at.x) < 50 && std::abs(aim.y - glove.at.y) < 50) {
                player.press(A);
            }
            return false;
        }

        if (s.overlay == CASTLE && g.place >= 0 && !s.message) { // the hall is turning
            return ++g.waited < 90;
        }
        if (!g.click || !s.gloves.empty()) { // the others' choice for now
            return false;
        }

        // The games whose minigames are in, to turn on and off: the one chosen is drawn bigger.
        if (s.logos.size() == 3 && !s.message && g.at.x < 82 && g.at.y > s.logos[0].at.y - 12 && g.at.y < s.logos[2].at.y + 12) {
            const float small = std::min({ s.logos[0].size, s.logos[1].size, s.logos[2].size });
            int chosen = -1, hit = 0;
            for (int i = 0; i < 3; i++) {
                if (s.logos[i].size > small * 1.04f) {
                    chosen = i;
                }
                if (std::abs(g.at.y - s.logos[i].at.y) < std::abs(g.at.y - s.logos[hit].at.y)) {
                    hit = i;
                }
            }
            if (chosen == hit) {
                player.press(A);
                return false;
            }
            player.step(hit > chosen ? DOWN : UP, {}, -2);
            return true;
        }

        if (!s.arrows.empty() && !s.message) {
            for (const Arrow& a : s.arrows) {
                if (std::abs(g.at.x - a.at.x) < 20 && std::abs(g.at.y - a.at.y) < 24) {
                    player.press(a.button);
                    return false;
                }
            }
            // The boards' games are tabs along the top, turned with L and R.
            if (s.overlay == PARTY_SETUP && g.at.y < 34 && s.arrows[0].button == LEFT && s.arrows[0].at.y == 72 && s.arrows[0].at.x == 64) {
                if (const uint16_t tab = tab_at(g.at)) {
                    player.press(tab);
                }
                return false;
            }
            float left = 0, right = 320;
            for (const Arrow& a : s.arrows) {
                if (a.button == LEFT) {
                    left = a.at.x;
                } else if (a.button == RIGHT) {
                    right = a.at.x;
                }
            }
            if ((g.at.x > left && g.at.x < right) || g.at.y > 175) {
                player.press(A);
            }
            return false;
        }

        // The castle's records have the games' tabs along the foot.
        if (s.overlay == CASTLE && !s.message && g.at.y > 196) {
            if (const uint16_t tab = tab_at(g.at)) {
                player.press(tab);
            }
            return false;
        }

        // The dial of turns, the one choice of party setup's with neither a glove nor arrows: 20 is up, and 35, down and
        // the custom number on from it, clockwise.
        if (s.overlay == PARTY_SETUP && !s.message) {
            if (g.place > 0) {
                player.press(A);
                return false;
            }
            const float dx = g.at.x - 160, dy = g.at.y - 77;
            if (std::abs(dx) > 48 || std::abs(dy) > 40) {
                return false;
            }
            g.place = 1;
            player.step(dx > 0 ? (dy < 0 ? UP : RIGHT) : (dy < 0 ? LEFT : DOWN), {}, -2);
            return true;
        }

        player.press(s.overlay == TITLE ? START : A);
        return false;
    }

    // Whether the mouse has a say on this screen.
    bool listens(const Screen& s) {
        if (s.overlay >= 1 && s.overlay <= MINIGAMES) {
            return false;
        }
        if (on_board(s.overlay)) {
            return s.message || s.choice || s.pause;
        }
        return s.overlay > 0;
    }

    // The cursor's place, to see it move.
    std::pair<Point, int> cursor(const Screen& s, int seat) {
        if (s.choice) {
            return { {}, s.choice->selected };
        }
        if (const Glove* mine = own(s, seat)) {
            return { mine->at, -1 };
        }
        return { {}, -2 };
    }

    // This frame's buttons.
    // The rules shown before a minigame, each game's own page of them: the button of what is at `at`, 0 for nothing.
    // Start, Practice, and the pages, which C Left and C Right turn. And the Mini-Game Room's "Want to play again?".
    enum Rules { NoRules, Rules1, Rules2, Rules3, PlayAgain };
    Rules rules_shown(const uint8_t* rdram, int slot) {
        const Memory m{ rdram };
        switch (slot) {
        case 0: return m.u32(OMOVL) == 0x70 ? Rules3 : m.u32(OMOVL) == 0x68 ? PlayAgain : NoRules;
        case 1: return m.u32(OMOVL_2) == 0x5F || m.u32(OMOVL_2) == 0x60 ? Rules2 : NoRules;
        case 2: return m.u32(OMOVL_1) == 0x6F ? Rules1 : NoRules;
        default: return NoRules;
        }
    }

    uint16_t rules_button(Rules rules, Point at) {
        const auto in = [&](float left, float top, float right, float bottom) {
            return at.x >= left && at.x <= right && at.y >= top && at.y <= bottom;
        };
        switch (rules) {
        case Rules3:
            return in(195, 144, 245, 168) ? START : in(246, 144, 303, 168) ? R_TAB : in(76, 144, 300, 230) ? C_RIGHT : 0;
        case PlayAgain:
            return in(108, 194, 217, 209) ? A : in(108, 209, 217, 225) ? B : 0;
        case Rules2:
            return in(186, 102, 250, 138) ? START : in(230, 139, 297, 161) ? R_TAB : in(78, 139, 297, 228) ? C_RIGHT : 0;
        case Rules1:
            return in(152, 98, 220, 134) ? START : in(224, 118, 294, 142) ? R_TAB : in(118, 142, 162, 162) ? C_LEFT :
                in(95, 142, 298, 230) ? C_RIGHT : 0;
        default:
            return 0;
        }
    }

    uint16_t play(const uint8_t* rdram, int slot) {
        Events now;
        {
            std::lock_guard lock{ events_mutex };
            now = events;
            events.moved = false;
            events.left = events.right = events.wheel = 0;
        }
        if (recompinput::game_input_disabled()) { // one of the program's own pages is over the game
            player.goal = {};
            player.hold = player.wait = 0;
            return 0;
        }
        if (player.hold > 0) {
            player.hold--;
        } else {
            player.held = 0;
        }
        const bool used = now.moved || now.left || now.right || now.wheel;
        player.idle = used ? 0 : player.idle + 1;
        if (player.idle > 300 && !player.goal.on && !player.held && !player.wait) {
            player.shown = 0;
            return 0;
        }

        if (const Rules rules = rules_shown(rdram, slot); rules || slot != 0) { // and nothing else in a guest's minigame
            player.goal = {};
            player.wait = 0;
            const uint16_t button = rules && now.left && !player.held ? rules_button(rules, now.at) : 0;
            if (trace() && rules && now.left) {
                std::fprintf(stderr, "[mouse] click at %.0f,%.0f: rules %d, %04X\n", now.at.x, now.at.y, int(rules), button);
            }
            if (button) {
                player.press(button);
            }
            return player.held;
        }

        const Screen s = read_screen(rdram);
        if (s.overlay != player.overlay) {
            player.overlay = s.overlay;
            player.goal = {};
            player.wait = 0;
        }
        if (!listens(s)) {
            player.goal = {};
            return player.held;
        }
        netplay::Session* match = mp_netplay::session();
        const int seat = match ? int(match->seat()) : 0;

        if (trace() && now.left) {
            std::fprintf(stderr, "[mouse] click at %.0f,%.0f: overlay 0x%02X, %s, %zu gloves, %zu arrows%s\n", now.at.x,
                now.at.y, s.overlay, s.choice ? "a choice" : "no choice", s.gloves.size(), s.arrows.size(),
                s.message ? ", a message" : "");
        }

        if (now.left) {
            player.goal = { .on = true, .click = true, .at = now.at };
        } else if (now.right) {
            player.goal = {};
            player.press(B);
            return player.held;
        } else if (now.wheel) {
            player.goal = {};
            player.press(now.wheel > 0 ? UP : DOWN);
            return player.held;
        } else if (now.moved && !player.goal.click) {
            player.goal = { .on = true, .click = false, .at = now.at };
        }
        // A menu that has just come up takes the option the mouse is on already.
        player.shown = s.choice || !s.gloves.empty() ? player.shown + 1 : 0;
        if (!player.shown) {
            player.learned.clear(); // the next menu's options may be others
        }
        if (player.shown == 6 && !player.goal.on) {
            player.goal = { .on = true, .click = false, .at = now.at };
        }

        // A press is waited for: until the cursor has moved and is still again, or for long enough to say it won't.
        if (player.wait > 0) {
            const auto [at, selected] = cursor(s, seat);
            const bool moved = selected != player.tried_selected || distance(at, player.tried_at) > 1.5f;
            static Point last;
            player.still = distance(at, last) < 0.6f ? player.still + 1 : 0;
            last = at;
            if (moved && (s.choice || player.still >= 2)) {
                player.wait = 0;
                player.goal.tries = 0;
                if (selected == -1 && s.overlay != MODE_SELECT && s.overlay != CASTLE) {
                    player.learned[edge(s.overlay, player.tried_at, player.tried)] = at;
                    if (trace()) {
                        std::fprintf(stderr, "[mouse] %04X: %.0f,%.0f to %.0f,%.0f\n", player.tried, player.tried_at.x,
                            player.tried_at.y, at.x, at.y);
                    }
                }
            } else if (--player.wait == 0 && !moved) {
                player.goal.tries++;
                if (selected == -1 && s.overlay != MODE_SELECT && s.overlay != CASTLE) {
                    player.learned[edge(s.overlay, player.tried_at, player.tried)] = player.tried_at;
                }
            }
            return player.held;
        }
        if (player.goal.on && !player.held) {
            player.goal.on = advance(s, seat);
            if (trace() && player.held) {
                std::fprintf(stderr, "[mouse] presses %04X\n", player.held);
            }
            if (!player.goal.on) {
                player.goal = {};
            }
        }
        return player.held;
    }
}

void menu_mouse::begin() {
    static bool done = false;
    if (!done) {
        done = true;
        SDL_AddEventWatch(watch, nullptr);
    }
}

void menu_mouse::frame(const uint8_t* rdram, int slot) {
    down = play(rdram, slot);
}

// The runtime's reading of a pad (MP3's main.cpp, runtime-patches/launcher.patch), from the game's controller thread.
bool combined_get_input(int player_index, uint16_t* buttons, float* x, float* y) {
    const bool there = recompinput::profiles::get_n64_input(player_index, buttons, x, y);
    if (player_index == 0) {
        *buttons |= down.load();
    }
    return there;
}
