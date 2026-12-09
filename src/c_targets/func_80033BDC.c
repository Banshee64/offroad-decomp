/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 unk0;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 *gCoinSettings;
extern s32 gCredits, gExtraCredits, gCoins;
extern s32 gCreditsAvail, gCreditsNeeded, gCoinsNeeded;
extern char *gCreditsPromptSuffix;
extern char gTextCreditsToStart[];
extern s32 gFreePlay;
extern s32 gPromptMsgEnabled;
extern s32 D_80101D58;
extern volatile u32 gPadInputPressed[];
extern s32 D_80097144, gContinuing, D_8009577C;
extern s32 gGameMode;
extern u32 gFrameFunc, gFrameFuncDefault;
extern s32 D_800CF620, gLinkHeaderFlags;
extern Entry8008277C *gLinkPackets;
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

/* Race-state task: refresh the lap/time values (gCreditsAvail, gCreditsNeeded,
   gCoinsNeeded) and flags, and when either gPadInputPressed word has bit 2 set,
   ask CreditsSpend whether to finish: if so, stop sounds, reset state,
   switch gGameMode to 2, record the result and start GameModeStartTask,
   ending this task; otherwise just clear the bits. */
void CreditsStartWatchTask(void)
{
    s32 flag;
    s32 a;
    s32 b;

    a = gCredits + gExtraCredits;
    b = gCoinSettings[8];
    gCreditsAvail = a;
    gCreditsPromptSuffix = gTextCreditsToStart;
    gCreditsNeeded = b;
    gCoinsNeeded = (b - a) * gCoinSettings[5] - gCoins;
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
            gLinkPackets[gLinkSlot].unk0 = 0;
            gLinkPackets[gLinkSlot].unk4 = (gRaceTimeLeft << 16) | gRandIndex;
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
