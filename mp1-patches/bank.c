// The end of a party (#583): MP1's results (its overlay 0x64) end with the coins and Stars its players kept going into
// the coin bank. The program plays that scene alone, after MP3's own Results (src/combined.cpp's combined_bank_scene,
// docs/decisions.md 91), and nothing else ever goes to this overlay in it: MP1's party end leaves for MP3's Results
// (mp1_goto_hook). So its table is left out, and what MP1 counts and saves on its way out, which is MP3's to do.
#include "patches.h"

void SetFadeInTypeAndTime(s16 type, s16 frames);
s32 func_80072718(void); // whether the screen still fades
void HuPrcSleep(s32 frames);
void HuPrcVSleep(void);
s16 omOvlReturnEx(s16);
// The status panels: made, each player's place on its panel, its corner by that place, one brought in.
void func_800544E4(void);
void func_80054834(s32 player, s32 place);
void func_80054744(s32 player, s32 corner);
void func_80054868(s32 corner);
void func_8004F754(void* number, s32 x, s32 y);
void func_80066DC4(s16 group, s16 sprite, s16 x, s16 y);
void func_800F8CFC_ResultsScene(void); // the table, which the overlay's start made, gone
void func_800FB8C8_ResultsScene(void); // the bank and its sums made
void func_800FA61C_ResultsScene(void); // the scene, which ends the overlay's part (0x800F5144) and never returns
// What the overlay made, freed as its own way out does.
void func_800FC028_ResultsScene(void);
void func_800FBDF0_ResultsScene(void);
void func_8004F5F0(void);
void func_80054654(void);
void func_80070ED4(void);
void func_800532F4(void);
void MBModelClose(void);

#define PLAYERS 4
#define STARS(player) (*(s16*)(0x800F32BC + (player) * 0x30))
#define RANKING ((s16*)0x800ED154)     // the players from first to fourth
#define BONUS_STARS ((s16*)0x800ED168) // each player's, none here: MP3 has added them already
#define STARS_BEFORE ((s32*)0x800FC498)
#define CORNERS ((s32*)0x800FC0C8)
#define SUMS ((void**)0x800FC44C)      // the coins' and the Stars', each a number, an x and a picture
#define SUMS_X (*(s16*)0x800FC4BC)
#define SUMS_X_STARS (*(s16*)0x800FC524)
#define SUM_COIN (*(s16*)0x800FC45A)
#define SUM_STAR (*(s16*)0x800FC45E)
#define COINS_Y 0xAA
#define STARS_Y 0xCC

// The overlay's main process, from where its table has gone.
RECOMP_PATCH void func_800FB054_ResultsScene(void) {
    s32 i;
    s32 x;

    func_800F8CFC_ResultsScene();
    SetFadeInTypeAndTime(0, 0x10);
    HuPrcSleep(0x1A);
    for (i = 0; i < PLAYERS; i++) {
        STARS_BEFORE[i] = STARS(i);
        STARS(i) += BONUS_STARS[i];
    }
    func_800FB8C8_ResultsScene();
    func_800544E4();
    for (i = 0; i < PLAYERS; i++) {
        func_80054834(RANKING[i], i + 0x1C);
        func_80054744(RANKING[i], i);
    }
    // The sums slide in from the right as the panels come.
    for (x = 0; x >= -0x140; x -= 0x10) {
        func_8004F754(SUMS[0], x + 0x172, COINS_Y);
        func_8004F754(SUMS[1], x + 0x172, STARS_Y);
        func_80066DC4(SUMS_X, 0, x + 0x190, COINS_Y);
        func_80066DC4(SUMS_X_STARS, 0, x + 0x190, STARS_Y);
        func_80066DC4(SUM_COIN, 0, x + 0x1A4, COINS_Y);
        func_80066DC4(SUM_STAR, 0, x + 0x1A4, STARS_Y);
        HuPrcVSleep();
        if (x == 0) {
            for (i = 0; i < PLAYERS; i++) {
                func_80054868(CORNERS[i]);
            }
        }
    }
    func_800FA61C_ResultsScene();
}

// Its way out, once the screen is black.
RECOMP_PATCH void func_800FB71C_ResultsScene(void) {
    if (func_80072718() != 0) {
        return;
    }
    func_800FC028_ResultsScene();
    func_800FBDF0_ResultsScene();
    func_8004F5F0();
    func_80054654();
    func_80070ED4();
    func_800532F4();
    MBModelClose();
    omOvlReturnEx(1);
}
