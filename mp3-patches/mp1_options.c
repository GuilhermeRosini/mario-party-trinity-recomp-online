// The combined program's: MP1's party options at MP3's party setup (its msetup overlay, 0x78), on any board: all on on
// an MP1 board, and on MP2's and MP3's, whose own games haven't them, all off until they are turned on. MP2's Bowser
// Bomb is a row after them on every board, on until it is turned off, and Pirate Land has one of its own last (its dock
// spaces as ? spaces, off until it is turned on). MP3
// asks its rules one at a time, Tumble's window saying what each is (the number of turns, the Mini-Game option,
// Bonus), each a step of func_80107FB4_msetup's table; Bonus's step (501C00.c's func_80107E48_msetup, its mode 7) is
// patched here to ask MP1's options after it: a window of rows, one for each
// option with its state, and OK, as MP3's windows give a choice; A on a row turns it on or off, OK goes on to MP3's
// "Are these settings OK?", B back to Bonus. src/boards.cpp keeps the rows' options (combined_mp1_options), an MP1
// board's and the others' apart and the Bomb's one for all, and the party keeps them in its boardData
// (mp3-patches/boards.c's MP1_OPTIONS, NO_BOMB and PL_DOCKS).

#include "patches.h"

extern s16 D_8011A882_msetup; // the setup's mode: its step sets it and waits for 0
extern s16 D_8011A886_msetup; // the mode's answer: 0 its first, negative B
extern u8 D_8011AA43_msetup;  // Bonus, given (1) or not
extern s16 D_8011A948_msetup; // the pad setting up the party
void HuPrcVSleep(void);
void func_8010B82C_msetup(s32 message);

// The native (src/boards.cpp): the options the rows show, a bit each, set to set first where set is 0 or more, and from
// ROWS_SHIFT up which rows the board has: the blocks' with MP1, the item shops' and battle spaces' on its boards only,
// the Bomb's with MP2, the docks' on Pirate Land.
s32 combined_mp1_options(s32 set);
__asm__(".globl combined_mp1_options\n combined_mp1_options = 0x8F000F78\n");

#define MODE_BONUS 7
#define ROWS 10 // MP1_OPTIONS's bits, in their order, then the Bomb's and the docks'
#define ROWS_SHIFT 16
#define ROWS_X 0x24
#define ROWS_Y(n) ((n) < 8 ? 0x02 + (8 - (n)) * 5 : 0x02)
#define ROWS_W 0x74
#define ROWS_H(n) (((n) + 2) * 14)

// Each option's row: MP1's blocks by MP1's names, then, on an MP1 board only, MP3's item shops and MP2's
// battle spaces, which none had (off at first): MP2's and MP3's boards have those of their own. Then MP2's Bomb, and
// Pirate Land's docks (\xC3 a question mark).
static const char* const row_names[ROWS] = { "Event Block", "Speed Block", "Slow Block",
                                             "Warp Block",  "Plus Block",  "Minus Block",
                                             "Item Shop",   "Battle Spaces", "Bowser Bomb",
                                             "Dock \xC3 Spaces" };
// Tumble's: MP3's text (0x05 0x0F to 0x16 0x19 its colour, 0x5C an apostrophe, 0x85 a full stop).
static const char ask_text[] __attribute__((aligned(8))) =
    "\x0B" "Choose this board\\s\n\x05\x0F" "Mario Party\x16\x19 options\x85";
static char rows_text[ROWS * 32 + 16] __attribute__((aligned(8)));

static char* text_add(char* at, const char* s) {
    while (*s != 0) {
        *at++ = *s++;
    }
    return at;
}

// The rows as MP3's choices (0x0C to 0x0D each), an option's state after its name, On in colour.
static void rows_write(s32 options) {
    char* at = rows_text;
    s32 i;

    *at++ = 0x0B;
    for (i = 0; i < ROWS; i++) {
        if (!(options & (1 << (i + ROWS_SHIFT)))) {
            continue;
        }
        *at++ = 0x0C;
        at = text_add(at, row_names[i]);
        at = text_add(at, (options & (1 << i)) ? "  \x05\x0F" "On\x16\x19" : "  Off");
        *at++ = 0x0D;
        *at++ = '\n';
    }
    *at++ = 0x0C;
    at = text_add(at, "OK");
    *at++ = 0x0D;
    *at = 0;
}

// The option of the row-th row shown.
static s32 row_option(s32 options, s32 row) {
    s32 i;

    for (i = 0; i < ROWS; i++) {
        if ((options & (1 << (i + ROWS_SHIFT))) && row-- == 0) {
            break;
        }
    }
    return i;
}

// The rows' step: 0 on OK, -1 on B. Nothing (0) where the board has no rows, without MP1 and MP2.
static s32 mp1_rows(void) {
    s32 options = combined_mp1_options(-1);
    s32 rows = 0;
    s32 row = 0;
    s32 i;
    s16 window;

    for (i = 0; i < ROWS; i++) {
        rows += (options >> (i + ROWS_SHIFT)) & 1;
    }
    if (rows == 0) {
        return 0;
    }
    func_8010B82C_msetup((s32)(u32)ask_text);
    window = func_80061188_main(-1, ROWS_X, ROWS_Y(rows), ROWS_W, ROWS_H(rows), 0);
    func_8005FE54_main(window, 1 << D_8011A948_msetup);
    rows_write(options);
    func_8005B43C_main(window, (s32)(u32)rows_text, -1, -1);
    func_80061388_main(window);
    while (1) {
        while (func_8005E0C0_main(window) != 0) {
            HuPrcVSleep();
        }
        row = func_8005E1D8_main(window, row, 0);
        if (row < 0 || row >= rows) {
            break;
        }
        options = combined_mp1_options((options ^ (1 << row_option(options, row))) & ((1 << ROWS) - 1));
        rows_write(options);
        func_8005B43C_main(window, (s32)(u32)rows_text, -1, -1);
    }
    func_80061A5C_main(window, 0);
    func_8005F364_main(window);
    return row < 0 ? -1 : 0;
}

// Bonus's step, as MP3's (its mode, then its answer in D_8011AA43), then MP1's options; B on them asks
// Bonus again. The next step's index, the one before on B.
RECOMP_PATCH s16 func_80107E48_msetup(s16 step) {
    while (1) {
        D_8011A882_msetup = MODE_BONUS;
        while (D_8011A882_msetup != 0) {
            HuPrcVSleep();
        }
        D_8011AA43_msetup = D_8011A886_msetup == 0 ? 1 : 0;
        if (D_8011A886_msetup < 0) {
            return step - 1;
        }
        if (mp1_rows() >= 0) {
            return step + 1;
        }
    }
}
