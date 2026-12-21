/* Credits, continue, race start/timer/finish tasks, announcer and countdown
 * (0x80033348-0x80037EA0).
 * The rest of the object 0x80030E50-0x80037EA0; see race_setup.c. */
/* module: 0x80033348 0x80037EA0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087900 */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_object.h"
#include "offroad_draw.h"
#include "offroad_sound.h"
#include "offroad_dma_matching.h"
#include "offroad_names.h"
#include "offroad_camera.h"
#include "offroad_os.h"
#include "offroad_racer.h"

/* The tasks started by RacerFinish (countdown, record blink, banner) take a start
 * count in their first word; one view for the three (no shared type). */
typedef struct {
    GAME_TASK_HEAD
    /* 0x14 */ s32 count;
} FinishCountTask;

extern s32 gFreePlay;
extern s32 gCoins;
extern u32 gCreditsTextFlags;
extern char gTextInsert[], gTextCoins[];
extern float gTextScale; /* text scale */
extern void TextSetFont(s32);
extern s32 gPlayerCash[];
extern s16 gContinuePlayer;
extern void ContinueStep(void);
extern s32 gCoinsNeeded;
extern char gTextPressA[], gTextContinueInsertCoins[], gTextInsertCoin[], gTextToContinue[], gTextPressBToExit[];
extern s32 gContinueBonus;
extern s32 gRaceTimeExpired;
extern s32 gContinuing;
extern void TextDrawBonus(s32, s32, s32);
extern void CreditsAuxDrawStub(void);
extern s32 CreditsSpend(void);
extern s32 gPromptMsgEnabled;
extern s32 gCreditStartUnused; /* write-only: cleared when a credit starts a game, never read */
extern s32 gDemoExitRequest; /* -1 at game-state init and here; DemoRaceStartTask starts DemoExitTask when >= 0; no other writer */
extern s32 gModeChangeCode; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern RaceLinkPacket *gLinkPackets;
extern s32 gLinkSlot;
extern u32 gRandIndex;
extern void ClockStop(void);
extern void GameModeStartTask(void);
extern void CreditsPromptShow(void);
extern s32 gPromptMsgTimer;
extern char gTextPressStart[];
extern char gTextInsertCoins[];
extern void HudDrawMessageLines(void);
extern void CreditsPromptHide(void);
extern char gTextBuf[];
extern u8 *gPromptMsgRecord;
extern void PlayerSlotCycleStep(void);
extern s32 gLinkPlayerCount;
extern s32 gBitCount2[];
extern void HudFreeRaceStep(void);
extern u8 gTextFreeRace[];
extern u8 gTextForFirstPlace[];
extern s32 gNewRecordRank;
extern u8 gTextNewTrackRecord[];
extern u8 gTextNewHotDriver[];
extern u8 gTextFreeRaceBang[];
extern u8 gTextJoin[];
extern u8 gTextNow[];
extern u8 gTextWaySuffix[];
extern s32 gSkyChoice;
extern float gTrackDifficulty[];
extern float gDifficulty;
extern s32 gLocalRaceStarted, gRaceEndReady, gRaceTimeUp, gTimeUpAll;
extern s32 gTimeUpLocal;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern SheetDesc gFxSheetDesc, gObjSheetDesc;
extern u8 gFxPaletteTable[], gObjCommonPaletteTable[];
extern s32 gObjSheetImageBases[];
extern s32 gTrackSlot1Words[];
extern s32 gIdleRpmWobbleIndex;
extern s32 gObjDrawExtraPart, gFreeRaceWon;
extern s32 gPlayerFinished, gFinishedBeforePlayer;
extern RaceTime gWinnerTime;
extern RaceTaskList gTrackRawTaskLists[], gTrackTaskLists[];
extern void LinkStubModeBegin(void), RaceResetState(void), RaceStartStub(void);
extern void RaceChooseAiTrucks(void);
extern void SkyLoad(s32);
extern void HudRaceInit(void);
extern void TrackLoad(s32), GfxPlaceListBuffers(s32);
extern void RaceRewardsReset(void), TrackObjectsInit(void), RacerInitAll(void);
extern void RacerInitRaceControls(void), RacerUpdateWheels(void), CameraStartRace(void);
extern void RacerPlaceOnGrid(s32 *);
extern void SurfaceSoundStart(void);
extern void LinkStubModeReady(void);
extern void RaceTimerTask(void), RaceIntroTask(void), ParticleUpdateTask(void);
extern void PickupWaitTask(void), AnnouncerTask(void), AnimTask(void);
extern void TrackStreamTask(void), MarkerUpdateTask(void), RacerPhysicsTask(void);
extern void RaceInputTask(void), RacerControlTask(void);
extern void RaceTimerStep(void);
extern void RaceFinishTask(void);
extern s32 gQualifyMode;
extern s32 gQualifyStage;
extern s32 gPrizeLastPlace[];
extern s32 gPlacePrizes[];
extern s32 gSpeedInMph;
extern float FloatRecipSafe(float);
extern void RaceResultsStep(void);
extern float gFinishDifficultyStep[];
extern u8 gTextYouPlaced[];
extern u8 gTextTimeExpired[];
extern u8 gTextYouRanked[];
extern u8 gTextOverallRank[];
extern volatile s32 gSoundStopPending;
extern s32 gAttractTrack;
extern s32 gCatchUpDisabled; /* only cleared (GameStateInit) and tested == 0 here and in AiUpdateCatchUp */
extern void RaceLeaveTask(void);
extern s32 gNumHumanRacers;
extern s32 gRaceEndedByTimeout;
extern s32 gFinishCountdown;
extern void AnnouncerPickLine(void);
extern s32 gAnnouncerAltLines[];
extern s32 gPlaceSounds[];
extern float RandAbsA(void);
extern void AnnouncerStartLine(void);
extern void ClockClear(void);
extern void HudFreeRaceTask(void);
extern void CountdownShow1(void);
extern void CountdownShow2(void);
extern void CountdownShowGo(void);
extern void RaceJudgeLaunchStep(void);
extern void RacerStartNitro(Racer *);
extern void ClockStartCountdown(void);
extern void RaceReleaseGridStep(void);
extern void RacerPhysicsPreRace(Racer *);
extern void RacerPhysicsDrive(Racer *);
extern void HudNewRecordStep(void);
extern void HudFreeRaceBanner(void);
extern void RaceFinishCountdownTask(void);
extern void FinishLoopSoundTask(void);
extern s32 gRecordTrack;
extern RaceTime gLastFinishTime;
extern int abs(int);
extern void RacerCheckOvertake(Racer *);
extern void ClockStopCountdown(void);
extern s32 ScoreBestTimeRank(void);
extern void FinishLoopSoundStep(void);
extern RaceRecordTime gBestTimeTables[][10];
extern RaceTruckChance gAiTruckChances[][4][3];
extern float RandAbs(void);

/* Finish the race when the alternate mode (gFreePlay) is set or the total
   gCreditsAvail has reached gCreditsNeeded: run the alternate step, or deduct the
   limit from the counter (moving a deficit to gExtraCredits) and refresh the
   total, then display the three counters. Returns 1 when finished. The
   inner re-test of gFreePlay is retail's: jump threading only shortens the
   taken || branch. */
s32 CreditsSpend(void)
{
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        if (gFreePlay != 0) {
            ArcadeStubCount(AUDIT_FREE_PLAY_CREDITS);
        } else {
            gCredits -= gCreditsNeeded;
            if (gCredits < 0) {
                gExtraCredits += gCredits;
                gCredits = 0;
            }
            ArcadeStubCount(AUDIT_PAID_CREDITS);
            gCreditsAvail = gCredits + gExtraCredits;
        }
        ArcadeStubSet(AUDIT_CREDITS, gCredits);
        ArcadeStubSet(AUDIT_PARTIAL_CREDITS, gCoins);
        ArcadeStubSet(AUDIT_BONUS_CREDITS, gExtraCredits);
        return 1;
    }
    return 0;
}

/* While the context timer (word 5) runs, draw the countdown panel and its two
   captions, then count the timer down by the frame delta; always reschedule
   the context callback. */
void CreditsInsertCoinsStep(void)
{
    if ((s32)TASK_CTX(u32)[5] > 0) {
        TextSetFont(1);
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, TASK_CTX(u32)[6], gCreditsPromptSuffix);
        TextSetFont(0);
        gTextFlags |= 4;
        gTextScale = 1.5f;
        TextDraw(366, 114, gTextInsert);
        TextDraw(366, 166, gTextCoins);
        gTextFlags &= ~4;
        gTextScale = 1.0f;
        TASK_CTX(u32)[5] -= gFrameTicks;
        if ((s32)TASK_CTX(u32)[5] < 0)
            TASK_CTX(u32)[5] = 0;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Spend the current cost from the player's funds (whole units in gCredits
   and gExtraCredits, change in gCoins); returns 0 when they can't afford it. */
