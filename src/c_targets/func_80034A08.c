/* kmc-flags: -g */
#include "offroad_sound.h"

typedef void (*Task)(void);

typedef struct {
    s32 count;
    Task *tasks;
} TaskList;

typedef struct {
    u32 unk0;
    u8 unk4[0x38 - 4];
    float unk38;
    u8 unk3C[4];
    float unk40;
    u8 unk44[72 - 0x44];
} Racer94A74; /* 72 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gLinkDisabled, gLinkSession, gTrack, gNumPlayers, gSkyChoice;
extern float gTrackDifficulty[];
extern float gDifficulty, gCarriedDifficulty;
extern s32 gMinRetraces, gTrackTimeLimit, gContinuing;
extern s32 gPathDirection;
extern s16 gNumLaps;
extern s32 gRaceStarted, gLocalRaceStarted, gRaceEndReady, gRaceTimeUp, gTimeUpAll;
extern s32 gTimeUpLocal, gAnnouncerEvents, gLinkHeaderFlags;
extern u8 D_8012C5A4;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern s32 gRacerTrucks[];
extern s32 gNumRacers;
extern u8 gFxSheetDesc[], gObjSheetDesc[], D_801E44C0[], D_801D0560[];
extern s32 gFxSheetPalette[], gObjSheetPalettes[];
extern void *gTrackSlot1Descs[];
extern s32 gTrackSlot1Words[];
extern void *gSharedFxAsset, *gFxSheetData;
extern void *gObjSheetTexels[2];
extern s32 gObjSheetData[2];
extern s32 gIdleRpmWobbleIndex;
extern Racer94A74 D_80094A74[];
extern s32 gTrackStartCamPos[];
extern s32 gObjDrawExtraPart, gPadEnableMask, gRaceTimeExpired, gNewRecordRank, D_801001D0;
extern s32 gRaceWinner, gPlayerFinished, gFinishedBeforePlayer;
extern s16 gNumFinished;
extern s32 gFinishTime, D_80092948, D_8009294C;
extern s32 gWinnerTime, D_80101F74, D_80101F78;
extern TaskList gTrackRawTaskLists[], gTrackTaskLists[];
extern volatile u32 gRaceInputActive; /* volatile: retail keeps the -1 argument ahead of the store */
extern void func_80048340(void), RaceResetState(void), func_80048380(void);
extern void ArcadeStubCount(s32);
extern void AssetLoad(s32, s32);
extern void RaceChooseAiTrucks(void);
extern void RacerSpawnTruckObjs(s32 *, s32);
extern s32 RandUpToA(s32);
extern void SkyLoad(s32);
extern void HudRaceInit(void);
extern void TrackLoad(s32), GfxPlaceListBuffers(s32);
extern void *AssetDescUnpack(void *, s32 *);
extern void RaceRewardsReset(void), TrackObjectsInit(void), RacerInitAll(void);
extern void RacerInitRaceControls(void), RacerUpdateWheels(void), CameraStartRace(void);
extern void RacerPlaceOnGrid(s32 *);
extern void SurfaceSoundStart(void);
extern void func_80048348(void), func_80048328(s32);
extern u32 *TaskCreate(Task, u32);
extern u32 *TaskCreateRaw(Task, u32);
extern void TaskSetNext(u32 callback, s32 delay);
extern void RaceTimerTask(void), RaceIntroTask(void), ParticleUpdateTask(void);
extern void PickupWaitTask(void), AnnouncerTask(void), AnimTask(void);
extern void TrackStreamTask(void), MarkerUpdateTask(void), RacerPhysicsTask(void);
extern void RaceInputTask(void), RacerControlTask(void);

/* Race setup task: resets link/race flags, plays the intro sound cues,
   starts the track's music (SkyLoad, chosen by gSkyChoice and the
   track gTrack), loads the track resources, seeds each racer's start
   position from gTrackStartCamPos, and spawns the track's object tasks
   (gTrackRawTaskLists/gTrackTaskLists lists) plus the race-loop tasks. */
void RaceStartTask(void)
{
    float f;
    s32 music;
    s32 i;

    if (gLinkDisabled == 0) {
        func_80048340();
    }
    RaceResetState();
    f = gTrackDifficulty[gTrack];
    gMinRetraces = 2;
    gDifficulty = f;
    if (gLinkSession == 0 && f < gCarriedDifficulty) {
        gDifficulty = gCarriedDifficulty;
    }
    ArcadeStubCount(117);
    if (gLinkSession != 0) {
        gTrackTimeLimit -= 5;
        ArcadeStubCount(137);
        ArcadeStubCount(gLinkSession + 137);
    } else {
        ArcadeStubCount(124);
    }
    if (gContinuing != 0) {
        if (gLinkSession != 0) {
            ArcadeStubCount(141);
            ArcadeStubCount(gLinkSession + 141);
        } else {
            ArcadeStubCount(128);
        }

    } else {
        music = gLinkSession != 0 ? 132 : 127;
        ArcadeStubCount(music);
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
    func_80048380();
    D_8012C5A4 = 127;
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
    gSharedFxAsset = AssetDescUnpack(gFxSheetDesc, gFxSheetPalette);
    gFxSheetData = D_801E44C0;
    gObjSheetTexels[0] = AssetDescUnpack(gObjSheetDesc, gObjSheetPalettes);
    gObjSheetData[0] = (s32)D_801D0560;
    gObjSheetTexels[1] = AssetDescUnpack(gTrackSlot1Descs[gTrack], &gObjSheetPalettes[1]);
    gObjSheetData[1] = gTrackSlot1Words[gTrack];
    RaceRewardsReset();
    gIdleRpmWobbleIndex = 0;
    for (i = 0; i < gNumPlayers; i++) {
        D_80094A74[i].unk38 = gTrackStartCamPos[0];
        D_80094A74[i].unk40 = gTrackStartCamPos[1];
        if (gPathDirection != 1) {
            D_80094A74[i].unk0 -= 0x80000000;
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
    D_801001D0 = 0;
    gRaceWinner = 0;
    gPlayerFinished = 0;
    gNumFinished = 0;
    gFinishedBeforePlayer = 0;
    gFinishTime = 0;
    D_80092948 = 0;
    D_8009294C = 0;
    gWinnerTime = 0;
    D_80101F74 = 0;
    D_80101F78 = 0;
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
            TaskCreate(MarkerUpdateTask, 0xC01)[5] = i;
        }
    }
    TaskCreate(RacerPhysicsTask, 0xC00);
    TaskCreate(RaceInputTask, 0xC01);
    TaskCreate(RacerControlTask, 0xC00);
    if (gLinkDisabled == 0) {
        func_80048348();
    }
    if (gLinkSession != 0) {
        func_80048328(3);
    }
    gRaceInputActive |= 1;
    TaskSetNext(gCurrentTask[1], -1);
}
