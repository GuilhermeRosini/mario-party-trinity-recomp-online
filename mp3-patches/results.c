// The combined program's: the board's thumbnail on MP3's end-of-game Results (its boardresult2 overlay, 0x55). Its
// top left shows the board played as a 100x46 thumbnail, which func_80107964_boardresult2 makes once from a table of
// the boards' files by GwSystem's current_board_index; a guest board plays on MP3's host (Chilly Waters, 0), so it
// showed Chilly's. func_80108958_boardresult2, which the screen calls right after making it and again at each move of
// its cursor (its window's message and func_80105B98_boardresult2's motion, by the cursor), is patched here to put the
// guest board's own in the thumbnail's sprite first (src/boards.cpp's combined_results_picture: its board select
// picture in the frame of MP3's own), then do what it did. Each call makes it again, as nothing marks a sprite made
// for an earlier screen: the member's picture is changed in place (func_80055024_main keeps its place, priority and
// whether it shows), the old one killed and the new one put in the group's list, which the screen's end kills.

//
// The first message after a party is the coin bank's (src/bank.cpp): what the party put in, and what it holds now.

#include "patches.h"
#include "game/board.h"

void HuSprKill(s16);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void func_80105B98_boardresult2(s16, s16);

// The native (src/boards.cpp): the thumbnail of the guest board MP3 plays, as an MP3 sprite file at dst, made in the
// frame of MP3's thumbnail at frame (its file as read); its size, 0 with no guest board. dst NULL: the size alone.
s32 combined_results_picture(void* frame, void* dst);
__asm__(".globl combined_results_picture\n combined_results_picture = 0x8F000F7C\n");

// func_800F4528_name_81's sprite group, as the screen keeps the thumbnail's (one member, its sprite in sprites[0]).
typedef struct ResultsGroup {
    struct ResultsGroup* next;
    struct ResultsGroup* prev;
    s16 count;
    s16 group;
    s16* sprites;
} ResultsGroup;

#define THUMBNAIL (*(ResultsGroup**)0x801099CC)  // the thumbnail's group
#define THUMBNAIL_FILES ((s32*)0x801098C4)       // each MP3 board's thumbnail file, by current_board_index
#define MESSAGES ((s32*)0x8010996C)              // the window's message, by CHOICE
#define SCREEN (*(void***)0x801099C8)            // the screen's struct: its window at +8
#define CHOICE (*(s32*)0x801097B0 + *(s32*)0x801097B4) // where the cursor is
#define MOTIONS ((s32*)0x801099F8)               // by CHOICE, an index of MOTION_IDS
#define MOTION_IDS ((s16*)0x80109A38)

// The coins the party that just ended put in the bank (mp3-patches/boards.c's party_bank), until they were told of; what
// the bank holds, -1 in an online match, which has the same words on every PC; and minigame_room.c's text.
extern s32 party_banked;
s32 combined_bank_coins(void);
char* text_add(char* at, const char* text);
char* number_add(char* at, s32 n);
static char bank_text[192] __attribute__((aligned(8)));

static s32 results_message(void) {
    char* at;

    if (party_banked <= 0) {
        return MESSAGES[CHOICE];
    }
    at = text_add(bank_text, "\x0B" "This party\\s \x05\x0F");
    at = number_add(at, party_banked);
    at = text_add(at, " coins\x16\x19 went into the coin bank\x85\x0A");
    if (combined_bank_coins() >= 0) {
        at = text_add(at, "It holds ");
        at = number_add(at, combined_bank_coins());
        at = text_add(at, " now\x85 ");
    }
    text_add(at, "Open minigames with them\x0A" "in the Mini\x3DGame Room\x85");
    party_banked = 0;
    return (s32)(u32)bank_text;
}

static void guest_thumbnail(void) {
    ResultsGroup* g = THUMBNAIL;
    void* frame;
    void* data;
    s32 size;
    s16 sprite;

    if (GwSystem.current_board_index != 0 || g == NULL || g->sprites == NULL) {
        return;
    }
    frame = DataReadTemp(THUMBNAIL_FILES[0]);
    size = combined_results_picture(frame, NULL);
    if (size > 0 && (data = HuMemMemoryAllocTemp(size)) != NULL) {
        combined_results_picture(frame, data);
        sprite = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
        func_80055024_main(g->group, 0, sprite, 0);
        if (g->sprites[0] >= 0) {
            HuSprKill(g->sprites[0]);
        }
        g->sprites[0] = sprite;
    }
    DataCloseTemp(frame);
}

RECOMP_PATCH void func_80108958_boardresult2(void) {
    s16 window;

    guest_thumbnail();
    window = *(s16*)((u8*)SCREEN + 8);
    func_8005D294_main(window);
    func_8005B43C_main(window, results_message(), -1, -1);
    func_80105B98_boardresult2(**(s16**)(*(u8**)((u8*)SCREEN[0] + 0x3C) + 0x40), MOTION_IDS[MOTIONS[CHOICE]]);
}
