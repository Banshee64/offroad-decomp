/* kmc-flags: -g */
#include "offroad_sound.h"

typedef void (*Task)(void);

typedef struct {
    s32 a, b, c;
} Time3;

typedef struct {
    u8 unk0[0x4];
    s32 truck;
    u8 unk8[0x2F4 - 0x8];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gLinkDisabled, gFrontEndSound;
extern u8 gPrimColorR, gPrimColorG, gPrimColorB, gCabinetLamps, D_8012C5A4;
extern s32 gMinRetraces;
extern s32 gRacerTrucks, D_8006D9EC, D_8006D9F0, D_8006D9F4;
extern u8 gDefaultRacerTrucks[];
extern s32 gObjDrawExtraPart;
extern u32 gPadEnableMask;
extern s32 gGameMode;
extern s32 D_800CF620, gLinkHeaderFlags, gLinkPlayerCount, gContinuing;
extern s32 gCameraMode[];
extern s32 gLinkSlotMask, D_8009496C;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern s32 gNewRecordRank;
extern s32 gNumPlayers;
extern Time3 gNewRecordTime, gFinishTime;
extern s32 gNewRecordTruck;
extern s32 gPlayerRacers[];
extern Record80103BF0 gRacers[];
extern s32 gPromptMsgTimer, D_800949F8;
extern float gCarriedDifficulty;
extern float gTrackDifficulty[];
extern volatile s32 D_800D530C;
extern s32 D_8012C218;
extern s32 D_8006D9B0;
extern s32 gRecordTrack, gAttractTrack;
extern void GfxPlaceListBuffers(s32);
extern void func_80048340(void);
extern void AssetLoad(s32, s32);
extern void RaceResetState(void);
extern void func_80048380(void);
extern void RacerSpawnTruckObjs(u8 *, s32);
extern void CreditsLayoutInit(void);
extern void func_8030EF04(void);
extern void ObjPoolInit(void);
extern void func_80048348(void);
extern u32 *TaskCreate(Task, u32);
extern u32 *TaskCreateRaw(Task, u32);
extern void RacerObjsResetDefault(void);
extern void FrameCountersReset(void);
extern void func_80048310(void);
extern void CameraTask(void), func_8030D4F8(void), func_8030D078(void), func_8031C454(void);
extern void func_8031EF68(void), func_8031FB20(void), func_80048320(void), CreditsPromptTask(void);
extern void CreditsStartWatchTask(void), func_803159E4(void), PlayerSlotCycleTask(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Front-end/game-mode start task: resets display state, then starts the
   tasks for the game state in gGameMode (0 race, 2 attract, 4 results,
   6 return to menu, 7 time trial) and ends itself. */
void GameModeStartTask(void)
{
    u32 *t;

    GfxPlaceListBuffers(9);
    gPrimColorR = 255;
    gPrimColorG = 255;
    gPrimColorB = 255;
    if (gLinkDisabled == 0) {
        func_80048340();
    }
    AssetLoad(5, 0);
    RaceResetState();
    gMinRetraces = 2;
    gCabinetLamps &= 0x3F;
    func_80048380();
    D_8012C5A4 = 127;
    gRacerTrucks = 0;
    D_8006D9EC = 1;
    D_8006D9F0 = 2;
    D_8006D9F4 = 3;
    RacerSpawnTruckObjs(gDefaultRacerTrucks, 8);
    CreditsLayoutInit();
    func_8030EF04();
    ObjPoolInit();
    gObjDrawExtraPart = 1;
    gPadEnableMask = 832;
    gMusicEnabled = gFrontEndSound;
    gEffectsEnabled = gFrontEndSound;
    if (gLinkDisabled == 0) {
        func_80048348();
    }
    switch (gGameMode) {
    case 4:
        D_800CF620 = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gContinuing = 1;
        gCameraMode[0] = 8;
        gLinkSlotMask = D_8009496C;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        TaskCreate(CameraTask, 0xC000)[5] = 0;
        if (gNewRecordRank != -1 && gNumPlayers == 1) {
            gNewRecordTime = gFinishTime;
            gNewRecordTruck = gRacers[gPlayerRacers[0]].truck;
            TaskCreateRaw(func_8030D4F8, 0xC000);
        } else {
            RacerObjsResetDefault();
            gGameMode = 2;
            TaskCreateRaw(func_8030D078, 0xC000);
        }
        break;
    case 6:
        SoundStopAll();
        gPromptMsgTimer = 900;
        D_800949F8 = 0;
        gGameMode = 0;
        gCarriedDifficulty = gTrackDifficulty[0];
        while (D_800D530C != 0) {
        }
        goto race;
    case 2:
        FrameCountersReset();
        if (gLinkDisabled & 2) {
            func_80048310();
        }
        D_800CF620 = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gLinkSlotMask = D_8009496C;
        SoundStopSlot(0);
        gPadEnableMask = 832;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        RacerObjsResetDefault();
        gCameraMode[0] = 8;
        TaskCreate(CameraTask, 0xC000)[5] = 0;
        D_8012C218 = 0;
        t = TaskCreateRaw(func_8031C454, 0xC000);
        t[5] = (u32)func_8031EF68;
        t[6] = 1;
        while (D_800D530C != 0) {
        }
        break;
    case 0:
        if (gLinkDisabled & 2) {
            func_80048310();
            if (gLinkDisabled == 0) {
                TaskCreateRaw(func_80048320, 17);
                break;
            }
        }
    race:
        D_800CF620 = 6;
        gLinkHeaderFlags = 0;
        if (D_8006D9B0 == 1) {
            D_8012C218 = D_8006D9B0;
            t = TaskCreateRaw(func_8031C454, 0xC000);
            t[5] = (u32)func_8031FB20;
            t[6] = 0;
            break;
        }
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        TaskCreateRaw(func_803159E4, 0xC000);
        break;
    case 7:
        D_800CF620 = 6;
        gLinkHeaderFlags = 0;
        if (gLinkDisabled == 0) {
            TaskCreate(PlayerSlotCycleTask, 0xC000);
        }
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        gCameraMode[0] = 8;
        gRecordTrack = gAttractTrack;
        TaskCreate(CameraTask, 0xC000)[5] = 0;
        TaskCreateRaw(func_8030D4F8, 0xC000);
        break;
    }
    TaskSetNext(gCurrentTask[1], -1);
}