s32 CreditsSpendCoins(void)
{
    u32 *child;
    s32 whole;

    if (gCreditsAvail >= gCreditsNeeded) {
        gCoins -= gCreditsNeeded;
        if (gCoins < 0) {
            gCredits--;
            if (gCredits < 0) {
                gExtraCredits += gCredits;
                gCredits = 0;
            }
            gCoins += gCoinSettings[5];
    }
    ArcadeStubCount(AUDIT_PAID_CREDITS);
    whole = gCredits;
    gCreditsAvail = (whole + gExtraCredits) * gCoinSettings[5] + gCoins;
    ArcadeStubSet(AUDIT_CREDITS, whole);
    ArcadeStubSet(AUDIT_PARTIAL_CREDITS, gCoins);
    ArcadeStubSet(AUDIT_BONUS_CREDITS, gExtraCredits);
    ArcadeStubCount(AUDIT_SPEED_SHOP_CREDITS);
    gPlayerCash[gContinuePlayer] += 20;
    SoundPlay(0x43B);
    child = (u32 *)TASK_CTX(u32)[6];
    if (child) child[5] = 0;
    return 1;
    }
    return 0;
}

/* Task step that ends the current task. */
void TaskEndStep(void)
{
    TaskSetNext(TASK_CTX(u32)[1],-1);
}

/* Empty stub. */
void RaceFlowUnused1(void)
{
}

/* Continue screen task: store the available credits (gCredits +
 * gExtraCredits) in creditsAtStart and gCreditsAvail, 20 in blinkTimer, the
 * continue cost (coin setting 9) in gCreditsNeeded, then run ContinueStep. */
void ContinueTask(void)
{
    u32 cost, total;
    ContinueCtx *context;
    total = gCredits + gExtraCredits;
    cost = gCoinSettings[9];
    context = TASK_CTX(ContinueCtx);
    gContinueUnused = -1;
    context->creditsAtStart = total;
    context->blinkTimer = 20;
    gCreditsAvail = total;
    gCreditsNeeded = cost;
    TaskSetNext((u32)ContinueStep, 1);
}

/* Continue screen step: refresh the credit and coin counts, blink the
   prompt (blinkTimer counts down by gFrameTicks and wraps from -20 to 20;
   shown while >= 0), draw the continue texts and bonus, and call the empty
   stub CreditsAuxDrawStub. Continue (arcade counters, add gContinueBonus to the
   player's cash, set gContinuing, end the task) when a credit arrived since
   the task started and CreditsSpend agrees, or when the continuing player
   presses button 0x20 and CreditsSpend agrees. */
void ContinueStep(void)
{
    gCreditsAvail = gCredits + gExtraCredits;
    gCoinsNeeded = (gCreditsNeeded - gCreditsAvail) * gCoinSettings[5] - gCoins;
    TextSetFont(0);
    gTextFlags |= 4;
    TASK_CTX(ContinueCtx)->blinkTimer -= gFrameTicks;
    if (TASK_CTX(ContinueCtx)->blinkTimer < -20) {
        TASK_CTX(ContinueCtx)->blinkTimer = 20;
    }
    gCabinetLamps &= ~1;
    if (TASK_CTX(ContinueCtx)->blinkTimer >= 0) {
        if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextPressA);
            gCabinetLamps |= 1;
        } else if (gCoinsNeeded >= 2) {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextContinueInsertCoins);
        } else {
            TextDraw(gCreditsTextX, gCreditsTextY, gTextInsertCoin);
        }
    }
    TextDraw(gCreditsTextX, gCreditsTextY + 35, gTextToContinue);
    if (gContinueBonus > 0) {
        gTextPalette = 64;
        TextDrawBonus(gCreditsTextX, gTextY + gTextLineHeight + 8, gContinueBonus * 10000);
    }
    gTextPalette = 32;
    gCreditsAuxX = gCreditsTextX;
    gCreditsAuxY = gTextY + gTextLineHeight + 8;
    CreditsAuxDrawStub();
    TextSetFont(1);
    gTextPalette = 96;
    gTextFlags |= 4;
    TextDraw(gCreditsTextX, gCreditsTextY + 75, gTextPressBToExit);
    TextSetFont(0);
    if (gFreePlay == 0 && TASK_CTX(ContinueCtx)->creditsAtStart < gCreditsAvail && CreditsSpend()) {
        goto finish; /* shared tail: retail has one copy of the continue block */
    }
    if ((gNumPlayers == 2
         && ((gContinuePlayer == 0 && (gPadInputPressed[0] & 0x20)) || (gContinuePlayer == 1 && (gPadInputPressed[1] & 0x20))))
        || (gNumPlayers == 1 && (gPadInputPressed[0] & 0x20))) {
        gPadInputPressed[0] &= ~0x20;
        gPadInputPressed[1] &= ~0x20;
        if (CreditsSpend()) {
        finish:
            ArcadeStubCount(AUDIT_TOTAL_CONTINUES);
            if (gRaceTimeExpired != 0) {
                ArcadeStubCount(AUDIT_CONTINUES_ON_EXPIRED_RACES);
            }
            ArcadeStubSet(AUDIT_GAME_IN_PROGRESS, 1);
            ArcadeStubSet(174, 1);
            gPlayerCash[gContinuePlayer] += gContinueBonus;
            gContinuing = 1;
            TaskSetNext(TASK_CTX(ContinueCtx)->callback, -1);
            return;
        }
    }
    TaskSetNext(TASK_CTX(ContinueCtx)->callback, 1);
}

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
    gContinueUnused = -1;
    if ((gPadInputPressed[0] & 4) || (gPadInputPressed[1] & 4)) {
        if (CreditsSpend()) {
            ArcadeStubCount(AUDIT_TOTAL_STARTS);
            ArcadeStubSet(AUDIT_GAME_IN_PROGRESS, 1);
            ArcadeStubSet(174, 1);
            gCreditStartUnused = 0;
            gContinuing = 0;
            gDemoExitRequest = -1;
            if (gGameMode == 1) {
                ClockStop();
                TaskKillClass(2048, 2048);
                TaskKillClass(2560, 2560);
                gFrameFunc = gFrameFuncDefault;
            } else {
                TaskKillClass(0xC000, 0xC000);
            }
            gPadInputPressed[0] &= ~4;
            gModeChangeCode = 0;
            gLinkHeaderFlags = 0;
            gGameMode = 2;
            gPadInputPressed[1] &= ~4;
            gLinkPackets[gLinkSlot].header = 0;
            gLinkPackets[gLinkSlot].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
            GfxFullScreenQuad();
            TaskCreate(GameModeStartTask, 0xC000);
            TaskSetNext(TASK_CTX(s32)[1], -1);
            return;
        }
        gPadInputPressed[0] &= ~4;
        gPadInputPressed[1] &= ~4;
    }
    TaskSetNext(TASK_CTX(s32)[1], 1);
}

/* Credits prompt task: word 5 = 1 and a 30-tick show time when a game can
 * start (free play or enough credits), else 0 and 60 ticks; word 7 = 0; then
 * CreditsPromptShow. */
void CreditsPromptTask(void)
{
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        TASK_CTX(u32)[5] = 1;
        TASK_CTX(u32)[6] = 30;
    } else {
        TASK_CTX(u32)[5] = 0;
        TASK_CTX(u32)[6] = 60;
    }
    TASK_CTX(u32)[7] = 0;
    TaskSetNext((u32)CreditsPromptShow, 0);
}

/* Credits prompt, shown phase: counts down task word 6 and then hands over to
   CreditsPromptHide (re-arming the count at 30 and clearing bit 0 of
   gCabinetLamps). While running, either shows the gTextPressStart message (sound
   1209 once, sets bit 0 of gCabinetLamps) when gFreePlay is set or
   gCreditsAvail has reached gCreditsNeeded, or draws the counter at 13/16 scale
   followed by the gTextInsertCoins message. Then runs down the gPromptMsgTimer
   timer. */
