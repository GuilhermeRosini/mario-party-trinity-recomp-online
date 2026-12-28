// The combined program's: which minigames a party draws from, at MP3's party setup (its msetup overlay, 0x78). Its
// Mini-Game option is a star with ALL (Normal Play) on one side and EASY on the other; Normal Play has a button for
// each game beside it here, which leaves that game's minigames out, and Easy Play one that opens a list of every
// minigame to draw from, a page for each game. Up and Down go from the star to the buttons, A presses one, Left, Right or
// B go back to the star, and Start goes on with the side shown from any of them. The list grows out of Tumble's caption
// and shrinks back into it.
//
// Each choice is its own option's: a Normal party draws from the games left on, an Easy one from the list's, which is
// the easy set until it is changed. The list's "Apply to Normal Play" has a Normal party draw by both.
// src/minigame_toggles.cpp keeps them, and mp3-patches/roulette.c asks minigame_allowed for each it might draw.

#include "patches.h"
#include "game/board.h"

typedef s16 Array2D[2][18];

typedef struct UnkStarLift {
    char unk_00[4];
    s16 unk4; // the option shown, and the answer: 0 all, 1 the easy ones, -1 back
} UnkStarLift;

typedef struct Mp2Minigame { // roulette.c's
    s8 id;
    const char* name;
    u8 easy;
} Mp2Minigame;

// src/minigame_toggles.cpp's MinigameChoices, read (put 0) or kept.
typedef struct MinigameChoices {
    u8 games;       // Normal Play's games, a bit each: MP1's the lowest
    u8 own_easy;    // the list was changed from the easy set
    u8 easy[3][16]; // Easy Play's minigames, by game and ID
    u8 normal;      // the list is Normal Play's too
} MinigameChoices;
void combined_minigame_choices(MinigameChoices* choices, s32 put);
__asm__(".globl combined_minigame_choices\n combined_minigame_choices = 0x8F000FD4\n");
// src/logos.cpp's: a picture as a sprite file at dst, its size (dst NULL: the size alone; 0: none).
s32 combined_minigames_picture(s32 kind, void* dst, s32 look, s32 detail);
__asm__(".globl combined_minigames_picture\n combined_minigames_picture = 0x8F000FDC\n");
// The engine's (hud.cpp): a sprite that jumped is drawn where it is, with no frames in between; NULL forgets them all.
void recomp_hud_sprite_nudge(void* sprite, s32 quarters, s32 jumped);
__asm__(".globl recomp_hud_sprite_nudge\n recomp_hud_sprite_nudge = 0x8F000FE0\n");
s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h);
s32 combined_room_unlocked(s32 game, s32 id); // -1 without the game (2 MP2, 1 MP1)
const Mp2Minigame* mp2_room_pool(s32 kind, s32* count);
const Mp2Minigame* mp1_pool(s32 kind, s32* count);

s16 HmfAnimRead(HmfData* data, s32 file, char* name);
void* DataRead(s32 file);
void HuMemMemoryFreePerm(void* ptr);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void* HuMemMemoryAllocPerm(u32 size);
void HuPrcVSleep(void);
s16 func_80055810_main(void*);
void func_80032FC0_main(s16 anim, s32 arg1, s32 arg2);
void func_80033430_main(s16);
void func_8001C258_main(s16, s32, s32);
void func_8001C448_main(s16);
void func_8001ACDC_main(s16);
void Hu3DModelRotSet(s16, f32, f32, f32);
void func_80055458_main(s16 group, s16 member, u16 alpha);
void func_8010B82C_msetup(s32 message);
void func_8010B858_msetup();
void func_8010B998_msetup();
s32 func_8010D684_msetup(s16 pad, s16* held);
void func_8010DDD8_msetup(void*);
omObjData* func_8010DE38_msetup(s32, s32, s32);
void func_8010E4BC_msetup(Array2D*, s32, s32);
void func_8010E4D8_msetup(Array2D*, s32);
void func_8010E8C8_msetup(Array2D*, s32, s32, f32, f32, f32, f32, s32);
s32 func_801138F8_msetup(UnkStarLift* arg0, s32 file, s32* texts, s32 first);
extern s32 D_80119E7C_msetup[]; // the option's texts, in a duel: asked, then one for each side of the star
extern s32 D_80119E88_msetup[]; // in a party
extern char D_8011A6D8_msetup[];
extern s16 D_8011A890_msetup; // Tumble's caption
extern s16 D_8011A938_msetup; // 1 for a duel
extern s16 D_8011A948_msetup; // the pad setting up the party
extern TextWindow* D_800CC69C_main;

#define GAMES 3
#define GAME_MP3 3
#define KINDS 6 // enums.h's, MINIGAME_4P to MINIGAME_1V1
#define EASY 0x80
#define ALL_GAMES 7
#define ALL_KINDS -1
#define MP2_ROOM_ONLY 5 // the end of its Item list, Driver's Ed's courses, which no party plays
#define SPRITE_HIDDEN 0x8000

#define PAD_A 0x8000
#define PAD_B 0x4000
#define PAD_START 0x1000
#define PAD_UP 0x0800
#define PAD_DOWN 0x0400
#define PAD_LEFT 0x0200
#define PAD_RIGHT 0x0100
#define PAD_L 0x0020
#define PAD_R 0x0010

#define SOUND_MOVE 1
#define SOUND_PRESS 2
#define SOUND_NO 4
#define SOUND_OPEN 0x11D
#define SOUND_CLOSE 0x137

// MP3's minigames of each kind, its roulette's lists (D_801020C8_shared_board, not in memory at the setup) in their
// order, those of its easy lists marked.
static const u8 mp3_4p[] = { 0x15 | EASY, 0x16, 0x17, 0x18, 0x19 | EASY, 0x1B, 0x1C | EASY, 0x1D | EASY, 0x1E | EASY,
                             0x1F, 0x20, 0x21 | EASY, 0x22 | EASY, 0x23, 0x24, 0x25, 0x26 | EASY, 0x27, 0x28 | EASY,
                             0x2C };
static const u8 mp3_1v3[] = { 0x01, 0x02 | EASY, 0x03 | EASY, 0x04 | EASY, 0x05 | EASY, 0x06 | EASY, 0x07, 0x08,
                              0x09 | EASY, 0x0A | EASY };
static const u8 mp3_2v2[] = { 0x0B | EASY, 0x0C | EASY, 0x0D, 0x0E, 0x0F, 0x10 | EASY, 0x11 | EASY, 0x12, 0x13 | EASY,
                              0x14 };
