// Practice on MP1's rules screen (overlay 0x6F), as MP2's and MP3's have it (docs/decisions.md 67): R there turns to a
// page of its own, in MP2's words, where START plays the minigame with nothing won, lost or recorded and R turns back.
// R in the practice, or its end, goes back to the rules, where START plays it for real.
//
// The minigame is called as the rules screen calls it for a board, with the history's entry under it the rules screen
// itself: every MP1 minigame leaves by omOvlReturnEx(1), so each comes back there on its own. What a minigame changes
// for the game after it (coins, records, flags, which minigame it is) is kept from before the practice and put back: as
// it was when the rules screen opened, as that screen, opened again, sets the players up again. For Deep Sea Divers it
// turns the two teams (0, 1) into places (0 to 3), and done over places it gave a player place 4, which is nobody's: the
// player was missing and player 1 was there twice (#542).
#include "patches.h"

// src/combined.cpp's (mp1-patches/panels.c names its address).
s32 combined_panel_file(s32 file);

void omSystemKeyCheckSetup(void);
void func_8005FFFC(void);
void func_800607E8(void);
void func_800608EC(omObjData*);
void func_800F6990_MinigameInstructions(void);
s16 func_800F885C_MinigameInstructions(s32 minigame);
s16 func_800F8910_MinigameInstructions(s32 minigame);
void func_800F84B0_MinigameInstructions(void);
TextWindow* func_8006DD60(s16 window);

#define RULES 0x6F
#define BUTTON_R 0x10
#define BUTTON_START 0x1000
#define BUTTON_C_LEFT 2
#define BUTTON_C_RIGHT 1
#define HIDDEN 0x8000

// Pictures: MP2's "PRACTICE R", its "QUIT R" and its title of the practice page (src/combined.cpp's FROM_MP2 before
// their numbers), MP3's "QUIT R" over a minigame.
#define FILE_PRACTICE 0x020B0022
#define FILE_PAGE_QUIT 0x020B0023
#define FILE_PAGE_TITLE 0x020B001A
#define FILE_QUIT 0x000094
#define PRACTICE_X 258
#define PRACTICE_Y 129
// Where the window's own title is.
#define PAGE_TITLE_X 196
#define PAGE_TITLE_Y 151
#define QUIT_X 160
#define QUIT_Y 216
// Where that is on the minigame's own: Handcar Havoc's times, the player at Knock Block Tower's foot and on Teetering
// Towers' first tower, Mario Bandstand's notes.
#define HANDCAR_HAVOC 0x2F
#define KNOCK_BLOCK_TOWER 0x20
#define TEETERING_TOWERS 0x19
#define ASIDE_QUIT_X 248
#define MARIO_BANDSTAND 0x26
#define BANDSTAND_QUIT_Y 24

// The overlay's history (its index), and the overlay there now: its event and stat, and whether it is on its way out.
#define HISTORY_AT (*(s16*)0x800C597E)
#define OVERLAY (*(s32*)0x800F09F4)
#define OVERLAY_EVENT (*(s16*)0x800C597A)
#define OVERLAY_STAT (*(u16*)0x800C597C)
#define OVERLAY_ENDS (*(u8*)0x800C5982)
#define PAUSED (*(s8*)0x800F384E)
#define CAN_PAUSE (*(u8*)0x800F64F2)
// The object of the messages over a minigame (START, FINISH), which runs in every one, paused or not.
#define MESSAGES (*(omObjData**)0x800F64E0)
// The buttons held as the pads gave them: a minigame clears the game's own of a player who has to wait.
#define PADS_HELD ((u16*)0x800ECE08)
#define PADS_PRESSED ((u16*)0x800F5460)

