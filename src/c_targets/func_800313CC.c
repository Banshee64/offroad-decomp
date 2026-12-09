/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gNumRacers;
extern u32 gSavedPhysicsFuncs[], gSavedControlFns[];
extern u32 gRacers[];
void RacerRestoreCallbacks(void)
{
    s32 i;
    u32 *rec;
    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i * 189];
        rec[5] = gSavedPhysicsFuncs[i];
        rec[6] = gSavedControlFns[i];
    }
}
