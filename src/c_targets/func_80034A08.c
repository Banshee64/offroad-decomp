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
extern s32 D_80082750, D_80105D84, gTrack, gNumPlayers, D_8006D9E0;
extern float gTrackDifficulty[];
extern float gDifficulty, D_80090408;
extern s32 gMinRetraces, D_800907EC, D_800949AC;
extern s32 gPathDirection;
extern s16 gNumLaps;
extern s32 gRaceStarted, D_80095998, D_800903F4, D_8015E5D0, D_800D541C;
extern s32 D_80094970, gAnnouncerEvents, D_8012C33C;
extern u8 D_8012C5A4;
extern s32 D_8006EC18, D_8006EC1C;
extern s32 gRacerTrucks[];
extern s32 gNumRacers;
extern u8 D_801EAE00[], D_801D2728[], D_801E44C0[], D_801D0560[];
extern s32 D_80102118[], D_8009697C[];
extern void *D_8006E148[];
extern s32 D_8006E16C[];
extern void *D_800903EC, *D_800971BC;
extern void *D_80105F64[2];
extern s32 D_800907F0[2];
extern s32 D_8006D18C;
extern Racer94A74 D_80094A74[];
extern s32 gTrackStartCamPos[];
extern s32 D_8007F804, D_8006D068, D_80103AB4, gNewRecordRank, D_801001D0;
extern s32 gRaceWinner, D_80106010, gFinishedBeforePlayer;
extern s16 gNumFinished;
extern s32 gFinishTime, D_80092948, D_8009294C;
extern s32 gWinnerTime, D_80101F74, D_80101F78;
extern TaskList D_8008763C[], D_800875F4[];
extern volatile u32 D_8006D008; /* volatile: retail keeps the -1 argument ahead of the store */
extern void func_80048340(void), func_80030FD0(void), func_80048380(void);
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
   starts the track's music (SkyLoad, chosen by D_8006D9E0 and the
   track gTrack), loads the track resources, seeds each racer's start
   position from gTrackStartCamPos, and spawns the track's object tasks
   (D_8008763C/D_800875F4 lists) plus the race-loop tasks. */
void RaceStartTask(void)
{
    float f;
    s32 music;
    s32 i;

    if (D_80082750 == 0) {
        func_80048340();
    }
    func_80030FD0();
    f = gTrackDifficulty[gTrack];
    gMinRetraces = 2;
    gDifficulty = f;
    if (D_80105D84 == 0 && f < D_80090408) {
        gDifficulty = D_80090408;
    }
    ArcadeStubCount(117);
    if (D_80105D84 != 0) {
        D_800907EC -= 5;
        ArcadeStubCount(137);
        ArcadeStubCount(D_80105D84 + 137);
    } else {
        ArcadeStubCount(124);
    }
    if (D_800949AC != 0) {
        if (D_80105D84 != 0) {
            ArcadeStubCount(141);
            ArcadeStubCount(D_80105D84 + 141);
        } else {
            ArcadeStubCount(128);
        }

    } else {
        music = D_80105D84 != 0 ? 132 : 127;
        ArcadeStubCount(music);
    }
    gPathDirection = 1;
    gNumLaps = 1;
    gRaceStarted = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_80094970 = 0;
    gAnnouncerEvents = 0;
    D_8012C33C = 0;
    func_80048380();
    D_8012C5A4 = 127;
    if (gNumPlayers == 1) {
        gMusicEnabled = D_8006EC18;
    } else {
        gMusicEnabled = 0;
    }
    gEffectsEnabled = D_8006EC1C;
    MusicPlay(15);
    AssetLoad(36, 0);
    RaceChooseAiTrucks();
    RacerSpawnTruckObjs(gRacerTrucks, gNumRacers);
    if (gTrack == 5) {
        switch (D_8006D9E0) {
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
        switch (D_8006D9E0) {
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
    D_800903EC = AssetDescUnpack(D_801EAE00, D_80102118);
    D_800971BC = D_801E44C0;
    D_80105F64[0] = AssetDescUnpack(D_801D2728, D_8009697C);
    D_800907F0[0] = (s32)D_801D0560;
    D_80105F64[1] = AssetDescUnpack(D_8006E148[gTrack], &D_8009697C[1]);
    D_800907F0[1] = D_8006E16C[gTrack];
    RaceRewardsReset();
    D_8006D18C = 0;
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
    D_8007F804 = 1;
    D_8006D068 = 832;
    D_80103AB4 = 0;
    gNewRecordRank = -1;
    D_801001D0 = 0;
    gRaceWinner = 0;
    D_80106010 = 0;
    gNumFinished = 0;
    gFinishedBeforePlayer = 0;
    gFinishTime = 0;
    D_80092948 = 0;
    D_8009294C = 0;
    gWinnerTime = 0;
    D_80101F74 = 0;
    D_80101F78 = 0;
    TaskCreate(RaceTimerTask, 0x801);
    for (i = 0; i < D_8008763C[gTrack].count; i++) {
        TaskCreateRaw(D_8008763C[gTrack].tasks[i], 0x800);
    }
    for (i = 0; i < D_800875F4[gTrack].count; i++) {
        TaskCreate(D_800875F4[gTrack].tasks[i], 0x800);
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
    if (D_80105D84 != 0 || gNumPlayers == 2) {
        for (i = 0; i < gNumPlayers; i++) {
            TaskCreate(MarkerUpdateTask, 0xC01)[5] = i;
        }
    }
    TaskCreate(RacerPhysicsTask, 0xC00);
    TaskCreate(RaceInputTask, 0xC01);
    TaskCreate(RacerControlTask, 0xC00);
    if (D_80082750 == 0) {
        func_80048348();
    }
    if (D_80105D84 != 0) {
        func_80048328(3);
    }
    D_8006D008 |= 1;
    TaskSetNext(gCurrentTask[1], -1);
}
