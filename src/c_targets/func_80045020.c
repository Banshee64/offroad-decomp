/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_8007F898, D_8007F894;
extern u32 D_801020B0, D_8012C270, D_8007F95C;
extern s32 func_8004CCA4(u32 *, s32);

/* Walk the list behind D_801020B0 and move every node whose signed distance
   on axis (func_8004CCA4), widened by its radius (word 21 points at a float),
   falls inside [D_8007F898, D_8007F894] to the front of D_8012C270, setting
   the D_8007F95C flag in word 5 and the backup link in word 3. Returns the
   number of nodes moved. Written with labels like its siblings: the list
   test appears at the restart and after each move (jump2 cross-jumps the two
   copies), and one u32 value carries the link words and the distance. */
s32 func_80045020(s32 axis)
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
    previous = &D_801020B0;
    low = D_8007F898;
    destination = &D_8012C270;
again:
    value = *previous;
    if (value) goto visit;
    return moved;
visit:
    record = (u32 *)(unsigned long)value;
    value = func_8004CCA4(record, axis);
    radius = *(float *)(unsigned long)record[21];
    if ((s32)value < 0) {
        value += radius;
        if ((s32)value >= low) goto insert;
skip:
        previous = record;
        goto again;
    }
    value -= radius;
    if (D_8007F894 < (s32)value) goto skip;
insert:
    value = record[5];
    head = *destination;
    value |= D_8007F95C;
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
