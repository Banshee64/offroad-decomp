/* kmc-flags: -g */
#include "offroad_race.h"


extern s32 *gCurrentTask; /* current scheduler context */
extern s32 *gCoinSettings;
extern s32 gCredits, gExtraCredits, gCoins;
extern s32 gCreditsAvail, gCreditsNeeded, gCoinsNeeded;
extern char *gCreditsPromptSuffix;
extern char gTextCreditsToStart[];
extern s32 gFreePlay;
extern s32 gPromptMsgEnabled;
extern s32 D_80101D58; /* write-only: set to -1 here and in ContinueTask, never read */
extern volatile u32 gPadInputPressed[];
extern s32 D_80097144; /* write-only: cleared when a credit starts a game, never read */
extern s32 gContinuing;
extern s32 D_8009577C; /* -1 at game-state init and here; DemoRaceStartTask starts DemoExitTask when >= 0; no other writer */
extern s32 gGameMode;
extern u32 gFrameFunc, gFrameFuncDefault;
extern s32 D_800CF620; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern s32 gLinkHeaderFlags;
extern RaceLinkPacket *gLinkPackets;
extern s32 gLinkSlot;
extern u32 gRaceTimeLeft, gRandIndex;
extern s32 ArcadeValueGet(s32);
extern s32 CreditsSpend(void);
extern void ArcadeStubCount(s32);
extern void ArcadeStubSet(s32, s32);
extern void ClockStop(void);
extern void TaskKillClass(s32, s32);
extern void GfxFullScreenQuad(void);
extern void TaskCreate(void (*)(void), s32);
extern void GameModeStartTask(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Credit start watcher: refresh the credit values (gCreditsAvail,
   gCreditsNeeded = coin setting 8, gCoinsNeeded) and the prompt flag; when
   either pad presses bit 2 and CreditsSpend agrees, kill the demo race tasks
   (game mode 1) or the front-end tasks, switch gGameMode to 2, write this
   slot's link packet and start GameModeStartTask, ending this task;
   otherwise just clear the bits. */
void CreditsStartWatchTask(void)
{
    s32 flag;
    s32 available;
    s32 needed;

    available = gCredits + gExtraCredits;
    needed = gCoinSettings[8];
    gCreditsAvail = available;
    gCreditsPromptSuffix = gTextCreditsToStart;
    gCreditsNeeded = needed;
    gCoinsNeeded = (needed - available) * gCoinSettings[5] - gCoins;
    flag = 0;
    if (gFreePlay == 0) {
        flag = ArcadeValueGet(26) != 0;
    }
    gPromptMsgEnabled = flag;
    D_80101D58 = -1;
    if ((gPadInputPressed[0] & 4) || (gPadInputPressed[1] & 4)) {
        if (CreditsSpend()) {
            ArcadeStubCount(118);
            ArcadeStubSet(241, 1);
            ArcadeStubSet(174, 1);
            D_80097144 = 0;
            gContinuing = 0;
            D_8009577C = -1;
            if (gGameMode == 1) {
                ClockStop();
                TaskKillClass(2048, 2048);
                TaskKillClass(2560, 2560);
                gFrameFunc = gFrameFuncDefault;
            } else {
                TaskKillClass(0xC000, 0xC000);
            }
            gPadInputPressed[0] &= ~4;
            D_800CF620 = 0;
            gLinkHeaderFlags = 0;
            gGameMode = 2;
            gPadInputPressed[1] &= ~4;
            gLinkPackets[gLinkSlot].header = 0;
            gLinkPackets[gLinkSlot].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
            GfxFullScreenQuad();
            TaskCreate(GameModeStartTask, 0xC000);
            TaskSetNext(gCurrentTask[1], -1);
            return;
        }
        gPadInputPressed[0] &= ~4;
        gPadInputPressed[1] &= ~4;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
