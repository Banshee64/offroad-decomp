/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjActiveList;

/* Walk the records after previous (link in word 1) and resolve the packed IDs
   in words 2 and 4 to active objects (searching count of them). Records whose
   word 2 now holds a pointer (bit 31 set) move to destination's list. The
   window span is unused. */
void ObjChildrenResolve(u32 *previous, u32 *destination, s32 count, s32 unused_span)
{
    u32 *record;
    u32 *object;
    u32 value;
    s32 remaining;
    u32 original;
    u32 sign;
    u32 pointer_bit;
    u32 next;
    (void)unused_span;
    if (!previous[1]) goto done;
    pointer_bit = 0x80000000U;
again:
    record = (u32 *)(unsigned long)previous[1];
    value = record[2];
    original = value;
    value <<= 16;
    sign = original >> 31;
    sign ^= 1;
    original = original != 0;
    sign &= original;
    value |= 0x8000;
    if (sign) {
        object = &gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (u32 *)(unsigned long)object[0];
            if (object[6] == value) goto first_found;
        }
    }
second:
    value = record[4];
    original = value;
    value <<= 16;
    sign = original >> 31;
    sign ^= 1;
    original = original != 0;
    sign &= original;
    value |= 0x8000;
    if (sign) {
        object = &gObjActiveList;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (u32 *)(unsigned long)object[0];
            if (object[6] == value) {
                record[4] = (u32)(unsigned long)object;
                break;
            }
        }
        if (remaining >= 0) goto resolved;
        previous = record;
        goto check;
    }
    goto resolved;
first_found:
    record[2] = (u32)(unsigned long)object;
    goto second;
resolved:
    value = record[2];
    sign = value & pointer_bit;
    if (sign) goto transfer;
    previous = record;
    goto check;
transfer:
    value = record[1];
    next = destination[1];
    previous[1] = value;
    record[1] = next;
    destination[1] = (u32)(unsigned long)record;
check:
    if (previous[1]) goto again;
done:
}
