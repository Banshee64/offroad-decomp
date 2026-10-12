#include "offroad_types.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#define LIST_REG(type, name, reg) register type name __asm__(reg)
#else
#define LIST_REG(type, name, reg) type name
#endif
extern u32 D_800970B0[], D_8010223C[];

void func_80044EF0(void)
{
    LIST_REG(u32 *, previous, "$5") = D_800970B0;
    LIST_REG(u32 *, destination, "$7") = D_8010223C;
    LIST_REG(u32 *, record, "$4");
    u32 first, second, next, head;
    while (previous[1] != 0) {
        record = (u32 *)(unsigned long)previous[1];
        first = record[2];
        second = record[4];
        __asm__("" : : "r"(first), "r"(second));
        if ((first & 0x80000000U) || (second & 0x80000000U)) {
            previous = record;
        } else {
            next = record[1];
            head = destination[1];
            previous[1] = next;
            record[1] = head;
            destination[1] = (u32)(unsigned long)record;
        }
    }
}
#undef LIST_REG
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
