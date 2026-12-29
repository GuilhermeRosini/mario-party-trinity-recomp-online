// The combined program's: a song's volume, the same on every copy in an online match, as mp3-patches/song_volume.c says
// of MP3. MP2's boards ask it the same way as they open (func_80066C34_67834 and func_80074DB8_759B8), and so does
// Chance Time. The functions are MP3's instruction for instruction, but for where the players' count is.

#include "patches.h"

#define SONG_PLAYERS 4
#define FULL 0x7F
#define SONG_SET_VOLUME 2
#define SONG_SET_VOLUME_ALL 3

// A song player, 0x34 bytes; the manager's first word is the players' array and its byte 0x10 how many there are.
#define PLAYER(m, h) (*(u8**)(m) + (h) * 0x34)
#define PLAYER_STATE(p) (*(s32*)((p) + 0x20))
#define PLAYER_VOLUME(p) (*(s8*)((p) + 0x2F))

extern u32 prc_zero_dead_stack; // the engine's patches/process.c: on in an online match (MP2's patches/netplay.c)
u8* func_800100FC_10CFC(void);
s32 func_80010E74_11A74(s32 song, void* options);
void func_8000FE48_10A48(s32 player, s32 code, s32 value); // a message to the sound thread
u32 func_80011018_11C18(s32 player);                       // the player's state, from the frame's facts

PATCH_STATE static s8 volumes[SONG_PLAYERS] = { FULL, FULL, FULL, FULL };

// @recomp Starts a song, and notes its volume.
RECOMP_PATCH s32 func_80010E58_11A58(s32 song) {
    s32 player = func_80010E74_11A74(song, NULL);

    if (player >= 0 && player < SONG_PLAYERS) {
        volumes[player] = FULL;
    }
    return player;
}

// @recomp Sets a song player's volume, every playing one's with player < 0, and notes it.
RECOMP_PATCH void func_8001122C_11E2C(s32 player, s32 volume) {
    u8* m = func_800100FC_10CFC();
    s32 i;

    for (i = 0; i < SONG_PLAYERS; i++) {
        if (player == i || (player < 0 && func_80011018_11C18(i) >= 2)) {
            volumes[i] = volume;
        }
    }
    if (m == NULL) {
        return;
    }
    if (player >= 0) {
        PLAYER_VOLUME(PLAYER(m, player)) = volume;
        func_8000FE48_10A48(player, SONG_SET_VOLUME, volume);
        return;
    }
    func_8000FE48_10A48(0, SONG_SET_VOLUME_ALL, volume);
    for (i = 0; i < *(s8*)(m + 0x10); i++) {
        if (PLAYER_STATE(PLAYER(m, i)) >= 2) {
            PLAYER_VOLUME(PLAYER(m, i)) = volume;
        }
    }
}

// @recomp A song player's volume: in a match, as noted.
RECOMP_PATCH s32 func_80011308_11F08(s32 player) {
    u8* m = func_800100FC_10CFC();

    if (m == NULL) {
        return 0;
    }
    if (prc_zero_dead_stack && player >= 0 && player < SONG_PLAYERS) {
        return volumes[player];
    }
    return PLAYER_VOLUME(PLAYER(m, player));
}
