/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"

extern s32 gObjFreeLowWater;
extern s32 ListCount(void **node);

/* Retain the lowest observed count for the shared linked-list head. */
void ObjTrackFreeLow(void)
{
    s32 count = ListCount((void **)gObjFreeList); /* each object's first word links the list */

    if (count < gObjFreeLowWater) {
        gObjFreeLowWater = count;
    }
}
