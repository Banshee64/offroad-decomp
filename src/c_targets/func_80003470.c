/* kmc-flags: -g */
#include "offroad_racer.h"

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gPhysicsSubsteps;
extern float gPhysicsStep;
extern s32 gNumRacers;
extern s32 gRaceStarted;
extern Racer gRacers[];
extern void AiUpdateCatchUp(void);
extern void PathSelectCurrent(Racer *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Per-frame racer task: after AiUpdateCatchUp, set the frame step
   gPhysicsSubsteps (ticks, capped at 4) and gPhysicsStep = 1, then for every
   record run down its timers (word 0x30 only once gRaceStarted is set,
   clearing flags 0xC00000 when it expires; word 0x2BC adjusts four
   floats on expiry; word 0x2C0), clear flag 0x2000, call PathSelectCurrent
   and the record's callback (unless flag 0x40000000), and zero word 0x24
   for flag 0x200 records. */
void RacerControlTask(void)
{
    s32 i;
    Racer *rec;

    AiUpdateCatchUp();
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks > 4) {
        gPhysicsSubsteps = 4;
    }
    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i];
        if (gRaceStarted != 0 && rec->controlTimer != 0) {
            rec->controlTimer -= gFrameTicks;
            if (rec->controlTimer < 0) {
                rec->controlTimer = 0;
            }
        }
        if ((rec->flags & 0xC00000) && rec->controlTimer == 0) {
            rec->flags &= ~0xC00000;
        }
        rec->flags &= ~0x2000;
        if (rec->nitroTimer != 0) {
            rec->nitroTimer -= gFrameTicks;
            if (rec->nitroTimer <= 0) {
                rec->nitroTimer = 0;
                rec->torqueScale -= 0.67f;
                rec->boost -= 0.3f;
                rec->gripScale += 0.15f;
                rec->driveRatio = rec->baseDriveRatio;
            }
        }
        if (rec->helmetValue != 0) {
            rec->helmetValue -= gFrameTicks;
            if (rec->helmetValue < 0) {
                rec->helmetValue = 0;
            }
        }
        PathSelectCurrent(rec);
        if (!(rec->flags & 0x40000000) && rec->controlFunc != 0) {
            rec->controlFunc(rec);
        }
        if (rec->flags & 0x200) {
            rec->throttle = 0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
