/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_camera.h"
#include "offroad_os.h"

extern s32 gFrontEndSound;
extern u8 gPrimColorR, gPrimColorG, gPrimColorB;
extern s32 gObjDrawExtraPart;
extern s32 D_800CF620; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern s32 gLinkPlayerCount, gContinuing;
extern s32 gLinkSlotMaskInit;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern s32 gNewRecordRank;
extern RaceTime gNewRecordTime;
extern s32 gNewRecordTruck;
extern s32 gPromptMsgTimer;
extern s32 D_800949F8; /* write-only: cleared on the attract-mode reset, never read */
extern float gTrackDifficulty[];
extern volatile s32 gSoundStopPending;
extern s32 D_8012C218; /* write-only: 0 on the menu entry, gFirstBoot on the first boot, never read */
extern s32 gFirstBoot;
extern s32 gRecordTrack, gAttractTrack;
extern void GfxPlaceListBuffers(s32);
extern void LinkStubModeBegin(void);
extern void RaceResetState(void);
extern void RaceStartStub(void);
extern void CreditsLayoutInit(void);
extern void FrontEndAssetsInit(void);
extern void ObjPoolInit(void);
extern void LinkStubModeReady(void);
extern void RacerObjsResetDefault(void);
extern void LinkStubDropped(void);
extern void CameraTask(void), FrontEndStateTask(void), FrontEndResultsTask(void), FrontEndMenuTask(void);
extern void gFrontEndMainMenu(void), func_8031FB20(void), LinkStubTask(void), CreditsPromptTask(void);
extern void CreditsStartWatchTask(void), FrontEndSplashTask(void), PlayerSlotCycleTask(void);

/* Front-end/game-mode start task: resets display state, then starts the
   tasks for the game state in gGameMode (0 race, 2 attract, 4 results,
   6 return to menu, 7 time trial) and ends itself. */
void GameModeStartTask(void)
{
    FrontEndMenuCtx *task;

    GfxPlaceListBuffers(9);
    gPrimColorR = 255;
    gPrimColorG = 255;
    gPrimColorB = 255;
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    AssetLoad(5, 0);
    RaceResetState();
    gMinRetraces = 2;
    gCabinetLamps &= 0x3F;
    RaceStartStub();
    gRoadFeelLevel = 127;
    gRacerTrucks[0] = 0;
    gRacerTrucks[1] = 1;
    gRacerTrucks[2] = 2;
    gRacerTrucks[3] = 3;
    RacerSpawnTruckObjs(gDefaultRacerTrucks, 8);
    CreditsLayoutInit();
    FrontEndAssetsInit();
    ObjPoolInit();
    gObjDrawExtraPart = 1;
    gPadEnableMask = 832;
    gMusicEnabled = gFrontEndSound;
    gEffectsEnabled = gFrontEndSound;
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
    switch (gGameMode) {
    case 4:
        D_800CF620 = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gContinuing = 1;
        gCameraMode[0] = 8;
        gLinkSlotMask = gLinkSlotMaskInit;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        if (gNewRecordRank != -1 && gNumPlayers == 1) {
            gNewRecordTime = gFinishTime;
            gNewRecordTruck = gRacers[gPlayerRacers[0]].truck;
            TaskCreateRaw(FrontEndStateTask, 0xC000);
        } else {
            RacerObjsResetDefault();
            gGameMode = 2;
            TaskCreateRaw(FrontEndResultsTask, 0xC000);
        }
        break;
    case 6:
        SoundStopAll();
        gPromptMsgTimer = 900;
        D_800949F8 = 0;
        gGameMode = 0;
        gCarriedDifficulty = gTrackDifficulty[0];
        while (gSoundStopPending != 0) {
        }
        goto race; /* joins case 0 after its link check (a fall-through would run the check) */
    case 2:
        FrameCountersReset();
        if (gLinkDisabled & 2) {
            LinkStubDropped();
        }
        D_800CF620 = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gLinkSlotMask = gLinkSlotMaskInit;
        SoundStopSlot(0);
        gPadEnableMask = 832;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        RacerObjsResetDefault();
        gCameraMode[0] = 8;
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        D_8012C218 = 0;
        task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
        task->menu = gFrontEndMainMenu;
        task->flag = 1;
        while (gSoundStopPending != 0) {
        }
        break;
    case 0:
        if (gLinkDisabled & 2) {
            LinkStubDropped();
            if (gLinkDisabled == 0) {
                TaskCreateRaw(LinkStubTask, 17);
                break;
            }
        }
    race:
        D_800CF620 = 6;
        gLinkHeaderFlags = 0;
        if (gFirstBoot == 1) {
            D_8012C218 = gFirstBoot;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = func_8031FB20;
            task->flag = 0;
            break;
        }
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        TaskCreateRaw(FrontEndSplashTask, 0xC000);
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
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        TaskCreateRaw(FrontEndStateTask, 0xC000);
        break;
    }
    TaskSetNext(gCurrentTask->callback, -1);
}
