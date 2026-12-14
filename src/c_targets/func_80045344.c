/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gObjFlagActive;

/* One bubble pass over the list after previous, walked as u32 words like its
   caller ObjSortAll (link at word 1, flags at word 5, keys at word 10): a
   movable node (flags & gObjFlagActive) whose key on axis is greater than its
   successor's swaps with it. One u32 value carries each link load and the
   flags word. The first two arguments are the working cursors; callers pass
   their current cursor values, which are overwritten before use. */
void ObjListBubblePass(u32 *current, u32 *next, u32 *previous, s32 axis)
{
    u32 value;
    s32 key, nextKey;

    value = previous[1];
    if (value == 0) return;
    current = (u32 *)(unsigned long)value;
    next = (u32 *)(unsigned long)current[1];
    if (next == 0) return;
again:
    key = current[10 + axis];
    nextKey = next[10 + axis];
    value = current[5];
    if (nextKey < key && (value & gObjFlagActive)) {
        previous[1] = (u32)(unsigned long)next;
        value = next[1];
        previous = next;
        next[1] = (u32)(unsigned long)current;
        next = (u32 *)(unsigned long)value;
        current[1] = value;
    } else {
        value = next[1];
        previous = current;
        current = next;
        next = (u32 *)(unsigned long)value;
    }
    if (value) goto again;
}
