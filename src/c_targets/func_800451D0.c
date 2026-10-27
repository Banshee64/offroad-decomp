/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 *D_8012C270, *D_8007F848;
extern u32 D_8007F830, D_8009599C, D_8015E5B4;
extern u32 D_80095988[], D_801067B8[], D_800970B0[];
extern void func_80045344(u32 *, u32 *, u32 *, s32);
extern void func_80045650(s32), func_800453FC(s32), func_800453D0(s32);
extern void func_80045454(s32), func_80045428(s32), func_80045480(s32);

/* Bubble-sort the list behind the D_8007F848 sentinel by descending key on
   axis (stopping early if D_8007F830 is cleared), refresh every node's backup
   link, then run one bubble pass over the active list and over D_800970B0 and,
   unless D_8015E5B4 is set, the per-axis follow-up passes. The first two
   arguments of func_80045344 are its working registers, so the current
   cursor values are passed through unchanged. */
void func_800451D0(s32 axis)
{
    u32 *previous;
    u32 *current, *next, *head;
    u32 value;
    s32 changed;
    s32 b;

    D_8007F830 = 1;
restart:
    previous = D_8007F848;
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
        if (!D_8007F830) goto sorted;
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
sorted:
    previous = D_8012C270;
    do {
        value = previous[0];
        previous[3] = value;
        previous = (u32 *)(unsigned long)value;
    } while (value);
    value = D_8009599C;
    previous = value ? D_801067B8 : D_80095988;
    func_80045344(next, current, previous, axis);
    func_80045344(next, current, D_800970B0, axis);
    value = D_8015E5B4;
    if (!value) {
        func_80045650(axis);
        func_800453FC(axis);
        func_800453D0(axis);
        func_80045454(axis);
        func_80045428(axis);
        func_80045480(axis);
    }
}
