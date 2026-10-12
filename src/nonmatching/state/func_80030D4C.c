#include "offroad_dma_matching.h"
void func_80030D4C(char *destination,char *source)
{
    s32 check;
    unsigned char value;
#ifndef OFFROAD_HOST_TEST
    u32 reserved[3];
#endif
    while(*destination) destination++;
    goto test;
copy:
    *destination++=value;
test:
    check=*(signed char *)source;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(check));
#endif
    value=*(volatile unsigned char *)source++;
    if(check) goto copy;
    *destination=0;
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
