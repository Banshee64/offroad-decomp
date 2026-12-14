/* kmc-flags: -g */
#include "offroad_object.h"

extern SceneObject *gObjActiveList;

/* Bubble-sort the list behind gObjActiveList by descending viewDepth[axis],
   like the twin ObjSortAll (one u32 value carries the next links, hence the
   casts), then refresh every node's backup link. The retail routine
   reads the head node before testing it. All three loops are goto loops. */
void ObjSortActive(s32 axis)
{
    SceneObject *previous;
    SceneObject *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

restart:
    previous = (SceneObject *)&gObjActiveList;
    value = (u32)previous->next;
    head = (SceneObject *)value;
    current = (SceneObject *)value;
    value = (u32)((SceneObject *)value)->next;
    changed = 0;
    next = (SceneObject *)value;
    if (head == 0) return;
    if (value) {
again:
        value = current->viewDepth[axis];
        nextKey = next->viewDepth[axis];
        if ((s32)value < nextKey) {
            previous->next = next;
            value = (u32)next->next;
            changed = 1;
            previous = next;
            next->next = current;
            next = (SceneObject *)value;
            current->next = (SceneObject *)value;
            if (value) goto again;
            goto restart;
        }
        previous = current;
        value = (u32)next->next;
        current = next;
        next = (SceneObject *)value;
        if (value) goto again;
        if (changed) goto restart;
    }
    previous = gObjActiveList;
backup:
    value = (u32)previous->next;
    previous->link = (SceneObject *)value;
    previous = (SceneObject *)value;
    if (value) goto backup;
}
