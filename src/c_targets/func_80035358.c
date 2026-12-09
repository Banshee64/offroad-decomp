/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x54 - 0x4];
    s32 progress;
    u8 unk58[0x64 - 0x58];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 D_800903F4, D_80105D84, D_80106010, gRaceTimeLeft;
extern s32 gNumRacers;
extern Record80103BF0 gRacers[];
extern Record80103BF0 *gRacersByPlace[];
extern s32 D_8015E5D0;
extern u16 gNumFinished;
extern float gCountdownScale;
extern s32 gNumPlayers;
extern s32 gPlayerRacers[];
extern u32 gAnnouncerEvents;
extern s32 D_801001C4;
extern s32 D_80103378;
extern s32 D_8006D9C8[];
extern s32 D_8006E278[];
extern s32 gPlayerCash[];
extern u32 gFinishTime, D_80092948, D_8009294C;
extern s32 gSpeedInMph;
extern u32 *gRaceWinner;
extern void ArcadeStubSet(s32, s32);
extern void ClockStop(void);
extern void TaskKillClass(s32, s32);
extern float FloatRecipSafe(float);
extern void RaceTimerStep(void);
extern void RaceResultsStep(void);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask

/* Race-finish task: waits for D_800903F4 (or aborts to RaceTimerStep when
   the race was quit), then ranks the remaining racers by place, awards
   each player's score (context word 7, from D_8006E278 by place) and the
   time bonus (word 6), and hands over to RaceResultsStep. */
void RaceFinishTask(void)
{
    s32 i;
    s32 j;
    Record80103BF0 *r;
    float f;

    if (D_800903F4 == 0) {
        if (D_80105D84 != 0 && D_80106010 == 0 && gRaceTimeLeft != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            D_8015E5D0 = 0;
            TaskSetNext((u32)RaceTimerStep, 0);
            return;
        }
        TaskSetNext(CTX[1], 1);
        return;
    }
    ArcadeStubSet(241, 0);
    ArcadeStubSet(174, 0);
    ClockStop();
    TaskKillClass(2048, 2049);
    gCountdownScale = 0.1f;
    for (i = gNumFinished; i < gNumRacers; i++) {
        if (gRacersByPlace[i]->flags & 4) {
            continue;
        }
        r = gRacersByPlace[i];
        if (gNumFinished < r->place) {
            for (j = r->place - 1; j >= gNumFinished; j--) {
                gRacersByPlace[j]->place++;
                gRacersByPlace[j + 1] = gRacersByPlace[j];
            }
            gRacersByPlace[gNumFinished] = r;
            r->place = gNumFinished;
        }
        gNumFinished++;
    }
    CTX[7] = 0;
    for (j = 0; j < gNumPlayers; j++) {
        if ((gRacers[gPlayerRacers[j]].flags & 8) || (D_80105D84 != 0 && D_80106010 != 0)) {
            gAnnouncerEvents |= 0x4000;
            if (D_801001C4 == 1 && gRacers[gPlayerRacers[j]].place > D_8006D9C8[D_80103378]) {
                CTX[7] = 0;
            } else {
                CTX[7] = D_8006E278[gRacers[gPlayerRacers[j]].place];
            }
            gPlayerCash[j] += CTX[7];
            CTX[7] *= 10000;
        } else {
            gAnnouncerEvents |= 0x200;
        }
    }
    CTX[8] = 300;
    gMasterVolumeTarget = gMasterVolume;
    if (gNumPlayers == 1) {
        f = FloatRecipSafe(((float)gFinishTime * 60.0f + (float)D_80092948 + (float)D_8009294C * 0.01f) * 60.0f);
        f = f * (float)gRacers[gPlayerRacers[1]].progress;
        if (gSpeedInMph != 0) {
            f *= 0.584406853f;
        } else {
            f *= 0.940310657f;
        }
        CTX[6] = f;
        if (gRaceWinner != 0 && (*gRaceWinner & 1)) {
            CTX[8] += 120;
        }
    } else {
        CTX[8] += 120;
    }
    CTX[9] = 0;
    TaskSetNext((u32)RaceResultsStep, 1);
}
