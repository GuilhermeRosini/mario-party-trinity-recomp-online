// The combined program's: a party taken up again in an online match. A player whose game closed comes back to the match
// (the engine's src/netplay/menu.cpp, runtime-patches/netplay.patch): every player's program starts over into a new match
// on the last one's save, which holds the party as of its latest turn (MP3 suspends a party at each turn's start, from
// the second on). Here the title, the first screen of that match, goes on to that party with nothing asked: it reads the
// file last played, takes the party out of it and goes to the board, as file select (func_80107CF8_filesel) and Party
// Mode's hub (func_80107CEC_modesel, its "continue") do between them, and leaves the same way back, by the hub.
//
// opBtnStartCheck and opTitleMain are written out in C from the game's own code (0x80106188 and 0x80105FC0).

#include "patches.h"
#include "game/board.h"

#define OVL_BOARDCALL 0x47
#define OVL_OPENING 0x58
#define OVL_HUB 0x77
#define OVL_FILE_SELECT 0x79
#define OVL_TITLE 0x7A
#define FLAG_RUNNING 0 // the party being played has a suspended copy
#define FLAG_PARTY 0x16 // the file has a suspended party
#define LAST_FILE (*(u8*)0x800D09A9) // the file last played, of the three
#define HISTORY_AT (*(s16*)0x800A1768)
#define DEMO_AFTER 0x1519
#define PRESSED (*(u16*)0x800D5558) // the first controller's buttons, new this frame

typedef struct Went {
    s32 overlay;
    s16 event;
    u16 stat;
} Went;
#define HISTORY ((Went*)0x800D2010) // the overlays to go back to

// The native (src/online.cpp): 1 in a match that takes up the last one's party, until it is asked with take.
s32 combined_online_resume(s32 take);
__asm__(".globl combined_online_resume\n combined_online_resume = 0x8F001014\n");

void func_8001F38C_main(s32, s32, s32);
void opTitleSetup(void);
Process* func_80105F68_opening(void);
void WipeCreateIn(s32 type, s32 frames);
s32 WipeStatGet(void);
void HuPrcSleep(s32 frames);
void HuPrcVSleep(void);
s32 GWContErrorGet(void); // 1 with the controllers as they should be
s32 opDemoEndGet(void);
void opTitleKill(void);
void func_8005F524_main(void);
void omOvlKill(void);
s32 omOvlCallEx(s32 overlay, s16 event, u16 stat);
void omOvlGotoEx(s32 overlay, s16 event, u16 stat);
s32 func_8005086C_main(void); // the file's suspended party, into GwSystem and GwPlayer
void func_800465DC_main(s32);   // the hub's way in, as file select sets it
s32 _CheckFlag(s32 flag);
void _SetFlag(s32 flag);

static void came_by(s32 overlay, u16 stat) {
    Went* went = &HISTORY[HISTORY_AT];

    went->overlay = overlay;
    went->event = 0;
    went->stat = stat;
}

// The party of the file last played: 0 if it has none (then the title is the title).
static s32 take_up_party(void) {
    if (LAST_FILE >= 3) {
        return 0;
    }
    SLCurBoxNoSet(LAST_FILE);
    // The file, read into GwCommon: not 0 when it can't be (its header has it give nothing).
    if (((s32 (*)(void))func_80050800_main)() != 0 || _CheckFlag(FLAG_PARTY) == 0) {
        return 0;
    }
    return func_8005086C_main() == 0;
}

// The title's way out: its music and picture gone, its objects ended.
static void leave_title(Process* self, Process* demo) {
    WipeCreateOut(0xB, 0x14);
    HuAudSeqFadeOut(0x14);
    do {
        HuPrcVSleep();
    } while (WipeStatGet() != 0);
    if (HuPrcChildGet(self) != 0) {
        omDelPrcObj(demo);
    }
    opTitleKill();
    func_8005F524_main();
    omOvlKill();
}

// Start, on the opening's story and on the title. @recomp A match that takes up a party skips the story, which plays for
// nearly a minute before the title.
RECOMP_PATCH s32 opBtnStartCheck(void) {
    if (combined_online_resume(0)) {
        return 1;
    }
    return GWContErrorGet() == 1 ? (PRESSED >> 12) & 1 : 0;
}

RECOMP_PATCH void opTitleMain(void) {
    Process* self;
    Process* demo;
    s32 frames = 0;
    s32 resume;

    func_8001F38C_main(0, 0x40, 0x40);
    opTitleSetup();
    self = HuPrcCurrentGet();
    demo = func_80105F68_opening();
    WipeColorSet(0xFF, 0xFF, 0xFF);
    WipeCreateIn(0xB, 0x10);
    HuPrcSleep(0x10);
    // @recomp A match that goes on from the last one's save doesn't wait for Start.
    resume = combined_online_resume(1) && take_up_party();
    if (resume) {
        leave_title(self, demo);
        func_800465DC_main(0);
        GwSystem.playMode = 1;
        _SetFlag(FLAG_RUNNING);
        came_by(OVL_TITLE, 0x81);
        HISTORY_AT++;
        came_by(OVL_HUB, 0x91);
        omOvlCallEx(OVL_BOARDCALL, 0, 0x92);
        omDelPrcObj(NULL);
        for (;;) {
            HuPrcVSleep();
        }
    }
    HuPrcSleep(0x3C);
    for (;;) {
        HuPrcVSleep();
        if (opBtnStartCheck() != 0) {
            leave_title(self, demo);
            omOvlGotoEx(OVL_FILE_SELECT, 0, 0x91);
            break;
        }
        if ((HuPrcChildGet(self) != 0 && opDemoEndGet() == 0) && frames++ < DEMO_AFTER) {
            continue;
        }
        leave_title(self, demo);
        omOvlGotoEx(OVL_OPENING, 1, 0x90);
        break;
    }
    omDelPrcObj(NULL);
    for (;;) {
        HuPrcVSleep();
    }
}