void CreditsPromptShow(void)
{
    TextSetFont(1);
    gTextScale = 1.0f;
    if (TASK_CTX(s32)[6] <= 0) {
        TASK_CTX(s32)[6] = 30;
        gCabinetLamps &= ~1;
        TaskSetNext((u32)CreditsPromptHide, 0);
        return;
    }
    TASK_CTX(s32)[6] -= gFrameTicks;
    if (gFreePlay != 0 || gCreditsAvail >= gCreditsNeeded) {
        if (TASK_CTX(s32)[5] == 0) {
            TASK_CTX(s32)[5] = 1;
            SoundPlayInOwnSlot(1209);
        }
        TextDrawTruncated(gTextPressStart, 0, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        gCabinetLamps |= 1;
    } else {
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, gCreditsNeeded, gCreditsPromptSuffix);
        gTextScale = 1.0f;
        gTextFlags &= ~gCreditsTextFlags;
        if (gCoinsNeeded >= 2) {
            TextDrawTruncated(gTextInsertCoins, 0, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        } else {
            TextDrawTruncated(gTextInsertCoins, 1, gCreditsTextX, gCreditsTextY, gCreditsTextFlags);
        }
    }
    CreditsAuxDrawStub();
    if (gPromptMsgEnabled == 0) {
        gPromptMsgTimer = 0;
    }
    if (gPromptMsgTimer != 0) {
        gPromptMsgTimer -= gFrameTicks;
        if (gPromptMsgTimer < 0) {
            gPromptMsgTimer = 0;
        }
        HudDrawMessageLines();
    }
    TextSetFont(0);
    TaskSetNext(TASK_CTX(s32)[1], 1);
}

/* Credits prompt, hidden phase: count task word 6 down by gFrameTicks, still
 * drawing the credit count when a game cannot start, and run down
 * gPromptMsgTimer; when it expires, toggle word 7, re-arm word 6 (30 or 60
 * by word 5) and go back to CreditsPromptShow. */
void CreditsPromptHide(void)
{
    s32 timeLeft;

    TextSetFont(1);
    gTextScale = 1.0f;
    timeLeft = TASK_CTX(u32)[6];
    if (timeLeft <= 0) {
        TASK_CTX(u32)[7] ^= 1;
        if (TASK_CTX(u32)[5] != 0) {
            TASK_CTX(u32)[6] = 30;
        } else {
            TASK_CTX(u32)[6] = 60;
        }
        TaskSetNext((u32)CreditsPromptShow, 0);
        return;
    }
    TASK_CTX(u32)[6] = timeLeft - gFrameTicks;
    if (gFreePlay == 0 && gCreditsAvail < gCreditsNeeded) {
        gTextScale = 0.8125f;
        gTextFlags |= gCreditsTextFlags;
        TextDrawIntSuffix(gCreditsCountX, gCreditsCountY, gCreditsNeeded, gCreditsPromptSuffix);
        gTextScale = 1.0f;
        gTextFlags &= ~gCreditsTextFlags;
    }
    CreditsAuxDrawStub();
    if (gPromptMsgEnabled == 0) {
        gPromptMsgTimer = 0;
    }
    if (gPromptMsgTimer != 0) {
        gPromptMsgTimer -= gFrameTicks;
        if (gPromptMsgTimer < 0) {
            gPromptMsgTimer = 0;
        }
        HudDrawMessageLines();
    }
    TextSetFont(0);
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Draw text at (x, y) with extra flags set; when cut is non-zero, draw a copy
   with the last `cut` characters removed. */
void TextDrawTruncated(char *text, s32 cut, s32 x, s32 y, u32 flags)
{
    char *shown;

    if (cut != 0) {
        shown = gTextBuf;
        do {
            *shown = *text;
            shown++;
        } while (*text++ != 0);
        shown -= cut + 1;
        *shown = 0;
        shown = gTextBuf;
    } else {
        shown = text;
    }
    gTextFlags |= flags;
    TextDraw(x, y, shown);
    gTextFlags &= ~flags;
}

/* Draw up to three lines (string pointers at +0x3C, +0x38, +0x34 of the
   record in gPromptMsgRecord) at 0.8125 scale, one line height apart. */
void HudDrawMessageLines(void)
{
    char *text;

    gTextScale = 0.8125f;
    gTextFlags |= 4;
    gTextX = gCreditsTextX;
    gTextY = gCreditsCountY;
    if (gCreditsAvail < gCreditsNeeded) {
        gTextY = gCreditsCountY - gTextLineHeight;
    }
    text = *(char **)(gPromptMsgRecord + 0x3C);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = gCreditsTextX;
    }
    text = *(char **)(gPromptMsgRecord + 0x38);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
        gTextY -= gTextLineHeight;
        gTextX = gCreditsTextX;
    }
    text = *(char **)(gPromptMsgRecord + 0x34);
    if (*text != 0) {
        TextDraw(gTextX, gTextY, text);
    }
    gTextFlags &= ~4;
    gTextScale = 1.0f;
}

/* Empty stub. */
void CreditsAuxDrawStub(void)
{
}

/* Scheduler step: set context words 5/6, then continue at PlayerSlotCycleStep. */
void PlayerSlotCycleTask(void)
{
    TASK_CTX(u32)[5] = 8;
    TASK_CTX(u32)[6] = 0;
    TaskSetNext((u32)PlayerSlotCycleStep, 0);
}

/* Every 20 ticks rotate the one-hot selection in context word 5 (bits 8..1)
   to the next bit allowed by gLinkSlotMask; set gCabinetLamps bits 0xC0 when the
   selection equals 1 << gLinkSlot. */