static const u8 mp3_item[] = { 0x3B | EASY, 0x3C | EASY, 0x3D | EASY, 0x3E | EASY, 0x3F | EASY, 0x40 | EASY };
static const u8 mp3_battle[] = { 0x1A, 0x29, 0x2A | EASY, 0x2B | EASY, 0x2D | EASY, 0x2E | EASY, 0x2F, 0x30 };
static const u8 mp3_duel[] = { 0x31 | EASY, 0x32 | EASY, 0x33 | EASY, 0x34, 0x35 | EASY, 0x36, 0x37 | EASY, 0x38 | EASY,
                               0x39 | EASY, 0x3A };
static const struct {
    const u8* ids;
    s32 count;
} mp3_kinds[KINDS] = {
    { mp3_4p, ARRAY_COUNT(mp3_4p) },     { mp3_1v3, ARRAY_COUNT(mp3_1v3) },       { mp3_2v2, ARRAY_COUNT(mp3_2v2) },
    { mp3_item, ARRAY_COUNT(mp3_item) }, { mp3_battle, ARRAY_COUNT(mp3_battle) }, { mp3_duel, ARRAY_COUNT(mp3_duel) },
};

static MinigameChoices choices;

static s32 game_here(s32 game) {
    return game == GAME_MP3 || combined_room_unlocked(game, 0) >= 0;
}

static s32 games_here(void) {
    return (game_here(1) ? 1 : 0) | (game_here(2) ? 2 : 0) | 4;
}

// The kind's i-th minigame of a game: its ID, name (a text or MP3's message) and whether it is in the easy set; FALSE
// past the last.
static s32 minigame_at(s32 game, s32 kind, s32 i, s32* id, s32* name, s32* easy) {
    const Mp2Minigame* pool;
    s32 count;

    if (game == GAME_MP3) {
        if (i >= mp3_kinds[kind].count) {
            return FALSE;
        }
        *id = mp3_kinds[kind].ids[i] & ~EASY;
        *easy = (mp3_kinds[kind].ids[i] & EASY) != 0;
        *name = *id + FILE_FROM_OVL_ID(boardcall) - 1;
        return TRUE;
    }
    pool = game == 1 ? mp1_pool(kind, &count) : mp2_room_pool(kind, &count);
    if (game == 2 && kind == MINIGAME_ITEM) {
        count -= MP2_ROOM_ONLY;
    }
    if (i >= count) {
        return FALSE;
    }
    *id = pool[i].id;
    *easy = pool[i].easy;
    *name = (s32)(u32)pool[i].name;
    return TRUE;
}

static s32 list_has(s32 game, s32 id) {
    return choices.easy[game - 1][id >> 3] >> (id & 7) & 1;
}

static void list_set(u8 list[3][16], s32 game, s32 id, s32 on) {
    u8* byte = &list[game - 1][id >> 3];

    *byte = on ? *byte | 1 << (id & 7) : *byte & ~(1 << (id & 7));
}

static void easy_set(u8 list[3][16]) {
    s32 game;
    s32 kind;
    s32 i;
    s32 id;
    s32 name;
    s32 easy;

    for (i = 0; i < GAMES * 16; i++) {
        list[0][i] = 0;
    }
    for (game = 1; game <= GAMES; game++) {
        for (kind = 0; kind < KINDS; kind++) {
            for (i = 0; minigame_at(game, kind, i, &id, &name, &easy); i++) {
                list_set(list, game, id, easy);
            }
        }
    }
}

static void choices_read(void) {
    combined_minigame_choices(&choices, 0);
    if ((choices.games & games_here()) == 0) { // only games that are not here any more
        choices.games = ALL_GAMES;
    }
    if (!choices.own_easy) {
        easy_set(choices.easy);
    }
}

static void choices_keep(void) {
    u8 easy[3][16];
    s32 i;

    easy_set(easy);
    choices.own_easy = FALSE;
    for (i = 0; i < GAMES * 16; i++) {
        if (easy[0][i] != choices.easy[0][i]) {
            choices.own_easy = TRUE;
        }
    }
    combined_minigame_choices(&choices, 1);
}

// roulette.c's: the choice read again before a list is drawn, and whether a party may draw one of the kind's by it, as
// the option it plays by (MP3's flag 0x20: Easy Play).
void minigame_choices_read(void) {
    choices_read();
}

s32 minigame_allowed(s32 game, s32 id, s32 easy) {
    return (easy || choices.games >> (game - 1) & 1) && ((!easy && !choices.normal) || list_has(game, id));
}

// The games, a bit each, a party still draws any of its minigames from: for a kind that has none left. Normal Play's
// own where the list leaves nothing of them.
s32 minigame_games(s32 easy) {
    s32 games = 0;
    s32 i;

    for (i = 0; i < GAMES * 128; i++) {
        if (minigame_allowed(i / 128 + 1, i % 128, easy)) {
            games |= 1 << i / 128;
        }
    }
    return games == 0 && !easy ? choices.games : games;
}

// A picture as a sprite, -1 without it.
static s16 picture_make(s32 kind, s32 look, s32 detail) {
    s32 size = combined_minigames_picture(kind, NULL, look, detail);
    s16 anim;
    void* data;

    if (size == 0 || ((data = HuMemMemoryAllocTemp(size)) == NULL && (data = HuMemMemoryAllocPerm(size)) == NULL)) {
        return -1;
    }
    combined_minigames_picture(kind, data, look, detail);
    anim = func_80055810_main(data);
    HuMemMemoryFreeTemp(data);
    return anim;
}

static s16 logo_make(s32 game, s32 w, s32 h, s32 detail) {
    s32 size = combined_logo(game, NULL, w * detail, h * detail);
    s16 anim;
    void* data;

    if (size == 0 || ((data = HuMemMemoryAllocTemp(size)) == NULL && (data = HuMemMemoryAllocPerm(size)) == NULL)) {
        return -1;
    }
    combined_logo(game, data, w * detail, h * detail);
    anim = func_80055810_main(data);
    HuMemMemoryFreeTemp(data);
    return anim;
}

static void sprite_set(s16 group, s16 member, s16 anim, s32 priority, s32 x, s32 y, f32 wide, f32 high) {
    if (anim == -1) {
        return;
    }
    func_80055024_main(group, member, anim, 0);
    HuSprPriSet(group, member, priority);
    func_80054904_main(group, member, x, y);
    HuSprScaleSet(group, member, wide, high);
}

static void sprite_show(s16 group, s16 member, s32 shown) {
    if (shown) {
        HuSprAttrReset(group, member, SPRITE_HIDDEN);
    } else {
        HuSprAttrSet(group, member, SPRITE_HIDDEN);
    }
}

// A text drawn smaller than its size. Message Box Text at Hide During Animation (MP3's patches/window_text.c) hides a
// window's text while the window is under its full height, as one that opens or closes is, and a text that stays small
// would never show. So a small text's window is noted here, its scale is set past the function the option watches, and
// its text is shown as the game shows it without the option.
#define WINDOW_SPRITES 22
#define WINDOW_TEXT 1 // the sprite the text is
extern s32 D_800A1EA0_main; // sprman.c's: set when a sprite is shown or hidden
static u16 small_windows; // a bit each

