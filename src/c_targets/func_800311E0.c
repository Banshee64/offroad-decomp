/* kmc-flags: -g */
#include "offroad_types.h"
/* Reset the eight racer objects (VehObjReset): word 6 = 0x2000 | (i % 4) << 16,
   word 7 = gDefaultRacerTrucks[i]; gTruckPickMap becomes the identity. */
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
