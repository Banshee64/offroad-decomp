/* Front-end overlay: entry tasks, the upgrade shop and the shift choice
 * (0x8030CA40-0x8030D690). One retail object: pad words follow it. The
 * overlay (asset 0x05) is loaded to 0x8030CA40 by GameModeStartTask. */
/* Draft (not built): 9 of 13 functions match; 8030CB34 (7 words, load
 * order), 8030CEC8 (outer offset induction), FrontEndResultsTask and
 * FrontEndStateTask (loop shape) still differ. Move to src/frontend/ with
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

extern s32 D_80090478, D_800903C8, D_800903E8, D_80097138, D_80103AA8;
extern s32 D_8006D9E4;
extern s32 *D_8006E120;
extern u32 D_80102120[];

/* Overlay data (still raw). */
extern s32 D_8031DF34[];
extern s32 D_8031E5C4[];          /* shop price by item */
typedef struct FeState {
    void (*enter)(void);
    void (*update)(void);
} FeState;
extern FeState D_8031E6B4[];      /* front-end screens, by D_80322C70 */
extern u8 D_8031F628[], D_8031F690[];
extern u8 D_80322B68[];
extern s32 D_80322BE4, D_80322BE8, D_80322C70;

typedef struct FeMenuTask {
    u8 pad[0x14];
    /* 0x14 */ void *menu;
    /* 0x18 */ s32 flag;
} FeMenuTask;

extern void func_8030D6C0(void), func_8030DE48(void), func_8030F0D0(void), func_8030FA1C(void);
extern void FrontEndMenuTask(void);
extern void RaceStartTask(void);
extern void FrameTwoPlayer(void);
extern void *func_80069800(void *, int, u32);
void func_8030D5DC(void);
void func_8030D614(void);

/* Entering the front end: a new game resets both players' tuning (5 levels
 * to 0, nitro to 2) and cash; a continue caps cash at 800 and tops nitro up
 * to 2. */
void func_8030CA40(void)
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

void func_8030CB2C(void)
{
}

/* Upgrade shop: on A or Start, buy one level of item D_80322BE8 (0 engine
 * torque, 1 tires, 2 nitro, 3 top speed, 4 boost; 5 is the exit) for the
 * player's cash, up to 10 levels. The spend adds to tuning word 5. Short of
 * cash it raises D_80103AA8. */
