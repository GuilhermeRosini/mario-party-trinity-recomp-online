// The coin bank: what a party's four players end with goes in, a Star as 50 coins (mp3-patches/boards.c's party_over),
// and it buys minigames not yet played in the Mini-Game Room (mp3-patches/minigame_room.c) and costumes, to wear on
// any board (mp3-patches/records.c's bank page). It is this player's, for every save file, as the played list is, in a file
// beside the launcher's ROMs ("coins 523"). The Stars that came in are counted too ("stars 12"), only to be shown on the
// castle's green computer (mp3-patches/records.c). The costumes bought are there as bits ("costumes 5": 0 and 2), in
// src/costumes.h's numbers, and the one worn ("worn 2"), which all four players wear on every board of a party until it
// is taken off. They are MP2's five, for sale from the start, and five outfits themed on a board, each once a party was
// finished on it. Yoshi's colours (src/yoshi.cpp) are there the same way ("yoshis 5" and "yoshi 2").
//
// It sells special banks too, MP1's Lucky Box and Casino Box and two of the program's own ("specials 3", a bit each in
// Special's order, and "special 1", the one in use): each party's coins, the Stars' with them, come to more there, by a
// rule of its own. MP1's scene of the bank plays them (mp1-patches/bank.c), on every board.
//
// In an online match every player's own bank gets the party's coins, as the minigames that come up go in every player's
// own list, but nothing is sold for the rest of the run: the room goes by the host's list then (src/combined.cpp's
// own_files_online), the same on every PC, and a bank is not. The costume worn there is the host's ("C 2" among the
// files it sends), and so are Yoshi's colour ("Y 2") and the special bank ("S 1"), so that every PC has the same models
// and the same scene.
//
// Rewind and save states put it back with the games, and the played list with it (src/combined.cpp): a party taken back
// and played on again pays in once, and a minigame's coins never come back with it left open.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "recomp.h"
#include "librecomp/game.hpp"

#include "bank.h"
#include "board_records.h"
#include "costumes.h"
#include "rewind_state.h"
#include "yoshi.h"

// src/combined.cpp's: whether the room goes by an online match's host's files, and a minigame opened in this player's
// room (its game, 1 to 3, and its ID; MP3's index from 0) as one that came up in a party is.
bool combined_room_online();
void combined_room_open(int game, int id);
// src/boards.cpp's: whether there are costumes to wear, MP2's ROM being there, and whether MP1's is.
bool combined_boards_costumes();
bool combined_boards_mp1();

namespace {
    constexpr int32_t MOST = 99999;
    constexpr int32_t STAR = 50;
    constexpr int COSTUMES = COMBINED_COSTUMES;
    constexpr int SPECIALS = combined_bank::SPECIALS;
    constexpr int32_t LUCKY = 10; // the Lucky Box's percent, MP1's

    std::filesystem::path path() {
        return recomp::get_config_path() / "coin_bank.txt";
    }

    struct Bank {
        int32_t coins = 0; // to spend
        int32_t stars = 0; // ever put in
        int32_t costumes = 0; // bought, a bit each
        int32_t worn = -1;    // one of those, -1 none
        int32_t yoshis = 0;   // his colours bought, a bit each
        int32_t yoshi = -1;   // the one put on, -1 his own green
        int32_t specials = 0; // special banks bought, a bit each
        int32_t special = -1; // the one in use, -1 the plain one
        int32_t extra = 0;    // what it gave the last party, for the scene; not in the file

        bool operator==(const Bank&) const = default;
    };

    Bank& bank() {
        static Bank kept = [] {
            std::ifstream in(path());
            std::string word;
            int32_t value = 0;
            Bank read;
            while (in >> word >> value) {
                if (word == "coins" || word == "stars") {
                    (word == "coins" ? read.coins : read.stars) = std::clamp<int32_t>(value, 0, MOST);
                }
                else if (word == "costumes") {
                    read.costumes = value & ((1 << COSTUMES) - 1);
                }
                else if (word == "worn") {
                    read.worn = value;
                }
                else if (word == "yoshis") {
                    read.yoshis = value & ((1 << COMBINED_YOSHIS) - 1);
                }
                else if (word == "yoshi") {
                    read.yoshi = value;
                }
                else if (word == "specials") {
                    read.specials = value & ((1 << SPECIALS) - 1);
                }
                else if (word == "special") {
                    read.special = value;
                }
            }
            if (read.worn < 0 || read.worn >= COSTUMES || (read.costumes >> read.worn & 1) == 0) {
                read.worn = -1;
            }
            if (read.yoshi < 0 || read.yoshi >= COMBINED_YOSHIS || (read.yoshis >> read.yoshi & 1) == 0) {
                read.yoshi = -1;
            }
            if (read.special < 0 || read.special >= SPECIALS || (read.specials >> read.special & 1) == 0) {
                read.special = -1;
            }
            return read;
        }();
        return kept;
    }

