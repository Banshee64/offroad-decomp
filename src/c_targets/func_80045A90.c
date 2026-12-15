/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"

extern float gPickupKindOdds[];
extern s32 gPickupVariantCounts[];
extern float RandSigned(void);
extern float RandAbs(void);

/* Scheduler task: every 600 ticks (context timer), while gPickupCount < 15,
   on a coin flip pick a bucket from the gPickupKindOdds thresholds and pass it
   to PickupSpawnAhead. Then, if the next timed event in gPickupSchedule is due
   (before the leader's section + 4), spawn it (or one of its
   gPickupVariantCounts[kind] variants) and advance past the group when spawning
   succeeds or the event is overdue. Re-arms itself for the next tick. */
void PickupSpawnTask(void)
{
    s32 n;
    PickupEvent *event;
    float roll;

    TASK_CTX(PickupTask)->timer += gFrameTicks;
    if (TASK_CTX(PickupTask)->timer > 600) {
        TASK_CTX(PickupTask)->timer = 0;
        if (gPickupCount < 15 && RandSigned() < 0.5f) {
            n = 0;
            roll = RandAbs();
            while (gPickupKindOdds[n] < roll) {
                n++;
            }
            PickupSpawnAhead(n);
        }
    }
    if (gPickupSchedule->time != 0 && gPickupSchedule->time < gRacersByPlace[0]->section + 4) {
        event = gPickupSchedule;
        n = gPickupVariantCounts[event->kind];
        if (n != 0) {
            event += RandUpTo(n);
        }
        if (PickupSpawnRing(event->x, event->z, event->time, event->kind, 1) != 0
            || gPickupSchedule->time < gRacersByPlace[0]->section - 3) {
            gPickupSchedule += n + 1;
        }
    }
    TaskSetNext(TASK_CTX(PickupTask)->callback, 1);
}