void PlayerSlotCycleStep(void)
{
    s32 remaining;
    u32 start;

    if (gLinkDisabled != 0 || (gLinkPlayerCount < 3 && gBitCount2[gLinkPresentMask] >= 3)) {
        gCabinetLamps &= 0x3F;
        TaskSetNext(TASK_CTX(u32)[1], -1);
        return;
    }
    remaining = TASK_CTX(u32)[6] - gFrameTicks;
    TASK_CTX(u32)[6] = remaining;
    if (remaining <= 0) {
        TASK_CTX(u32)[6] = 20;
        if (TASK_CTX(u32)[5] == 1 << gLinkSlot) {
            gCabinetLamps &= 0x3F;
        }
        start = TASK_CTX(u32)[5];
        do {
            TASK_CTX(u32)[5] = ((s32)TASK_CTX(u32)[5] >> 1) & 0xF;
            if (TASK_CTX(u32)[5] == 0) {
                TASK_CTX(u32)[5] = 8;
            }
            if (TASK_CTX(u32)[5] == start) {
                gCabinetLamps &= 0x3F;
                TaskSetNext(TASK_CTX(u32)[1], -1);
                return;
            }
        } while (!(TASK_CTX(u32)[5] & gLinkSlotMask));
        if (TASK_CTX(u32)[5] == 1 << gLinkSlot) {
            gCabinetLamps |= 0xC0;
        }
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Scheduler step: set context word 5 to 200, then continue at HudFreeRaceStep. */
void HudFreeRaceTask(void)
{
    TASK_CTX(u32)[5] = 200;
    TaskSetNext((u32)HudFreeRaceStep, 0);
}

/* Draw the centred "free race" / "for first place" lines while task word 5
 * (counted down by gFrameTicks) is non-negative, then end the task. */
void HudFreeRaceStep(void)
{
    s32 remaining = TASK_CTX(u32)[5];

    if (remaining >= 0) {
        TASK_CTX(u32)[5] = remaining - gFrameTicks;
        TextSetFont(1);
        gTextPalette = 0x60;
        gTextFlags |= 4;
        TextDraw(0x100, 336, gTextFreeRace);
        TextDraw(0x100, gTextLineHeight + 336, gTextForFirstPlace);
        TextSetFont(0);
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], -1);
}

/* Blink "new track record" (record rank 0) or "new hot driver" at the top of
 * the screen: shown while task word 5 >= 0, re-armed to 20 below -10. */
void HudNewRecordStep(void)
{
    s32 remaining = TASK_CTX(u32)[5] - gFrameTicks;

    TASK_CTX(u32)[5] = remaining;
    if (remaining >= 0) {
        TextSetFont(1);
        gTextPalette = 0x20;
        gTextFlags |= 4;
        if (gNewRecordRank == 0) {
            TextDraw(0x100, 82, gTextNewTrackRecord);
        } else {
            TextDraw(0x100, 82, gTextNewHotDriver);
        }
        TextSetFont(0);
    } else if (remaining < -10) {
        TASK_CTX(u32)[5] = 20;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Draw the centred "free race!" banner every frame. */
void HudFreeRaceBanner(void)
{
    TextSetFont(0);
    gTextPalette = 0x20;
    gTextFlags |= 4;
    TextDraw(0x100, 0x34, gTextFreeRaceBang);
    TextSetFont(0);
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Join-in prompt: blink "join" / "now" (blink counts down, re-armed to
 * 20 below -20) around the player count with the way suffix. */
void HudJoinNowStep(void)
{
    s32 remaining;

    TextSetFont(0);
    gTextFlags |= 4;
    remaining = TASK_CTX(RaceJoinTask)->blink - gFrameTicks;
    TASK_CTX(RaceJoinTask)->blink = remaining;
    if (remaining >= 0) {
        gTextPalette = 0x20;
        TextDraw(0x100, 0x9D, gTextJoin);
        TextDraw(0x100, 0xD9, gTextNow);
    } else if (remaining < -20) {
        TASK_CTX(RaceJoinTask)->blink = 20;
    }
    gTextPalette = 0x40;
    TextDrawIntSuffix(0x100, 0xBB, TASK_CTX(RaceJoinTask)->players, gTextWaySuffix);
    TextSetFont(0);
    TaskSetNext(TASK_CTX(RaceJoinTask)->callback, 1);
}

/* Race setup task: sets the difficulty (carried over unless link play),
   counts the race in the arcade counters, resets race flags, starts music
   15, picks the AI trucks, loads the sky (SkyLoad, chosen by gSkyChoice and
   the track gTrack), the HUD and the track resources, seeds each player
   camera's eye x/z from gTrackStartCamPos (turning its yaw half a circle
   when gPathDirection is not 1), places the racers, and spawns the track's
   object tasks (gTrackRawTaskLists/gTrackTaskLists) plus the race-loop
   tasks. Ends itself. */
void RaceStartTask(void)
{
    float difficulty;
    s32 counterId;
    s32 i;

    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    RaceResetState();
    difficulty = gTrackDifficulty[gTrack];
    gMinRetraces = 2;
    gDifficulty = difficulty;
    if (gLinkSession == 0 && difficulty < gCarriedDifficulty) {
        gDifficulty = gCarriedDifficulty;
    }
    ArcadeStubCount(AUDIT_TOTAL_PLAYS);
    if (gLinkSession != 0) {
        gTrackTimeLimit -= 5;
        ArcadeStubCount(AUDIT_LINKED_PLAYS);
        ArcadeStubCount(gLinkSession + AUDIT_LINKED_PLAYS);
    } else {
        ArcadeStubCount(AUDIT_UNLINKED_PLAYS);
    }
    if (gContinuing != 0) {
        if (gLinkSession != 0) {
            ArcadeStubCount(AUDIT_LINKED_RACE_CONTINUES);
            ArcadeStubCount(gLinkSession + AUDIT_LINKED_RACE_CONTINUES);
        } else {
            ArcadeStubCount(AUDIT_UNLINKED_RACE_CONTINUES);
        }

    } else {
        counterId = gLinkSession != 0 ? AUDIT_LINKED_RACE_STARTS : AUDIT_UNLINKED_RACE_STARTS;
        ArcadeStubCount(counterId);
    }
    gPathDirection = 1;
    gNumLaps = 1;
    gRaceStarted = 0;
    gLocalRaceStarted = 0;
    gRaceEndReady = 0;
    gRaceTimeUp = 0;
    gTimeUpAll = 0;
    gTimeUpLocal = 0;
    gAnnouncerEvents = 0;
    gLinkHeaderFlags = 0;
    RaceStartStub();
    gRoadFeelLevel = 127;
    if (gNumPlayers == 1) {
        gMusicEnabled = gMusicOnDefault;
    } else {
        gMusicEnabled = 0;
    }
    gEffectsEnabled = gEffectsOnDefault;
    MusicPlay(15);
    AssetLoad(36, 0);
    RaceChooseAiTrucks();
    RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
    if (gTrack == 5) {
        switch (gSkyChoice) {
        case 0:
            SkyLoad(RandUpToA(2) + 9);
            break;
        case 1:
            SkyLoad(9);
            break;
        case 2:
            SkyLoad(10);
            break;
        case 3:
            SkyLoad(11);
            break;
        default:
            break;
        }
    } else {
        switch (gSkyChoice) {
        case 0:
            SkyLoad(RandUpToA(11));
            break;
        case 1:
            SkyLoad(RandUpToA(2));
            break;
        case 2:
            SkyLoad(RandUpToA(1) + 3);
            break;
        case 3:
            SkyLoad(RandUpToA(3) + 5);
            break;
        default:
            break;
        }
    }
    HudRaceInit();
    TrackLoad(gTrack);
    GfxPlaceListBuffers(gTrack);
    gFxPaletteBase = AssetDescUnpack(&gFxSheetDesc, &gFxImageBase);
    gFxSheetData = (s32)gFxPaletteTable;
    gObjSheetPaletteBases[0] = AssetDescUnpack(&gObjSheetDesc, gObjSheetImageBases);
    gObjSheetPaletteTables[0] = (s32)gObjCommonPaletteTable;
    gObjSheetPaletteBases[1] = AssetDescUnpack(gTrackSlot1Descs[gTrack], &gObjSheetImageBases[1]);
    gObjSheetPaletteTables[1] = gTrackSlot1Words[gTrack];
    RaceRewardsReset();
    gIdleRpmWobbleIndex = 0;
    for (i = 0; i < gNumPlayers; i++) {
        gCameras[i].eye.x = gTrackStartCamPos[0];
        gCameras[i].eye.z = gTrackStartCamPos[1];
        if (gPathDirection != 1) {
            gCameras[i].angle[1] -= 0x80000000;
        }
    }
    TrackObjectsInit();
    RacerInitAll();
    RacerInitRaceControls();
    RacerPlaceOnGrid(gTrackStartCamPos);
    RacerUpdateWheels();
    gObjDrawExtraPart = 1;
    gPadEnableMask = 832;
    gRaceTimeExpired = 0;
    gNewRecordRank = -1;
    gFreeRaceWon = 0;
    gRaceWinner = 0;
    gPlayerFinished = 0;
    gNumFinished = 0;
    gFinishedBeforePlayer = 0;
    gFinishTime.minutes = 0;
    gFinishTime.seconds = 0;
    gFinishTime.hundredths = 0;
    gWinnerTime.minutes = 0;
    gWinnerTime.seconds = 0;
    gWinnerTime.hundredths = 0;
    TaskCreate(RaceTimerTask, 0x801);
    for (i = 0; i < gTrackRawTaskLists[gTrack].count; i++) {
        TaskCreateRaw(gTrackRawTaskLists[gTrack].tasks[i], 0x800);
    }
    for (i = 0; i < gTrackTaskLists[gTrack].count; i++) {
        TaskCreate(gTrackTaskLists[gTrack].tasks[i], 0x800);
    }
    TaskCreate(RaceIntroTask, 0x1800);
    TaskCreate(ParticleUpdateTask, 0xC01);
    SurfaceSoundStart();
    TaskCreate(PickupWaitTask, 0x800);
    if (gNumPlayers == 1) {
        TaskCreate(AnnouncerTask, 0x801);
    }
    TaskCreateRaw(AnimTask, 0x801);
    TaskCreateRaw(TrackStreamTask, 0x800);
    CameraStartRace();
    if (gLinkSession != 0 || gNumPlayers == 2) {
        for (i = 0; i < gNumPlayers; i++) {
            ((PlayerTask *)TaskCreate(MarkerUpdateTask, 0xC01))->player = i;
        }
    }
    TaskCreate(RacerPhysicsTask, 0xC00);
    TaskCreate(RaceInputTask, 0xC01);
    TaskCreate(RacerControlTask, 0xC00);
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
    if (gLinkSession != 0) {
        LinkStubSetState(3);
    }
    gRaceInputActive |= 1;
    TaskSetNext(TASK_CTX(u32)[1], -1);
}

/* Scheduler step: copy gRaceTimeLeft into context word 5, continue at RaceTimerStep. */
void RaceTimerTask(void)
{
    TASK_CTX(u32)[5] = gRaceTimeLeft;
    TaskSetNext((u32)RaceTimerStep, 2);
}

/* Race clock step: below 11 seconds (no player hidden by flag 8) cue the
 * announcer at 10 and beep each second under 4, flag time up at 0 (single
 * player); task word 5 holds the last second seen. In game mode 4, flag race
 * time up and go to RaceFinishTask. */
void RaceTimerStep(void)
{
    u32 hidden;
    u32 count;

    gScreenBlanked = 0;
    if (gGameMode != 4) {
        hidden = gRacers[gPlayerRacers[0]].flags & 8;
        if (gNumPlayers == 2) {
            hidden |= gRacers[gPlayerRacers[1]].flags & 8;
        }
        count = gRaceTimeLeft;
        if (count < TASK_CTX(u32)[5] && ((count < 11) & (hidden == 0))) {
            if (count == 10) {
                gAnnouncerEvents |= 1;
            } else if (count < 4 && gNumPlayers == 1) {
                SoundPlayInOwnSlot(960);
            }
            if (gRaceTimeLeft == 0 && gNumPlayers == 1) {
                gTimeUpLocal = 1;
                if (gLinkSession == 0) {
                    gTimeUpAll = 1;
                }
            }
        }
        TASK_CTX(u32)[5] = gRaceTimeLeft;
        TaskSetNext(TASK_CTX(u32)[1], 1);
    } else {
        gRaceTimeUp = 1;
        if (gLinkSession == 0) {
            gRaceEndReady = 1;
        }
        TaskSetNext((u32)RaceFinishTask, 1);
    }
}

#define CTX TASK_CTX(s32)

/* Race-finish task: waits for gRaceEndReady (or goes back to RaceTimerStep
   when a link race resumes), then ranks the unfinished racers by place,
   awards each finished player's prize (context word 7, from gPlacePrizes by
   place, none past the qualifying limit), stores the average speed (word 6,
   progress / finish time in mph or km/h; retail reads gPlayerRacers[1]
   here), sets the results time (word 8: 300, +120) and hands over to
   RaceResultsStep. */
void RaceFinishTask(void)
{
    s32 i;
    s32 j;
    Racer *racer;
    float avgSpeed;

    if (gRaceEndReady == 0) {
        if (gLinkSession != 0 && gPlayerFinished == 0 && gRaceTimeLeft != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            gRaceTimeUp = 0;
            TaskSetNext((u32)RaceTimerStep, 0);
            return;
        }
        TaskSetNext(CTX[1], 1);
        return;
    }
    ArcadeStubSet(AUDIT_GAME_IN_PROGRESS, 0);
    ArcadeStubSet(174, 0);
    ClockStop();
    TaskKillClass(2048, 2049);
    gCountdownScale = 0.1f;
    for (i = gNumFinished; i < gNumRacers; i++) {
        if (gRacersByPlace[i]->flags & 4) {
            continue;
        }
        racer = gRacersByPlace[i];
        if (gNumFinished < racer->place) {
            for (j = racer->place - 1; j >= gNumFinished; j--) {
                gRacersByPlace[j]->place++;
                gRacersByPlace[j + 1] = gRacersByPlace[j];
            }
            gRacersByPlace[gNumFinished] = racer;
            racer->place = gNumFinished;
        }
        gNumFinished++;
    }
    CTX[7] = 0;
    for (j = 0; j < gNumPlayers; j++) {
        if ((gRacers[gPlayerRacers[j]].flags & 8) || (gLinkSession != 0 && gPlayerFinished != 0)) {
            gAnnouncerEvents |= 0x4000;
            if (gQualifyMode == 1 && gRacers[gPlayerRacers[j]].place > gPrizeLastPlace[gQualifyStage]) {
                CTX[7] = 0;
            } else {
                CTX[7] = gPlacePrizes[gRacers[gPlayerRacers[j]].place];
            }
            gPlayerCash[j] += CTX[7];
            CTX[7] *= 10000;
        } else {
            gAnnouncerEvents |= 0x200;
        }
    }
    CTX[8] = 300;
    gMasterVolumeTarget = gMasterVolume;
    if (gNumPlayers == 1) {
        avgSpeed = FloatRecipSafe(((float)(u32)gFinishTime.minutes * 60.0f + (float)(u32)gFinishTime.seconds + (float)(u32)gFinishTime.hundredths * 0.01f) * 60.0f);
        avgSpeed = avgSpeed * (float)gRacers[gPlayerRacers[1]].progress;
        if (gSpeedInMph != 0) {
            avgSpeed *= 0.584406853f;
        } else {
            avgSpeed *= 0.940310657f;
        }
        CTX[6] = avgSpeed;
        if (gRaceWinner != 0 && (gRaceWinner->flags & 1)) {
            CTX[8] += 120;
        }
    } else {
        CTX[8] += 120;
    }
    CTX[9] = 0;
    TaskSetNext((u32)RaceResultsStep, 1);
}

/* Results step: while task word 8 counts down, fade the master volume,
   play sound 0x456 once and draw the single player's place, prize and
   overall link rank; then stop the sounds, kill the race tasks, decay the
   players' tuning, carry the difficulty forward and go to RaceLeaveTask. */
void RaceResultsStep(void)
{
    s32 i;

    gRaceInputActive &= ~1;
    if (TASK_CTX(s32)[8] > 0) {
        if (TASK_CTX(s32)[8] < gMasterVolume) {
            MasterVolumeSet(TASK_CTX(s32)[8]);
        }
        TASK_CTX(s32)[8] -= gFrameTicks;
        if (TASK_CTX(s32)[8] < 0xB4 && TASK_CTX(s32)[9] == 0) {
            TASK_CTX(s32)[9] = SoundPlayInOwnSlot(0x456);
        }
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        if (gNumPlayers == 1) {
            if (gRacers[gPlayerRacers[0]].flags & 8) {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                if (gRacers[gPlayerRacers[0]].place >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, 0x131, gTextYouPlaced);
                gTextScale = 1.0f;
                gTextFlags &= ~4;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gRacers[gPlayerRacers[0]].place + 1);
                if (TASK_CTX(s32)[7] != 0) {
                    gTextScale = 0.75f;
                    gTextX = 0x100;
                    gTextFlags |= 4;
                    TextDrawBonus(0x100, 0x14F, TASK_CTX(s32)[7]);
                    gTextFlags &= ~4;
                }
            } else if (gLinkSession == 0 || gPlayerFinished == 0) {
                gTextX = 0x100;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                TextDraw(0x100, 0x131, gTextTimeExpired);
                gTextFlags &= ~4;
            } else {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                if (gRacers[gPlayerRacers[0]].place >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, 0x131, gTextYouRanked);
                gTextScale = 1.0f;
                gTextFlags &= ~4;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gRacers[gPlayerRacers[0]].place + 1);
                if (TASK_CTX(s32)[7] != 0) {
                    gTextScale = 0.75f;
                    gTextX = 0x100;
                    gTextFlags |= 4;
                    TextDrawBonus(0x100, 0x14F, TASK_CTX(s32)[7]);
                    gTextFlags &= ~4;
                }
            }
            if (gLinkSession != 0 && gCatchUpDisabled == 0) {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                gTextY += 0x1A;
                if (gFinishedBeforePlayer >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, gTextY, gTextOverallRank);
                gTextFlags &= ~4;
                gTextScale = 1.0f;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gFinishedBeforePlayer + 1);
                gTextY = (float)gTextY + 3.25f;
            }
        }
        TaskSetNext(TASK_CTX(s32)[1], 1);
    } else {
        for (i = 0; i < gNumPlayers; i++) {
            SoundUpdateEngine(0, 0, 0, i);
        }
        SoundStopPlayer(2);
        do {
        } while (gSoundStopPending != 0);
        MasterVolumeSet(gMasterVolumeTarget);
        gCountdownScale = 0.0f;
        gCountdownSprite = 0;
        GfxFullScreenQuad();
        TaskKillClass(0x800, 0x800);
        TaskKillClass(0xA00, 0xA00);
        gDemoRacer = 0;
        gLinkSession = 0;
        gDemoSegment = 0;
        gAttractTrack = 8;
        for (i = 0; i < gNumPlayers; i++) {
            RacerDecayTuning(i);
        }
        if (gNumPlayers == 1 && (gRacers[gPlayerRacers[0]].flags & 8) && gCatchUpDisabled == 0) {
            if (gCarriedDifficulty < gDifficulty && gFinishedBeforePlayer < 4) {
                gCarriedDifficulty = gDifficulty;
            }
            if (gQualifyMode != 1) {
                gCarriedDifficulty += gFinishDifficultyStep[gFinishedBeforePlayer];
            }
            if (gCarriedDifficulty > 1.0f) {
                gCarriedDifficulty = 1.0f;
            } else if (gCarriedDifficulty < 0.0f) {
                gCarriedDifficulty = 0.0f;
            }
        }
        TaskSetNext((u32)RaceLeaveTask, 2);
    }
}

/* Leave the race: restore the default frame function, start
 * GameModeStartTask and end this task. */
void RaceLeaveTask(void)
{
    gModeChangeCode = 4;
    gLinkHeaderFlags = 0;
    gFrameFunc = gFrameFuncDefault;
    TaskCreate(GameModeStartTask, 0xC000);
    TaskSetNext(TASK_CTX(u32)[1], -1);
}

/* Race-end countdown task (timer in the task). While counting: aborts
   (clearing flag 0x200 on every record) if gRaceTimeLeft or gPlayerFinished is
   set, sets flag 0x200 on all records at 180, and ends early once all
   gNumHumanRacers finishers have float 0xF0 below 1. When it runs out: silences
   the engines, records the final time, copies gCameraModeChoice to gSavedCameraModes,
   plays the result jingles and switches gGameMode to state 4. */
void RaceEndCountdownTask(void)
{
    s32 i;
    s32 n;

    if (TASK_CTX(RaceCountdownTask)->timer > 0) {
        if (gRaceTimeLeft != 0 || gPlayerFinished != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, -1);
            return;
        }
        if (TASK_CTX(RaceCountdownTask)->timer == 180) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags |= 0x200;
            }
        }
        n = 0;
        for (i = 0; i < gNumRacers; i++) {
            if ((gRacers[i].flags & 1) && gRacers[i].speed < 1.0f) {
                n++;
            }
        }
        if (n == gNumHumanRacers) {
            TASK_CTX(RaceCountdownTask)->timer = 0;
        }
        TASK_CTX(RaceCountdownTask)->timer -= gFrameTicks;
        TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, 1);
        return;
    }
    for (i = 0; i < gNumPlayers; i++) {
        SoundUpdateEngine(0, 0, 0, i);
    }
    SoundStopPlayer(2);
    gFinishTime.minutes = gRaceTime.minutes;
    gFinishTime.seconds = gRaceTime.seconds;
    gFinishTime.hundredths = gRaceTime.hundredths;
    for (i = 0; i < gNumPlayers; i++) {
        gSavedCameraModes[i] = gCameraModeChoice[i];
    }
    gRaceTimeExpired = 1;
    ArcadeStubCount(AUDIT_EXPIRED_RACES);
    ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_EXPIRED_RACES);
    if (gLinkSession != 0) {
        ArcadeStubCount(AUDIT_LINKED_EXPIRED_RACES);
    } else {
        ArcadeStubCount(AUDIT_UNLINKED_EXPIRED_RACES);
    }
    gPadEnableMask &= 0xBF8DFFFF;
    MusicPlay(6);
    gGameMode = 4;
    gRaceEndedByTimeout = 1;
    TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, -1);
}