    // Written beside and put in the old one's place, so a run ended meanwhile leaves one of the two whole.
    bool save(const Bank& value) {
        std::error_code ec;
        std::filesystem::create_directories(recomp::get_config_path(), ec);
        std::filesystem::path next = path();
        next += ".new";
        {
            std::ofstream out(next, std::ios::trunc);
            out << "coins " << value.coins << "\nstars " << value.stars << '\n';
            if (value.costumes != 0) {
                out << "costumes " << value.costumes << '\n';
            }
            if (value.worn >= 0) {
                out << "worn " << value.worn << '\n';
            }
            if (value.yoshis != 0) {
                out << "yoshis " << value.yoshis << '\n';
            }
            if (value.yoshi >= 0) {
                out << "yoshi " << value.yoshi << '\n';
            }
            if (value.specials != 0) {
                out << "specials " << value.specials << '\n';
            }
            if (value.special >= 0) {
                out << "special " << value.special << '\n';
            }
            out.close();
            if (!out) {
                ec = std::make_error_code(std::errc::io_error);
            }
        }
        if (!ec) {
            std::filesystem::rename(next, path(), ec);
        }
        if (ec) {
            fprintf(stderr, "[combined] the coin bank could not be written to %s\n", path().string().c_str());
            return false;
        }
        return true;
    }

    KeptRecords<Bank> bank_kept(bank, [] { save(bank()); });

    int hosts_worn = -1, hosts_yoshi = -1, hosts_special = -1; // an online match's

    // Whether a costume is for sale: MP2's are, an outfit once its board was played, a party finished there. The guest
    // boards' are counted here (src/board_records.cpp), MP3's in its save, nine bytes a board in RAM, the games first.
    bool for_sale(uint8_t* rdram, int costume) {
        constexpr gpr MP3_COUNTS = (gpr)(int32_t)0x800CC0E7;
        static constexpr struct { const char* guest; int own; } boards[COMBINED_OUTFITS] = {
            { "mp1-peachs-birthday-cake", -1 }, { "mp1-warios-battle-canyon", -1 }, { "mp2-bowser-land", -1 },
            { nullptr, 0 }, { nullptr, 4 }, // Chilly Waters, Creepy Cavern, by current_board_index
        };
        if (costume < COMBINED_MP2_COSTUMES) {
            return true;
        }
        const auto& board = boards[costume - COMBINED_MP2_COSTUMES];
        return board.guest != nullptr ? combined_board_records::games(board.guest) > 0
            : MEM_BU(9 * board.own, MP3_COUNTS) != 0;
    }
}

int combined_bank::worn() {
    return combined_room_online() ? hosts_worn : bank().worn;
}

int combined_bank::yoshi() {
    // For a test, a colour whatever the bank has.
    static const char* tested = std::getenv("COMBINED_YOSHI");
    return tested != nullptr ? std::atoi(tested) : combined_room_online() ? hosts_yoshi : bank().yoshi;
}

int combined_bank::special() {
    // For a test, one whatever the bank has.
    static const char* tested = std::getenv("COMBINED_SPECIAL_BANK");
    return !combined_boards_mp1() ? -1 : tested != nullptr ? std::clamp(std::atoi(tested), -1, SPECIALS - 1)
        : combined_room_online() ? hosts_special : bank().special;
}

int combined_bank::extra() {
    return bank().extra;
}

void combined_bank::bet(int won) {
    bank().coins = std::clamp<int32_t>(bank().coins + won, 0, MOST);
    fprintf(stderr, "[combined] the coin bank: the Casino Box %s, %d coins, %d coins now\n",
        won > 0 ? "doubled the party's" : won < 0 ? "halved the party's" : "left the party's as they were", won, bank().coins);
    save(bank());
}

