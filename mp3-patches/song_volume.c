// The combined program's: a song's volume, the same on every copy in an online match. A song starts at full volume, but
// it is the sound thread that writes that, when it gets to the start, which is a frame early or late from one PC to the
// next. A board that asks as it opens (MBStart, which brings a song playing low back up in a process of its own) then
// made that process on one copy and not on the other: seen with a party taken up again (online_resume.c), where the
// board opens a few frames after its song starts. A song's fades start from the same answer.
//
// So in a match the volume is what the game itself last did to it: full as a song starts, then what it sets. MP3's
// patches/frame_facts.c does the same for whether a song plays. Out of a match the game's own answer stands.

#include "patches.h"
#include "game/audio.h"

#define SONG_PLAYERS 4
#define FULL 0x7F
#define SONG_SET_VOLUME 2
#define SONG_SET_VOLUME_ALL 3

// A song player, 0x34 bytes; the manager's first word is the players' array and its byte 0x18 how many there are.
#define PLAYER(m, h) (*(u8**)(m) + (h) * 0x34)
#define PLAYER_STATE(p) (*(s32*)((p) + 0x20))
#define PLAYER_VOLUME(p) (*(s8*)((p) + 0x2F))

extern u32 prc_zero_dead_stack; // the engine's patches/process.c: on in an online match (MP3's patches/netplay.c)
u8* func_800025B4_main(void);
s32 func_8000332C_main(s32 song, void* options);
void func_80002300_main(s32 player, s32 code, s32 value); // a message to the sound thread
u32 func_800034D8_main(s32 player);                       // the player's state, from the frame's facts

NETPLAY_STATE static s8 volumes[SONG_PLAYERS] = { FULL, FULL, FULL, FULL };

// @recomp Starts a song, and notes its volume.
RECOMP_PATCH s16 func_80003310_main(s16 song) {
    s32 player = func_8000332C_main(song, NULL);

    if (player >= 0 && player < SONG_PLAYERS) {
        volumes[player] = FULL;
    }
    return player;
}

// @recomp Sets a song player's volume, every playing one's with player < 0, and notes it.
RECOMP_PATCH void func_800036E8_main(s16 player, s32 volume) {
    u8* m = func_800025B4_main();
    s32 i;

    for (i = 0; i < SONG_PLAYERS; i++) {
        if (player == i || (player < 0 && func_800034D8_main(i) >= 2)) {
            volumes[i] = volume;
        }
    }
    if (m == NULL) {
        return;
    }
    if (player >= 0) {
        PLAYER_VOLUME(PLAYER(m, player)) = volume;
        func_80002300_main(player, SONG_SET_VOLUME, volume);
        return;
    }
    func_80002300_main(0, SONG_SET_VOLUME_ALL, volume);
    for (i = 0; i < *(s8*)(m + 0x18); i++) {
        if (PLAYER_STATE(PLAYER(m, i)) >= 2) {
            PLAYER_VOLUME(PLAYER(m, i)) = volume;
        }
    }
}

// @recomp A song player's volume: in a match, as noted.
RECOMP_PATCH s32 func_800037C4_main(s16 player) {
    u8* m = func_800025B4_main();

    if (m == NULL) {
        return 0;
    }
    if (prc_zero_dead_stack && player >= 0 && player < SONG_PLAYERS) {
        return volumes[player];
    }
    return PLAYER_VOLUME(PLAYER(m, player));
}
