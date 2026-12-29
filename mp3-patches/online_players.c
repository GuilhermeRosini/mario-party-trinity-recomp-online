// The combined program's: how many play, in an online match. MP3's party setup (its msetup overlay, 0x78) asks "How many
// will play this time?", its hand on 1 at first, and makes the rest computer players: whoever set a room of two up with
// A alone left the second player's character to the computer. Online every player in the room plays: the hand starts on
// the match's count, and an answer below it is put back to it, so only a place nobody has is the computer's. A duel's
// question, for its two places, goes the same way. Offline both are MP3's.
//
// The setup asks each of its questions through a table by its mode (func_80117820_msetup), which its overlay's load
// brings back; the setup's first step, which finds the players' pads, puts the two functions below in it.

#include "patches.h"

typedef struct StarLift {
    char unk_00[4];
    s16 choice; // the hand's place, from 0; below 0 for none yet, and for B
} StarLift;

typedef s32 (*AskFunc)(StarLift* lift);

extern u32 prc_zero_dead_stack; // the engine's patches/process.c: on in an online match (MP3's patches/netplay.c)
extern u8 D_8011AA30_msetup[4]; // each player's pad: the pads with a controller, then the others
extern u8 D_8011AA34_msetup[4];
extern u8 D_8011AA38_msetup[4];
extern u8 D_8011AA3C_msetup[4];
extern u8 D_8011AA40_msetup[8]; // the setup's answers: people, computers, handicap, Bonus, controllers, board, ...
extern s16 D_8011A948_msetup;   // the pad setting up the party
extern AskFunc D_80119FF0_msetup[];

#define PEOPLE D_8011AA40_msetup[0]
#define COMPUTERS D_8011AA40_msetup[1]
#define CONTROLLERS D_8011AA40_msetup[4]
#define MODE_PARTY 1 // the table's "How many will play this time?"
#define MODE_DUEL 9
#define NO_PAD 0xFF

s32 func_8010F87C_msetup(StarLift* lift); // MP3's question for a party
s32 func_801167B8_msetup(StarLift* lift); // and for a duel
s32 CheckControllerRead(s16 pad);         // whether the pad has a controller

static s32 ask_online(StarLift* lift, AskFunc ask, s32 places) {
    s32 people = CONTROLLERS < places ? CONTROLLERS : places;
    s32 answer;

    if (people < 1) {
        return ask(lift);
    }
    PEOPLE = people;
    lift->choice = people - 1;
    answer = ask(lift);
    if (lift->choice >= 0) {
        lift->choice = people - 1;
        PEOPLE = people;
        COMPUTERS = places - people;
    }
    return answer;
}

static s32 ask_party(StarLift* lift) {
    return ask_online(lift, func_8010F87C_msetup, 4);
}

static s32 ask_duel(StarLift* lift) {
    return ask_online(lift, func_801167B8_msetup, 2);
}

// The setup's first step, as MP3's: the pads with a controller are the first players', the others' after them, and its
// answers start over.
RECOMP_PATCH void func_80106DF8_msetup(void) {
    s32 controllers = 0;
    s32 i, k, pad;

    for (i = 0; i < 4; i++) {
        D_8011AA30_msetup[i] = NO_PAD;
        D_8011AA34_msetup[i] = i;
        D_8011AA38_msetup[i] = NO_PAD;
        D_8011AA3C_msetup[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        if (CheckControllerRead(i)) {
            D_8011AA30_msetup[controllers++] = i;
        }
    }
    for (i = 0; i < 4; i++) {
        if (D_8011AA30_msetup[i] != NO_PAD) {
            continue;
        }
        for (pad = 0; pad < 4; pad++) { // the first pad no player has
            for (k = 0; k < 4 && D_8011AA30_msetup[k] != pad; k++) {
            }
            if (k == 4) {
                break;
            }
        }
        D_8011AA30_msetup[i] = pad;
    }
    PEOPLE = 0;
    COMPUTERS = 4;
    D_8011AA40_msetup[2] = 0;
    D_8011AA40_msetup[3] = 0;
    CONTROLLERS = controllers;
    D_8011AA40_msetup[5] = 0;
    D_8011AA40_msetup[6] = 0;
    D_8011AA40_msetup[7] = 0;
    D_8011A948_msetup = D_8011AA30_msetup[0];
    // @recomp Online the match says how many play.
    if (prc_zero_dead_stack) {
        D_80119FF0_msetup[MODE_PARTY] = ask_party;
        D_80119FF0_msetup[MODE_DUEL] = ask_duel;
    }
}
