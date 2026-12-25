/* Front-end overlay: entry tasks, the upgrade shop and the shift choice
 * (0x8030CA40-0x8030D690). One retail object: pad words follow it. The
 * overlay (asset 0x05) is loaded to 0x8030CA40 by GameModeStartTask. */
/* Draft (not built): 10 of 13 functions match; 8030CEC8 (outer offset
 * induction), FrontEndResultsTask (1 word, addu operand order) and
 * FrontEndStateTask (enter-call registers, addu order) still differ.
 * Move to src/frontend/ with
 * this line as a module line and add the rows when all match:
 * module: 0x8030CA40 0x8030D690 */
/* kmc-flags: -g */
/* kmc-rodata: 0x803204D0 */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_racer.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_sound.h"

extern s32 gContinuing;
extern s32 gPlayerCash[];
extern s16 gContinuePlayer;
extern volatile RacerControls gPadControls[];
extern s32 gManualShift[];
extern u32 gRaceTimeLeft;
extern s32 gQualifyMode, gQualifyStage, gRaceEndedByTimeout, gPlayerRacers[];
extern s32 gPrizeLastPlace[];
extern s16 gAiDifficulty;
extern void (*gFrameFuncRace)(void);
extern DrawBlit *gFullScreenSprite;
extern float gRoadFeelRate;
extern s32 gSpriteFrameTimer, gSpritePingPongFrame, gSpriteFrameReverse;
extern s32 gCatchUpDisabled, gFirstBootMenu, gPlayerTruckPick[], gTruckPickMap[];
extern s32 gLinkDisabled, gViewIndex, gNumPlayers, gGameMode, gPathDirection;
extern Camera *gCamera;
extern Camera gCameras[];
extern s32 gRacerTrucks[], gDefaultRacerTrucks[];

extern s32 gCircuitRace, gFeCycle, gFeAltClock, gFeEntryPos, gShopShortOfCash;
extern s32 gHiddenTrackWon;
extern s32 *gRecordRows;
extern s32 gCircuitResults[];

/* Overlay data (still raw). */
extern s32 gFeSettingsBuffer[];
extern s32 gFeShopPrices[];          /* shop price by item */
typedef struct FeState {
    void (*enter)(void);
    void (*update)(void);
} FeState;
extern FeState gFeScreens[];      /* front-end screens, by gMenuScreen */
extern u8 gFeMenuCircuit[], gFeMenuRankTooLow[];
extern u8 gFeBounce[];
extern s32 gFeCurScreen, gFeShopCursor, gMenuScreen;

typedef struct FeMenuTask {
    u8 pad[0x14];
    /* 0x14 */ void *menu;
    /* 0x18 */ s32 flag;
} FeMenuTask;

extern void FeCameraClearanceSync(void), FeSceneDepthSort(void), FeTurntableInit(void), FeDrawFrame(void);
extern void FrontEndMenuTask(void);
extern void RaceStartTask(void);
extern void FrameTwoPlayer(void);
extern void *func_80069800(void *, int, u32);
void FeScreensReset(void);
void FeTruckPickDefaults(void);

/* Entering the front end: a new game resets both players' tuning (5 levels
 * to 0, nitro to 2) and cash; a continue caps cash at 800 and tops nitro up
 * to 2. */
void FeNewGameReset(void)
{
    s32 i;

    if (gContinuing == 0) {
        for (i = 0; i < 2; i++) {
            gPlayerTuning[i].value[4] = 0;
            gPlayerTuning[i].value[1] = 0;
            gPlayerTuning[i].value[3] = 0;
            gPlayerTuning[i].value[2] = 0;
            gPlayerTuning[i].value[5] = 0;
            gPlayerTuning[i].value[0] = 2;
            gPlayerCash[0] = gPlayerCash[1] = 0;
        }
    } else {
        for (i = 0; i < 2; i++) {
            if (gPlayerCash[i] > 800) gPlayerCash[i] = 800;
            if (gPlayerTuning[i].value[0] < 2) gPlayerTuning[i].value[0] = 2;
        }
    }
}

void FeMainStub(void)
{
}

/* Upgrade shop: on A or Start, buy one level of item gFeShopCursor (0 engine
 * torque, 1 tires, 2 nitro, 3 top speed, 4 boost; 5 is the exit) for the
 * player's cash, up to 10 levels. The spend adds to tuning word 5. Short of
 * cash it raises gShopShortOfCash. */
