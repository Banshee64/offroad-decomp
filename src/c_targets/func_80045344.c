/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_8007F95C;

/* One bubble pass over the list after previous, walked as u32 words like its
   caller func_800451D0 (link at word 1, flags at word 5, keys at word 10): a
   movable node (flags & D_8007F95C) whose key on axis is greater than its
   successor's swaps with it. One u32 value carries each link load and the
   flags word. The first two arguments are the working cursors; callers pass
   their current cursor values, which are overwritten before use. */
void func_80045344(u32 *current, u32 *next, u32 *previous, s32 axis)
{
    u32 value;
    s32 a, b;

    value = previous[1];
    if (value == 0) return;
    current = (u32 *)(unsigned long)value;
    next = (u32 *)(unsigned long)current[1];
    if (next == 0) return;
again:
    a = current[10 + axis];
    b = next[10 + axis];
    value = current[5];
    if (b < a && (value & D_8007F95C)) {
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
