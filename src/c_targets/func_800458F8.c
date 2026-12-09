/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern void **gObjFreeList;
extern s32 gObjFreeLowWater;
extern s32 ListCount(void **node);

/* Retain the lowest observed count for the shared linked-list head. */
void ObjTrackFreeLow(void)
{
    s32 count = ListCount(gObjFreeList);

    if (count < gObjFreeLowWater) {
        gObjFreeLowWater = count;
    }
}