void FeShopBuy(void)
{
    RaceTuning *tuning;
    s32 *slot;
    s32 level;
    s32 player;

    player = gContinuePlayer;
    if (gPadInputPressed[player] & 0x24) {
        if (gFeShopCursor != 5) {
            tuning = &gPlayerTuning[player];
            switch (gFeShopCursor) {
            case 0:
                level = tuning->value[1];
                slot = (s32 *)&tuning->value[1];
                break;
            case 1:
                level = tuning->value[3];
                slot = (s32 *)&tuning->value[3];
                break;
            case 2:
                level = tuning->value[0];
                slot = (s32 *)&tuning->value[0];
                break;
            case 3:
                level = tuning->value[2];
                slot = (s32 *)&tuning->value[2];
                break;
            case 4:
                level = tuning->value[4];
                slot = (s32 *)&tuning->value[4];
                break;
            }
            if (level < 10) {
                if (gFeShopPrices[gFeShopCursor] > gPlayerCash[gContinuePlayer]) {
                    gShopShortOfCash = 1;
                    gPadInputPressed[gContinuePlayer] &= ~0x24;
                    return;
                }
                gPlayerCash[gContinuePlayer] -= gFeShopPrices[gFeShopCursor];
                gPlayerTuning[gContinuePlayer].value[5] += gFeShopPrices[gFeShopCursor];
                level++;
                *slot = level;
                if (level == 6 && gFeShopCursor == 3) {
                    SoundPlayInOwnSlot(0x48F);
                }
                SoundPlay(0x43B);
                if (gRaceTimeLeft < 15) {
                    gRaceTimeLeft = 15;
                }
            }
            gPadInputPressed[gContinuePlayer] &= ~0x24;
        }
    }
}

/* Left/right on the stick: 1 past +0.5, 0 past -0.5, else current. */
s32 FeStickChoice(s32 current)
{
    if (gPadControls[gContinuePlayer].steer > 0.5f) {
        return 1;
    }
    if (gPadControls[gContinuePlayer].steer < -0.5f) {
        return 0;
    }
    return current;
}

/* FeStickChoice with a click (sound 0x432) when the choice changes. */
s32 FeStickChoiceClick(s32 current)
{
    s32 choice = FeStickChoice(current);
    if (choice != current) {
        SoundPlay(0x432);
    }
    return choice;
}

/* Automatic or manual shifting: the stick toggles gManualShift; A/Start or
 * the time running out confirms it (audit 0x9A automatic, 0x9B manual). */
s32 FeShiftChoice(void)
{
    s32 sound;

    gManualShift[gContinuePlayer] = FeStickChoiceClick(gManualShift[gContinuePlayer]);
    if (!(gPadInputPressed[gContinuePlayer] & 0x20) && gRaceTimeLeft != 0) {
        return 0;
    }
    if (gManualShift[gContinuePlayer] == 0) {
        ArcadeStubCount(0x9A);
        sound = 0x45F;
    } else {
        ArcadeStubCount(0x9B);
        sound = 0x462;
    }
    SoundPlayInOwnSlot(sound);
    gRaceTimeLeft = 0;
    gPadInputPressed[gContinuePlayer] &= ~0x24;
    return 1;
}

/* Checksum of the cabinet's settings memory: nine 50-word blocks read with
 * ArcadeStubRead, the first from 1600, then 2600 down to 1200. */
/* 2 words differ: retail shifts n straight into the argument register
 * (sll a0; addiu a0,a0,1200), here through v0. `n` steps by 25 on its own:
 * any form that multiplies block inside the loop lets loop.c fold the
 * offset into one induction (and with the offset set after the decrement,
 * GCC 2.7 then starts it at 2800 instead of 1600: wrong code, real KMC
 * too). The only exact form found reuses the inner loop's pointer `p` for
 * n * 8, which no evidence supports. */
s32 FeSettingsChecksum(void)
{
    s32 *buffer = gRecordRows;
    s32 sum;
    s32 block;
    s32 offset;
    s32 *p;
    s32 i;
    s32 n;

    block = 8;
    sum = 0;
    offset = 1600;
    n = 200;
    while (block >= 0) {
        ArcadeStubRead(offset, 50, buffer);
        p = buffer;
        for (i = 49; i >= 0; i--) {
            sum += *p++;
        }
        n -= 25;
        block--;
        offset = 1200;
        offset += n * 8;
    }
    return sum;
}

void FeSettingsSave(void)
{
    ArcadeStubWrite(300, 450, gFeSettingsBuffer);
    ArcadeStubSet(0x12A, 3);
    FeSettingsChecksum();
    ArcadeStubSet(0x12B, 3);
}

/* Reset the front-end state: truck pick, sprite timers, input words, the
 * road feel, the tuning (FeNewGameReset) and the clock. */
void FeStateReset(void)
{
    gPlayerTruckPick[gContinuePlayer] = 0;
    gSpriteSrcY = 0;
    gSpritePingPongFrame = 0;
    gSpriteFrameReverse = 0;
    gFeAltClock = 0;
    gCatchUpDisabled = 0;
    gFeEntryPos = 0;
    gFeCycle = 0;
    gRoadFeelLevel = 0x40;
    gRoadFeelRate = 2.0f;
    gPadInputPressed[gContinuePlayer] &= 0xC083;
    FeNewGameReset();
    gSpriteFrameTimer = 6;
    gSpriteQuad = gFullScreenSprite;
    ClockClear();
    ClockResetTime(0);
}