// The rules screen's: its text window (-1 none), shown whole, still waiting for START (0 no more), its fade out over;
// the minigame, and the one player it is for if it is for one.
#define RULES_WINDOW (*(s16*)0x8010F408)
#define RULES_SHOWN (*(u8*)0x8010E950)
#define RULES_WAITING (*(s16*)0x8010F764)
#define RULES_OVER (*(s16*)0x8010F400)
#define RULES_KIND (*(s16*)0x8010F760)
#define RULES_PLAYER (*(s16*)0x8010F772)
#define RULES_MINIGAME (*(s16*)0x8010F766)
#define MINIGAMES ((s32(*)[5])0x8010E4F0)     // each one's overlay first
#define MINIGAME_ADVICE(minigame) ((s16*)&MINIGAMES[minigame][3]) // its one or two texts of advice, 0 none
// The window's page: 0 the controls, 1 the rules, 2 the advice, or 3 and 4 where there are two of it.
#define RULES_PAGE (*(s16*)0x8010F4EA)
// The window's sprites on its title's bar: the two arrows and the words. Before them are the window's speech bubble's
// two and the bar itself.
#define TITLE_FIRST 15
#define TITLE_LAST 17
#define FOR_BOWSER 0x2B                       // flags: whose the minigame is, and whether it was one already
#define FOR_BOWSER_ALREADY 0x2D
#define FOR_BOARD_A 0x2C
#define FOR_BOARD_B 0x30
#define NO_RESULTS 0x29
#define RULES_NO_RESULTS (*(s16*)0x8010F4E0)

// CHOSEN is the practice page: the rules screen ended from it goes into the practice.
enum { PRACTICE_NONE, PRACTICE_CHOSEN, PRACTICE_PLAYING, PRACTICE_RETURNING };

NETPLAY_STATE static s16 practice = PRACTICE_NONE;
NETPLAY_STATE static s16 picture = -1;        // its sprite group, in the rules or the minigame
NETPLAY_STATE static s16 page_quit = -1;      // the practice page's two
NETPLAY_STATE static s16 page_title = -1;
NETPLAY_STATE static s16 leaving = 0;
NETPLAY_STATE static f32 picture_scale = 0.0f;
NETPLAY_STATE static u16 held[4] = { 0 };
NETPLAY_STATE static omOvlHisData kept_history = { 0 };
NETPLAY_STATE static u8 kept_players[sizeof(GwPlayer)] = { 0 };
NETPLAY_STATE static u8 kept_common[sizeof(GwCommon)] = { 0 };
NETPLAY_STATE static u8 kept_system[sizeof(GwSystem)] = { 0 };

// MP2's words for it, in MP1's characters.
static const char text_practice[] =
    "Practice\x10" "this\x10" "Mini=Game\x85\n" "No\x10" "win\x10" "or\x10" "loss\x10" "is\x10" "recorded\x82\n" "though\x85";

static void copy(void* to, const void* from, s32 size) {
    s32 i;
    for (i = 0; i < size; i++) {
        ((u8*)to)[i] = ((const u8*)from)[i];
    }
}

static s32 is_human(s32 player) {
    return (GwPlayer[player].flags & 1) == 0;
}

static s16 picture_made(s32 file, s32 x, s32 y) {
    s32 number = combined_panel_file(file);
    void* data;
    s16 anim, group;

    if (number == 0) {
        return -1;
    }
    data = DataRead(number);
    anim = func_800678A4(data);
    DataClose(data);
    group = func_80064EF4(1, 0);
    func_80067208(group, 0, anim, 0);
    func_80067384(group, 0, 9);
    func_800674BC(group, 0, 0x1000);
    func_80066DC4(group, 0, x, y);
    return group;
}

// Whether a player who may start the minigame pressed R.
static s32 practice_pressed(void) {
    s32 i;
    if (RULES_KIND == 0) {
        return is_human(RULES_PLAYER) && (PADS_PRESSED[GwPlayer[RULES_PLAYER].port] & BUTTON_R);
    }
    for (i = 0; i < 4; i++) {
        if (is_human(i) && (PADS_PRESSED[GwPlayer[i].port] & BUTTON_R)) {
            return 1;
        }
    }
    return 0;
}

