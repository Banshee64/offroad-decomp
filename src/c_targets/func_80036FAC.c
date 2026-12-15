/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_racer.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern void RacerPhysicsPreRace(Racer *);
extern void RacerPhysicsDrive(Racer *);

/* Scheduler task counting down context word 7. Each time the step timer
   (word 6) runs out, it processes record index word 5 and moves on to the
   previous one: unflagged records among the last four get flag 0x400000
   (the last two also bump word 0x2C8 via RacerRequestNitro), reaching index
   gPlayerRacers toggles bit 30 in three globals, and records still on
   RacerPhysicsPreRace switch to RacerPhysicsDrive. Fades gCountdownScale in by 0.1 per
   tick; when the countdown ends, clears it and gCountdownSprite and stops. */
void RaceReleaseGridStep(void)
{
    Racer *rec;
    s32 i;

    if (TASK_CTX(s32)[7] > 0) {
        TASK_CTX(s32)[7] -= gFrameTicks;
        TASK_CTX(s32)[6] -= gFrameTicks;
        if (TASK_CTX(s32)[6] <= 0 && (i = TASK_CTX(s32)[5]) >= 0) {
            rec = &gRacers[i];
            if (!(rec->flags & 1) && i >= gNumRacers - 4) {
                rec->flags |= 0x400000;
                if (TASK_CTX(s32)[5] >= gNumRacers - 2) {
                    rec->nitroCount++;
                    RacerRequestNitro(rec);
                }
            }
            if (TASK_CTX(s32)[5]-- == gPlayerRacers[0]) {
                gPadInputPressed[0] &= ~0x40000000;
                gPadEnableMask |= 0x40000000;
                gPadInputPressed[1] &= ~0x40000000;
            }
            rec->controlFunc = rec->defaultControlFunc;
            if (rec->physicsFunc == RacerPhysicsPreRace) {
                rec->rpm = 0;
                rec->physicsFunc = RacerPhysicsDrive;
            }
            TASK_CTX(s32)[6] += 2;
        }
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TaskSetNext(TASK_CTX(s32)[1], 1);
    } else {
        gCountdownSprite = 0;
        gCountdownScale = 0.0f;
        TaskSetNext(TASK_CTX(s32)[1], -1);
    }
}
