/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_camera.h"
#include "offroad_draw.h"
#include "offroad_os.h"

extern s32 gSkyChoice;
extern float gTrackDifficulty[];
extern float gDifficulty;
extern s32 gContinuing;
extern s32 gLocalRaceStarted, gRaceEndReady, gRaceTimeUp, gTimeUpAll;
extern s32 gTimeUpLocal;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern SheetDesc gFxSheetDesc, gObjSheetDesc;
extern u8 gFxPaletteTable[], gObjCommonPaletteTable[];
extern s32 gObjSheetImageBases[];
extern s32 gTrackSlot1Words[];
extern s32 gIdleRpmWobbleIndex;
extern s32 gObjDrawExtraPart, gRaceTimeExpired, gNewRecordRank, gFreeRaceWon;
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
