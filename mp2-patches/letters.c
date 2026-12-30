// A message box's letters: each one told to the program as it is written, for the texts in Portuguese
// (src/game_text.cpp). MP2 has nothing of it: what the function writes is what MP2's writes.
#include "patches.h"

// combined_letter(window, picture, letter | colour << 8 | game << 16, x << 16 | y)
void combined_letter(u8* window, u8* picture, s32 letter, s32 at);
__asm__(".globl combined_letter\n combined_letter = 0x8F001018\n");

#define WINDOW(i) (*(u8**)0x800F920C + (i) * 0x27C)
#define FONT (*(u8**)0x800FD8C4)          // its letters, from 0x30 on, at the offset in its third word
#define LANGUAGE (*(u8*)0x800CD851)       // 1 (Japanese): every letter 10 pixels wide
#define LETTER_WIDTHS ((u8*)0x800CD888)
#define LETTER_W 10
#define LETTER_H 12
#define LETTER_SOLID 0xF

void func_8008B62C_8C22C(s16 window);
u8* func_8008B3BC_8BFBC(s16 window); // the window's picture, 4 bits a pixel
void func_8008B154_8BD54(s16 window, s16 x, s16 y, s16 width, s16 height);

// One letter at x, y (not in the decomp: what its code does): its solid pixels in the colour's number + 1.
RECOMP_PATCH void func_8008AD94_8B994(s16 window, u8 letter, u8 color, s16 x, s16 y) {
    u8* w = WINDOW(window);
    s16 stride = *(s16*)(w + 0x44);
    const u8* glyph;
    u8* pixels;
    s32 width, i, j;

    func_8008B62C_8C22C(window);
    if (y < 0) {
        y = 0;
    }
    if (x < 0) {
        x = 0;
    }
    pixels = func_8008B3BC_8BFBC(window);
    combined_letter(w, pixels, letter | color << 8 | 2 << 16, (s32)((u32)x << 16 | (u16)y));
    glyph = FONT + ((s32*)FONT)[2] + (letter - 0x30) * (LETTER_W * LETTER_H / 2);
    width = LANGUAGE == 1 ? LETTER_W : LETTER_WIDTHS[letter];
    w[0x34] = width;
    if ((*(u32*)(w + 0x38) & 4) && letter != 0x80 && letter != 0x81 && color == 0) {
        func_8008B154_8BD54(window, x - 1, y - 2, width + w[0x29] + 3, 0xE);
    }
    for (i = 0; i < LETTER_H; i++) {
        for (j = 0; j < (width & ~1); j++) {
            u8 v = glyph[i * (LETTER_W / 2) + j / 2];
            u8* p = pixels + (y * stride + x) / 2 + i * (stride / 2) + ((x & 1) + j) / 2;

            if ((j & 1 ? v & 0xF : v >> 4) == LETTER_SOLID) {
                *p = (x + j) & 1 ? (*p & 0xF0) | ((color + 1) & 0xF) : (*p & 0xF) | (u8)((color + 1) << 4);
            }
        }
    }
}
