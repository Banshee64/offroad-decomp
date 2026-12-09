/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gNumRacers;
extern RacerFunc gSavedPhysicsFuncs[], gSavedControlFns[];
extern Racer gRacers[];
void RacerRestoreCallbacks(void)
{
    s32 i;
    Racer *rec;
    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i];
        rec->physicsFunc = gSavedPhysicsFuncs[i];
        rec->controlFunc = gSavedControlFns[i];
    }
}
