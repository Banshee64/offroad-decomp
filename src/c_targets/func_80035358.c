/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 gRaceEndReady, gPlayerFinished;
extern s32 gRaceTimeUp;
extern s32 gQualifyMode;
extern s32 gQualifyStage;
extern s32 gPrizeLastPlace[];
extern s32 gPlacePrizes[];
extern s32 gPlayerCash[];
extern s32 gSpeedInMph;
extern void ClockStop(void);
extern float FloatRecipSafe(float);
extern void RaceTimerStep(void);
extern void RaceResultsStep(void);

#define CTX TASK_CTX(s32)

/* Race-finish task: waits for gRaceEndReady (or goes back to RaceTimerStep
   when a link race resumes), then ranks the unfinished racers by place,
   awards each finished player's prize (context word 7, from gPlacePrizes by
   place, none past the qualifying limit), stores the average speed (word 6,
   progress / finish time in mph or km/h; retail reads gPlayerRacers[1]
   here), sets the results time (word 8: 300, +120) and hands over to
   RaceResultsStep. */
void RaceFinishTask(void)
{
    s32 i;
    s32 j;
    Racer *racer;
    float avgSpeed;

    if (gRaceEndReady == 0) {
        if (gLinkSession != 0 && gPlayerFinished == 0 && gRaceTimeLeft != 0) {
            for (i = 0; i < gNumRacers; i++) {
                gRacers[i].flags &= ~0x200;
            }
            gRaceTimeUp = 0;
            TaskSetNext((u32)RaceTimerStep, 0);
            return;
        }
        TaskSetNext(CTX[1], 1);
        return;
    }
    ArcadeStubSet(AUDIT_GAME_IN_PROGRESS, 0);
    ArcadeStubSet(174, 0);
    ClockStop();
    TaskKillClass(2048, 2049);
    gCountdownScale = 0.1f;
    for (i = gNumFinished; i < gNumRacers; i++) {
        if (gRacersByPlace[i]->flags & 4) {
            continue;
        }
        racer = gRacersByPlace[i];
        if (gNumFinished < racer->place) {
            for (j = racer->place - 1; j >= gNumFinished; j--) {
                gRacersByPlace[j]->place++;
                gRacersByPlace[j + 1] = gRacersByPlace[j];
            }
            gRacersByPlace[gNumFinished] = racer;
            racer->place = gNumFinished;
        }
        gNumFinished++;
    }
    CTX[7] = 0;
    for (j = 0; j < gNumPlayers; j++) {
        if ((gRacers[gPlayerRacers[j]].flags & 8) || (gLinkSession != 0 && gPlayerFinished != 0)) {
            gAnnouncerEvents |= 0x4000;
            if (gQualifyMode == 1 && gRacers[gPlayerRacers[j]].place > gPrizeLastPlace[gQualifyStage]) {
                CTX[7] = 0;
            } else {
                CTX[7] = gPlacePrizes[gRacers[gPlayerRacers[j]].place];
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
        avgSpeed = FloatRecipSafe(((float)(u32)gFinishTime.minutes * 60.0f + (float)(u32)gFinishTime.seconds + (float)(u32)gFinishTime.hundredths * 0.01f) * 60.0f);
        avgSpeed = avgSpeed * (float)gRacers[gPlayerRacers[1]].progress;
        if (gSpeedInMph != 0) {
            avgSpeed *= 0.584406853f;
        } else {
            avgSpeed *= 0.940310657f;
        }
        CTX[6] = avgSpeed;
        if (gRaceWinner != 0 && (gRaceWinner->flags & 1)) {
            CTX[8] += 120;
        }
    } else {
        CTX[8] += 120;
    }
    CTX[9] = 0;
    TaskSetNext((u32)RaceResultsStep, 1);
}