static s32 text_is_small(s16 group) {
    s32 i;

    for (i = 0; small_windows >> i != 0; i++) {
        if ((small_windows >> i & 1) && D_800CC69C_main[i].unk_6C == group) {
            return TRUE;
        }
    }
    return FALSE;
}

void mp3_HuSprAttrReset(s16 group, s16 member, s32 attr); // MP3's patch, which this one stands before

RECOMP_PATCH void HuSprAttrReset(s16 group, s16 member, s32 attr) {
    if (small_windows != 0 && member == WINDOW_TEXT && text_is_small(group)) {
        HuSprite* sprite = HuSprGrpData[group]->members[member];

        if (sprite->unk_5C & attr & 0xC000) {
            D_800A1EA0_main = 1;
        }
        sprite->unk_5C &= ~attr;
        sprite->unk_24 = sprite->unk_5C;
        return;
    }
    mp3_HuSprAttrReset(group, member, attr);
}

static void text_scale(s16 window, f32 scale) {
    TextWindow* win = &D_800CC69C_main[window];
    s32 i;

    if (scale < 1.0f) {
        small_windows |= 1 << window;
    }
    *(f32*)((u8*)win + 0xEC) = scale;
    *(f32*)((u8*)win + 0xF0) = scale;
    for (i = 0; i < WINDOW_SPRITES; i++) {
        HuSprScaleSet(win->unk_6C, i, scale, scale);
    }
}

static void text_close(s16 window) {
    if (window != -1) {
        small_windows &= ~(1 << window);
        func_8005F364_main(window);
    }
}

// Text alone, no window behind it, its middle at (x, y).
// In the caption's own colours: a plain window has no outline and other colours, so its palette and the outline's place
// in it (byte 0x33) are the caption's here.
static s16 text_make(s32 x, s32 y, s32 w, s32 h, f32 scale, s32 priority) {
    s16 window = func_80061188_main(-1, x - w / 2, y - h / 2, w, h, 0);

    if (window != -1) {
        func_8005BEE0_main(window, 0);
        text_scale(window, scale);
        func_8005BE30_main(window, priority);
        bcopy(&D_800CC69C_main[D_8011A890_msetup], &D_800CC69C_main[window], 0x20);
        ((u8*)&D_800CC69C_main[window])[0x33] = 7;
        func_8005C060_main(window, 7, 0x40, 0x40, 0x40); // and takes the others along
    }
    return window;
}

// A text shown. One of MP3's messages without its colours: a few of its minigames' names bring their own.
static void text_set(s16 window, s32 message) {
    if (window != -1) {
        u8* from;
        u8* to;

        func_8005B43C_main(window, message, -1, -1);
        if ((u32)message < 0x80000000) {
            from = to = *(u8**)((u8*)&D_800CC69C_main[window] + 0xCC); // the window's own copy
            for (; *from != 0; from++) {
                if (*from > 8 && *from != 0x0F && *from != 0x16 && *from != 0x19) {
                    *to++ = *from;
                }
            }
            *to = 0;
        }
        func_8005BDFC_main(window, 0);
        func_8005FFA8_main(window);
    }
}

// The buttons left of the star: the games' on ALL, the list's on EASY. An arrow above and one below them, MP3's own of
// the star's two sides turned upright, show that Up and Down go there; all four are smaller than MP3 has its two.
#define BUTTON_DETAIL 2
#define BUTTON_X 44
#define BUTTONS_Y 34
#define BUTTONS_STEP 25
#define BUTTONS_SCALE 0.85f // the games' three, for room for the arrows over the characters' heads
#define BUTTON_Y 72 // the star's, and the arrows'
#define ARROW_SCALE 0.7f
#define ARROW_GAP 24 // from the list's button's middle to its arrow's
#define BUTTONS_ARROW_GAP 20 // and from a game's
#define BUTTON_PRIORITY 0x2800
#define BUTTON_TEXT_PRIORITY 0x2328
#define ON_STAR -1
#define LABEL_W 80 // the label's lines, set from the left as every text: as wide as they are
#define LABEL2_W 62
#define OFF_X 160 // over the star's top point
#define OFF_Y 16
#define OFF_W 116
#define OFF_SCALE 0.6f

static s16 button_group;
static s16 button_anims[GAMES];
static s16 button_texts[2]; // the list's, a line each
static s16 off_text = -1;   // over ALL
static s16 arrow_anims[2];  // MP3's, the left and the right one
static s32 button_games[GAMES]; // the games', top to bottom; 0 the list's
static s32 button_count;

static s32 buttons_y(s32 i) {
    return button_count == 1 ? BUTTON_Y : BUTTONS_Y + BUTTONS_STEP * i + (GAMES - button_count) * BUTTONS_STEP / 2;
}

static f32 button_scale(s32 i, s32 focus) {
    return (i == focus ? 1.12f : 1.0f) * (button_games[i] == 0 ? 1.0f : BUTTONS_SCALE) / BUTTON_DETAIL;
}

static void button_draw(s32 i, s32 focus) {
    f32 scale = button_scale(i, focus);
    s32 game = button_games[i];

    if (button_anims[i] != -1) {
        HuSprKill(button_anims[i]);
    }
    button_anims[i] = picture_make(game == 0 ? 4 : game, game == 0 || (choices.games >> (game - 1) & 1), BUTTON_DETAIL);
    sprite_set(button_group, i, button_anims[i], BUTTON_PRIORITY, BUTTON_X, buttons_y(i), scale, scale);
}

static void buttons_focus(s32 focus) {
    s32 i;

    for (i = 0; i < button_count; i++) {
        f32 scale = button_scale(i, focus);

        if (button_anims[i] != -1) {
            HuSprScaleSet(button_group, i, scale, scale);
        }
    }
    for (i = 0; i < 2; i++) {
        if (button_texts[i] != -1) {
            text_scale(button_texts[i], focus == 0 ? 0.9f : 0.8f);
        }
    }
}

static s32 list_leaves_out(void);

// Over ALL, why it is grey, where that is the list's doing: a game left out shows on its own button.
static void off_text_show(s32 shown) {
    if (shown == (off_text != -1)) {
        return;
    }
    if (shown) {
        off_text = text_make(OFF_X, OFF_Y, OFF_W, 0x14, OFF_SCALE, BUTTON_TEXT_PRIORITY);
        text_set(off_text, (s32)(u32) "\x0B\x07\x0F" "Some Mini\x3DGames Off\x16\x19");
    } else {
        text_close(off_text);
        off_text = -1;
    }
}