static s32 practice_offered(void) {
    if (RULES_KIND == 0) {
        return is_human(RULES_PLAYER);
    }
    return is_human(0) || is_human(1) || is_human(2) || is_human(3);
}

static void picture_shown(s16 group, s32 shown) {
    if (group < 0) {
        return;
    }
    func_80067354(group, 0, picture_scale, picture_scale);
    if (shown) {
        func_80067480(group, 0, HIDDEN);
    } else {
        func_800674BC(group, 0, HIDDEN);
    }
}

// The rules screen's every frame: its button comes with the text window and goes, as the window's title does, by a
// tenth a frame. On the practice page it is QUIT, and the window's title MP2's.
static void rules_button(void) {
    if (RULES_WAITING != 0) {
        if (RULES_WINDOW < 0 || RULES_SHOWN == 0 || !practice_offered()) {
            return;
        }
        if (picture < 0) {
            picture = picture_made(FILE_PRACTICE, PRACTICE_X, PRACTICE_Y);
            page_quit = picture_made(FILE_PAGE_QUIT, PRACTICE_X, PRACTICE_Y);
            page_title = picture_made(FILE_PAGE_TITLE, PAGE_TITLE_X, PAGE_TITLE_Y);
        }
        if (picture_scale < 1.0f) {
            picture_scale += 0.1f;
            if (picture_scale > 1.0f) {
                picture_scale = 1.0f;
            }
        }
    } else if (picture_scale > 0.0f) {
        picture_scale -= 0.1f;
        if (picture_scale < 0.0f) {
            picture_scale = 0.0f;
        }
    }
    picture_shown(picture, practice != PRACTICE_CHOSEN);
    picture_shown(page_quit, practice == PRACTICE_CHOSEN);
    picture_shown(page_title, practice == PRACTICE_CHOSEN);
}

// To the practice page, or back to the rules.
static void practice_turned(void) {
    s16 sprites = func_8006DD60(RULES_WINDOW)->unk_44;
    s32 i;

    practice = (practice == PRACTICE_CHOSEN) ? PRACTICE_NONE : PRACTICE_CHOSEN;
    RULES_PAGE = 1;
    for (i = TITLE_FIRST; i <= TITLE_LAST; i++) {
        if (practice == PRACTICE_CHOSEN) {
            func_800674BC(sprites, i, HIDDEN);
        } else {
            func_80067480(sprites, i, HIDDEN);
        }
    }
}

static void page_loaded(s16 window) {
    s16* advice = MINIGAME_ADVICE(RULES_MINIGAME);
    s32 text;

    if (practice == PRACTICE_CHOSEN) {
        text = (s32)text_practice;
    } else if (RULES_PAGE == 0) {
        text = func_800F8910_MinigameInstructions(RULES_MINIGAME);
    } else if (RULES_PAGE == 1) {
        text = func_800F885C_MinigameInstructions(RULES_MINIGAME);
    } else {
        text = advice[RULES_PAGE == 4];
    }
    LoadStringIntoWindow(window, (void*)text, -1, -1);
}

static void page_moved(s32 by) {
    s32 two = MINIGAME_ADVICE(RULES_MINIGAME)[1] != 0;
    s32 last = two ? 4 : 2;
    s32 page = RULES_PAGE + by;

    if (two && page == 2) {
        page += by;
    }
    RULES_PAGE = (page < 0) ? last : (page > last) ? 0 : page;
}

// The window's colours for the players' names: a side's, or each player's own.
static void window_names(s16 window) {
    s32 sides = 0;
    s32 one = 0;
    s32 other = 1;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GwPlayer[i].group > sides) {
            sides = GwPlayer[i].group;
        }
    }
    for (i = 0; i < 4; i++) {
        s32 side = GwPlayer[i].group;
        if (RULES_KIND == 2 && sides < 2) {
            side = (side == 0) ? 0 : 2;
        } else if (RULES_KIND == 3) {
            side = (side == 0) ? one++ : other++;
        }
        func_8006DA5C(window, (void*)(GwPlayer[i].character + 0x2C), side);
    }
}

