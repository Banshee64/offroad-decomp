/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_camera.h"
#include "offroad_draw.h"
#include "offroad_os.h"

extern s32 gAttractTrack, D_8009616C;
extern float gDifficulty;
extern float gTrackDifficulty[];
extern s32 gDemoRacerTrucks[];
extern SheetDesc gFxSheetDesc, gObjSheetDesc;
extern u8 gFxPaletteTable[], gObjCommonPaletteTable[];
extern s32 gObjSheetImageBases[];
extern s32 gTrackSlot1Words[];
extern s32 gLocalRaceStarted, gRaceEndReady, gRaceTimeUp, gTimeUpAll, gTimeUpLocal;
extern s32 gIdleRpmWobbleIndex;
extern TrackDesc *gTrackDescs[];
extern s32 gObjDrawExtraPart;
extern s32 gCameraRacer[];
extern s32 D_8009577C;
extern s32 gStartTime;
extern void LinkStubModeBegin(void);
extern void RaceResetState(void);
extern void RaceStartStub(void);
extern void SkyLoad(s32);
extern void ParticleInit(void);
extern void TrackLoad(s32);
extern void GfxPlaceListBuffers(s32);
extern void CreditsLayoutInit(void);
extern void TrackObjectsInit(void);
extern void RacerInitAll(void);
extern void RacerInitDemoControls(void);
extern void RacerPlaceOnGrid(s32 *);
extern void TrackObjectsRestart(TrackDesc *, s32);
extern void RacerResetAll(void);
extern void RacerUpdateWheels(void);
extern void RacerSaveCallbacks(void);
extern void DemoRaceMusicTask(void), CreditsPromptTask(void), CreditsStartWatchTask(void), DemoExitTask(void);
extern void ParticleUpdateTask(void), AnimTask(void), TrackStreamTask(void), RacerPhysicsTask(void);
extern void LinkWaitTask(void), RacerControlTask(void);
extern void CameraStartDemo(void);
extern void LinkStubModeReady(void);

/* Race start task: picks the course variant (cycling gAttractTrack 0..5 on a
   fresh start), resets race state, loads the course assets, places the
   camera (from the start grid on the first race, else at the demo racer's
   position), and starts the race tasks before ending itself. */
void DemoRaceStartTask(void)
{
    s32 n;

    if (gDemoSegment == 0) {
        if (++gAttractTrack >= 6) {
            gAttractTrack = 0;
        }
    }
    D_8009616C = 0;
    gPlayerTruckPick[0] = 0;
    gPlayerRacers[0] = gDemoRacer;
    gTrack = gAttractTrack;
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    RaceResetState();
    gCarriedDifficulty = 0;
    gMinRetraces = 2;
    gCabinetLamps &= 0x3F;
    gDifficulty = gTrackDifficulty[gTrack];
    RaceStartStub();
    gRoadFeelLevel = 127;
    gEffectsEnabled = 0;
    AssetLoad(36, 0);
    RacerSpawnTruckObjs(gDemoRacerTrucks, 8);
    if (gTrack == 5) {
        SkyLoad(RandUpToA(2) + 9);
    } else {
        SkyLoad(RandUpToA(8));
    }
    ParticleInit();
    TrackLoad(gTrack);
    GfxPlaceListBuffers(gTrack);
    gFxPaletteBase = AssetDescUnpack(&gFxSheetDesc, &gFxImageBase);
    gFxSheetData = (s32)gFxPaletteTable;
    gObjSheetPaletteBases[0] = AssetDescUnpack(&gObjSheetDesc, &gObjSheetImageBases[0]);
    gObjSheetPaletteTables[0] = (u32)gObjCommonPaletteTable;
    gObjSheetPaletteBases[1] = AssetDescUnpack(gTrackSlot1Descs[gTrack], &gObjSheetImageBases[1]);
    gObjSheetPaletteTables[1] = gTrackSlot1Words[gTrack];
    CreditsLayoutInit();
    gNumLaps = 1;
    gRaceStarted = 0;
    gLocalRaceStarted = 0;
    gRaceEndReady = 0;
    gRaceTimeUp = 0;
    gTimeUpAll = 0;
    gTimeUpLocal = 0;
    gAnnouncerEvents = 0;
    gPathDirection = 1;
    if (++gDemoSegment == 1) {
        gCamera->eye.x = gTrackStartCamPos[0];
        gCamera->eye.z = gTrackStartCamPos[1];
        TrackObjectsInit();
        gIdleRpmWobbleIndex = 0;
        gNumRacers = 8;
        RacerInitAll();
        RacerInitDemoControls();
        RacerPlaceOnGrid(gTrackStartCamPos);
    } else {
        n = gTrack;
        gCamera->eye.x = gRacers[gDemoRacer].pos.x;
        gCamera->eye.z = gRacers[gDemoRacer].pos.z;
        TrackObjectsRestart(gTrackDescs[n], gRacers[gDemoRacer].section);
        RacerResetAll();
    }
    RacerUpdateWheels();
    RacerSaveCallbacks();
    gGameMode = 1;
    gRaceWinner = 0;
    gNumFinished = 0;
    gObjDrawExtraPart = 1;
    TaskCreate(DemoRaceMusicTask, 0x8801);
    gCameraRacer[0] = gDemoRacer;
    gCameraTargets[0] = gRacerObjs[gDemoRacer];
    gCameraRacer[1] = gDemoRacer + 1;
    gCameraTargets[1] = gRacerObjs[gDemoRacer + 1];
    TaskCreate(CreditsPromptTask, 0x8801);
    TaskCreate(CreditsStartWatchTask, 0x8801);
    if (D_8009577C >= 0) {
        TaskCreateRaw(DemoExitTask, 0x8801);
    }
    TaskCreate(ParticleUpdateTask, 3073);
    TaskCreateRaw(AnimTask, 0x8801);
    TaskCreateRaw(TrackStreamTask, 0x8801);
    CameraStartDemo();
    TaskCreate(RacerPhysicsTask, 0x8C00);
    if (gLinkDisabled == 0) {
        TaskCreate(LinkWaitTask, 0x8C00);
    }
    TaskCreate(RacerControlTask, 0x8C00);
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
        if (gLinkDisabled == 0) {
            LinkStubSetState(7);
        }
    }
    ClockResetTime(gStartTime);
    TaskSetNext(gCurrentTask->callback, -1);
}
