#include "offroad_scheduler_matching.h"
extern u32 D_800970B0[], D_8007F994, D_8007F95C, D_8007F964;
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif

void func_80045650(s32 axis)
{
    LOCAL(u32 *, record, "$6") = D_800970B0;
    LOCAL(u32, select_mask, "$9") = D_8007F994;
    LOCAL(u32, value, "$5");
    LOCAL(u32 *, first, "$7");
    LOCAL(u32 *, second, "$8");
    LOCAL(u32, active_mask, "$3");
    LOCAL(u32, pointer_bit, "$8");
    LOCAL(u32, temporary, "$2");
    LOCAL(s32, a, "$5");
    s32 b;
#ifndef OFFROAD_HOST_TEST
    u32 frame[2];
#endif
again:
    value = record[1];
    if (!value) goto done;
    temporary = ((u32 *)(unsigned long)value)[5];
    temporary = select_mask & temporary;
    record = (u32 *)(unsigned long)value;
    if (!temporary) goto again;
    value = ((u32 *)(unsigned long)value)[2];
    KEEP(value);
    pointer_bit = 0x80000000U;
    KEEP(pointer_bit);
    if ((s32)value >= 0) goto only_second;
    first = (u32 *)(unsigned long)value;
    value = ((u32 *)(unsigned long)value)[5];
    active_mask = D_8007F95C;
    temporary = value & active_mask;
    KEEP(temporary);
    if (temporary) goto first_active;
    temporary = record[5];
    active_mask = D_8007F964;
    value = first[6] >> 16;
    if (temporary & active_mask) record[2] = value;
    value = record[4];
    temporary = value & pointer_bit;
    KEEP(temporary);
    first = (u32 *)(unsigned long)value;
    if (!temporary) goto deactivate;
    value = ((u32 *)(unsigned long)value)[5];
    temporary = value & D_8007F95C;
    KEEP(temporary);
    if (temporary) goto link_first;
    active_mask = record[5];
    temporary = D_8007F964;
    value = first[6] >> 16;
    if (active_mask & temporary) record[4] = value;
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
    value = ((u32 *)(unsigned long)value)[5];
    temporary = value & active_mask;
    KEEP(temporary);
    if (temporary) goto choose;
    active_mask = record[5];
    temporary = D_8007F964;
    value = second[6] >> 16;
    if (active_mask & temporary) record[4] = value;
link_first:
    value = first[0];
    temporary = D_8007F95C;
    record[0] = value;
    first[0] = (u32)(unsigned long)record;
    value = record[5];
    value |= temporary;
    record[5] = value;
    goto again;
choose:
    a = (s32)first[10 + axis];
    b = (s32)second[10 + axis];
    if (b >= a) goto link_first;
    record[4] = (u32)(unsigned long)first;
    /* Retail selects the record itself here, unlike the neighboring routine. */
    first = record;
    record[2] = (u32)(unsigned long)second;
    goto link_first;
only_second:
    value = record[4];
    temporary = value & pointer_bit;
    KEEP(temporary);
    first = (u32 *)(unsigned long)value;
    if (!temporary) goto deactivate;
    value = ((u32 *)(unsigned long)value)[5];
    temporary = value & D_8007F95C;
    KEEP(temporary);
    if (temporary) goto link_first;
    value = record[5];
    temporary = value & D_8007F964;
    KEEP(temporary);
    if (!temporary) goto deactivate;
    value = first[6] >> 16;
    record[4] = value;
    goto deactivate;
done:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(frame));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
