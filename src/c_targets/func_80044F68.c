/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gObjActiveSentinel, *gObjDormantSentinel;
extern s32 gObjDeactivateFar, gObjDeactivateNear;
extern u32 gObjFlagActive;

/* Walk the active list and move every object whose coordinate on axis
   (word 10 + axis), widened by its radius (word 21 points at a float), lies
   outside gObjDeactivateNear..gObjDeactivateFar to the dormant list, clearing
   gObjFlagActive (the previous node gets the link in words 0 and 3). */
void ObjDeactivateOutside(s32 axis)
{
    u32 *previous = gObjActiveSentinel;
    u32 *destination = gObjDormantSentinel;
    s32 high = gObjDeactivateFar;
    u32 *record;
    u32 value;
    s32 radius;
    float *radius_data;
    u32 temporary;
    u32 *key;
    u32 next;
again:
    value = previous[0];
    if (!value) goto done;
visit:
    record = (u32 *)(unsigned long)value;
    radius_data = (float *)(unsigned long)record[21];
    key = (u32 *)((unsigned long)((u32)axis << 2) + (unsigned long)record);
    radius = (s32)*radius_data;
    value = key[10];
    if ((s32)value >= 0) {
        value -= (u32)radius;
        temporary = high < (s32)value;
        if (temporary) goto remove;
        previous = record;
        goto again;
    }
    value += (u32)radius;
    if (gObjDeactivateNear < (s32)value) {
        previous = record;
        goto again;
    }
remove:
    temporary = gObjFlagActive;
    value = record[5];
    next = destination[0];
    value &= ~temporary;
    record[5] = value;
    value = record[0];
    previous[3] = value;
    previous[0] = value;
    record[0] = next;
    destination[0] = (u32)(unsigned long)record;
    if (value) goto visit;
done:
}
