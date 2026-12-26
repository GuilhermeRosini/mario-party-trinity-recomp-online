// Story Mode's results for Daisy and Waluigi, who are its heroes too here (mp3-patches/story.c). MP3's save keeps a
// finished story's ranks and difficulty for its six characters, one after the other and with the suspended story right
// behind, so a seventh and an eighth would be written over the others' and over it. Theirs are shown when the story
// ends and not kept: the save has no room for them, and the results book of the story menu has MP3's six pages.
//
// The result card (the storyresult overlay's, and the same one in the minigame overlay) takes a hero's face, name and
// difficulty from three lists that follow each other, six, six and four long. So a seventh hero's face is the first
// name's number and an eighth's the second's, and their names are the first two difficulties. Told apart here.

#include "patches.h"

enum { STORY_HEROES = 6, WALUIGI = 6, DAISY = 7 };

#define STORY_HERO (*(u8*)0x800D0309)
#define STORY_DIFFICULTY (*(u8*)0x800D030A)
#define STORY_RANKS ((u8*)0x800D030B) // [chapter], then the story's
#define SAVED_RANKS ((u8*)0x800D0318) // [hero * 12 + chapter]
#define SAVED_RANK ((u8*)0x800D0360)  // [hero]: the story's, 0 not finished
#define SAVED_DIFFICULTY ((u8*)0x800D0366)
#define CHAPTERS 12

#define NAME_TEXT 0x1C00       // a character's name, by its number
#define TITLE_TEXT 0x6100      // the card's title, one of two
#define DIFFICULTY_TEXT 0x6102 // four
#define FACE_WALUIGI 0x14001A  // the character menu's, 32 wide where the card's own are 40
#define FACE_DAISY 0x14001B

s32 _CheckFlag(s32 flag);
void _SetFlag(s32 flag);
void _ClearFlag(s32 flag);
void func_80050614_main(s16 write);

NETPLAY_STATE static s16 small_face = -1;  // the picture loaded for a face of the two, -1 none
NETPLAY_STATE static s16 name_window = -1; // the card's window for the name
NETPLAY_STATE static s16 after_title;      // the text just set was the card's title: the next is the name

// title.c's func_8000B838_main makes a sprite's picture of a file: the file for the one asked for, which is another only
// for the two faces the card's list hasn't, and then the picture it made of it.
s32 combined_story_result_file(s32 file) {
    return file == NAME_TEXT ? FACE_WALUIGI : file == NAME_TEXT + 1 ? FACE_DAISY : file;
}

void combined_story_result_picture(s32 file, s16 picture) {
    if (file == NAME_TEXT || file == NAME_TEXT + 1) {
        small_face = picture;
    } else if (picture == small_face) {
        small_face = -1;
    }
}

static void card_sprite(s16 group, s16 sprite, s16 picture, u16 priority, s16 x, s16 y) {
    f32 scale = picture >= 0 && picture == small_face ? 40.0f / 32.0f : 1.0f;

    func_80055458_main(group, sprite, 0x100);
    HuSprAttrReset(group, sprite, 0xFFFF);
    HuSprAttrSet(group, sprite, 0x9000);
    HuSprScaleSet(group, sprite, scale, scale);
    func_800550F4_main(group, sprite, 0);
    func_80055024_main(group, sprite, picture, 0);
    HuSprPriSet(group, sprite, priority);
    func_80054904_main(group, sprite, x, y);
}

RECOMP_PATCH void func_801085E8_storyresult(s16 group, s16 sprite, s16 picture, u16 priority, s32 x, s32 y) {
    card_sprite(group, sprite, picture, priority, x, y);
}

RECOMP_PATCH void func_800E7930_minigame(s16 group, s16 sprite, s16 picture, u16 priority, s32 x, s32 y) {
    card_sprite(group, sprite, picture, priority, x, y);
}

// story.c's func_8005B43C_main asks for each text it sets by number: the card's name of a seventh and an eighth hero.
// A card sets its title, its name and its difficulty in this order when it opens, each in a window of its own.
u32 combined_story_result_text(s16 window, u32 id) {
    if (id == TITLE_TEXT || id == TITLE_TEXT + 1) {
        after_title = TRUE;
        return id;
    }
    if (after_title) {
        after_title = FALSE;
        if ((id >= NAME_TEXT && id < NAME_TEXT + STORY_HEROES) || id == DIFFICULTY_TEXT || id == DIFFICULTY_TEXT + 1) {
            name_window = window;
        }
    }
    if (window == name_window && (id == DIFFICULTY_TEXT || id == DIFFICULTY_TEXT + 1)) {
        return NAME_TEXT + STORY_HEROES + (id - DIFFICULTY_TEXT);
    }
    return id;
}

// How much of the hero's last result is in the save, which asks whether to write over it: none for the two.
RECOMP_PATCH s16 func_801070D8_storyresult(void) {
    s32 hero = STORY_HERO;
    s16 count = 0;
    s32 i;

    if (hero >= STORY_HEROES) {
        return 0;
    }
    if (SAVED_RANK[hero] != 0) {
        count++;
    }
    for (i = 0; i < CHAPTERS; i++) {
        if (SAVED_RANKS[hero * CHAPTERS + i] != 0) {
            count++;
        }
    }
    return count;
}

// Saves a finished story: its result where the save has a place for the hero's, and that it is over.
RECOMP_PATCH void func_80107140_storyresult(void) {
    s32 hero = STORY_HERO;
    s32 i;

    if (hero < STORY_HEROES) {
        SAVED_RANK[hero] = STORY_RANKS[CHAPTERS];
        for (i = 0; i < CHAPTERS; i++) {
            SAVED_RANKS[hero * CHAPTERS + i] = STORY_RANKS[i];
        }
        SAVED_DIFFICULTY[hero] = STORY_DIFFICULTY;
    }
    _ClearFlag(0x28);
    if (_CheckFlag(0x20)) {
        _SetFlag(0x29);
    } else {
        _ClearFlag(0x29);
    }
    func_80050614_main(1);
}
