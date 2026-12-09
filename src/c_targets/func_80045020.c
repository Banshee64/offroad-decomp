/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gObjActivateNear, gObjActivateFar;
extern u32 gObjDormantHead, gObjActiveList, gObjFlagActive;
extern s32 ObjViewDistSq(u32 *, s32);

/* Walk the list behind gObjDormantHead and move every node whose signed distance
   on axis (ObjViewDistSq), widened by its radius (word 21 points at a float),
   falls inside [gObjActivateNear, gObjActivateFar] to the front of gObjActiveList, setting
   the gObjFlagActive flag in word 5 and the backup link in word 3. Returns the
   number of nodes moved. Written with labels like its siblings: the list
   test appears at the restart and after each move (jump2 cross-jumps the two
   copies), and one u32 value carries the link words and the distance. */
s32 ObjActivateInside(s32 axis)
{
    s32 low;
    s32 moved;
    u32 *previous;
    u32 *destination;
    u32 *record;
    u32 head;
    u32 value;
    s32 radius;

    moved = 0;
    previous = &gObjDormantHead;
    low = gObjActivateNear;
    destination = &gObjActiveList;
again:
    value = *previous;
    if (value) goto visit;
    return moved;
visit:
    record = (u32 *)(unsigned long)value;
    value = ObjViewDistSq(record, axis);
    radius = *(float *)(unsigned long)record[21];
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
    value = record[5];
    head = *destination;
    value |= gObjFlagActive;
    record[5] = value;
    value = record[0];
    moved++;
    record[3] = head;
    *previous = value;
    record[0] = head;
    *destination = (u32)(unsigned long)record;
    if (value) goto visit;
    return moved;
}
