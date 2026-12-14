/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 *gObjActiveList;

/* Bubble-sort the list behind gObjActiveList by descending key on axis, walked
   as u32 words like the twin ObjSortAll (next at word 0, backup at word 3,
   keys at word 10), then refresh every node's backup link. The retail routine
   reads the head node before testing it. All three loops are goto loops. */
void ObjSortActive(s32 axis)
{
    u32 *previous;
    u32 *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

restart:
    previous = (u32 *)&gObjActiveList;
    value = previous[0];
    head = (u32 *)(unsigned long)value;
    current = (u32 *)(unsigned long)value;
    value = ((u32 *)(unsigned long)value)[0];
    changed = 0;
    next = (u32 *)(unsigned long)value;
    if (head == 0) return;
    if (value) {
again:
        value = current[10 + axis];
        nextKey = next[10 + axis];
        if ((s32)value < nextKey) {
            previous[0] = (u32)(unsigned long)next;
            value = next[0];
            changed = 1;
            previous = next;
            next[0] = (u32)(unsigned long)current;
            next = (u32 *)(unsigned long)value;
            current[0] = value;
            if (value) goto again;
            goto restart;
        }
        previous = current;
        value = next[0];
        current = next;
        next = (u32 *)(unsigned long)value;
        if (value) goto again;
        if (changed) goto restart;
    }
    previous = gObjActiveList;
backup:
    value = previous[0];
    previous[3] = value;
    previous = (u32 *)(unsigned long)value;
    if (value) goto backup;
}
