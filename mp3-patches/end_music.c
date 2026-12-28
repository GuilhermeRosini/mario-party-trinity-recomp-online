// MP3's copy of a guest's party end's song is loaded and started while MP3 is parked (src/combined.cpp's end_music,
// docs/boards.md), so MP3's sound driver reads the ROM without waiting for the cartridge's message, which a parked game
// gets none of.
#include "patches.h"

// size bytes of the ROM at src read to dst, done as it returns (a native, src/combined.cpp).
void combined_rom_read(void* dst, u32 src, s32 size);
__asm__(".globl combined_rom_read\n combined_rom_read = 0x8F001000\n");

// The sound driver's read of the ROM (its banks' headers, a song's MIDI, an effect's), chunk bytes at a time with a wait
// for each, 0 all at once.
RECOMP_PATCH void func_80000FE4_main(void* dst, u32 src, s32 size, s32 chunk) {
    (void)chunk;
    if (size > 0) {
        combined_rom_read(dst, src, size);
    }
}
