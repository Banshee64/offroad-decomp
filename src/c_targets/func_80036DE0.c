/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x24 - 0x4];
    float throttle;
    u8 unk28[0xD8 - 0x28];
    float rpm;
    u8 unkDC[0x100 - 0xDC];
    s32 unk100;
    u8 unk104[0x2C8 - 0x104];
    s32 nitroCount;
    u8 unk2CC[0x2F4 - 0x2CC];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceStarted;
extern s32 gNumHumanRacers;
extern u32 gAnnouncerEvents;
extern s32 gTrack;
extern Record80103BF0 gRacers[];
extern void RacerStartNitro(Record80103BF0 *);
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
    Record80103BF0 *rec;

    if (gRaceStarted != 0) {
        for (i = 0; i < gNumHumanRacers; i++) {
            if (gRacers[i].rpm >= 4000.0f) {
                gRacers[i].unk100 = 0;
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
