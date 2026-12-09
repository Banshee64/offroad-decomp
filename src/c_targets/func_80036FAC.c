/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_racer.h"

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gNumRacers;
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern volatile u32 gPadInputPressed[];
extern u32 gPadEnableMask;
extern s32 gCountdownSprite;
extern float gCountdownScale;
extern void RacerRequestNitro(Racer *);
extern void RacerPhysicsPreRace(Racer *);
extern void RacerPhysicsDrive(Racer *);
extern void TaskSetNext(u32 callback, s32 delay);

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

    if (gCurrentTask[7] > 0) {
        gCurrentTask[7] -= gFrameTicks;
        gCurrentTask[6] -= gFrameTicks;
        if (gCurrentTask[6] <= 0 && (i = gCurrentTask[5]) >= 0) {
            rec = &gRacers[i];
            if (!(rec->flags & 1) && i >= gNumRacers - 4) {
                rec->flags |= 0x400000;
                if (gCurrentTask[5] >= gNumRacers - 2) {
                    rec->nitroCount++;
                    RacerRequestNitro(rec);
                }
            }
            if (gCurrentTask[5]-- == gPlayerRacers[0]) {
                gPadInputPressed[0] &= ~0x40000000;
                gPadEnableMask |= 0x40000000;
                gPadInputPressed[1] &= ~0x40000000;
            }
            rec->controlFunc = rec->defaultControlFunc;
            if (rec->physicsFunc == RacerPhysicsPreRace) {
                rec->rpm = 0;
                rec->physicsFunc = RacerPhysicsDrive;
            }
            gCurrentTask[6] += 2;
        }
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        TaskSetNext(gCurrentTask[1], 1);
    } else {
        gCountdownSprite = 0;
        gCountdownScale = 0.0f;
        TaskSetNext(gCurrentTask[1], -1);
    }
}
