/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 *D_8012C270;

/* Bubble-sort the list behind D_8012C270 by descending key on axis, walked
   as u32 words like the twin func_800451D0 (next at word 0, backup at word 3,
   keys at word 10), then refresh every node's backup link. The retail routine
   reads the head node before testing it. All three loops are goto loops. */
void func_80045124(s32 axis)
{
    u32 *previous;
    u32 *current, *next, *head;
    u32 value;
    s32 changed;
    s32 b;

restart:
    previous = (u32 *)&D_8012C270;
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
        b = next[10 + axis];
        if ((s32)value < b) {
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
    previous = D_8012C270;
backup:
    value = previous[0];
    previous[3] = value;
    previous = (u32 *)(unsigned long)value;
    if (value) goto backup;
}