static void buttons_hide(void) {
    s32 i;

    off_text_show(FALSE);
    if (button_group != -1) {
        HuSprGrpKill(button_group);
        button_group = -1;
    }
    for (i = 0; i < GAMES; i++) {
        if (button_anims[i] != -1) {
            HuSprKill(button_anims[i]);
            button_anims[i] = -1;
        }
    }
    for (i = 0; i < 2; i++) {
        text_close(button_texts[i]);
        button_texts[i] = -1;
    }
    button_count = 0;
}

static void buttons_show(s32 easy) {
    s32 gap = easy ? ARROW_GAP : BUTTONS_ARROW_GAP;
    s32 here = games_here();
    s32 i;

    buttons_hide();
    off_text_show(!easy && list_leaves_out());
    if (easy) {
        button_games[button_count++] = 0;
    } else {
        for (i = 1; i <= GAMES; i++) {
            if (here >> (i - 1) & 1) {
                button_games[button_count++] = i;
            }
        }
        if (button_count == 1) { // MP3's alone: nothing to choose
            button_count = 0;
            return;
        }
    }
    button_group = HuSprGrpCreate(button_count + 2, 0);
    if (button_group == -1) {
        button_count = 0;
        return;
    }
    for (i = 0; i < button_count; i++) {
        button_draw(i, ON_STAR);
    }
    for (i = 0; i < 2; i++) { // MP3's left one is the one up, its right one the one down
        sprite_set(button_group, button_count + i, arrow_anims[i], BUTTON_PRIORITY, BUTTON_X,
                   i == 0 ? buttons_y(0) - gap : buttons_y(button_count - 1) + gap, ARROW_SCALE, ARROW_SCALE);
        if (arrow_anims[i] != -1) {
            func_800552DC_main(button_group, button_count + i, 270.0f);
        }
    }
    if (easy) {
        button_texts[0] = text_make(BUTTON_X, BUTTON_Y - 6, LABEL_W, 0x14, 0.8f, BUTTON_TEXT_PRIORITY);
        button_texts[1] = text_make(BUTTON_X, BUTTON_Y + 6, LABEL2_W, 0x14, 0.8f, BUTTON_TEXT_PRIORITY);
        text_set(button_texts[0], (s32)(u32) "\x0B\x05\x0F" "Enable\x5F" "Disable\x16\x19");
        text_set(button_texts[1], (s32)(u32) "\x0B\x05\x0F" "Mini\x3DGames\x16\x19");
    }
}

// Tumble's words on a button.
static char words[128] __attribute__((aligned(8)));
static const char* const game_names[GAMES] = { "Mario Party", "Mario Party 2", "Mario Party 3" };

static char* text_add(char* at, const char* s) {
    while (*s != 0) {
        *at++ = *s++;
    }
    return at;
}

static void button_say(s32 i, s32 only) {
    s32 game = button_games[i];
    char* at = words;

    if (game == 0) {
        at = text_add(at, "\x0B" "Choose the Mini\x3DGames\nthat Easy Play can pick\x85");
    } else if (only) {
        at = text_add(at, "\x0B" "One game has to stay on\x85");
    } else {
        at = text_add(at, "\x0B\x05\x0F");
        at = text_add(at, game_names[game - 1]);
        at = text_add(at, choices.games >> (game - 1) & 1 ? "\x16\x19 Mini\x3DGames\nare on\x85"
                                                          : "\x16\x19 Mini\x3DGames\nare off\x85");
    }
    *at = 0;
    func_8010B82C_msetup((s32)(u32)words);
}

// ALL in greys while any minigame is left out of Normal Play. Its picture and EASY's are 16-colour ones of one palette,
// so it is the palette that greys, while ALL's side shows.
static u16 icon_colours[16];
static u16* icon_palette;

static void icon_find(s16 anim) {
    s32 i;
    u8* table;

    icon_palette = NULL;
    if (anim < 0) {
        return;
    }
    table = *(u8**)0x800D408C + *(s16*)(*(u8**)0x800D1714 + anim * 0xC) * 0x18;
    if (*(u16*)(table + 0x14) < 0x8000) { // no address
        return;
    }
    icon_palette = *(u16**)(table + 0x14);
    for (i = 0; i < 16; i++) {
        icon_colours[i] = icon_palette[i];
    }
}

static void icon_grey(s32 grey) {
    s32 i;

    if (icon_palette == NULL) {
        return;
    }
    for (i = 0; i < 16; i++) {
        u16 c = icon_colours[i];

        if (grey) {
            s32 light = ((c >> 11 & 31) * 5 + (c >> 6 & 31) * 9 + (c >> 1 & 31) * 2) / 16;

            light = 4 + light * 5 / 8;
            c = light << 11 | light << 6 | light << 1 | (c & 1);
        }
        icon_palette[i] = c;
    }
}

static s32 list_count(s32 game, s32 of_kind, s32 on);

