/* kmc-flags: -g */
#include "offroad_types.h"
/* Reset the eight track objects: phase i % 4 in word 6, table value in word 7. */
extern u32 *gRacerObjs[], gDefaultRacerTrucks[], gTruckPickMap[];
extern void VehObjReset(u32 *);
void RacerObjsResetDefault(void)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        u32 *object = gRacerObjs[i];
        u32 mode;
        VehObjReset(object);
        mode = ((i % 4) << 16) | 0x2000;
        object[7] = gDefaultRacerTrucks[i];
        object[6] = mode;
        gTruckPickMap[i] = i;
    }
}