int combined_bank::before(int banked) {
    return combined_room_online() ? 0 : std::max(bank().coins - banked, 0);
}

std::string combined_bank::own_lines() {
    return (bank().worn < 0 ? "" : "C " + std::to_string(bank().worn) + '\n')
        + (bank().yoshi < 0 ? "" : "Y " + std::to_string(bank().yoshi) + '\n')
        + (bank().special < 0 ? "" : "S " + std::to_string(bank().special) + '\n');
}

void combined_bank::use_hosts() {
    hosts_worn = hosts_yoshi = hosts_special = -1;
}

bool combined_bank::use_line(const std::string& line) {
    static const struct { char letter; int count; int* hosts; const char* what; } kinds[] = {
        { 'C', COSTUMES, &hosts_worn, "costume" }, { 'Y', COMBINED_YOSHIS, &hosts_yoshi, "colour of Yoshi" },
        { 'S', SPECIALS, &hosts_special, "special bank" },
    };
    for (const auto& kind : kinds) {
        if (line.size() == 3 && line[0] == kind.letter && line[1] == ' ' && line[2] >= '0' && line[2] < '0' + kind.count) {
            *kind.hosts = line[2] - '0';
            fprintf(stderr, "[combined] the host's %s: %c\n", kind.what, line[2]);
            return true;
        }
    }
    return false;
}

// combined_bank_coins(): the coins in the bank, -1 where nothing is sold (an online match).
extern "C" void combined_bank_coins(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = combined_room_online() ? -1 : bank().coins;
}

// combined_bank_stars(): the Stars ever put in the bank. Not for an online match, as they differ on each PC.
extern "C" void combined_bank_stars(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = bank().stars;
}

// combined_bank_deposit(coins, stars, players, winner): a party's, all its players' together, with what the special bank
// in use adds: the Lucky Box a tenth, the Player and the Winner Bank those percent, worked out from the party's players
// (mp3-patches/boards.c), and the Casino Box nothing yet, as its scene is the bet (combined_bank::bet). The coins they
// came to.
extern "C" void combined_bank_deposit(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int32_t stars = std::clamp<int32_t>((int32_t)ctx->r5, 0, 4 * 99);
    const int32_t in = std::clamp<int32_t>((int32_t)ctx->r4, 0, 4 * 999) + stars * STAR;
    const int special = combined_bank::special();
    const int32_t percent = special == combined_bank::LUCKY_BOX ? LUCKY
        : special == combined_bank::PLAYER_BANK ? (int32_t)ctx->r6
        : special == combined_bank::WINNER_BANK ? (int32_t)ctx->r7 : 0;
    bank().extra = in * std::clamp<int32_t>(percent, 0, 100) / 100;
    bank().coins = std::min(bank().coins + in + bank().extra, MOST);
    bank().stars = std::min(bank().stars + stars, MOST);
    fprintf(stderr, "[combined] the coin bank: %d coins and %d Stars in, special bank %d, %d more, %d coins now\n",
        (int32_t)ctx->r4, (int32_t)ctx->r5, special, bank().extra, bank().coins);
    save(bank());
    ctx->r2 = in + bank().extra;
}

// combined_bank_buy(game, id, price): that minigame bought, open in the room from now on; 0 where the bank has too few
// coins, or could not be written.
extern "C" void combined_bank_buy(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int game = (int32_t)ctx->r4;
    const int id = (int32_t)ctx->r5;
    const int32_t price = (int32_t)ctx->r6;
    Bank after = bank();
    after.coins -= price;
    if (combined_room_online() || price < 0 || after.coins < 0 || !save(after)) {
        ctx->r2 = 0;
        return;
    }
    bank() = after;
    fprintf(stderr, "[combined] the coin bank: MP%d's minigame 0x%02X bought for %d, %d coins left\n", game, id, price,
        bank().coins);
    combined_room_open(game, id);
    ctx->r2 = 1;
}

// combined_bank_costumes(): the costumes bought, a bit each, from bit 10 those not for sale yet, a bit each, and from bit
// 20 the one worn + 1, 0 none; -1 where there are none to sell (an online match, or no MP2).
extern "C" void combined_bank_costumes(uint8_t* rdram, recomp_context* ctx) {
    if (combined_room_online() || !combined_boards_costumes()) {
        ctx->r2 = -1;
        return;
    }
    int32_t state = bank().costumes | (bank().worn + 1) << 20;
    for (int i = 0; i < COSTUMES; i++) {
        if (!for_sale(rdram, i)) {
            state |= 1 << (10 + i);
        }
    }
    ctx->r2 = state;
}

