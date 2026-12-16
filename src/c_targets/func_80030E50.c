/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_race.h"

extern s32 D_80096994, gLocalRaceStarted, gRaceEndReady;
extern s32 gRaceTimeUp, gTimeUpAll, gRaceEndedByTimeout, gTimeUpLocal;
extern s32 D_8009616C;
extern s32 D_801067D0, gNewRecordRank, D_80105FF8;
extern s32 gAttractTrack, D_8009577C, gContinueBonus, gPromptMsgTimer;
extern float gArcadeDifficultyFrac;
extern void RaceResetState(void), TextInit(void);
extern void TextFontAdd(s32), TextSetFont(s32);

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
    RaceResetState();
    gMinRetraces = 1;
    TextInit();
    TextFontAdd(0);
    TextFontAdd(2);
    TextSetFont(0);
    selection0 = D_8006EBD0;
    selection1 = D_8006EBD8;
    D_80096994 = 0;
    gRaceStarted = 0;
    gLocalRaceStarted = 0;
    gRaceEndReady = 0;
    gRaceTimeUp = 0;
    gTimeUpAll = 0;
    gRaceEndedByTimeout = 0;
    gTimeUpLocal = 0;
    gDemoRacer = 0;
    D_8009616C = -1;
    gPlayerTruckPick[0] = -1;
    gLinkSession = 0;
    D_801067D0 = 0;
    gDemoSegment = 0;
    gNewRecordRank = -1;
    D_80105FF8 = 0;
    gTrack = 0;
    gAttractTrack = mode;
    D_8009577C = -1;
    D_8006EBD4 = selection0;
    D_8006EBDC = selection1;
    randomValue = ArcadeValueGet(ARCADE_DIFFICULTY);
    scale = 0.1f;
    gArcadeDifficultyFrac = (float)randomValue * scale;
    gContinueBonus = ArcadeValueGet(ARCADE_CONTINUE_CASH);
    gPromptMsgTimer = 900;
    RandSetIndex(0);
}
