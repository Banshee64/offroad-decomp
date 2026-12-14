/* kmc-flags: -g */
#include "offroad_object.h"

extern u32 gObjFlagActive;

/* One bubble pass over the list after previous (a sentinel; nodes linked by
   listNext, keyed by viewDepth[axis]), like its caller ObjSortAll: a
   movable node (flags & gObjFlagActive) whose key on axis is greater than its
   successor's swaps with it. One u32 value carries each link load and the
   flags word. The first two arguments are the working cursors; callers pass
   their current cursor values, which are overwritten before use. */
void ObjListBubblePass(SceneObject *current, SceneObject *next, SceneObject *previous, s32 axis)
{
    u32 value;
    s32 key, nextKey;

    value = (u32)previous->listNext;
    if (value == 0) return;
    current = (SceneObject *)value;
    next = current->listNext;
    if (next == 0) return;
again:
    key = current->viewDepth[axis];
    nextKey = next->viewDepth[axis];
    value = current->flags;
    if (nextKey < key && (value & gObjFlagActive)) {
        previous->listNext = next;
        value = (u32)next->listNext;
        previous = next;
        next->listNext = current;
        next = (SceneObject *)value;
        current->listNext = (SceneObject *)value;
    } else {
        value = (u32)next->listNext;
        previous = current;
        current = next;
        next = (SceneObject *)value;
    }
    if (value) goto again; /* a do-while loop allocates differently */
}
