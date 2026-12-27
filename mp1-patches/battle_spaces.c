// A party's battle spaces (docs/boards.md, "An MP1 board's battle spaces") on the board MP1 draws for a scene of its own.
// MP1 has no such kind of space, but its table of ten has one without a picture: the start's. For a scene of a party with
// battle spaces that picture is MP2's Battle one, those spaces are of that kind, and the start is of none, which has no
// picture either. A scene is played by its overlay, not by a space's kind, so nothing else sees it.
#include "patches.h"
#include "spaces.h"

// src/combined.cpp's (mp1-patches/panels.c names the first one's address).
s32 combined_panel_file(s32 file);
s32 combined_battle_space(s32 n); // the party's n-th battle space, -1 none
__asm__(".globl combined_battle_space\n combined_battle_space = 0x8F000F14\n");

// MP2's round Battle picture on the board and on the map view (src/combined.cpp's FROM_MP2 before their numbers).
#define FILE_BATTLE 0x020A0035
#define FILE_BATTLE_MAP 0x020A0053

void LoadSpaceTextures(s16 type);
void func_8003C2D0(s32 arg0);
void func_80053020(void);
void func_80053064(void);
void func_800532E0(void);
void func_800544E4(void);
void func_80045680(void);
void func_800434E4(void);
void func_80046720(void);
void func_8003FCD4(void);
void func_8006CEA0(void);
void func_80053080(void);

#define BACKGROUNDS 0xFE2310 // where the boards' backgrounds are in the ROM
#define UNK_EC (*(s16*)0x800D86EC)
#define UNK_EE (*(s16*)0x800D86EE)
#define UNK_F0 (*(s16*)0x800D86F0)

RECOMP_PATCH void LoadSpaceTextures(s16 type) {
    u32* files = type == 0 ? D_800C4FD4 : type == 1 ? D_800C4FFC : D_800C5024;
    s32 battle = combined_battle_space(0) < 0 || type > 1 ? 0 :
        combined_panel_file(type == 0 ? FILE_BATTLE : FILE_BATTLE_MAP);
    s32 i;

    D_800D8140 = type;
    for (i = 0; i < SPACE_TYPE_TOTAL; i++) {
        s32 file = i == SPACE_TYPE_START ? battle : files[i];
        D_800D8118[i] = file != 0 ? DataRead(file) : NULL;
    }
}

// A board made: its background, spaces, models and the rest, then the party's battle spaces.
RECOMP_PATCH void func_80056A08(s32 arg0, s16 arg1, s32 arg2, s32 arg3) {
    s32 i;

    LoadBackgroundData((void*)BACKGROUNDS);
    if (arg0 >= 0) {
        LoadBackgroundIndex(arg0);
    }
    LoadInitialSpaceTextures();
    if (arg1 >= 0) {
        LoadBoardSpaces(0xA, arg1);
        if (D_800D8118[SPACE_TYPE_START] != NULL) {
            for (i = 0; i < spaceCnt; i++) {
                if (BoardSpaceGet(i)->spaceType == SPACE_TYPE_START) {
                    BoardSpaceTypeSet(i, SPACE_TYPE_INVISIBLE);
                }
            }
            for (i = 0; i < 4 && combined_battle_space(i) >= 0; i++) {
                BoardSpaceTypeSet(combined_battle_space(i), SPACE_TYPE_START);
            }
        }
    }
    func_8003C2D0(arg2);
    MBModelInit();
    func_80053020();
    func_80053064();
    func_800532E0();
    func_800544E4();
    func_80045680();
    func_800434E4();
    func_80046720();
    func_8003FCD4();
    func_8006CEA0();
    UNK_EC = -1;
    UNK_EE = 0;
    UNK_F0 = 0;
    func_80053080();
}
