/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gNumRacers;
extern Racer gRacers[];
extern RacerFunc gSavedPhysicsFuncs[], gSavedControlFns[];

/* Saves each racer's physics and control callbacks into gSavedPhysicsFuncs/gSavedControlFns and clears them. */
void RacerSaveCallbacks(void)
{
    s32 i;
    Racer *record;
    RacerFunc saved;

    for (i = 0; i < gNumRacers; i++) {
        record = &gRacers[i];
        gSavedPhysicsFuncs[i] = record->physicsFunc;
        saved = record->controlFunc;
        record->physicsFunc = 0;
        gSavedControlFns[i] = saved;
        record->controlFunc = 0;
    }
}
