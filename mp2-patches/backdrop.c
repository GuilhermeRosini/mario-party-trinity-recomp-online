// The picture behind the end of a party's coin bank scene (bank.c) on MP3's boards: MP3's own of the board (src/combined.cpp's
// scene_backdrop), where MP2 has one for each of its boards only. MP2 loads its own as ever, the same 5x5 tiles, and
// each tile's pixels are the other's, as mp1-patches/backdrop.c does for MP1's scenes.
#include "patches.h"
#include "PR/os.h"

// src/combined.cpp's.
s32 combined_backdrop_tile(s32 tile, void* out); // tile's pixels at out, as the game numbers them; 0 if it is MP2's own
__asm__(".globl combined_backdrop_tile\n combined_backdrop_tile = 0x8F000F18\n");

typedef struct {
    /* 0x00 */ u16 unk0;
    /* 0x02 */ s16 tile;
    /* 0x04 */ void* data;
    /* 0x08 */ void* archive;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8* bytes;
} BackgroundTile;

#define TILES_IN ((OSMesgQueue*)0x800E12C0)
#define TILES_OUT ((OSMesgQueue*)0x800E13A0)
#define THREAD_OVER ((OSMesgQueue*)0x800E1480)
#define ARCHIVE (*(void**)0x800DF9D0)
#define WORK (*(void**)0x800DF9CC)
#define TABLES (*(void**)0x800DFE50)
#define PACKED_HVQS 0x48565153

void func_80096C10_97810(s32);
void func_80096708_97308(void* tables);
s32 func_8007C058_7CC58(s32, s32, s32);
void func_8007C094_7CC94(s16);
void func_80096188_96D88(void* packed, void* pixels, s32 width, void* work);
void func_80051204_51E04(void* archive, void* pixels, s32 size);

// The thread that decompresses a background's tiles.
RECOMP_PATCH void func_800512F8_51EF8(void) {
    BackgroundTile* tile;
    s32 was;

    func_80096C10_97810(0xFF);
    func_80096708_97308(TABLES);
    while (TRUE) {
        osRecvMesg(TILES_IN, (OSMesg*)&tile, OS_MESG_BLOCK);
        if (tile == NULL) {
            break;
        }
        ARCHIVE = tile->archive;
        was = func_8007C058_7CC58(0xFF, 0xFF, 0xFF);
        // @recomp The board's own game's picture, if the scene has one.
        if (combined_backdrop_tile(tile->tile, tile->data)) {
        } else if (*(u32*)ARCHIVE == PACKED_HVQS) {
            func_80096188_96D88((u8*)ARCHIVE + 4, tile->data, 0x40, WORK);
        } else {
            func_80051204_51E04((u8*)ARCHIVE + 4, tile->data, 0x1800);
        }
        func_8007C094_7CC94((s16)was);
        osSendMesg(TILES_OUT, tile, OS_MESG_NOBLOCK);
    }
    osSendMesg(THREAD_OVER, (OSMesg)2, OS_MESG_NOBLOCK);
    osDestroyThread(NULL);
}
