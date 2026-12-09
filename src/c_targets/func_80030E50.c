/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern s32 gGameMode, D_8006EBD4, D_8006EBDC, gMinRetraces;
extern s32 D_8006EBD0, D_8006EBD8;
extern s32 D_80096994, gRaceStarted, D_80095998, D_800903F4;
extern s32 D_8015E5D0, D_800D541C, D_800969A0, D_80094970;
extern s32 D_80097128, D_8009616C, D_80096168, D_80105D84;
extern s32 D_801067D0, D_80096178, gNewRecordRank, D_80105FF8;
extern s32 gTrack, D_80100124, D_8009577C, D_80094A60, D_80092940;
extern float D_80101B24;
extern void func_80030FD0(void), TextInit(void);
extern void TextFontAdd(s32), TextSetFont(s32), RandSetIndex(s32);
extern s32 ArcadeValueGet(s32);

/* Initialize the game-state counters and retain the configured selections. */
void GameStateInit(void)
{
    s32 mode = 6;
    s32 selection0, selection1;
    s32 randomValue;
    float scale;
    gGameMode = mode;
    D_8006EBD4 = 0;
    D_8006EBDC = 0;
    func_80030FD0();
    gMinRetraces = 1;
    TextInit();
    TextFontAdd(0);
    TextFontAdd(2);
    TextSetFont(0);
    selection0 = D_8006EBD0;
    selection1 = D_8006EBD8;
    D_80096994 = 0;
    gRaceStarted = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_800969A0 = 0;
    D_80094970 = 0;
    D_80097128 = 0;
    D_8009616C = -1;
    D_80096168 = -1;
    D_80105D84 = 0;
    D_801067D0 = 0;
    D_80096178 = 0;
    gNewRecordRank = -1;
    D_80105FF8 = 0;
    gTrack = 0;
    D_80100124 = mode;
    D_8009577C = -1;
    D_8006EBD4 = selection0;
    D_8006EBDC = selection1;
    randomValue = ArcadeValueGet(30);
    scale = 0.1f;
    D_80101B24 = (float)randomValue * scale;
    D_80094A60 = ArcadeValueGet(40);
    D_80092940 = 900;
    RandSetIndex(0);
}
