#include "offroad_dma_matching.h"
extern void func_8004C4AC(u32);
void func_80040A78(u32 *model)
{
    DMA_LOCAL(u32 *, record, "$16") = model;
    DMA_LOCAL(u32, detached, "$17") = record[19];
    s32 i;
    record[0] &= 0xFDFFFFFF;
    func_8004C4AC(detached);
    i = 0;
    record[19] = 0;
    do {
        if (record[0x16C / 4] == detached) {
            record[0x16C / 4] = 0;
            record[0x178 / 4] = (u32)-1;
        }
        i++;
        record += 26;
    } while (i < 4);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
