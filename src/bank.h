// The coin bank's costume and Yoshi's colour (src/bank.cpp), for the boards and for an online match's files.

#pragma once

#include <string>

namespace combined_bank {
    // The bought costume all the players wear on every board, in board_costume's numbers (src/boards.cpp), the host's in
    // an online match; -1 none.
    int worn();
    // The bought colour Yoshi has (src/yoshi.h), the host's in an online match; -1 his own green.
    int yoshi();

    // For an online match's files (src/combined.cpp's combined_own_files and combined_use_own_files): this player's own
    // as lines, none on as the match's are to come, and one of the host's lines, false for another's.
    std::string own_lines();
    void use_hosts();
    bool use_line(const std::string& line);
}