// The text window's process: the game's, with R's page. START ends the screen from there as from the others.
RECOMP_PATCH void func_800F7C58_MinigameInstructions(void) {
    s16 window = func_8007194C(0x50, 0xC6, 4);
    s32 nobody;
    s32 wait = 0x3C;
    s32 i;

    RULES_WINDOW = window;
    window_names(window);
    nobody = !practice_offered();
    RULES_PAGE = 1;
    omAddPrcObj(func_800F84B0_MinigameInstructions, 0x3F00, 0x800, 0);
    HuPrcSleep(0x1E);
    func_8006E288(window, 1);
    page_loaded(window);
    while (RULES_SHOWN == 0) {
        HuPrcVSleep();
    }
    func_80071C8C(window, 1);
    for (;;) {
        s32 page = RULES_PAGE;
        s32 turned = 0;

        HuPrcVSleep();
        if (RULES_OVER == 1) {
            break;
        }
        for (i = 0; i < 4; i++) {
            u16 pressed = PADS_PRESSED[(RULES_KIND == 0) ? GwPlayer[RULES_PLAYER].port : i];
            if ((pressed & (BUTTON_C_LEFT | BUTTON_C_RIGHT)) && practice != PRACTICE_CHOSEN) {
                page_moved((pressed & BUTTON_C_LEFT) ? -1 : 1);
                break;
            }
            if (pressed & BUTTON_START) {
                RULES_WAITING = 0;
            }
            if (RULES_KIND == 0) {
                break;
            }
        }
        if (nobody && --wait <= 0) {
            RULES_WAITING = 0;
        }
        if (RULES_WAITING == 0) {
            break;
        }
        if (practice_pressed()) {
            practice_turned();
            turned = 1;
        }
        if (turned || RULES_PAGE != page) {
            func_8006EB40(window);
            page_loaded(window);
            while (func_8006FCC0(window) != 0) {
                HuPrcVSleep();
            }
        }
    }
    func_80071E80(window, 1);
    for (;;) {
        HuPrcVSleep();
    }
}

RECOMP_PATCH void func_800F6948_MinigameInstructions(void) {
    rules_button();
    if (RULES_OVER == 1) {
        if (RULES_WINDOW != -1) {
            func_80072080(RULES_WINDOW);
        }
        func_800F6990_MinigameInstructions();
    }
}

// The rules screen's end: into the minigame, with what comes after it in the history under it.
RECOMP_PATCH void func_800F6990_MinigameInstructions(void) {
    s32 overlay = MINIGAMES[RULES_MINIGAME][0];
    s32 after = -1;
    s16 stat = 0;

    func_80070ED4();
    if (practice == PRACTICE_CHOSEN) {
        s16 event = OVERLAY_EVENT;
        u16 own_stat = OVERLAY_STAT;
        kept_history = omovlhis[HISTORY_AT];
        practice = PRACTICE_PLAYING;
        if (omOvlCallEx(overlay, 0, 0x14)) {
            omOvlHisChg(1, RULES, event, own_stat);
            return;
        }
        practice = PRACTICE_NONE; // no room in the history (it never fills): the minigame itself
    }
    if (_CheckFlag(FOR_BOWSER)) {
        if (!_CheckFlag(FOR_BOWSER_ALREADY)) {
            after = 0x7D;
            stat = 0x92;
        }
    } else if (RULES_NO_RESULTS == 0 && !_CheckFlag(NO_RESULTS)) {
        if (_CheckFlag(FOR_BOARD_A) || _CheckFlag(FOR_BOARD_B)) {
            after = 0x7B;
            stat = 0x92;
        } else {
            after = 0x7C;
            stat = 0x14;
        }
    }
    if (after < 0) {
        omOvlGotoEx(overlay, 0, 0x14);
        return;
    }
    omOvlCallEx(overlay, 0, 0x14);
    omOvlHisChg(1, after, 0, stat);
}

