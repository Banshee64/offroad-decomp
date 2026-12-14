/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gNumRacers;
extern RacerFunc gSavedPhysicsFuncs[], gSavedControlFns[];
extern Racer gRacers[];
/* Put back every racer's physics and control callbacks from the saved
 * copies. */
void RacerRestoreCallbacks(void)
{
    s32 i;
    Racer *racer;
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->physicsFunc = gSavedPhysicsFuncs[i];
        racer->controlFunc = gSavedControlFns[i];
    }
}