/* Count the task timer down (mirrored in gFinishCountdown); when done, stop the
   sounds, snapshot the clock for the single-player case and switch to
   state 4. */
void RaceFinishCountdownTask(void)
{
    if (TASK_CTX(RaceCountdownTask)->timer > 0) {
        s32 remaining = TASK_CTX(RaceCountdownTask)->timer - gFrameTicks;

        TASK_CTX(RaceCountdownTask)->timer = remaining;
        gFinishCountdown = remaining;
        TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, 1);
        return;
    }
    ClockStop();
    if (gNumPlayers == 1) {
        if (!(gRacers[gPlayerRacers[0]].flags & 8)) {
            SoundUpdateEngine(0, 0, 0, 0);
            SoundStopPlayer(2);
            gFinishTime.minutes = gRaceTime.minutes;
            gFinishTime.seconds = gRaceTime.seconds;
            gFinishTime.hundredths = gRaceTime.hundredths;
            gPadEnableMask &= 0xBF8DFFFF;
            gSavedCameraModes[0] = gCameraModeChoice[0];
            MusicPlay(6);
        }
    } else {
        SoundUpdateEngine(0, 0, 0, 0);
        SoundUpdateEngine(0, 0, 0, 1);
        SoundStopPlayer(2);
    }
    gRaceEndedByTimeout = 0;
    gGameMode = 4;
    TaskSetNext(TASK_CTX(RaceCountdownTask)->callback, -1);
}

