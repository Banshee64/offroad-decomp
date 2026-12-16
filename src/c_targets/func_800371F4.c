/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_draw.h"

/* The tasks started here (countdown, record blink, banner) take a start
 * count in their first word; one view for the three (no shared type). */
typedef struct {
    GAME_TASK_HEAD
    /* 0x14 */ s32 count;
} FinishCountTask;

extern void HudNewRecordStep(void);
extern void HudFreeRaceBanner(void);
extern void RaceFinishCountdownTask(void);
extern void FinishLoopSoundTask(void);
extern s32 gFreePlay;
extern s32 gRecordTrack;
extern s32 gFinishedBeforePlayer;
extern s32 gNewRecordRank;
extern s32 gFreeRaceWon;
extern RaceTime gWinnerTime;
extern s32 gPlayerFinished;
extern RaceTime gLastFinishTime;
extern int abs(int);
extern void RacerCheckOvertake(Racer *);
extern void ClockStopCountdown(void);
extern s32 ScoreBestTimeRank(void);
extern float FloatRecipSafe(float);

/* Racer crossing the finish line. Skips racers already finished (flag 8);
   flag 4 just finishes. The first finisher records the race time; the racer
   is moved up the standings array gRacersByPlace to the next finishing place.
   With flag 2 (apparently the player-controlled racer) this posts the
   result, spawns the result tasks and sets gAnnouncerEvents bits from how close
   the finish was (in hundredths of a second). Flag 0x40000000 is cleared
   at the end. */
void RacerFinish(Racer *racer)
{
    FinishCountTask *task;
    s32 i;
    s32 n;
    s32 delay;
    float scale;

    if (racer->flags & 8) {
        return;
    }
    if (!(racer->flags & 2)) {
        if (!(gRacers[gPlayerRacers[0]].flags & 8)) {
            gFinishedBeforePlayer++;
        }
    }
    if (racer->flags & 4) {
        racer->flags |= 8;
        racer->controlFunc = RacerStopControl;
        return;
    }
    if (gPlayerFinished == 0 && (racer->flags & 1)) {
        gPlayerFinished = 1;
        task = TaskCreate(RaceFinishCountdownTask, 0xC00);
        if (task) {
            task->count = 180;
        }
    }
    RacerCheckOvertake(racer);
    if (gNumFinished == 0) {
        gRaceWinner = racer;
        gWinnerTime = gRaceTime;
    }
    if (gNumFinished < racer->place) {
        for (n = racer->place - 1; n >= gNumFinished; n--) {
            gRacersByPlace[n]->place++;
            gRacersByPlace[n + 1] = gRacersByPlace[n];
        }
        gRacersByPlace[gNumFinished] = racer;
        racer->place = gNumFinished;
    }
    racer->flags |= 8;
    racer->nitroTimer = 0;
    gNumFinished++;
    if (racer->flags & 2) {
        SoundUpdateEngine(0, 0, 0, RacerPlayerIndex(racer));
        SoundStopPlayer(RacerPlayerIndex(racer));
        ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_FINISHES);
        gFinishTime = gRaceTime;
        gRecordTrack = gTrack;
        gNewRecordRank = ScoreBestTimeRank();
        if (gNewRecordRank != -1) {
            task = TaskCreate((void *)HudNewRecordStep, 0xC01);
            if (task) {
                task->count = 20;
            }
        }
        ((FinishCountTask *)TaskCreate(FinishLoopSoundTask, 0x2801))->delay = 2;
        ClockStopCountdown();
        gPadEnableMask &= 0xBF8DFFFF;
        if (gRaceWinner != &gRacers[gPlayerRacers[0]]) {
            MusicPlay(6);
            n = ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
            n -= ((gLastFinishTime.minutes * 60 + gLastFinishTime.seconds) * 100 + gLastFinishTime.hundredths);
            n = (n < 0) ? -n : n;
            if (n < 71) {
                if (racer->place == 1) {
                    if (n < 31) {
                        gAnnouncerEvents |= 0x10;
                    } else if (n < 51) {
                        gAnnouncerEvents |= 0x20;
                    } else {
                        gAnnouncerEvents |= 0x40;
                    }
                } else {
                    gAnnouncerEvents |= 0x40;
                }
            }
        } else {
            gAnnouncerEvents |= 0x400;
            MusicPlay(3);
            delay = 20;
            gHudBlinkTimer = delay;
            ArcadeStubCount(gTrack * 4 + AUDIT_TRACK_FIRST_PLACES);
            ArcadeStubCount(racer->truck + AUDIT_TRUCK_WINS);
            if (gLinkSession != 0) {
                n = ArcadeValueGet(AUDIT_LINKED_FIRSTS) + 1;
                ArcadeStubSet(AUDIT_LINKED_FIRSTS, n);
                scale = n * 100.0f;
                ArcadeStubSet(AUDIT_LINKED_FIRST_PLACE_PCT, (s32)(scale * FloatRecipSafe(ArcadeValueGet(AUDIT_LINKED_PLAYS))));
                n = ArcadeValueGet(ARCADE_MULTI_PLAYER_FREE_RACE);
                if (gFreePlay == 0 && n != 0 && gLinkSession >= n) {
                    gFreeRaceWon = 1;
                    task = TaskCreate((void *)HudFreeRaceBanner, 0xC01);
                    if (task) {
                        task->count = delay;
                    }
                }
            }
        }
    } else if (gRaceWinner == &gRacers[gPlayerRacers[0]] && racer->place == 1) {
        n = ((gRaceTime.minutes * 60 + gRaceTime.seconds) * 100 + gRaceTime.hundredths);
        n -= ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
        if (n < 31) {
            gAnnouncerEvents |= 0x10;
        } else if (n < 60) {
            gAnnouncerEvents |= 0x20;
        }
    }
    racer->controlFunc = RacerStopControl;
    racer->flags &= ~0x40000000;
    for (i = 0; i < gNumPlayers; i++) {
        if (racer->body == gCameraTargets[i]) {
            gSavedCameraModes[i] = gCameraModeChoice[i];
            CameraForceMode4(i);
        }
    }
    if (gGameMode == 1) {
        gDemoSegment = 0;
        if (racer->body == gCameraTargets[0] && gRaceTimeLeft >= 4) {
            gRaceTimeLeft = 3;
        }
    }
    gLastFinishTime = gRaceTime;
}
