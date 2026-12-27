// The Event Block's scenes (Koopa's, Boo's and Bowser's; docs/boards.md) on MP2's and MP3's boards: the picture behind
// them is the board's own game's (src/combined.cpp's scene_backdrop), where MP1 has one for each of its boards only.
// MP1 loads its own as ever, the same 5x5 tiles under the same camera, and each tile's pixels are the other's.
#include "patches.h"
#include "PR/os.h"

// src/combined.cpp's (mp1-patches/panels.c names the first one's address).
s32 combined_backdrop_tile(s32 tile, void* out); // tile's pixels at out, as the game numbers them; 0 if it is MP1's own
__asm__(".globl combined_backdrop_tile\n combined_backdrop_tile = 0x8F000F18\n");

// src/48D90.c's own.
typedef struct {
    /* 0x00 */ u16 unk0;
    /* 0x02 */ s16 tile;
    /* 0x04 */ void* data;
    /* 0x08 */ void* archive;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8* bytes;
} BackgroundTile;

extern OSMesgQueue D_800D7F20;
extern OSMesgQueue D_800D7FD8;
extern OSMesgQueue D_800D8090;
extern void* D_800D673C;

void func_8007F54C(void* packed, void* pixels, s32 width, void* work);
void func_8007FAC0(void);

// func_8004A394: the thread that decompresses a background's tiles.
RECOMP_PATCH void func_8004A394(void) {
    BackgroundTile* tile;

    func_8007FAC0();
    while (TRUE) {
        osRecvMesg(&D_800D7F20, (OSMesg*)&tile, OS_MESG_BLOCK);
        if (tile == NULL) {
            break;
        }
        // @recomp The board's own game's picture, if the scene has one.
        if (!combined_backdrop_tile(tile->tile, tile->data)) {
            func_8007F54C(tile->archive, tile->data, 0x40, D_800D673C);
        }
        osSendMesg(&D_800D7FD8, tile, OS_MESG_NOBLOCK);
    }
    osSendMesg(&D_800D8090, (OSMesg)2, OS_MESG_NOBLOCK);
    osDestroyThread(NULL);
}