/* Scheduler step: clear the announcer state, then continue at AnnouncerPickLine. */
void AnnouncerTask(void)
{
    TASK_CTX(AnnouncerCtx)->altIndex = 0;
    TASK_CTX(AnnouncerCtx)->voice = 0;
    TASK_CTX(AnnouncerCtx)->line = 0;
    TASK_CTX(AnnouncerCtx)->lineTicks = 0;
    TASK_CTX(AnnouncerCtx)->cooldown = 0;
    TaskSetNext((u32)AnnouncerPickLine, 0);
}

#undef CTX
#define CTX TASK_CTX(AnnouncerCtx)

/* Announcer task: waits while the current voice plays, then picks the next
   voice line from the pending gAnnouncerEvents events (one per call, highest
   priority first; some only shortly after the previous line, lineTicks) and
   hands it to AnnouncerStartLine. An event whose test fails falls through. */
void AnnouncerPickLine(void)
{
    CTX->cooldown -= gFrameTicks;
    if (CTX->cooldown < 0) {
        CTX->cooldown = 0;
    }
    if (CTX->line != 0) {
        if (CTX->voice != 0 && SoundGetPlaying(CTX->voice)) {
            CTX->lineTicks += gFrameTicks;
            TaskSetNext(CTX->callback, 1);
            return;
        }
        CTX->line = 0;
    }
    if (gRacers[gPlayerRacers[0]].flags & 8) {
        gAnnouncerEvents &= ~0x203;
    }
    if (gAnnouncerEvents == 0) {
        TaskSetNext(CTX->callback, 1);
        return;
    }
    if (gAnnouncerEvents & 0x800) {
        gAnnouncerEvents &= ~0x800;
        if (CTX->lineTicks < 180) {
            CTX->line = 1335;
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x1000) {
        gAnnouncerEvents &= ~0x1000;
        if (CTX->lineTicks < 180) {
            CTX->line = 1380;
            goto play;
        }
    }
    if (gAnnouncerEvents & 2) {
        gAnnouncerEvents &= ~2;
        CTX->line = gAnnouncerAltLines[CTX->altIndex];
        CTX->altIndex = (CTX->altIndex + 1) & 1;
        goto play;
    }
    if (gAnnouncerEvents & 1) {
        gAnnouncerEvents &= ~1;
        if (gRaceTimeLeft < 11) {
            CTX->line = 1263;
            goto play;
        }
    }
    if (gAnnouncerEvents & 8) {
        gAnnouncerEvents &= ~8;
        if (CTX->lineTicks < 60) {
            CTX->line = 1254;
            if (RandAbsA() > 0.5f) {
                CTX->line = 1389;
            }
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x400) {
        gAnnouncerEvents &= ~0x400;
        CTX->line = 1398;
        goto play;
    }
    if (gAnnouncerEvents & 0x10) {
        gAnnouncerEvents &= ~0x10;
        CTX->line = 1407;
        goto play;
    }
    if (gAnnouncerEvents & 0x40) {
        gAnnouncerEvents &= ~0x40;
        CTX->line = 1353;
        goto play;
    }
    if (gAnnouncerEvents & 0x20) {
        gAnnouncerEvents &= ~0x20;
        CTX->line = 1326;
        if (RandAbsA() > 0.5f) {
            CTX->line = 1236;
        }
        goto play;
    }
    if (gAnnouncerEvents & 0x200) {
        gAnnouncerEvents &= ~0x200;
        CTX->line = 1344;
        goto play;
    }
    if (gAnnouncerEvents & 0x4000) {
        gAnnouncerEvents &= ~0x4000;
        SoundPlayInOwnSlot(gPlaceSounds[gRacers[gPlayerRacers[0]].place]);
        TaskSetNext(CTX->callback, 1);
        return;
    }
    if (gAnnouncerEvents & 0x2000) {
        gAnnouncerEvents &= ~0x2000;
        if (CTX->lineTicks < 60 && CTX->cooldown == 0) {
            CTX->line = 1245;
            if (RandAbsA() > 0.5f) {
                CTX->line = 1362;
            }
        }
    }
play: /* goto play: an event that found a line skips the rest of the chain */
    CTX->lineTicks = 0;
    if (CTX->line != 0) {
        TaskSetNext((u32)AnnouncerStartLine, 0);
    } else {
        TaskSetNext(CTX->callback, 1);
    }
}

/* Retry SoundPlayInOwnSlot(line) each frame, accumulating elapsed time
   in lineTicks, until it yields a handle (kept in voice). */
void AnnouncerStartLine(void)
{
    s32 handle = SoundPlayInOwnSlot(TASK_CTX(AnnouncerCtx)->line);

    TASK_CTX(AnnouncerCtx)->voice = handle;
    if (handle == 0) {
        TASK_CTX(AnnouncerCtx)->lineTicks += gFrameTicks;
        TaskSetNext(TASK_CTX(AnnouncerCtx)->callback, 1);
        return;
    }
    TaskSetNext((u32)AnnouncerPickLine, 0);
}

/* Race intro task: set the race clock (track limit + the arcade start bonus), count
 * the track in the arcade audits, start the free-race banner task when the
 * arcade settings allow it (linked play or first place),
 * then run the countdown (CountdownShow1). */
void RaceIntroTask(void)
{
    ClockResetTime(gTrackTimeLimit + ArcadeValueGet(ARCADE_START_BONUS_TIME));
    ClockClear();
    ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_STARTS);
    if (gLinkSession != 0) {
        s32 freeRaceLimit = ArcadeValueGet(ARCADE_MULTI_PLAYER_FREE_RACE);

        if ((gFreePlay == 0) && (freeRaceLimit != 0)) {
            if (!(gLinkSession < freeRaceLimit)) {
                TaskCreate(HudFreeRaceTask, 0x1800);
            }
        }
    } else if (gFreePlay == 0 && ArcadeValueGet(ARCADE_FIRST_PLACE_FREE_RACE) != 0) {
        TaskCreate(HudFreeRaceTask, 0x1800);
    }
    TaskSetNext((u32)CountdownShow1, 0);
}

/* Countdown, first step: wait until no player camera is in an intro mode (>=
 * 3), then enable the race pad bits, pick a random 85-114 tick hold in task
 * word 6, play sound 1182, show countdown sprite 1 and go to CountdownShow2. */
void CountdownShow1(void)
{
    if (gCameraMode[0] >= 3) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    if (gNumPlayers == 2 && gCameraMode[1] >= 3) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    gRaceHudActive = 1;
    gPadInputPressed[0] &= 0xFF8FFFFF;
    gPadEnableMask |= 0x700000;
    gPadInputPressed[1] &= 0xFF8FFFFF;
    TASK_CTX(u32)[6] = RandUpTo(30) + 85;
    SoundPlayInOwnSlot(1182);
    gCountdownSprite = 1;
    gCountdownScale = 0.1f;
    TaskSetNext((u32)CountdownShow2, 0);
}

/* While context word 6 is positive: raise gCountdownScale by 0.1 (capped at 1.0)
   and count word 6 down. Otherwise restart the fade at 0.1 and continue at
   CountdownShowGo. */
void CountdownShow2(void)
{
    if ((s32)TASK_CTX(u32)[6] > 0) {
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TASK_CTX(u32)[6] -= gFrameTicks;
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    SoundPlayInOwnSlot(0x4A7);
    gCountdownSprite = 2;
    gCountdownScale = 0.1f;
    TASK_CTX(u32)[6] += 85;
    TaskSetNext((u32)CountdownShowGo, 0);
}

/* Same fade-in as CountdownShow2; when it ends, reset state for the next
   step (RaceJudgeLaunchStep). */
void CountdownShowGo(void)
{
    if ((s32)TASK_CTX(u32)[6] > 0) {
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TASK_CTX(u32)[6] -= gFrameTicks;
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    SoundStopSlot(0);
    SoundPlayInOwnSlot(0x4B0);
    gCountdownSprite = 3;
    gLocalRaceStarted = 1;
    gCountdownScale = 0.1f;
    if (gLinkSession == 0) {
        gRaceStarted = 1;
    }
    TASK_CTX(u32)[5] = gNumRacers - 1;
    TASK_CTX(u32)[6] = 0;
    TASK_CTX(u32)[7] = 60;
    if (gMusicEnabled != 0) {
        gPadEnableMask |= 0x20000;
    }
    gPadInputPressed[0] &= 0xBFFDFFFF;
    gPadInputPressed[1] &= 0xBFFDFFFF;
    TaskSetNext((u32)RaceJudgeLaunchStep, 1);
}

/* Scheduler task: once gRaceStarted is set, flag every record whose float
   0xD8 reached 4000 (0x800000, clearing word 0x100) or else whose float
   0x24 exceeds 0.8 (0x400000, bumping word 0x2C8 and calling
   RacerStartNitro), mirroring bit 1 records into gAnnouncerEvents (0x1000 /
   0x800). Then hands over to RaceReleaseGridStep; otherwise waits a tick. */
void RaceJudgeLaunchStep(void)
{
    s32 i;
    Racer *rec;

    if (gRaceStarted != 0) {
        for (i = 0; i < gNumHumanRacers; i++) {
            if (gRacers[i].rpm >= 4000.0f) {
                gRacers[i].grip[1] = 0.0f;
                gRacers[i].flags |= 0x800000;
                if (gRacers[i].flags & 2) {
                    gAnnouncerEvents |= 0x1000;
                }
            } else if (gRacers[i].throttle > 0.8f) {
                gRacers[i].flags |= 0x400000;
                if (gRacers[i].flags & 2) {
                    gAnnouncerEvents |= 0x800;
                }
                rec = &gRacers[i];
                rec->nitroCount = gRacers[i].nitroCount + 1;
                RacerStartNitro(rec);
            }
        }
        ClockStartCountdown();
        MusicPlayTrack(gTrack);
        TaskSetNext((u32)RaceReleaseGridStep, 0);
    } else {
        TaskSetNext(TASK_CTX(u32)[1], 1);
    }
}

/* Scheduler task counting down context word 7. Each time the step timer
   (word 6) runs out, it processes record index word 5 and moves on to the
   previous one: unflagged records among the last four get flag 0x400000
   (the last two also bump word 0x2C8 via RacerRequestNitro), reaching index
   gPlayerRacers toggles bit 30 in three globals, and records still on
   RacerPhysicsPreRace switch to RacerPhysicsDrive. Fades gCountdownScale in by 0.1 per
   tick; when the countdown ends, clears it and gCountdownSprite and stops. */
void RaceReleaseGridStep(void)
{
    Racer *rec;
    s32 i;

    if (TASK_CTX(s32)[7] > 0) {
        TASK_CTX(s32)[7] -= gFrameTicks;
        TASK_CTX(s32)[6] -= gFrameTicks;
        if (TASK_CTX(s32)[6] <= 0 && (i = TASK_CTX(s32)[5]) >= 0) {
            rec = &gRacers[i];
            if (!(rec->flags & 1) && i >= gNumRacers - 4) {
                rec->flags |= 0x400000;
                if (TASK_CTX(s32)[5] >= gNumRacers - 2) {
                    rec->nitroCount++;
                    RacerRequestNitro(rec);
                }
            }
            if (TASK_CTX(s32)[5]-- == gPlayerRacers[0]) {
                gPadInputPressed[0] &= ~0x40000000;
                gPadEnableMask |= 0x40000000;
                gPadInputPressed[1] &= ~0x40000000;
            }
            rec->controlFunc = rec->defaultControlFunc;
            if (rec->physicsFunc == RacerPhysicsPreRace) {
                rec->rpm = 0;
                rec->physicsFunc = RacerPhysicsDrive;
            }
            TASK_CTX(s32)[6] += 2;
        }
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TaskSetNext(TASK_CTX(s32)[1], 1);
    } else {
        gCountdownSprite = 0;
        gCountdownScale = 0.0f;
        TaskSetNext(TASK_CTX(s32)[1], -1);
    }
}

/* Step the racer's lap: down while flag 0x800 is set (returns 0),
   otherwise up, returning whether it reached gNumLaps. Flag 8 freezes it. */
s32 RacerCountLap(Racer *racer)
{
    s32 flags = racer->flags;

    if (flags & 8) {
        return 0;
    }
    if (flags & 0x800) {
        racer->lap--;
        return 0;
    }
    return ++racer->lap >= gNumLaps;
}

/* Racer crossing the finish line. Skips racers already finished (flag 8);
   flag 4 just finishes. The first finisher records the race time; the racer
   is moved up the standings array gRacersByPlace to the next finishing place.
   With flag 2 (apparently the player-controlled racer) this posts the
   result, spawns the result tasks and sets gAnnouncerEvents bits from how close
   the finish was (in hundredths of a second). Flag 0x40000000 is cleared
   at the end. */
void RacerFinish(Racer *racer)
{
    FinishCountTask *task;
    s32 i;
    s32 n;
    s32 delay;
    float scale;

    if (racer->flags & 8) {
        return;
    }
    if (!(racer->flags & 2)) {
        if (!(gRacers[gPlayerRacers[0]].flags & 8)) {
            gFinishedBeforePlayer++;
        }
    }
    if (racer->flags & 4) {
        racer->flags |= 8;
        racer->controlFunc = RacerStopControl;
        return;
    }
    if (gPlayerFinished == 0 && (racer->flags & 1)) {
        gPlayerFinished = 1;
        task = TaskCreate(RaceFinishCountdownTask, 0xC00);
        if (task) {
            task->count = 180;
        }
    }
    RacerCheckOvertake(racer);
    if (gNumFinished == 0) {
        gRaceWinner = racer;
        gWinnerTime = gRaceTime;
    }
    if (gNumFinished < racer->place) {
        for (n = racer->place - 1; n >= gNumFinished; n--) {
            gRacersByPlace[n]->place++;
            gRacersByPlace[n + 1] = gRacersByPlace[n];
        }
        gRacersByPlace[gNumFinished] = racer;
        racer->place = gNumFinished;
    }
    racer->flags |= 8;
    racer->nitroTimer = 0;
    gNumFinished++;
    if (racer->flags & 2) {
        SoundUpdateEngine(0, 0, 0, RacerPlayerIndex(racer));
        SoundStopPlayer(RacerPlayerIndex(racer));
        ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_FINISHES);
        gFinishTime = gRaceTime;
        gRecordTrack = gTrack;
        gNewRecordRank = ScoreBestTimeRank();
        if (gNewRecordRank != -1) {
            task = TaskCreate((void *)HudNewRecordStep, 0xC01);
            if (task) {
                task->count = 20;
            }
        }
        ((FinishCountTask *)TaskCreate(FinishLoopSoundTask, 0x2801))->delay = 2;
        ClockStopCountdown();
        gPadEnableMask &= 0xBF8DFFFF;
        if (gRaceWinner != &gRacers[gPlayerRacers[0]]) {
            MusicPlay(6);
            n = ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
            n -= ((gLastFinishTime.minutes * 60 + gLastFinishTime.seconds) * 100 + gLastFinishTime.hundredths);
            n = (n < 0) ? -n : n;
            if (n < 71) {
                if (racer->place == 1) {
                    if (n < 31) {
                        gAnnouncerEvents |= 0x10;
                    } else if (n < 51) {
                        gAnnouncerEvents |= 0x20;
                    } else {
                        gAnnouncerEvents |= 0x40;
                    }
                } else {
                    gAnnouncerEvents |= 0x40;
                }
            }
        } else {
            gAnnouncerEvents |= 0x400;
            MusicPlay(3);
            delay = 20;
            gHudBlinkTimer = delay;
            ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_FIRST_PLACES);
            ArcadeStubCount(racer->truck + AUDIT_TRUCK_WINS);
            if (gLinkSession != 0) {
                n = ArcadeValueGet(AUDIT_LINKED_FIRSTS) + 1;
                ArcadeStubSet(AUDIT_LINKED_FIRSTS, n);
                scale = n * 100.0f;
                ArcadeStubSet(AUDIT_LINKED_FIRST_PLACE_PCT, (s32)(scale * FloatRecipSafe(ArcadeValueGet(AUDIT_LINKED_PLAYS))));
                n = ArcadeValueGet(ARCADE_MULTI_PLAYER_FREE_RACE);
                if (gFreePlay == 0 && n != 0 && gLinkSession >= n) {
                    gFreeRaceWon = 1;
                    task = TaskCreate((void *)HudFreeRaceBanner, 0xC01);
                    if (task) {
                        task->count = delay;
                    }
                }
            }
        }
    } else if (gRaceWinner == &gRacers[gPlayerRacers[0]] && racer->place == 1) {
        n = ((gRaceTime.minutes * 60 + gRaceTime.seconds) * 100 + gRaceTime.hundredths);
        n -= ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
        if (n < 31) {
            gAnnouncerEvents |= 0x10;
        } else if (n < 60) {
            gAnnouncerEvents |= 0x20;
        }
    }
    racer->controlFunc = RacerStopControl;
    racer->flags &= ~0x40000000;
    for (i = 0; i < gNumPlayers; i++) {
        if (racer->body == gCameraTargets[i]) {
            gSavedCameraModes[i] = gCameraModeChoice[i];
            CameraForceMode4(i);
        }
    }
    if (gGameMode == 1) {
        gDemoSegment = 0;
        if (racer->body == gCameraTargets[0] && gRaceTimeLeft >= 4) {
            gRaceTimeLeft = 3;
        }
    }
    gLastFinishTime = gRaceTime;
}

/* Scheduler step: clear context word 5, then continue at FinishLoopSoundStep. */
void FinishLoopSoundTask(void)
{
    TASK_CTX(u32)[5] = 0;
    TaskSetNext((u32)FinishLoopSoundStep, 0);
}

/* Keep the context's sound slot handle only while that slot still plays sound
   0x1B3; otherwise (re)start it, then resume the callback. */
void FinishLoopSoundStep(void)
{
    u32 handle = TASK_CTX(SoundLoopTask)->handle;

    if (handle != 0 && gSoundSlotsPtr[handle].id != 0x1B3) {
        TASK_CTX(SoundLoopTask)->handle = 0;
    }
    if (TASK_CTX(SoundLoopTask)->handle == 0) {
        TASK_CTX(SoundLoopTask)->handle = SoundPlayScaled(0x1B3, 0xB0, 1.0f);
    }
    TaskSetNext(TASK_CTX(SoundLoopTask)->callback, 1);
}

/* Rank (0-9) the current race time (gFinishTime minutes, seconds,
   hundredths) would take in track gRecordTrack's best-times
   table, or -1 when it does not place or with more than one player. */
s32 ScoreBestTimeRank(void)
{
    s32 track = gRecordTrack + 1;
    RaceRecordTime *row = gBestTimeTables[track];
    s32 rank = -1;
    s32 i;
    s32 time;

    if (gNumPlayers != 1) {
        return -1;
    }
    time = (gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths;
    for (i = 9; i >= 0; i--) {
        row--;
        if ((row->minutes * 60 + row->seconds) * 100 + row->hundredths < time) {
            return rank;
        }
        rank = i;
    }
    return rank;
}

/* Choose the computer opponents' cars: mark the player cars (one, or two in
   mode 2) as taken, roll a car for each remaining class from the course's
   cumulative chance table, then assign the picks to the other racers
   (alternating two picks when the two players differ, otherwise cycling
   three) and flag them when gLinkSession is set. The modulus is held in a
   variable, so retail divides by a register. */
void RaceChooseAiTrucks(void)
{
    s32 picks[4];
    s32 used;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    float roll;
    u8 car;
    s32 *slots;

    slots = gDefaultRacerTrucks;
    RandSetIndex(TimeGetLow32());
    car = RACE_TRUCK_BYTE(&slots[gPlayerTruckPick[0]]);
    used = 0;
    AiTruckGroupMark(&used, car);
    if (gNumPlayers == 2) {
        AiTruckGroupMark(&used, RACE_TRUCK_BYTE(&slots[gPlayerTruckPick[1]]));
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if (!((used >> i) & 1)) {
            roll = RandAbs();
            j = 0;
            while (gAiTruckChances[gTrack][i][j].chance < roll) {
                j++;
            }
            picks[n++] = gAiTruckChances[gTrack][i][j].truck;
        }
    }
    if (gNumPlayers == 2 && gRacerTrucks[0] != gRacerTrucks[1]) {
        i = 2;
        n = 1;
        for (k = 2; k < gNumRacers; k++) {
            gRacerTrucks[k] = picks[n % i];
            if (gLinkSession != 0) {
                gGridEntryFlags[k] |= 0x08000000;
            }
            n += (k % i == 0);
        }
    } else {
        i = 3;
        for (k = gNumPlayers; k < gNumRacers; k++) {
            gRacerTrucks[k] = picks[k % i];
            if (gLinkSession != 0) {
                gGridEntryFlags[k] |= 0x08000000;
            }
        }
    }
}

/* Set bit g in *flags for each of the four three-truck groups that holds
   truck key. Retail reads gAiTruckChances from its base address, i.e. the
   first track's table, whatever the current track. */
void AiTruckGroupMark(u32 *flags,s32 key)
{
    s32 group=0;
    u32 one;
    key&=255;
    one=1;
    do {
        s32 i=0;
        u32 bit=one<<group;
        do {
            if(gAiTruckChances[0][group][i].truck==key)*flags|=bit;
            i++;
        }while(i<3);
        group++;
    }while(group<4);
}
