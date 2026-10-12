#include "offroad_scheduler_matching.h"
extern u32 D_8007F95C, D_8007F964;
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif

void func_800454B4(u32 skip_mask, u32 *record, s32 axis)
{
    LOCAL(u32, value, "$7");
    LOCAL(u32 *, first, "$8");
    LOCAL(u32 *, second, "$9");
    LOCAL(u32, flags, "$11");
    LOCAL(u32, active_mask, "$10");
    LOCAL(u32, pointer_bit, "$3");
    LOCAL(u32, temporary, "$2");
    LOCAL(s32, a, "$7");
    s32 b;
#ifndef OFFROAD_HOST_TEST
    u32 frame[2];
#endif
again:
    value = record[1];
    record = (u32 *)(unsigned long)value;
    if (!value) goto done;
    flags = record[5];
    if (flags & skip_mask) goto again;
    value = record[2];
    KEEP(value);
    pointer_bit = 0x80000000U;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(pointer_bit) : "0"(pointer_bit));
#endif
    if ((s32)value >= 0) goto only_second;
    first = (u32 *)(unsigned long)value;
    value = first[5];
    active_mask = D_8007F95C;
    temporary = value & active_mask;
    KEEP(temporary);
    if (temporary) goto first_active;
    temporary = D_8007F964;
    value = first[6] >> 16;
    if (flags & temporary) record[2] = value;
    value = record[4];
    temporary = value & pointer_bit;
    KEEP(temporary);
    first = (u32 *)(unsigned long)value;
    if (!temporary) goto deactivate;
    value = first[5];
    temporary = value & D_8007F95C;
    KEEP(temporary);
    if (temporary) goto link_first;
    temporary = record[5];
    pointer_bit = D_8007F964;
    value = first[6] >> 16;
    if (temporary & pointer_bit) record[4] = value;
deactivate:
    temporary = D_8007F95C;
    value = record[5];
    value &= ~temporary;
    record[5] = value;
    goto again;
first_active:
    value = record[4];
    temporary = value & pointer_bit;
    KEEP(temporary);
    second = (u32 *)(unsigned long)value;
    if (!temporary) goto link_first;
    value = second[5];
    temporary = value & active_mask;
    KEEP(temporary);
    if (temporary) goto choose;
    temporary = D_8007F964;
    value = second[6] >> 16;
    if (flags & temporary) record[4] = value;
link_first:
    value = first[0];
    temporary = D_8007F95C;
    record[0] = value;
    first[0] = (u32)(unsigned long)record;
    value = record[5];
    value |= temporary;
    record[5] = value;
    goto again;
only_second:
    value = record[4];
    temporary = value & pointer_bit;
    KEEP(temporary);
    first = (u32 *)(unsigned long)value;
    if (!temporary) goto deactivate;
    value = first[5];
    temporary = value & D_8007F95C;
    KEEP(temporary);
    if (temporary) goto link_first;
    temporary = flags & D_8007F964;
    KEEP(temporary);
    if (!temporary) goto deactivate;
    value = first[6] >> 16;
    record[4] = value;
    goto deactivate;
choose:
    a = (s32)first[10 + axis];
    b = (s32)second[10 + axis];
    if (b >= a) goto link_first;
    record[4] = (u32)(unsigned long)first;
    first = second;
    record[2] = (u32)(unsigned long)first;
    goto link_first;
done:
#ifndef OFFROAD_HOST_TEST
    /* Preserve the retail leaf's otherwise unused eight-byte frame. */
    __asm__ volatile("" : "=m"(frame));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
