// The coin bank: what a party's four players end with goes in, a Star as 50 coins (mp3-patches/boards.c's party_over),
// and it buys minigames not yet played in the Mini-Game Room (mp3-patches/minigame_room.c). It is this player's, for
// every save file, as the played list is, in a file beside the launcher's ROMs ("coins 523"). The Stars that came in
// are counted too ("stars 12"), only to be shown on the castle's green computer (mp3-patches/records.c).
//
// In an online match every player's own bank gets the party's coins, as the minigames that come up go in every player's
// own list, but nothing is sold for the rest of the run: the room goes by the host's list then (src/combined.cpp's
// own_files_online), the same on every PC, and a bank is not.
//
// Rewind and save states put it back with the games, and the played list with it (src/combined.cpp): a party taken back
// and played on again pays in once, and a minigame's coins never come back with it left open.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "recomp.h"
#include "librecomp/game.hpp"

#include "rewind_state.h"

// src/combined.cpp's: whether the room goes by an online match's host's files, and a minigame opened in this player's
// room (its game, 1 to 3, and its ID; MP3's index from 0) as one that came up in a party is.
bool combined_room_online();
void combined_room_open(int game, int id);

namespace {
    constexpr int32_t MOST = 99999;
    constexpr int32_t STAR = 50;

    std::filesystem::path path() {
        return recomp::get_config_path() / "coin_bank.txt";
    }

    struct Bank {
        int32_t coins = 0; // to spend
        int32_t stars = 0; // ever put in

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
    if (combined_room_online() || price < 0 || bank().coins < price || !save({ bank().coins - price, bank().stars })) {
        ctx->r2 = 0;
        return;
    }
    bank().coins -= price;
    fprintf(stderr, "[combined] the coin bank: MP%d's minigame 0x%02X bought for %d, %d coins left\n", game, id, price,
        bank().coins);
    combined_room_open(game, id);
    ctx->r2 = 1;
}
