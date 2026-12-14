/* kmc-flags: -g */
#include "offroad_scene.h"
/* Reset the eight racer body objects (VehObjReset): tag = 0x2000 | (i % 4) << 16,
   kind = gDefaultRacerTrucks[i]; gTruckPickMap becomes the identity. */
extern RacerBody *gRacerObjs[];
extern u32 gDefaultRacerTrucks[], gTruckPickMap[];
extern void VehObjReset(RacerBody *);
void RacerObjsResetDefault(void)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        RacerBody *object = gRacerObjs[i];
        u32 mode;
        VehObjReset(object);
        mode = ((i % 4) << 16) | 0x2000;
        object->kind = gDefaultRacerTrucks[i];
        object->tag = mode;
        gTruckPickMap[i] = i;
    }
}
