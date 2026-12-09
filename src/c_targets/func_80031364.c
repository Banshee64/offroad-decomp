/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gNumRacers;
extern u32 gRacers[], gSavedPhysicsFuncs[], gSavedControlFns[];

/* Saves each racer's physics and control callbacks into gSavedPhysicsFuncs/gSavedControlFns and clears them. */
void RacerSaveCallbacks(void)
{
    s32 i;
    u32 *record;
    u32 saved;

    for (i = 0; i < gNumRacers; i++) {
        record = &gRacers[i * 189];
        gSavedPhysicsFuncs[i] = record[5];
        saved = record[6];
        record[5] = 0;
        gSavedControlFns[i] = saved;
        record[6] = 0;
    }
}
