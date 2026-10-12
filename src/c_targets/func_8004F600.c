#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 *volatile D_80103894;
extern volatile s32 D_801001E8;
extern volatile u32 D_80103AE0;
extern u32 D_80105EB0[][5];
extern volatile s32 D_80096998;
extern void func_8004FE60(void);
void func_8004F600(void)
{
    u32 *cursor = D_80103894;
    SCHEDULER_RESULT(unsigned long, temporary);
#ifdef OFFROAD_HOST_TEST
    u32 length;
    s32 slot, target;
    u32 count, base;
#else
    register u32 length __asm__("$3");
    register s32 slot __asm__("$5"), target __asm__("$6");
    register u32 count __asm__("$4"), base __asm__("$7");
#endif
    slot = D_801001E8;
    count = D_80103AE0;
    target = D_801001E8;
    cursor[0] = 0xe9000000;
    cursor[2] = 0xb8000000;
    cursor[1] = 0;
    cursor[3] = 0;
    base = D_80105EB0[slot][0];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(base) : "0"(base) : "memory");
#endif
    slot = D_801001E8;
    count++;
    temporary = (unsigned long)(cursor + 2);
    cursor += 4;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(temporary), "=r"(cursor) : "0"(temporary), "1"(cursor));
#endif
    D_80103894 = (u32 *)temporary;
    temporary = (unsigned long)-1;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(temporary) : "0"(temporary) : "memory");
#endif
    D_80103AE0 = count;
    D_80103894 = cursor;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(cursor) : "0"(cursor) : "memory");
#endif
    length = (u32)((unsigned long)cursor - base);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(length) : "0"(length));
#endif
    D_80096998 = slot;
    D_801001E8 = (s32)temporary;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    D_80105EB0[target][2] = length;
    func_8004FE60();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
