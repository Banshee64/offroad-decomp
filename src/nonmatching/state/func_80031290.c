#include "offroad_dma_matching.h"
extern s32 D_80101B1C;
extern u32 D_80103BF0[], D_8007F974;
extern u32 *D_80096A50[];
extern void func_80044894(u32 *);
void func_80031290(void)
{
    DMA_LOCAL(s32, i, "$17") = 0;
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    if (D_80101B1C > 0) {
      DMA_LOCAL(u32, sentinel, "$19") = (u32)-1;
      DMA_LOCAL(u32 *, record, "$16") = D_80103BF0;
      DMA_LOCAL(u32 **, objects, "$18") = D_80096A50;
      DMA_KEEP(sentinel);
      do {
        u32 *object = *objects;
        DMA_LOCAL(u32, mask, "$2") = D_8007F974;
        DMA_LOCAL(u32, flags, "$3") = object[5];
#ifndef OFFROAD_HOST_TEST
        __asm__("" : "=r"(objects) : "0"(objects), "r"(flags));
#endif
        objects++;
        DMA_KEEP(record);
        mask = ~mask;
        object[2] = 0;
        object[8] = 0;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(flags) : "0"(flags), "r"(mask) : "memory");
#endif
        flags &= mask;
        object[5] = flags;
        record[0x178 / 4] = sentinel;
        record[0x16C / 4] = 0; record[0x170 / 4] = 0;
        record[0x1E0 / 4] = sentinel;
        record[0x1D4 / 4] = 0; record[0x1D8 / 4] = 0;
        record[0x248 / 4] = sentinel;
        record[0x23C / 4] = 0; record[0x240 / 4] = 0;
        record[0x2B0 / 4] = sentinel;
        record[0x2A4 / 4] = 0; record[0x2A8 / 4] = 0;
        record[0] = 0;
        func_80044894(object);
        DMA_KEEP(i);
        i++;
        record += 189;
      } while (i < D_80101B1C);
    }
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
