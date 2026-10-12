#include "offroad_dma_matching.h"
extern u32 * volatile D_800928E4;
extern volatile u32 D_80106720, D_80096A34;
extern volatile u16 D_80102208;
extern u32 func_800041AC(u32 *, u32);
u32 *func_8003BDAC(u32 *object, u32 *owner, u32 flags)
{
    u32 *entry = D_800928E4;
    DMA_LOCAL(u32, head, "$4") = D_80106720;
    DMA_LOCAL(u32, count, "$2") = D_80096A34;
    DMA_LOCAL(u32, serial, "$3") = D_80102208;
    DMA_LOCAL(u32, next, "$7") = entry[0];
    DMA_LOCAL(u32, argument, "$5");
    DMA_LOCAL(u32, next_serial, "$2");
    SCHEDULER_RESULT(u32 *, result);
    DMA_KEEP(next);
    flags |= 0x1000;
    count++;
    DMA_KEEP(count);
    D_80096A34 = count;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "memory");
#endif
    next_serial=serial+1;
    serial<<=16;
    DMA_KEEP(serial);
    entry[0] = head;
    entry[1] = (u32)(unsigned long)object;
    argument=object[21];
    D_80106720 = (u32)(unsigned long)entry;
    D_80102208 = next_serial;
    object[6] = serial | flags;
    object[15] = 0;
    object[17] = 0;
    D_800928E4 = (u32 *)(unsigned long)next;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "$4");
#endif
    object[22] = func_800041AC(object, argument);
    object[2] = (u32)(unsigned long)owner;
    object[10] = owner[10];
    {
        DMA_LOCAL(u32, last, "$3");
        last = owner[11];
        result = entry;
        DMA_KEEP(result);
        object[11] = last;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
