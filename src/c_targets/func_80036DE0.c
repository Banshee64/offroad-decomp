/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceStarted;
extern s32 gNumHumanRacers;
extern u32 gAnnouncerEvents;
extern s32 gTrack;
extern Racer gRacers[];
extern void RacerStartNitro(Racer *);
extern void ClockStartCountdown(void);
extern void RaceReleaseGridStep(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task: once gRaceStarted is set, flag every record whose float
   0xD8 reached 4000 (0x800000, clearing word 0x100) or else whose float
   0x24 exceeds 0.8 (0x400000, bumping word 0x2C8 and calling
   RacerStartNitro), mirroring bit 1 records into gAnnouncerEvents (0x1000 /
   0x800). Then hands over to RaceReleaseGridStep; otherwise waits a tick. */
void RaceJudgeLaunchStep(void)
{
    s32 i;
    Racer *rec;

    if (gRaceStarted != 0) {
        for (i = 0; i < gNumHumanRacers; i++) {
            if (gRacers[i].rpm >= 4000.0f) {
                gRacers[i].grip[1] = 0.0f;
                gRacers[i].flags |= 0x800000;
                if (gRacers[i].flags & 2) {
                    gAnnouncerEvents |= 0x1000;
                }
            } else if (gRacers[i].throttle > 0.8f) {
                gRacers[i].flags |= 0x400000;
                if (gRacers[i].flags & 2) {
                    gAnnouncerEvents |= 0x800;
                }
                rec = &gRacers[i];
                rec->nitroCount = gRacers[i].nitroCount + 1;
                RacerStartNitro(rec);
            }
        }
        ClockStartCountdown();
        MusicPlayTrack(gTrack);
        TaskSetNext((u32)RaceReleaseGridStep, 0);
    } else {
        TaskSetNext(gCurrentTask[1], 1);
    }
}
