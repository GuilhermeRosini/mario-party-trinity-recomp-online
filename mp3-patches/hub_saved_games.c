// The combined program's: the board of a suspended party in MP3's Party Mode hub (its modesel overlay). With a party and
// a duel both suspended, the cannon asks which to go on with and shows the two in a panel each, the party's with its
// board's name in a picture, by GwSystem's current_board_index: Chilly Waters for a party on any guest board, as file
// select's panel was (mp3-patches/file_select.c, which has the rest of it).
//
// func_8010CC38_modesel is that whole question: it makes the panels hidden (func_8010C094_modesel, which unpacks the
// party into GwSystem, makes its panel, then unpacks the duel over it), shows them, moves the glove between them until A
// or B, and ends them. Here the party is unpacked once more first, to keep its guest board, and that board's name takes
// the name's place before the panels show. Nothing else in the hub names the suspended party's board.
//
// Written out in C from the game's own code (rom 0x4FF128).

#include "patches.h"
#include "game/board.h"

void func_8005086C_main(void); // the file's suspended party, unpacked into GwSystem and GwPlayer
void HuPrcVSleep(void);
void func_80105DD0_modesel(s32 slot, s32 picture); // a slot's sprite made, of a slot's picture
void func_80105F20_modesel(s32 slot);              // its sprite and picture ended
void func_80106000_modesel(s32 slot);              // hidden
void func_8010601C_modesel(s32 slot, s32 x, s32 y);
void func_80106194_modesel(s32 slot, s32 priority);
u16 func_80109A58_modesel(s32 player);             // the stick as the D-pad's buttons
void func_8010C094_modesel(void);                  // the two panels made
void func_8010C874_modesel(void);                  // shown
void func_8010CA30_modesel(void);                  // hidden
void func_8010CB34_modesel(void);                  // ended
void func_8010E000_modesel(s32 choice, s32* x, s32* y); // where the glove points at a choice
void func_8010E280_modesel(s32 slot, s32 choice);  // the glove moved there

// mp3-patches/file_select.c's.
s32 suspended_guest(void);
s32 guest_name_picture(s32 guest, s16* picture);

#define PRESSED (*(vu16*)0x800D5558) // the first controller's buttons newly pressed
#define PICTURES ((s16*)0x8010FE10)  // each slot's picture

#define GLOVE 1    // the glove's slot
#define NAME 0x14  // the party's board's
#define NAME_X 0x50
#define NAME_Y 0x6E // the middle of a name of one line
#define ONE_LINE 8

#define CHOICE_PARTY 0xE
#define CHOICE_DUEL 0xF

#define BUTTON_A 0x8000
#define BUTTON_B 0x4000
#define BUTTONS_WAY 0x0F00

RECOMP_PATCH s32 func_8010CC38_modesel(void) {
    s32 choice = CHOICE_PARTY;
    s32 guest, height, x, y;
    s16 picture;
    u16 buttons;

    func_8005086C_main();
    guest = suspended_guest();
    func_8010C094_modesel();
    if (guest != 0 && (height = guest_name_picture(guest, &picture)) != 0) {
        func_80105F20_modesel(NAME);
        PICTURES[NAME] = picture;
        func_80105DD0_modesel(NAME, NAME);
        func_80106194_modesel(NAME, 5);
        // The first line stays where a name of one line is.
        func_8010601C_modesel(NAME, NAME_X, NAME_Y + (height - ONE_LINE) / 2);
        func_80106000_modesel(NAME);
    }
    func_8010C874_modesel();
    for (;;) {
        func_8010E000_modesel(choice, &x, &y);
        func_8010601C_modesel(GLOVE, x, y);
        HuPrcVSleep();
        buttons = PRESSED;
        buttons |= func_80109A58_modesel(0);
        if (buttons & BUTTON_A) {
            break;
        }
        if (buttons & BUTTON_B) {
            choice = -1;
            break;
        }
        if (buttons & BUTTONS_WAY) {
            choice = choice == CHOICE_PARTY ? CHOICE_DUEL : CHOICE_PARTY;
            func_8010E280_modesel(GLOVE, choice);
        }
    }
    func_8010CA30_modesel();
    func_8010CB34_modesel();
    return choice;
}
