// The coin bank: what a party's four players end with goes in, a Star as 50 coins (mp3-patches/boards.c's party_over),
// and it buys minigames not yet played in the Mini-Game Room (mp3-patches/minigame_room.c) and costumes, to wear on
// any board (mp3-patches/records.c's bank page). It is this player's, for every save file, as the played list is, in a file
// beside the launcher's ROMs ("coins 523"). The Stars that came in are counted too ("stars 12"), only to be shown on the
// castle's green computer (mp3-patches/records.c). The costumes bought are there as bits ("costumes 5": 0 and 2), in
// src/costumes.h's numbers, and the one worn ("worn 2"), which all four players wear on every board of a party until it
// is taken off. They are MP2's five, for sale from the start, and five outfits themed on a board, each once a party was
// finished on it. Yoshi's colours (src/yoshi.cpp) are there the same way ("yoshis 5" and "yoshi 2").
//
// In an online match every player's own bank gets the party's coins, as the minigames that come up go in every player's
// own list, but nothing is sold for the rest of the run: the room goes by the host's list then (src/combined.cpp's
// own_files_online), the same on every PC, and a bank is not. The costume worn there is the host's ("C 2" among the
// files it sends), and so is Yoshi's colour ("Y 2"), so that every PC has the same models.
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
// src/boards.cpp's: whether there are costumes to wear, MP2's ROM being there.
bool combined_boards_costumes();

namespace {
    constexpr int32_t MOST = 99999;
    constexpr int32_t STAR = 50;
    constexpr int COSTUMES = COMBINED_COSTUMES;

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
            }
            if (read.worn < 0 || read.worn >= COSTUMES || (read.costumes >> read.worn & 1) == 0) {
                read.worn = -1;
            }
            if (read.yoshi < 0 || read.yoshi >= COMBINED_YOSHIS || (read.yoshis >> read.yoshi & 1) == 0) {
                read.yoshi = -1;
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

    int hosts_worn = -1, hosts_yoshi = -1; // an online match's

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

int combined_bank::before(int banked) {
    return combined_room_online() ? 0 : std::max(bank().coins - banked, 0);
}

std::string combined_bank::own_lines() {
    return (bank().worn < 0 ? "" : "C " + std::to_string(bank().worn) + '\n')
        + (bank().yoshi < 0 ? "" : "Y " + std::to_string(bank().yoshi) + '\n');
}

void combined_bank::use_hosts() {
    hosts_worn = hosts_yoshi = -1;
}

bool combined_bank::use_line(const std::string& line) {
    const bool colour = line.rfind("Y ", 0) == 0;
    if (line.size() != 3 || (!colour && line.rfind("C ", 0) != 0) || line[2] < '0'
        || line[2] >= '0' + (colour ? COMBINED_YOSHIS : COSTUMES)) {
        return false;
    }
    (colour ? hosts_yoshi : hosts_worn) = line[2] - '0';
    fprintf(stderr, "[combined] the host's %s: %c\n", colour ? "colour of Yoshi" : "costume", line[2]);
    return true;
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

// combined_bank_deposit(coins, stars): a party's, all its players' together. The coins they came to.
extern "C" void combined_bank_deposit(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int32_t stars = std::clamp<int32_t>((int32_t)ctx->r5, 0, 4 * 99);
    const int32_t in = std::clamp<int32_t>((int32_t)ctx->r4, 0, 4 * 999) + stars * STAR;
    bank().coins = std::min(bank().coins + in, MOST);
    bank().stars = std::min(bank().stars + stars, MOST);
    fprintf(stderr, "[combined] the coin bank: %d coins and %d Stars in, %d coins now\n", (int32_t)ctx->r4,
        (int32_t)ctx->r5, bank().coins);
    save(bank());
    ctx->r2 = in;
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