// Whether Normal Play goes by the list too, and it leaves out a minigame of a game that is on.
static s32 list_leaves_out(void) {
    s32 on = choices.games & games_here();
    s32 i;

    for (i = 1; i <= GAMES; i++) {
        if (choices.normal && (on >> (i - 1) & 1) && list_count(i, ALL_KINDS, FALSE) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 normal_draws_all(void) {
    s32 here = games_here();

    return (choices.games & here) == here && !list_leaves_out();
}

// The list: a page for each game here, its logo at the top. A page has a line for all of its game's minigames, then each
// kind's: a line for all of the kind, and its minigames.
#define ROWS 8
#define ROWS_MAX 100
#define ROW_STEP 18
#define ROWS_Y 80 // the first one's middle
#define BOX_X 20
#define BOX_Y 22
#define BOX_W 280
#define BOX_H 204
#define CAPTION_X 25
#define CAPTION_Y 182
#define CAPTION_W 214
#define CAPTION_H 45
#define BOX_CORNER 16
#define BOX_FRAMES 10
#define BOX_ALPHA 0xE0
#define PAGE_X (BOX_X + BOX_W / 2) // the logo's and the title's middle
#define PAGE_LOGO_Y 34
#define PAGE_LOGO_W 108
#define PAGE_LOGO_H 37
#define PAGE_LOGO_DETAIL 2
#define TITLE_Y 61
#define TITLE_W 142 // its text is set from the left: as wide as that
#define TITLE_ARROW 80 // from the middle to an arrow's
#define TEXT_LEFT 36
#define TEXT_W 208
#define PILL_X 268
#define SCROLL_X 290
#define SCROLL_Y 73
#define SCROLL_H 140
#define REPEAT_AFTER 18
#define REPEAT_EVERY 3
#define MENU_DETAIL 3
// Over all of the screen but MP3's single pictures (the board's, the players' signs), which are nearest of all, at 1 and
// 2: pictures_behind.
#define PICTURES_BEHIND 0x150
#define BOX_PRIORITY 0x140
#define BAR_PRIORITY 0x130
#define PILL_PRIORITY 0x120
#define LIST_TEXT_PRIORITY 0x110
// The switch at the box's top right, over the title's arrow: its text and, under it, its pill.
#define NORMAL_TEXT_W 112 // at full size, the text wraps past it
#define NORMAL_TEXT_X 251 // past the games' logos, and ends where its pill does
#define NORMAL_TEXT_Y 31
#define NORMAL_PILL_Y 44
#define ON_NORMAL -1 // the row chosen, above the page's first

typedef struct Row {
    s8 kind;
    s8 id; // -1 the line of all of the kind, or of the game with ALL_KINDS
    s32 name;
} Row;

enum { // the group's sprites
    AT_BOX = 0,
    AT_BAR = 9,
    AT_TRACK,
    AT_THUMB,
    AT_LOGO,
    AT_ARROWS,
    AT_PILLS = AT_ARROWS + 2, // each row's OFF, ON, and those two on the row chosen
    AT_NORMAL = AT_PILLS + ROWS * 4, // the switch's, as a row's
    AT_END = AT_NORMAL + 4
};
enum { // their pictures, the same up to the pills
    ANIM_PILLS = AT_PILLS,
    ANIM_END = ANIM_PILLS + 4
};

static const char* const kind_lines[KINDS] = {
    "\x0B\x05\x0F" "4\x3D" "Player Mini\x3DGames\x16\x19", "\x0B\x05\x0F" "1\x3Dvs\x3D" "3 Mini\x3DGames\x16\x19",
    "\x0B\x05\x0F" "2\x3Dvs\x3D" "2 Mini\x3DGames\x16\x19", "\x0B\x05\x0F" "Item Mini\x3DGames\x16\x19",
    "\x0B\x05\x0F" "Battle Mini\x3DGames\x16\x19",         "\x0B\x05\x0F" "Duel Mini\x3DGames\x16\x19",
};

static Row rows[ROWS_MAX];
static s32 row_count;
static s32 page_game;
static s16 menu_group;
static s16 menu_anims[ANIM_END];
static s16 menu_title;
static s16 menu_normal;
static s16 menu_names[ROWS];

static void row_add(s32 kind, s32 id, s32 name) {
    if (row_count < ROWS_MAX) {
        rows[row_count].kind = kind;
        rows[row_count].id = id;
        rows[row_count++].name = name;
    }
}

// The page's rows, of page_game.
static void rows_make(void) {
    s32 kind;
    s32 i;
    s32 id;
    s32 name;
    s32 easy;

    row_count = 0;
    row_add(ALL_KINDS, -1, (s32)(u32) "\x0B\x05\x0F" "All Mini\x3DGames\x16\x19");
    for (kind = 0; kind < KINDS; kind++) {
        for (i = 0; minigame_at(page_game, kind, i, &id, &name, &easy); i++) {
            if (i == 0) {
                row_add(kind, -1, (s32)(u32)kind_lines[kind]);
            }
            row_add(kind, id, name);
        }
    }
}

// How many of a game's minigames of a kind (or ALL_KINDS) are on, or off.
static s32 list_count(s32 game, s32 of_kind, s32 on) {
    s32 n = 0;
    s32 kind;
    s32 i;
    s32 id;
    s32 name;
    s32 easy;

    for (kind = 0; kind < KINDS; kind++) {
        for (i = 0; (of_kind == ALL_KINDS || kind == of_kind) && minigame_at(game, kind, i, &id, &name, &easy); i++) {
            n += list_has(game, id) == on;
        }
    }
    return n;
}

static s32 row_on(const Row* row) {
    return row->id < 0 ? list_count(page_game, row->kind, FALSE) == 0 : list_has(page_game, row->id);
}

// A row pressed; FALSE, and nothing changed, if that would leave no minigame of any game.
static s32 row_press(const Row* row) {
    u8 before[16];
    s32 on = !row_on(row);
    s32 left = 0;
    s32 i;

    bcopy(choices.easy[page_game - 1], before, sizeof(before));
    for (i = 0; i < row_count; i++) {
        if (rows[i].id >= 0 && (row->id >= 0 ? rows[i].id == row->id
                                             : row->kind == ALL_KINDS || rows[i].kind == row->kind)) {
            list_set(choices.easy, page_game, rows[i].id, on);
        }
    }
    for (i = 1; i <= GAMES; i++) {
        left += game_here(i) ? list_count(i, ALL_KINDS, TRUE) : 0;
    }
    if (left == 0) {
        bcopy(before, choices.easy[page_game - 1], sizeof(before));
        return FALSE;
    }
    return TRUE;
}

static void piece_place(s32 piece, s32 x, s32 y, s32 w, s32 h) {
    s32 col = piece % 3;
    s32 row = piece / 3;

    if (menu_anims[piece] == -1) {
        return;
    }
    // Each scaled from 16 pixels, or from the 4 of a side's length, about its middle.
    func_80054904_main(menu_group, AT_BOX + piece,
                       col == 0 ? x + BOX_CORNER / 2 : col == 1 ? x + w / 2 : x + w - BOX_CORNER / 2,
                       row == 0 ? y + BOX_CORNER / 2 : row == 1 ? y + h / 2 : y + h - BOX_CORNER / 2);
    HuSprScaleSet(menu_group, AT_BOX + piece, col == 1 ? (w - BOX_CORNER * 2) / 4.0f : 1.0f,
                  row == 1 ? (h - BOX_CORNER * 2) / 4.0f : 1.0f);
}

// How far the box has grown at each frame, of BOX_GROWN: slow at both ends.
#define BOX_GROWN 160
static const u8 box_grown[BOX_FRAMES + 1] = { 0, 3, 12, 28, 50, 80, 110, 132, 148, 157, 160 };

// The box, step 0 the caption's own place and size, BOX_FRAMES the list's. Even sizes, for the pieces' middles.
static void box_place(s32 step) {
    s32 grown = box_grown[step];
    s32 x = CAPTION_X + (BOX_X - CAPTION_X) * grown / BOX_GROWN;
    s32 y = CAPTION_Y + (BOX_Y - CAPTION_Y) * grown / BOX_GROWN;
    s32 w = (CAPTION_W + (BOX_W - CAPTION_W) * grown / BOX_GROWN + 1) & ~1;
    s32 h = (CAPTION_H + (BOX_H - CAPTION_H) * grown / BOX_GROWN + 1) & ~1;
    s32 i;

    for (i = 0; i < 9; i++) {
        piece_place(i, x, y, w, h);
    }
}

// The box from one size to the other, a step a frame. The renderer smooths between two frames by pairing what is drawn in
// one with the like of it in the other, piece by piece: one with no pair is a step ahead of the rest, and the box comes
// apart. So each step is a jump to every piece.
static void box_move(s32 from, s32 to) {
    s32 step = from;
    s32 i;

    while (TRUE) {
        box_place(step);
        for (i = 0; i < 9; i++) {
            recomp_hud_sprite_nudge(((void**)(((u8**)0x800CDD70)[menu_group] + 0x10))[AT_BOX + i], 0, TRUE);
        }
        HuPrcVSleep();
        if (step == to) {
            break;
        }
        step += from < to ? 1 : -1;
    }
    recomp_hud_sprite_nudge(NULL, 0, FALSE);
}

static void caption_show(s32 shown) {
    TextWindow* caption = &D_800CC69C_main[D_8011A890_msetup];

    if (caption->unk_6C != -1 && caption->unk274 != -1) {
        sprite_show(caption->unk_6C, caption->unk274, shown);
    }
}

static s32 row_y(s32 i) {
    return ROWS_Y + ROW_STEP * i;
}

static s32 sprite_anim(s32 member) {
    return menu_anims[member < AT_PILLS ? member : ANIM_PILLS + (member - AT_PILLS) % 4];
}

static void menu_show(s32 member, s32 shown) {
    if (sprite_anim(member) != -1) {
        sprite_show(menu_group, member, shown);
    }
}

// The rows' pills, the bar and the thumb, of the page from its row top on, the row at chosen.
static void rows_marks(s32 top, s32 at) {
    s32 i;
    s32 j;

    for (i = 0; i < ROWS; i++) {
        s32 pill = top + i < row_count ? row_on(&rows[top + i]) + (top + i == at ? 2 : 0) : -1;

        for (j = 0; j < 4; j++) {
            menu_show(AT_PILLS + i * 4 + j, j == pill);
        }
    }
    for (j = 0; j < 4; j++) {
        menu_show(AT_NORMAL + j, j == (choices.normal ? 1 : 0) + (at == ON_NORMAL ? 2 : 0));
    }
    if (menu_anims[AT_BAR] != -1) {
        if (at != ON_NORMAL) {
            func_80054904_main(menu_group, AT_BAR, (TEXT_LEFT + SCROLL_X) / 2 - 3, row_y(at - top));
        }
        menu_show(AT_BAR, at != ON_NORMAL);
    }
    if (menu_anims[AT_THUMB] != -1 && row_count > ROWS) {
        s32 long_y = SCROLL_H * ROWS / row_count;

        HuSprScaleSet(menu_group, AT_THUMB, 1.0f, long_y / 4.0f);
        func_80054904_main(menu_group, AT_THUMB, SCROLL_X,
                           SCROLL_Y + long_y / 2 + (SCROLL_H - long_y) * top / (row_count - ROWS));
        menu_show(AT_TRACK, TRUE);
        menu_show(AT_THUMB, TRUE);
    }
}

static void rows_names(s32 top) {
    s32 i;

    for (i = 0; i < ROWS; i++) {
        text_set(menu_names[i], top + i < row_count ? rows[top + i].name : (s32)(u32) "\x0B");
    }
}

// The page of a game from its top, the row at chosen: its logo, rows and marks. The logo is large, so only this one's
// is loaded.
static void page_open(s32 game, s32 at) {
    page_game = game;
    rows_make();
    menu_show(AT_LOGO, FALSE);
    if (menu_anims[AT_LOGO] != -1) {
        HuSprKill(menu_anims[AT_LOGO]);
    }
    menu_anims[AT_LOGO] = logo_make(game, PAGE_LOGO_W, PAGE_LOGO_H, PAGE_LOGO_DETAIL);
    sprite_set(menu_group, AT_LOGO, menu_anims[AT_LOGO], PILL_PRIORITY, PAGE_X, PAGE_LOGO_Y, 1.0f / PAGE_LOGO_DETAIL,
               1.0f / PAGE_LOGO_DETAIL);
    menu_show(AT_LOGO, TRUE);
    rows_names(0);
    rows_marks(0, at);
}

// The next game here from page_game, step 1 or -1.
static s32 page_next(s32 step) {
    s32 game = page_game;

    do {
        game = (game - 1 + step + GAMES) % GAMES + 1;
    } while (!game_here(game));
    return game;
}

static void menu_make(void) {
    void* caption = DataRead(0x87);
    s32 i;

    for (i = 0; i < ANIM_END; i++) {
        menu_anims[i] = -1;
    }
    menu_title = -1;
    menu_normal = -1;
    for (i = 0; i < ROWS; i++) {
        menu_names[i] = -1;
    }
    for (i = 0; caption != NULL && i < 9; i++) {
        menu_anims[AT_BOX + i] = picture_make(10 + i, (s32)(u32)caption, 1);
    }
    if (caption != NULL) {
        HuMemMemoryFreePerm(caption);
    }
    menu_anims[AT_BAR] = picture_make(20, 0xF0D0B0FF, 1);
    menu_anims[AT_TRACK] = picture_make(20, 0xE0CCBCFF, 1);
    menu_anims[AT_THUMB] = picture_make(20, 0xE08848FF, 1);
    if (games_here() != 1 << (GAME_MP3 - 1)) { // more pages than one
        menu_anims[AT_ARROWS] = picture_make(6, 0, MENU_DETAIL);
        menu_anims[AT_ARROWS + 1] = picture_make(6, 1, MENU_DETAIL);
    }
    for (i = 0; i < 4; i++) {
        menu_anims[ANIM_PILLS + i] = picture_make(5, i, MENU_DETAIL);
    }

    menu_group = HuSprGrpCreate(AT_END, 0);
    if (menu_group == -1) {
        return;
    }
    for (i = 0; i < 9; i++) {
        sprite_set(menu_group, AT_BOX + i, menu_anims[AT_BOX + i], BOX_PRIORITY, 0, 0, 1.0f, 1.0f);
        if (menu_anims[AT_BOX + i] != -1) {
            func_80055458_main(menu_group, AT_BOX + i, BOX_ALPHA);
        }
    }
    sprite_set(menu_group, AT_BAR, menu_anims[AT_BAR], BAR_PRIORITY, 0, 0, (SCROLL_X - TEXT_LEFT - 6) / 4.0f, 17 / 4.0f);
    sprite_set(menu_group, AT_TRACK, menu_anims[AT_TRACK], BAR_PRIORITY, SCROLL_X, SCROLL_Y + SCROLL_H / 2, 0.75f,
               SCROLL_H / 4.0f);
    sprite_set(menu_group, AT_THUMB, menu_anims[AT_THUMB], PILL_PRIORITY, SCROLL_X, SCROLL_Y, 1.0f, 1.0f);
    for (i = 0; i < 2; i++) {
        sprite_set(menu_group, AT_ARROWS + i, menu_anims[AT_ARROWS + i], PILL_PRIORITY,
                   PAGE_X + (i == 0 ? -TITLE_ARROW : TITLE_ARROW), TITLE_Y, 1.0f / MENU_DETAIL, 1.0f / MENU_DETAIL);
    }
    for (i = 0; i < ROWS * 4; i++) {
        sprite_set(menu_group, AT_PILLS + i, menu_anims[ANIM_PILLS + i % 4], PILL_PRIORITY, PILL_X, row_y(i / 4),
                   1.0f / MENU_DETAIL, 1.0f / MENU_DETAIL);
    }
    for (i = 0; i < 4; i++) {
        sprite_set(menu_group, AT_NORMAL + i, menu_anims[ANIM_PILLS + i], PILL_PRIORITY, PILL_X, NORMAL_PILL_Y,
                   1.0f / MENU_DETAIL, 1.0f / MENU_DETAIL);
    }
}

// All but the box.
static void menu_marks_hide(void) {
    s32 i;

    for (i = AT_BAR; i < AT_END; i++) {
        menu_show(i, FALSE);
    }
}

static s32 clamped(s32 at, s32 low, s32 high) {
    return at < low ? low : at > high ? high : at;
}

// MP3's single pictures (InitEspriteSlot's, one sprite each) put behind the list's box, or back.
static void pictures_behind(s32 behind) {
    u8* slot = *(u8**)0x800CD1DC;
    s32 count = *(u16*)0x800C951C;
    s32 i;

    for (i = 0; slot != NULL && i < count; i++, slot += 0x24) {
        if (*(u16*)slot & 1) { // in use
            s16 group = *(s16*)(slot + 4);
            u8* sprite = *(u8**)(((u8**)0x800CDD70)[group] + 0x10);
            s32 priority = *(u16*)(sprite + 0x14);

            if (behind && priority < LIST_TEXT_PRIORITY) {
                HuSprPriSet(group, 0, priority + PICTURES_BEHIND);
            } else if (!behind && priority >= PICTURES_BEHIND && priority < PICTURES_BEHIND + LIST_TEXT_PRIORITY) {
                HuSprPriSet(group, 0, priority - PICTURES_BEHIND);
            }
        }
    }
}

// The list, until B or Start.
static void menu_run(void) {
    s32 at = 0;
    s32 top = 0;
    s32 frames = 0;
    s16 held;
    s32 i;

    func_8010B998_msetup();
    menu_make();
    if (menu_group != -1) {
        HuAudFXPlay(SOUND_OPEN);
        caption_show(FALSE);
        pictures_behind(TRUE);
        menu_marks_hide();
        box_move(0, BOX_FRAMES);
        menu_title = text_make(PAGE_X, TITLE_Y, TITLE_W, 0x14, 1.0f, LIST_TEXT_PRIORITY);
        text_set(menu_title, (s32)(u32) "\x0B\x05\x0F" "Enable\x5F" "Disable Mini\x3DGames\x16\x19");
        menu_normal = text_make(NORMAL_TEXT_X, NORMAL_TEXT_Y, NORMAL_TEXT_W, 0x14, 0.6f, LIST_TEXT_PRIORITY);
        if (menu_normal != -1) {
            func_8005BA90_main(menu_normal, NORMAL_TEXT_X, NORMAL_TEXT_Y); // a new window is kept left of 296
        }
        text_set(menu_normal, (s32)(u32) "\x0B" "Apply to Normal Play");
        for (i = 0; i < ROWS; i++) {
            menu_names[i] = text_make(TEXT_LEFT + TEXT_W / 2, row_y(i), TEXT_W, 0x14, 1.0f, LIST_TEXT_PRIORITY);
        }
        menu_show(AT_ARROWS, TRUE);
        menu_show(AT_ARROWS + 1, TRUE);
        page_game = GAME_MP3;
        page_open(page_next(1), 0); // the first one here
        func_8010D684_msetup(D_8011A948_msetup, &held);
    }
    while (menu_group != -1) {
        s32 pad;
        s32 to = at;
        s32 step;
        s32 new_top = top;

        HuPrcVSleep();
        pad = func_8010D684_msetup(D_8011A948_msetup, &held);
        if (pad & (PAD_B | PAD_START)) {
            break;
        }
        if (pad & PAD_A) {
            if (at == ON_NORMAL) {
                HuAudFXPlay(SOUND_PRESS);
                choices.normal ^= 1;
                rows_marks(top, at);
            } else if (row_press(&rows[at])) {
                HuAudFXPlay(SOUND_PRESS);
                rows_marks(top, at);
            } else {
                HuAudFXPlay(SOUND_NO);
            }
            continue;
        }
        if (pad & (PAD_LEFT | PAD_RIGHT)) { // the game before, or the next
            s32 game = page_next(pad & PAD_LEFT ? -1 : 1);

            if (game != page_game) {
                HuAudFXPlay(SOUND_MOVE);
                at = at == ON_NORMAL ? ON_NORMAL : 0;
                top = frames = 0;
                page_open(game, at);
            }
            continue;
        }
        frames = held & (PAD_UP | PAD_DOWN | PAD_L | PAD_R) ? frames + 1 : 0;
        if (frames > REPEAT_AFTER && (frames - REPEAT_AFTER) % REPEAT_EVERY == 0) {
            pad |= held & (PAD_UP | PAD_DOWN | PAD_L | PAD_R);
        }
        step = pad & PAD_UP ? -1 : pad & PAD_DOWN ? 1 : 0;
        if (step != 0) {
            to = at + step;
            if (to < ON_NORMAL || to >= row_count) { // around the ends, but not while held
                to = frames > REPEAT_AFTER ? at : to < ON_NORMAL ? row_count - 1 : ON_NORMAL;
            }
        } else if (pad & (PAD_L | PAD_R)) { // as many as are shown
            to = clamped(at + (pad & PAD_L ? -ROWS : ROWS), 0, row_count - 1);
            new_top = top + to - at;
        }
        if (to != at) {
            HuAudFXPlay(SOUND_MOVE);
            at = to;
            new_top = clamped(new_top, at - ROWS + 1, at == ON_NORMAL ? 0 : at);
            new_top = clamped(new_top, 0, row_count > ROWS ? row_count - ROWS : 0);
            if (new_top != top) {
                top = new_top;
                rows_names(top);
            }
            rows_marks(top, at);
        }
    }

    if (menu_group != -1) {
        choices_keep();
        HuAudFXPlay(SOUND_CLOSE);
        menu_marks_hide();
        text_close(menu_title);
        text_close(menu_normal);
        for (i = 0; i < ROWS; i++) {
            text_close(menu_names[i]);
        }
        box_move(BOX_FRAMES, 0);
        HuSprGrpKill(menu_group);
        pictures_behind(FALSE);
        caption_show(TRUE);
    }
    for (i = 0; i < ANIM_END; i++) {
        if (menu_anims[i] != -1) {
            HuSprKill(menu_anims[i]);
        }
    }
}

static void star_turn(s16 star, f32 from, f32 to, f32 step) {
    f32 y;

    for (y = from; step > 0 ? y < to : y > to; y += step) {
        Hu3DModelRotSet(star, 0.0f, y, 0.0f);
        HuPrcVSleep();
    }
}

// A game's button pressed: its minigames left out, or back; the last one stays.
static s32 game_press(s32 game) {
    s32 here = games_here();
    s32 on = (choices.games & here) ^ 1 << (game - 1);

    if (on == 0) {
        return FALSE;
    }
    choices.games = on | (ALL_GAMES & ~here); // one not here is on when it comes back
    choices_keep();
    return TRUE;
}

// The option's star: MP3's own screen (func_801138F8_msetup, which the duel's option and others keep), with the buttons.
static s32 option_star(UnkStarLift* arg0, s32 file, s32* texts) {
    Array2D models;
    omObjData* arrows;
    s16 star;
    s16 icon;
    s16 anim;
    s16 held;
    s32 side = 0;
    s32 said = -1;
    s32 focus = ON_STAR;
    s32 i;

    func_8010B998_msetup();
    arg0->unk4 = side;
    choices_read();
    button_group = -1;
    button_anims[0] = button_anims[1] = button_anims[2] = -1;
    button_texts[0] = button_texts[1] = -1;
    off_text = -1;
    button_count = 0;

    func_8010E4BC_msetup(&models, 2, 0);
    star = models[0][12];
    icon = models[1][12];
    anim = HmfAnimRead(*(HmfData**)(*(u8**)0x800D03F8 + star * 0xC0 + 0x64), file, D_8011A6D8_msetup);
    icon_find(anim);
    icon_grey(!normal_draws_all());
    func_8001C448_main(star);
    func_80032FC0_main(anim, 1, 1);
    func_8010E4D8_msetup(&models, 2);
    func_80032FF8_main(anim, side);
    arrows = func_8010DE38_msetup(0x60, 0xE0, 0x48);
    for (i = 0; i < 2; i++) { // its two pictures, each in a slot of its own, and what they were made from
        s16 slot = arrows == NULL ? -1 : arrows->model[i];

        arrow_anims[i] = arrows == NULL ? -1 : arrows->model[2 + i];
        if (slot != -1) {
            HuSprScaleSet(*(s16*)(*(u8**)0x800CD1DC + slot * 0x24 + 4), 0, ARROW_SCALE, ARROW_SCALE);
        }
    }
    func_8010B82C_msetup(texts[0]);
    func_8010B858_msetup();

    HuAudFXPlay(0x2D9);
    func_8010E8C8_msetup(&models, 2, 0xF, 720.0f, 565.0f, 0.1f, 1.52f, 1);
    arrows->work[0] = 1;
    arrows->work[1] = 0x24;
    func_8001C258_main(icon, 4, 4);
    star_turn(star, 0.0f, 180.0f, 25.714286f);
    Hu3DModelRotSet(star, 0.0f, 180.0f, 0.0f);
    buttons_show(side);
    func_8010D684_msetup(D_8011A948_msetup, &held);

    while (1) {
        s32 pad;
        s32 dir;

        if (said != side) {
            func_8010B82C_msetup(texts[1 + side]);
            said = side;
        }
        pad = func_8010D684_msetup(D_8011A948_msetup, &held);

        if ((focus == ON_STAR && (pad & PAD_A)) || (pad & PAD_START)) { // Start from the buttons too
            HuAudFXPlay(SOUND_PRESS);
            arg0->unk4 = side;
            break;
        }
        if (focus == ON_STAR && (pad & PAD_B)) {
            HuAudFXPlay(4);
            arg0->unk4 = -1;
            break;
        }
        // On MP3's screen Up and Down turn the star too; here they are the buttons', where there are any.
        dir = pad & PAD_RIGHT ? 1 : pad & PAD_LEFT ? -1 : 0;
        if (button_count == 0 && dir == 0) {
            dir = pad & PAD_UP ? 1 : pad & PAD_DOWN ? -1 : 0;
        }
        if (focus != ON_STAR && (dir != 0 || (pad & PAD_B))) {
            HuAudFXPlay(SOUND_MOVE);
            focus = ON_STAR;
            buttons_focus(focus);
            said = -1;
        } else if (dir != 0) {
            HuAudFXPlay(SOUND_MOVE);
            buttons_hide();
            side ^= 1;
            arrows->work[0] = dir > 0 ? 4 : 3;
            star_turn(star, 180.0f, 180.0f + dir * 180.0f, dir * 45.0f);
            func_80032FF8_main(anim, side);
            icon_grey(side == 0 && !normal_draws_all());
            star_turn(star, 0.0f, dir * 180.0f, dir * 45.0f);
            Hu3DModelRotSet(star, 0.0f, dir * 180.0f, 0.0f);
            buttons_show(side);
        } else if (button_count != 0 && (pad & (PAD_UP | PAD_DOWN))) {
            HuAudFXPlay(SOUND_MOVE);
            if (pad & PAD_DOWN) { // from the star to the top one, past the last to the star
                focus = focus + 1 >= button_count ? ON_STAR : focus + 1;
            } else {
                focus = focus == ON_STAR ? button_count - 1 : focus - 1;
            }
            buttons_focus(focus);
            if (focus == ON_STAR) {
                said = -1;
            } else {
                button_say(focus, FALSE);
            }
        } else if (focus != ON_STAR && (pad & PAD_A)) {
            if (button_games[focus] == 0) {
                buttons_hide();
                menu_run();
                buttons_show(side);
                buttons_focus(focus);
                button_say(focus, FALSE);
                func_8010D684_msetup(D_8011A948_msetup, &held);
            } else if (game_press(button_games[focus])) {
                HuAudFXPlay(SOUND_PRESS);
                button_draw(focus, focus);
                icon_grey(!normal_draws_all());
                off_text_show(list_leaves_out());
                button_say(focus, FALSE);
            } else {
                HuAudFXPlay(SOUND_NO);
                button_say(focus, TRUE);
            }
        }
        HuPrcVSleep();
    }

    buttons_hide();
    arrows->work[0] = 2;
    arrows->work[1] = 0x11;
    star_turn(star, 180.0f, 360.0f, 25.714286f);
    Hu3DModelRotSet(star, 0.0f, 0.0f, 0.0f);
    func_8001C258_main(icon, 4, 0);
    HuAudFXPlay(0x2DA);
    func_8010E8C8_msetup(&models, 2, 7, 360.0f, 400.0f, 1.52f, 0.1f, 1);
    func_8010DDD8_msetup(arrows);
    if (anim >= 0) {
        func_80033430_main(anim);
    }
    func_8001ACDC_main(star);
    func_8001ACDC_main(icon);
    return 0;
}

RECOMP_PATCH s16 func_80113E88_msetup(UnkStarLift* arg0) {
    if (D_8011A938_msetup == 1) {
        return func_801138F8_msetup(arg0, 0x00140050, D_80119E7C_msetup, 0);
    }
    return option_star(arg0, 0x00140050, D_80119E88_msetup);
}