void func_8030CB34(void)
{
    RaceTuning *tuning;
    s32 *slot;
    s32 level;
    s32 *price;
    s32 *cash;
    s32 player;

    player = gContinuePlayer;
    if (gPadInputPressed[player] & 0x24) {
        if (D_80322BE8 != 5) {
            tuning = &gPlayerTuning[player];
            switch (D_80322BE8) {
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
                price = &D_8031E5C4[D_80322BE8];
                player = gContinuePlayer;
                cash = &gPlayerCash[player];
                if (*price > *cash) {
                    D_80103AA8 = 1;
                    gPadInputPressed[player] &= ~0x24;
                    return;
                }
                *cash -= *price;
                gPlayerTuning[player].value[5] += *price;
                level++;
                *slot = level;
                if (level == 6 && D_80322BE8 == 3) {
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
s32 func_8030CD18(s32 current)
{
    if (gPadControls[gContinuePlayer].steer > 0.5f) {
        return 1;
    }
    if (gPadControls[gContinuePlayer].steer < -0.5f) {
        return 0;
    }
    return current;
}

/* func_8030CD18 with a click (sound 0x432) when the choice changes. */
s32 func_8030CD8C(s32 current)
{
    s32 choice = func_8030CD18(current);
    if (choice != current) {
        SoundPlay(0x432);
    }
    return choice;
}

/* Automatic or manual shifting: the stick toggles gManualShift; A/Start or
 * the time running out confirms it (audit 0x9A automatic, 0x9B manual). */
s32 func_8030CDD4(void)
{
    s32 sound;

    gManualShift[gContinuePlayer] = func_8030CD8C(gManualShift[gContinuePlayer]);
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
s32 func_8030CEC8(void)
{
    s32 *buffer = D_8006E120;
    s32 sum = 0;
    s32 block;
    s32 offset;
    s32 *p;
    s32 i;

    offset = 1600;
    for (block = 8; block >= 0; block--) {
        ArcadeStubRead(offset, 50, buffer);
        p = buffer;
        for (i = 49; i >= 0; i--) {
            sum += *p++;
        }
        offset = block * 200 + 1000;
    }
    return sum;
}

void func_8030CF58(void)
{
    ArcadeStubWrite(300, 450, D_8031DF34);
    ArcadeStubSet(0x12A, 3);
    func_8030CEC8();
    ArcadeStubSet(0x12B, 3);
}

/* Reset the front-end state: truck pick, sprite timers, input words, the
 * road feel, the tuning (func_8030CA40) and the clock. */
void func_8030CFA4(void)
{
    gPlayerTruckPick[gContinuePlayer] = 0;
    gSpriteSrcY = 0;
    gSpritePingPongFrame = 0;
    gSpriteFrameReverse = 0;
    D_800903E8 = 0;
    gCatchUpDisabled = 0;
    D_80097138 = 0;
    D_800903C8 = 0;
    gRoadFeelLevel = 0x40;
    gRoadFeelRate = 2.0f;
    gPadInputPressed[gContinuePlayer] &= 0xC083;
    func_8030CA40();
    gSpriteFrameTimer = 6;
    gSpriteQuad = gFullScreenSprite;
    ClockClear();
    ClockResetTime(0);
}

/* After a race: in qualifying mode (gQualifyMode 1, continuing) record the
 * place and finish time for stage gQualifyStage; a good enough place, or a
 * time-out, goes on to the next menu. Otherwise run the front-end screens
 * (D_8031E6B4) until one leaves the range 0-15, then start the race or the
 * Controller Pak menu. */
void FrontEndResultsTask(void)
{
    FeMenuTask *menu;
    u32 *entry;
    s32 slot;

    if (gQualifyMode == 1 && gContinuing != 0) {
        slot = D_80090478;
        entry = &D_80102120[gQualifyStage * 9 + slot];
        *entry = gRacers[gPlayerRacers[0]].place << 24;
        *entry |= gFinishTime.minutes << 16;
        *entry |= gFinishTime.seconds << 8;
        *entry |= gFinishTime.hundredths;
        if ((*entry >> 24) >= gPrizeLastPlace[gQualifyStage] || gRaceEndedByTimeout == gQualifyMode) {
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = D_8031F690;
            menu->flag = 0;
            TaskExit();
            return;
        }
        if (gQualifyStage == 3 && ((slot == 5 && gAiDifficulty < 2) || (slot == 8 && gAiDifficulty >= 2))) {
            if (D_80090478 == 8 && !(gRaceInputActive & 0x40000)) {
                D_8006D9E4 = 1;
                gRaceInputActive |= 0x40000;
            }
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = D_8031F628;
            menu->flag = 0;
            D_80090478++;
            TaskExit();
            return;
        }
    }
    if (D_80322C70 == 0) {
        func_80069800(D_80322B68, 0, 0x10);
        func_8030D614();
    }
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    gCamera = gCameras;
    gContinuePlayer = 0;
    gViewIndex = 0;
    gContinuePlayer = 0;
    gRaceInputActive &= ~3;
    func_8030D5DC();
    TaskWait(0, 1);
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
    for (;;) {
        SkyDraw(1);
        D_80322BE4 = D_80322C70;
        D_8031E6B4[D_80322C70].enter();
        if (D_80322C70 < 0 || D_80322C70 >= 16) {
            break;
        }
        func_8030D6C0();
        func_8030DE48();
        ObjSortAll(0);
        ObjDrawAll();
        D_8031E6B4[D_80322BE4].update();
        func_8030FA1C();
        TaskWait(0, 1);
    }
    if (D_80322C70 >= 0) {
        gContinuePlayer = 0;
        if (gQualifyMode == 1 && (D_80090478 != 0 || gQualifyStage != 0)) {
            gFirstBootMenu = gQualifyMode;
            gFrameFunc = gFrameFuncDefault;
            menu = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            menu->menu = D_8031F628;
            menu->flag = 0;
        } else {
            gPadInputPressed[0] &= ~0x24;
            gPadInputPressed[1] &= ~0x24;
            SoundStopAll();
            TaskCreate(RaceStartTask, 0x1800);
            gPathDirection = 1;
            gFrameFunc = gNumPlayers == 1 ? gFrameFuncRace : FrameTwoPlayer;
            gGameMode = 3;
            TaskKillClass(0xC000, 0xC000);
        }
    }
    TaskExit();
}

/* The attract-mode / record-entry front end: the same screen loop drawn
 * over the full-screen sprite. */
void FrontEndStateTask(void)
{
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    func_8030D5DC();
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
    for (;;) {
        SpriteDrawFullScreen();
        D_80322BE4 = D_80322C70;
        D_8031E6B4[D_80322C70].enter();
        if (D_80322C70 >= 0 && D_80322C70 < 16) {
            D_8031E6B4[D_80322BE4].update();
            func_8030FA1C();
            TaskWait(0, 1);
            continue;
        }
        break;
    }
    TaskExit();
}

void func_8030D5DC(void)
{
    func_8030CFA4();
    func_8030F0D0();
    TruckSelectStub();
    FrameCountersReset();
}

/* Default truck pick order (7..0 into gTruckPickMap) and the first four
 * racer trucks, then spawn the default truck objects. */
void func_8030D614(void)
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
