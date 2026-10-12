#include "offroad_dma_matching.h"
extern s32 D_80101B1C;
extern u32 D_80103BF0[], D_80090440[], D_80101F30[];
void func_80031364(void)
{
    DMA_LOCAL(s32, count, "$7") = D_80101B1C;
    DMA_LOCAL(s32, i, "$4") = 0;
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    if (count > 0) {
        DMA_LOCAL(u32 *, second, "$6") = D_80101F30;
        DMA_LOCAL(u32 *, first, "$5") = D_80090440;
        DMA_LOCAL(u32 *, record, "$3") = D_80103BF0;
        do {
            u32 saved;
            *first++ = record[5];
            saved = record[6];
            record[5] = 0;
            *second++ = saved;
            record[6] = 0;
            i++;
            record += 189;
        } while (i < count);
    }
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
