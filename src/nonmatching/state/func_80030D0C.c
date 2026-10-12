#include "offroad_dma_matching.h"
void func_80030D0C(char *destination,char *source,u32 count)
{
    DMA_LOCAL(u32, left, "$7")=count;
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    while(left--) {
        s32 value=*(signed char *)source++;
        DMA_LOCAL(char, byte, "$3");
        DMA_KEEP(value);
        byte=value;
        if(!value) break;
        *destination++=byte;
    }
    *destination=0;
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
