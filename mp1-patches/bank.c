// The end of a party (#583): MP1's results (its overlay 0x64) end with the coins and Stars its players kept going into
// the coin bank. The program plays that scene alone, after MP3's own Results (src/combined.cpp's combined_bank_scene,
// docs/decisions.md 94), and nothing else ever goes to this overlay in it: MP1's party end leaves for MP3's Results
// (mp1_goto_hook). So its table is left out, and what MP1 counts and saves on its way out, which is MP3's to do.
//
// The scene has MP1's own special banks, by the box the Mushroom Bank gave: the Lucky Box's interest, and the Casino Box's
// light over three answers until a player's A or B. They are the program's here (src/bank.cpp), with two more, the Player
// and the Winner Bank, which are the plain box with the Lucky Box's words. MP1's go by the party's coins alone. Here a
// Star is worth coins in the bank too (docs/decisions.md 76), so with a special bank those fall in after the players' own,
// and its words and its bet are about them all.
#include "patches.h"

// The status panels: made, each player's place on its panel, its corner by that place, one brought in.
void func_80054744(s32 player, s32 corner);
void func_8004F754(void* number, s32 x, s32 y);
void func_800F8CFC_ResultsEternalStar2(void); // the table, which the overlay's start made, gone
void func_800FB930_ResultsEternalStar2(void); // the bank and its sums made
void func_800F9C74_ResultsEternalStar2(void* fall); // coins falling into the bank, one frame
void func_800FA61C_ResultsEternalStar2(void); // the scene, which ends the overlay's part (0x800F5144) and never returns
// What the overlay made, freed as its own way out does.
void func_800FC090_ResultsEternalStar2(void);
void func_800FBE58_ResultsEternalStar2(void);
void func_800532F4(void);
void MBModelClose(void);

// src/combined.cpp's, of this scene: 0 the special bank in use, src/bank.h's number, -1 none; 1 what the party's Stars are
// worth in coins; 2 what the bank gave.
s32 combined_bank_special_scene(s32 what);
__asm__(".globl combined_bank_special_scene\n combined_bank_special_scene = 0x8F001010\n");
enum { LUCKY_BOX, CASINO_BOX, PLAYER_BANK, WINNER_BANK };

#define PLAYERS 4
#define STARS(player) (*(s16*)(0x800F32BC + (player) * 0x30))
#define COINS(player) (*(s16*)(0x800F32B8 + (player) * 0x30))
#define RANKING ((s16*)0x800ED154)     // the players from first to fourth
#define BONUS_STARS ((s16*)0x800ED168) // each player's, none here: MP3 has added them already
#define STARS_BEFORE ((s32*)0x800FC508)
#define CORNERS ((s32*)0x800FC138)
#define SUMS ((void**)0x800FC4BC)      // the coins' and the Stars', each a number, an x and a picture
#define SUMS_X (*(s16*)0x800FC52C)
#define SUMS_X_STARS (*(s16*)0x800FC594)
#define SUM_COIN (*(s16*)0x800FC4CA)
#define SUM_STAR (*(s16*)0x800FC4CE)
#define SLIDE_FROM 0xE0                // MP1's is 0, just right of its own screen, which a wide window shows
#define COINS_Y 0xAA
#define STARS_Y 0xCC
#define BANK (*(s32*)0x800ED140)
#define BANK_MOST 99999
#define BOX (*(s8*)0x800ED147)         // whose model stands there and what it does: 0 the plain one, 1 Lucky, 2 Casino
#define COINS_IN (*(s32*)0x800FC4B0)   // the coins to fall in next, and what the words say
#define COINS_BET (*(s32*)0x800FC4B4)  // the party's, as far as the bank has room: the Casino Box takes half of them
#define FALL 0x5A                      // frames until coins have fallen in
#define MUSIC_LEVEL (*(s16*)0x800CDB00) // times 256: MP3's song's, which plays on under the scene (mp3_music)
#define FADE_FRAMES 0x4B

typedef struct {
    /* 0x00 */ char unk_00[0x18];
    /* 0x18 */ f32 each_frame;
    /* 0x1C */ char unk_1C[0x14];
    /* 0x30 */ f32 due;
    /* 0x34 */ char unk_34[0x18];
    /* 0x4C */ u8 whose; // a player's place, or 4 for COINS_IN
} Fall;

static s8 special;    // the bank in use, until its coins are in
static s32 room;      // the bank's, before the party's coins
static s32 party;     // the players' coins, which their panels count down to 0 as they fall in

// The wait while the players' coins fall in, the scene's first call of it, and then the special bank's turn. What comes
// next reads COINS_IN: the Lucky Box gives a tenth of it, the Casino Box doubles it. The scene calls it again for the
// Casino Box's coins, with nothing left to do here.
RECOMP_PATCH void func_800FA5E0_ResultsEternalStar2(s32 coins) {
    s32 stars, all;
    Fall* fall;

    HuPrcSleep(coins == 1 ? 0x1E : coins == 2 ? 0x3C : FALL);
    if (special < 0) {
        return;
    }
    stars = combined_bank_special_scene(1);
    all = party + stars;
    if (stars > 0) {
        COINS_IN = stars;
        fall = (Fall*)omAddObj(0x1000, 0, 0, -1, func_800F9C74_ResultsEternalStar2);
        fall->each_frame = stars / 60.0f;
        fall->due = 1.0f;
        fall->whose = 4;
        HuPrcSleep(FALL);
    }
    COINS_IN = special == CASINO_BOX ? all : combined_bank_special_scene(2) * 10;
    COINS_BET = all < room ? all : room;
    special = -1;
}

// The overlay's main process, from where its table has gone.
RECOMP_PATCH void func_800FB0A4_ResultsEternalStar2(void) {
    s32 i;
    s32 x;

    func_800F8CFC_ResultsEternalStar2();
    SetFadeInTypeAndTime(0, 0x10);
    HuPrcSleep(0x1A);
    party = 0;
    for (i = 0; i < PLAYERS; i++) {
        party += COINS(i);
        STARS_BEFORE[i] = STARS(i);
        STARS(i) += BONUS_STARS[i];
    }
    special = combined_bank_special_scene(0);
    room = BANK_MOST - BANK;
    BOX = special == LUCKY_BOX ? 1 : special == CASINO_BOX ? 2 : 0;
    func_800FB930_ResultsEternalStar2();
    if (special == PLAYER_BANK || special == WINNER_BANK) {
        BOX = 1; // its model is made
    }
    func_800544E4();
    for (i = 0; i < PLAYERS; i++) {
        func_80054834(RANKING[i], i + 0x1C);
        func_80054744(RANKING[i], i);
    }
    // The sums slide in from the right as the panels come.
    for (x = SLIDE_FROM; x >= -0x140; x -= 0x10) {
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
    func_800FA61C_ResultsEternalStar2();
}

// Its way out, once the screen is black. MP1's song takes twice as long to fade as the picture, and goes on into what
// comes next; MP3's goes with the picture, as MP3 is back at once.
RECOMP_PATCH void func_800FB76C_ResultsEternalStar2(void) {
    if (func_80072718() != 0) {
        MUSIC_LEVEL = MUSIC_LEVEL > 0x7FFF / FADE_FRAMES ? MUSIC_LEVEL - 0x7FFF / FADE_FRAMES : 0;
        return;
    }
    func_800FC090_ResultsEternalStar2();
    func_800FBE58_ResultsEternalStar2();
    func_8004F5F0();
    func_80054654();
    func_80070ED4();
    func_800532F4();
    MBModelClose();
    omOvlReturnEx(1);
}
