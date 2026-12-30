// A message box's letters: each one told to the program as it is written, for the texts in Portuguese
// (src/game_text.cpp). MP1 has nothing of it: what the function writes is what MP1's writes.
#include "patches.h"

// combined_letter(window, picture, letter | colour << 8 | game << 16, x << 16 | y)
void combined_letter(u8* window, u8* picture, s32 letter, s32 at);
__asm__(".globl combined_letter\n combined_letter = 0x8F001018\n");

#define WINDOW(i) (*(u8**)0x800ED4B0 + (i) * 0x27C)
#define FONT (*(u8**)0x800F37D4)       // its coloured letters at the offset in its second word, its plain ones in its third
#define SMALL_FONT (*(u8**)0x800F3294) // plain ones only, 8x8
#define OTHER_THAN_JAPANESE (*(u8*)0x800C5DF2)
#define LETTER_WIDTHS ((u8*)0x800C5E34)
#define SMALL_WIDTHS ((u8*)0x800C5F34)
#define COLOURED 9

u8* func_8006F718(s16 window, u8 color); // the window's picture of that colour: 4 bits a pixel, the coloured one 8
void func_8006F3BC(s16 window, s16 x, s16 y, s32 width, s32 height); // a part of them all wiped

// One letter at x, y (not in the decomp: what its code does).
RECOMP_PATCH void func_8006EEB8(s16 window, u8 letter, u8 color, s16 x, s16 y) {
    u8* w = WINDOW(window);
    const u8* glyph;
    u8* pixels;
    s32 width, height, row, stride, i, j;

    if (y < 0) {
        y = 0;
    }
    if (x < 0) {
        x = 0;
    }
    pixels = func_8006F718(window, color);
    combined_letter(w, pixels, letter | color << 8 | 1 << 16, (s32)((u32)x << 16 | (u16)y));
    if (color < COLOURED) {
        if (w[5] == 0) {
            glyph = FONT + ((s32*)FONT)[2] + (letter - 0x30) * 60;
            width = OTHER_THAN_JAPANESE ? LETTER_WIDTHS[letter] : 10;
            height = 12;
            row = 5;
        } else {
            glyph = SMALL_FONT + ((s32*)SMALL_FONT)[2] + (letter - 0x30) * 32;
            width = OTHER_THAN_JAPANESE && SMALL_WIDTHS[letter] < 9 ? SMALL_WIDTHS[letter] : 8;
            height = 8;
            row = 4;
        }
        w[0x13] = width;
        if ((w[6] & 4) && letter != 0x80 && letter != 0x81 && color == 0) {
            func_8006F3BC(window, x - 1, y - 2, width + w[9] + 3, height + 2);
        }
        stride = *(s16*)(w + 0x1C);
        pixels += (y * stride + x) / 2;
        for (i = 0; i < height; i++) {
            for (j = 0; j < width / 2; j++) {
                if (x & 1) {
                    pixels[j] |= glyph[j] >> 4;
                    pixels[j + 1] |= glyph[j] << 4;
                } else {
                    pixels[j] |= glyph[j];
                }
            }
            glyph += row;
            pixels += stride / 2;
        }
        return;
    }
    w[0x13] = 10;
    if ((w[6] & 4) && letter != 0x80 && letter != 0x81) {
        func_8006F3BC(window, x - 1, y - 2, w[7] + 3, w[8] + 2);
    }
    glyph = FONT + ((s32*)FONT)[1] + (letter - 0x20) * 120;
    pixels += x + y * *(s16*)(w + 0x1C);
    for (i = 0; i < w[8]; i++) {
        for (j = 0; j < w[7]; j++) {
            pixels[j] |= *glyph++;
        }
        pixels += *(s16*)(w + 0x1C);
    }
}
