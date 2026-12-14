/* kmc-flags: -g */
#include "offroad_object.h"

extern SceneObject *gObjActiveList, *gObjActiveSentinel;
extern u32 gObjSortEnabled, gFrameParity, gScreenBlanked;
extern u32 gObjList2000[], gPickupList[], gObjChildLinked[];
extern void ObjListBubblePass(SceneObject *, SceneObject *, SceneObject *, s32);
extern void ObjRelinkChildrenSel(s32), ObjRelinkList2000(s32), ObjRelinkList4000(s32);
extern void ObjRelinkPickups(s32), ObjRelinkList1000(s32), ObjRelinkChildren(s32);

/* Bubble-sort the list behind the gObjActiveSentinel sentinel by descending key on
   axis (stopping early if gObjSortEnabled is cleared), refresh every node's backup
   link, then run one bubble pass over the active list and over gObjChildLinked and,
   unless gScreenBlanked is set, the per-axis follow-up passes. The first two
   arguments of ObjListBubblePass are its working registers, so the current
   cursor values are passed through unchanged. */
void ObjSortAll(s32 axis)
{
    SceneObject *previous;
    SceneObject *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

    gObjSortEnabled = 1;
restart:
    previous = gObjActiveSentinel;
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
        if (!gObjSortEnabled) goto sorted;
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
sorted:
    previous = gObjActiveList;
    do {
        value = (u32)previous->next;
        previous->link = (SceneObject *)value;
        previous = (SceneObject *)value;
    } while (value);
    value = gFrameParity;
    previous = value ? (SceneObject *)gPickupList : (SceneObject *)gObjList2000;
    ObjListBubblePass(next, current, previous, axis);
    ObjListBubblePass(next, current, (SceneObject *)gObjChildLinked, axis);
    value = gScreenBlanked;
    if (!value) {
        ObjRelinkChildrenSel(axis);
        ObjRelinkList2000(axis);
        ObjRelinkList4000(axis);
        ObjRelinkPickups(axis);
        ObjRelinkList1000(axis);
        ObjRelinkChildren(axis);
    }
}
