/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gNumRacers;
extern u32 gRacers[], gObjFlagCameraSettled;
extern u32 *gRacerObjs[];
extern void ObjAdd(u32 *);

/* Resets every racer: clears its object state and the four lap-split slots. */
void RacerResetAll(void)
{
    s32 i;
    u32 *record;
    u32 *object;

    for (i = 0; i < gNumRacers; i++) {
        object = gRacerObjs[i];
        record = &gRacers[i * 189];
        object[2] = 0;
        object[8] = 0;
        object[5] &= ~gObjFlagCameraSettled;
        record[0x178 / 4] = -1;
        record[0x16C / 4] = 0; record[0x170 / 4] = 0;
        record[0x1E0 / 4] = -1;
        record[0x1D4 / 4] = 0; record[0x1D8 / 4] = 0;
        record[0x248 / 4] = -1;
        record[0x23C / 4] = 0; record[0x240 / 4] = 0;
        record[0x2B0 / 4] = -1;
        record[0x2A4 / 4] = 0; record[0x2A8 / 4] = 0;
        record[0] = 0;
        ObjAdd(object);
    }
}
