/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u8 unk0[0x34];
    s32 key;
    u8 unk38[0x70 - 0x38];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x2F4 - 0x7C];
} Record80103BF0; /* 0x2F4 bytes */

typedef void (*Task)(void);

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 D_80096178, D_80100124, D_8009616C, D_80096168;
extern s32 D_80097128;
extern s32 gPlayerRacers[];
extern s32 gTrack;
extern s32 D_80082750;
extern s32 D_80090408, gMinRetraces;
extern u8 D_80094960;
extern float gDifficulty;
extern float gTrackDifficulty[];
extern u8 D_8012C5A4;
extern u8 D_800876D4[];
extern u8 D_801EAE00[], D_801D2728[], D_801E44C0[], D_801D0560[];
extern s32 D_80102118;
extern s32 D_8009697C[];
extern s32 D_800903EC;
extern s32 D_80105F64[];
extern u8 *D_800971BC;
extern u32 D_800907F0[];
extern u8 *D_8006E148[];
extern s32 D_8006E16C[];
extern s16 gNumLaps;
extern s32 gRaceStarted, D_80095998, D_800903F4, D_8015E5D0, D_800D541C, D_80094970;
extern u32 gAnnouncerEvents;
extern s32 gPathDirection;
extern u8 *gCamera;
extern s32 gTrackStartCamPos[];
extern s32 D_8006D18C;
extern s32 gNumRacers;
extern Record80103BF0 gRacers[];
extern s32 gTrackDescs[];
extern s32 gGameMode, gRaceWinner;
extern s16 gNumFinished;
extern s32 D_8007F804;
extern s32 gCameraRacer[];
extern s32 gCameraTargets[];
extern s32 gRacerObjs[];
extern s32 D_8009577C;
extern s32 gStartTime;
extern void func_80048340(void);
extern void func_80030FD0(void);
extern void func_80048380(void);
extern void AssetLoad(s32, s32);
extern void RacerSpawnTruckObjs(u8 *, s32);
extern s32 RandUpToA(s32);
extern void SkyLoad(s32);
extern void ParticleInit(void);
extern void TrackLoad(s32);
extern void GfxPlaceListBuffers(s32);
extern s32 AssetDescUnpack(u8 *, s32 *);
extern void CreditsLayoutInit(void);
extern void TrackObjectsInit(void);
extern void RacerInitAll(void);
extern void RacerInitDemoControls(void);
extern void RacerPlaceOnGrid(s32 *);
extern void TrackObjectsRestart(s32, s32);
extern void RacerResetAll(void);
extern void RacerUpdateWheels(void);
extern void func_80031364(void);
extern u32 *TaskCreate(Task, u32);
extern u32 *TaskCreateRaw(Task, u32);
extern void DemoRaceMusicTask(void), CreditsPromptTask(void), CreditsStartWatchTask(void), func_80048360(void);
extern void ParticleUpdateTask(void), AnimTask(void), TrackStreamTask(void), RacerPhysicsTask(void);
extern void LinkWaitTask(void), RacerControlTask(void);
extern void CameraStartDemo(void);
extern void func_80048348(void);
extern void func_80048328(s32);
extern void ClockResetTime(s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Race start task: picks the course variant (cycling D_80100124 0..5 on a
   fresh start), resets race state, loads the course assets, places the
   camera (from the start grid on the first race, else from the player's
   record), and starts the race tasks before ending itself. */
void DemoRaceStartTask(void)
{
    s32 n;

    if (D_80096178 == 0) {
        if (++D_80100124 >= 6) {
            D_80100124 = 0;
        }
    }
    D_8009616C = 0;
    D_80096168 = 0;
    gPlayerRacers[0] = D_80097128;
    gTrack = D_80100124;
    if (D_80082750 == 0) {
        func_80048340();
    }
    func_80030FD0();
    D_80090408 = 0;
    gMinRetraces = 2;
    D_80094960 &= 0x3F;
    gDifficulty = gTrackDifficulty[gTrack];
    func_80048380();
    D_8012C5A4 = 127;
    gEffectsEnabled = 0;
    AssetLoad(36, 0);
    RacerSpawnTruckObjs(D_800876D4, 8);
    if (gTrack == 5) {
        SkyLoad(RandUpToA(2) + 9);
    } else {
        SkyLoad(RandUpToA(8));
    }
    ParticleInit();
    TrackLoad(gTrack);
    GfxPlaceListBuffers(gTrack);
    D_800903EC = AssetDescUnpack(D_801EAE00, &D_80102118);
    D_800971BC = D_801E44C0;
    D_80105F64[0] = AssetDescUnpack(D_801D2728, &D_8009697C[0]);
    D_800907F0[0] = (u32)D_801D0560;
    D_80105F64[1] = AssetDescUnpack(D_8006E148[gTrack], &D_8009697C[1]);
    D_800907F0[1] = D_8006E16C[gTrack];
    CreditsLayoutInit();
    gNumLaps = 1;
    gRaceStarted = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_80094970 = 0;
    gAnnouncerEvents = 0;
    gPathDirection = 1;
    if (++D_80096178 == 1) {
        *(float *)(gCamera + 0x3C) = gTrackStartCamPos[0];
        *(float *)(gCamera + 0x44) = gTrackStartCamPos[1];
        TrackObjectsInit();
        D_8006D18C = 0;
        gNumRacers = 8;
        RacerInitAll();
        RacerInitDemoControls();
        RacerPlaceOnGrid(gTrackStartCamPos);
    } else {
        n = gTrack;
        *(float *)(gCamera + 0x3C) = gRacers[D_80097128].x;
        *(float *)(gCamera + 0x44) = gRacers[D_80097128].z;
        n = gTrackDescs[n];
        TrackObjectsRestart(n, gRacers[D_80097128].key);
        RacerResetAll();
    }
    RacerUpdateWheels();
    func_80031364();
    gGameMode = 1;
    gRaceWinner = 0;
    gNumFinished = 0;
    D_8007F804 = 1;
    TaskCreate(DemoRaceMusicTask, 0x8801);
    gCameraRacer[0] = D_80097128;
    gCameraTargets[0] = gRacerObjs[D_80097128];
    gCameraRacer[1] = D_80097128 + 1;
    gCameraTargets[1] = gRacerObjs[D_80097128 + 1];
    TaskCreate(CreditsPromptTask, 0x8801);
    TaskCreate(CreditsStartWatchTask, 0x8801);
    if (D_8009577C >= 0) {
        TaskCreateRaw(func_80048360, 0x8801);
    }
    TaskCreate(ParticleUpdateTask, 3073);
    TaskCreateRaw(AnimTask, 0x8801);
    TaskCreateRaw(TrackStreamTask, 0x8801);
    CameraStartDemo();
    TaskCreate(RacerPhysicsTask, 0x8C00);
    if (D_80082750 == 0) {
        TaskCreate(LinkWaitTask, 0x8C00);
    }
    TaskCreate(RacerControlTask, 0x8C00);
    if (D_80082750 == 0) {
        func_80048348();
        if (D_80082750 == 0) {
            func_80048328(7);
        }
    }
    ClockResetTime(gStartTime);
    TaskSetNext(gCurrentTask[1], -1);
}
