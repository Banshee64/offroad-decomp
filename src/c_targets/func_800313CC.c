/* kmc-flags: -g */
#include "offroad_racer.h"
extern RacerFunc gSavedPhysicsFuncs[], gSavedControlFns[];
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
