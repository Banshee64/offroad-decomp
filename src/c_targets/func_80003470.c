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

/* Per-frame racer task: after AiUpdateCatchUp, set gPhysicsSubsteps (frame
   ticks, capped at 4) and gPhysicsStep = 1, then for every racer run down
   controlTimer (only once gRaceStarted is set; flags 0xC00000 clear when it
   expires), nitroTimer (undoing the nitro tuning on expiry) and helmetValue,
   clear flag 0x2000, call PathSelectCurrent and controlFunc (unless flag
   0x40000000), and zero the throttle of flag 0x200 racers. */
void RacerControlTask(void)
{
    s32 i;
    Racer *racer;

    AiUpdateCatchUp();
    gPhysicsSubsteps = gFrameTicks;
    gPhysicsStep = 1.0f;
    if (gFrameTicks > 4) {
        gPhysicsSubsteps = 4;
    }
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        if (gRaceStarted != 0 && racer->controlTimer != 0) {
            racer->controlTimer -= gFrameTicks;
            if (racer->controlTimer < 0) {
                racer->controlTimer = 0;
            }
        }
        if ((racer->flags & 0xC00000) && racer->controlTimer == 0) {
            racer->flags &= ~0xC00000;
        }
        racer->flags &= ~0x2000;
        if (racer->nitroTimer != 0) {
            racer->nitroTimer -= gFrameTicks;
            if (racer->nitroTimer <= 0) {
                racer->nitroTimer = 0;
                racer->torqueScale -= 0.67f;
                racer->boost -= 0.3f;
                racer->gripScale += 0.15f;
                racer->driveRatio = racer->baseDriveRatio;
            }
        }
        if (racer->helmetValue != 0) {
            racer->helmetValue -= gFrameTicks;
            if (racer->helmetValue < 0) {
                racer->helmetValue = 0;
            }
        }
        PathSelectCurrent(racer);
        if (!(racer->flags & 0x40000000) && racer->controlFunc != 0) {
            racer->controlFunc(racer);
        }
        if (racer->flags & 0x200) {
            racer->throttle = 0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
