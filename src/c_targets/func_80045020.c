/* kmc-flags: -g */
#include "offroad_object.h"

extern s32 gObjActivateNear, gObjActivateFar;
extern u32 gObjDormantHead, gObjActiveList, gObjFlagActive;
extern s32 ObjViewDistSq(SceneObject *, s32);

/* Walk the list behind gObjDormantHead and move every node whose signed distance
   on axis (ObjViewDistSq), widened by its model's radius,
   falls inside [gObjActivateNear, gObjActivateFar] to the front of gObjActiveList, setting
   gObjFlagActive in its flags and the backup link in link. Returns the
   number of nodes moved. Written with labels like its siblings: the list
   test appears at the restart and after each move (jump2 cross-jumps the two
   copies), and one u32 value carries the link words and the distance. */
s32 ObjActivateInside(s32 axis)
{
    s32 low;
    s32 moved;
    SceneObject *previous;
    SceneObject *destination;
    SceneObject *record;
    SceneObject *head;
    u32 value;
    s32 radius;

    moved = 0;
    previous = (SceneObject *)&gObjDormantHead;
    low = gObjActivateNear;
    destination = (SceneObject *)&gObjActiveList;
again:
    value = (u32)previous->next;
    if (value) goto visit;
    return moved;
visit:
    record = (SceneObject *)value;
    value = ObjViewDistSq(record, axis);
    radius = record->model->radius;
    if ((s32)value < 0) {
        value += radius;
        if ((s32)value >= low) goto insert;
skip:
        previous = record;
        goto again;
    }
    value -= radius;
    if (gObjActivateFar < (s32)value) goto skip;
insert:
    value = record->flags;
    head = destination->next;
    value |= gObjFlagActive;
    record->flags = value;
    value = (u32)record->next;
    moved++;
    record->link = head;
    previous->next = (SceneObject *)value;
    record->next = head;
    destination->next = record;
    if (value) goto visit;
    return moved;
}