/* After a race: in qualifying mode (gQualifyMode 1, continuing) record the
 * place and finish time for stage gQualifyStage; a good enough place, or a
 * time-out, goes on to the next menu. Otherwise run the front-end screens
 * (gFeScreens) until one leaves the range 0-15, then start the race or the
 * Controller Pak menu. */
/* 1 word differs: retail adds the update index as addu v0,s0,v0 (table
 * first); here CSE knows screens is the constant table and puts it second. */
void FrontEndResultsTask(void)
{
    FeMenuTask *menu;
    FeState *screens; /* the entered screen, then the table */
    s32 i;

    if (gQualifyMode == 1 && gContinuing != 0) {
        i = gQualifyStage * 9 + gCircuitRace;
        gCircuitResults[i] = gRacers[gPlayerRacers[0]].place << 24;
        gCircuitResults[i] |= gFinishTime.minutes << 16;
        gCircuitResults[i] |= gFinishTime.seconds << 8;
        gCircuitResults[i] |= gFinishTime.hundredths;
        if ((gCircuitResults[i] >> 24) >= gPrizeLastPlace[gQualifyStage] || gRaceEndedByTimeout == gQualifyMode) {
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = gFeMenuRankTooLow;
            menu->flag = 0;
            TaskExit();
            return;
        }
        if (gQualifyStage == 3 && ((gCircuitRace == 5 && gAiDifficulty < 2) || (gCircuitRace == 8 && gAiDifficulty >= 2))) {
            if (gCircuitRace == 8 && !(gRaceInputActive & 0x40000)) {
                gHiddenTrackWon = 1;
                gRaceInputActive |= 0x40000;
            }
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = gFeMenuCircuit;
            menu->flag = 0;
            gCircuitRace++;
            TaskExit();
            return;
        }
    }
    if (gMenuScreen == 0) {
        func_80069800(gFeBounce, 0, 0x10);
        FeTruckPickDefaults();
    }
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    gCamera = gCameras;
    gContinuePlayer = 0;
    gViewIndex = 0;
    gContinuePlayer = 0;
    gRaceInputActive &= ~3;
    FeScreensReset();
    TaskWait(0, 1);
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
loop:
    SkyDraw(1);
    gFeCurScreen = gMenuScreen;
    screens = &gFeScreens[gMenuScreen];
    screens->enter();
    screens = gFeScreens;
    if (gMenuScreen >= 0) {
        if (gMenuScreen < 16) {
            FeCameraClearanceSync();
            FeSceneDepthSort();
            ObjSortAll(0);
            ObjDrawAll();
            screens[gFeCurScreen].update();
            FeDrawFrame();
            TaskWait(0, 1);
            goto loop;
        }
        gContinuePlayer = 0;
        if (gQualifyMode == 1 && (gCircuitRace != 0 || gQualifyStage != 0)) {
            gFirstBootMenu = gQualifyMode;
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = gFeMenuCircuit;
            menu->flag = 0;
        } else {
            gPadInputPressed[0] &= ~0x24;
            gPadInputPressed[1] &= ~0x24;
            SoundStopAll();
            TaskCreate(RaceStartTask, 0x1800);
            gPathDirection = 1;
            if (gNumPlayers == 1) {
                gFrameFunc = gFrameFuncRace;
            } else {
                gFrameFunc = FrameTwoPlayer;
            }
            gGameMode = 3;
            TaskKillClass(0xC000, 0xC000);
        }
    }
    TaskExit();
}

/* The attract-mode / record-entry front end: the same screen loop drawn
 * over the full-screen sprite. */
/* 8 words differ: in the enter call retail keeps the index in v1 and the
 * function in v0 (here swapped), and the update addu as above. */
void FrontEndStateTask(void)
{
    FeState *screens; /* the entered screen, then the table */

    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    FeScreensReset();
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
loop:
    SpriteDrawFullScreen();
    gFeCurScreen = gMenuScreen;
    screens = &gFeScreens[gMenuScreen];
    screens->enter();
    screens = gFeScreens;
    if (gMenuScreen >= 0) {
        if (gMenuScreen < 16) {
            screens[gFeCurScreen].update();
            FeDrawFrame();
            TaskWait(0, 1);
            goto loop;
        }
    }
    TaskExit();
}

void FeScreensReset(void)
{
    FeStateReset();
    FeTurntableInit();
    TruckSelectStub();
    FrameCountersReset();
}

/* Default truck pick order (7..0 into gTruckPickMap) and the first four
 * racer trucks, then spawn the default truck objects. */
void FeTruckPickDefaults(void)
{
    s32 i;

    for (i = 7; i >= 0; i--) {
        gTruckPickMap[i] = i;
    }
    gRacerTrucks[1] = 1;
    gRacerTrucks[2] = 2;
    gRacerTrucks[0] = 0;
    gRacerTrucks[3] = 3;
    RacerSpawnTruckObjs(gDefaultRacerTrucks, 8);
}
