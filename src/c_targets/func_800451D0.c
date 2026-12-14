/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 *gObjActiveList, *gObjActiveSentinel;
extern u32 gObjSortEnabled, gFrameParity, gScreenBlanked;
extern u32 gObjList2000[], gPickupList[], gObjChildLinked[];
extern void ObjListBubblePass(u32 *, u32 *, u32 *, s32);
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
    u32 *previous;
    u32 *current, *next, *head;
    u32 value;
    s32 changed;
    s32 nextKey;

    gObjSortEnabled = 1;
restart:
    previous = gObjActiveSentinel;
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
        if (!gObjSortEnabled) goto sorted;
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
sorted:
    previous = gObjActiveList;
    do {
        value = previous[0];
        previous[3] = value;
        previous = (u32 *)(unsigned long)value;
    } while (value);
    value = gFrameParity;
    previous = value ? gPickupList : gObjList2000;
    ObjListBubblePass(next, current, previous, axis);
    ObjListBubblePass(next, current, gObjChildLinked, axis);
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
