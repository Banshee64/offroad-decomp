/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0xF0 - 0x4];
    float speed;
    u8 unkF4[0x2F4 - 0xF4];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceTimeLeft;
extern s32 D_80106010;
extern s32 gNumRacers;
extern Record80103BF0 gRacers[];
extern s32 D_8009632C;
extern s32 gFrameTicks;
extern s32 gNumPlayers;
extern s32 gRaceTime, D_800962FC, D_80096300;
extern s32 gFinishTime, D_80092948, D_8009294C;
extern s32 D_8015E600[];
extern s32 D_800D52D8[];
extern s32 D_80103AB4;
extern s32 gTrack;
extern s32 D_80105D84;
extern u32 D_8006D068;
extern s32 gGameMode;
extern s32 D_800969A0;
extern void ArcadeStubCount(s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Race-end countdown task (context word 5). While counting: aborts
   (clearing flag 0x200 on every record) if gRaceTimeLeft or D_80106010 is
   set, sets flag 0x200 on all records at 180, and ends early once all
   D_8009632C finishers have float 0xF0 below 1. When it runs out: silences
   the engines, records the final time, copies D_800D52D8 to D_8015E600,
   plays the result jingles and switches gGameMode to state 4. */
void RaceEndCountdownTask(void)
{
    s32 i;
    s32 n;

    if (gCurrentTask[5] > 0) {
        if (gRaceTimeLeft != 0 || D_80106010 != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            TaskSetNext(gCurrentTask[1], -1);
            return;
        }
        if (gCurrentTask[5] == 180) {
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
        if (n == D_8009632C) {
            gCurrentTask[5] = 0;
        }
        gCurrentTask[5] -= gFrameTicks;
        TaskSetNext(gCurrentTask[1], 1);
        return;
    }
    for (i = 0; i < gNumPlayers; i++) {
        SoundUpdateEngine(0, 0, 0, i);
    }
    SoundStopPlayer(2);
    gFinishTime = gRaceTime;
    D_80092948 = D_800962FC;
    D_8009294C = D_80096300;
    for (i = 0; i < gNumPlayers; i++) {
        D_8015E600[i] = D_800D52D8[i];
    }
    D_80103AB4 = 1;
    ArcadeStubCount(120);
    ArcadeStubCount(gTrack * 4 + 183);
    if (D_80105D84 != 0) {
        ArcadeStubCount(133);
    } else {
        ArcadeStubCount(129);
    }
    D_8006D068 &= 0xBF8DFFFF;
    MusicPlay(6);
    gGameMode = 4;
    D_800969A0 = 1;
    TaskSetNext(gCurrentTask[1], -1);
}