// Whether a player pressed R in the minigame.
static s32 quit_pressed(void) {
    s32 pressed = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 port = GwPlayer[i].port;
        u16 now = PADS_HELD[port];
        if (is_human(i) && (now & ~held[port] & BUTTON_R)) {
            pressed = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        held[i] = PADS_HELD[i];
    }
    return pressed;
}

// The messages' object in a practice: "QUIT R", and leaving at R as a minigame leaves at its end.
static void practice_messages(omObjData* object) {
    s32 pressed = quit_pressed();

    if (picture < 0) {
        s32 aside = OVERLAY == HANDCAR_HAVOC || OVERLAY == KNOCK_BLOCK_TOWER || OVERLAY == TEETERING_TOWERS;
        picture = picture_made(FILE_QUIT, aside ? ASIDE_QUIT_X : QUIT_X,
            OVERLAY == MARIO_BANDSTAND ? BANDSTAND_QUIT_Y : QUIT_Y);
    }
    if (picture >= 0) {
        if (PAUSED) {
            func_800674BC(picture, 0, HIDDEN);
        } else {
            func_80067480(picture, 0, HIDDEN);
        }
    }
    if (!PAUSED && !OVERLAY_ENDS && !func_80072718()) {
        if (leaving) {
            omOvlReturnEx(1);
        } else if (pressed) {
            leaving = 1;
            func_800726AC(0, 0x14);
            func_80060398(0x28);
        }
    }
    func_800608EC(object);
}

// Every minigame's set-up calls this, and the rules screen's before it reads which minigame it is for.
RECOMP_PATCH void func_80060088(void) {
    s32 i;

    if (OVERLAY == RULES) {
        if (practice == PRACTICE_RETURNING) {
            copy(GwPlayer, kept_players, sizeof(GwPlayer));
            copy(&GwCommon, kept_common, sizeof(GwCommon));
            copy(&GwSystem, kept_system, sizeof(GwSystem));
            omovlhis[HISTORY_AT] = kept_history;
        } else {
            copy(kept_players, GwPlayer, sizeof(GwPlayer));
            copy(kept_common, &GwCommon, sizeof(GwCommon));
            copy(kept_system, &GwSystem, sizeof(GwSystem));
        }
        practice = PRACTICE_NONE;
    }
    picture = -1;
    page_quit = -1;
    page_title = -1;
    picture_scale = 0.0f;
    leaving = 0;
    for (i = 0; i < 4; i++) {
        held[i] = 0xFFFF; // R still held from the rules is no press
    }

    for (i = 0; i < 4; i++) {
        GwPlayer[i].coins_mg = 0;
    }
    if (OVERLAY_STAT & 0x10) {
        omSystemKeyCheckSetup();
        if (OVERLAY_STAT & 4) {
            CAN_PAUSE = 1;
        }
    }
    if (OVERLAY_STAT & 0x20) {
        func_8005FFFC();
    }
    func_800607E8();
    if (practice == PRACTICE_PLAYING) {
        MESSAGES->func_ptr = practice_messages;
    }
}

// The game's, but a practice left by R on the frame the minigame ends on its own goes back once.
RECOMP_PATCH s32 omOvlReturnEx(s16 level) {
    s32 at;

    if (practice == PRACTICE_RETURNING && OVERLAY_ENDS) {
        return 1;
    }
    if (practice == PRACTICE_PLAYING) {
        practice = PRACTICE_RETURNING;
    }
    at = HISTORY_AT - level;
    HISTORY_AT = at;
    if (at < 0) {
        HISTORY_AT = 0;
        omOvlGotoEx(omovlhis[0].overlayID, omovlhis[0].event, omovlhis[0].stat);
        return 0;
    }
    omOvlGotoEx(omovlhis[at].overlayID, omovlhis[at].event, omovlhis[at].stat);
    return 1;
}