// combined_bank_costume(costume, price): that costume put on, bought first if it isn't yet, or taken off if it is the one
// worn; 0 where the bank has too few coins, it isn't for sale yet, or the bank could not be written.
extern "C" void combined_bank_costume(uint8_t* rdram, recomp_context* ctx) {
    const int costume = (int32_t)ctx->r4;
    const int32_t price = (int32_t)ctx->r5;
    ctx->r2 = 0;
    if (combined_room_online() || costume < 0 || costume >= COSTUMES || price < 0) {
        return;
    }
    Bank after = bank();
    const bool bought = (after.costumes >> costume & 1) != 0;
    if (!bought && !for_sale(rdram, costume)) {
        return;
    }
    if (!bought) {
        after.coins -= price;
        after.costumes |= 1 << costume;
    }
    after.worn = bought && after.worn == costume ? -1 : costume;
    if (after.coins < 0 || !save(after)) {
        return;
    }
    bank() = after;
    fprintf(stderr, "[combined] the coin bank: costume %d %s, %d coins left\n", costume,
        !bought ? "bought and put on" : after.worn < 0 ? "taken off" : "put on", after.coins);
    ctx->r2 = 1;
}

// combined_bank_yoshis(): Yoshi's colours bought, a bit each, and from bit 20 the one put on + 1, 0 his own green; -1 where
// nothing is sold (an online match).
extern "C" void combined_bank_yoshis(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = combined_room_online() ? -1 : bank().yoshis | (bank().yoshi + 1) << 20;
}

// combined_bank_yoshi(colour, price): that colour put on Yoshi, bought first if it isn't yet, or, if he has it on, his own
// green again; 0 where the bank has too few coins, or could not be written.
extern "C" void combined_bank_yoshi(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int colour = (int32_t)ctx->r4;
    const int32_t price = (int32_t)ctx->r5;
    ctx->r2 = 0;
    if (combined_room_online() || colour < 0 || colour >= COMBINED_YOSHIS || price < 0) {
        return;
    }
    Bank after = bank();
    const bool bought = (after.yoshis >> colour & 1) != 0;
    if (!bought) {
        after.coins -= price;
        after.yoshis |= 1 << colour;
    }
    after.yoshi = bought && after.yoshi == colour ? -1 : colour;
    if (after.coins < 0 || !save(after)) {
        return;
    }
    bank() = after;
    fprintf(stderr, "[combined] the coin bank: Yoshi's colour %d %s, %d coins left\n", colour,
        !bought ? "bought and put on" : after.yoshi < 0 ? "taken off" : "put on", after.coins);
    ctx->r2 = 1;
}

// combined_bank_specials(): the special banks bought, a bit each, and from bit 20 the one in use + 1, 0 the plain one; -1
// where nothing is sold (an online match, or no MP1, whose scene they need).
extern "C" void combined_bank_specials(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = combined_room_online() || !combined_boards_mp1() ? -1 : bank().specials | (bank().special + 1) << 20;
}

// combined_bank_special(special, price): that bank used from now on, bought first if it isn't yet, or, if it is in use,
// the plain one again; 0 where the bank has too few coins, or could not be written.
extern "C" void combined_bank_special(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int special = (int32_t)ctx->r4;
    const int32_t price = (int32_t)ctx->r5;
    ctx->r2 = 0;
    if (combined_room_online() || !combined_boards_mp1() || special < 0 || special >= SPECIALS || price < 0) {
        return;
    }
    Bank after = bank();
    const bool bought = (after.specials >> special & 1) != 0;
    if (!bought) {
        after.coins -= price;
        after.specials |= 1 << special;
    }
    after.special = bought && after.special == special ? -1 : special;
    if (after.coins < 0 || !save(after)) {
        return;
    }
    bank() = after;
    fprintf(stderr, "[combined] the coin bank: special bank %d %s, %d coins left\n", special,
        !bought ? "bought and in use" : after.special < 0 ? "no longer in use" : "in use", after.coins);
    ctx->r2 = 1;
}
