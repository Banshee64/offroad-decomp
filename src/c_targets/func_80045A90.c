/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 time;
    float x;
    float z;
    s32 kind;
} Event801001A8; /* 16 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gPickupCount;
extern float gPickupKindOdds[];
extern s32 gPickupVariantCounts[];
extern Event801001A8 *gPickupSchedule;
extern u8 *gRacersByPlace;
extern float RandSigned(void);
extern float RandAbs(void);
extern void PickupSpawnAhead(s32);
extern s32 RandUpTo(s32);
extern s32 PickupSpawnRing(float, float, s32, s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task: every 600 ticks (context word 5), while gPickupCount < 15,
   on a coin flip pick a bucket from the gPickupKindOdds thresholds and pass it
   to PickupSpawnAhead. Then, if the next timed event in gPickupSchedule is due
   (before field 0x34 of gRacersByPlace + 4), spawn it (or one of its
   gPickupVariantCounts[kind] variants) and advance past the group when spawning
   succeeds or the event is overdue. Re-arms itself for the next tick. */
void PickupSpawnTask(void)
{
    s32 n;
    Event801001A8 *event;
    float roll;

    gCurrentTask[5] += gFrameTicks;
    if ((s32)gCurrentTask[5] > 600) {
        gCurrentTask[5] = 0;
        if (gPickupCount < 15 && RandSigned() < 0.5f) {
            n = 0;
            roll = RandAbs();
            while (gPickupKindOdds[n] < roll) {
                n++;
            }
            PickupSpawnAhead(n);
        }
    }
    if (gPickupSchedule->time != 0 && gPickupSchedule->time < *(s32 *)(gRacersByPlace + 0x34) + 4) {
        event = gPickupSchedule;
        n = gPickupVariantCounts[event->kind];
        if (n != 0) {
            event += RandUpTo(n);
        }
        if (PickupSpawnRing(event->x, event->z, event->time, event->kind, 1) != 0
            || gPickupSchedule->time < *(s32 *)(gRacersByPlace + 0x34) - 3) {
            gPickupSchedule += n + 1;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
