#include "offroad_dma_matching.h"
extern u32 D_8006E190[], D_8006E194[], D_8006E198[], D_8006E19C[];
extern u32 *D_80096A50[], D_8006D9E8[];
extern void func_80044410(void), func_80040E60(void), func_80040E84(u32);
extern u32 *func_80044598(u32);
extern u32 func_80040DE8(u32, u32 *);
void func_80031054(u32 *ids, s32 count)
{
    DMA_LOCAL(u32 *, initial, "$16") = ids;
    DMA_LOCAL(s32, total, "$22") = count;
    DMA_LOCAL(s32, i, "$18");
    DMA_LOCAL(u32 *, cursor, "$20");
    DMA_LOCAL(u32 **, objects, "$21");
    DMA_LOCAL(u32 *, cache, "$23");
    DMA_LOCAL(u32, id, "$19");
    DMA_LOCAL(u32, offset, "$16");
    DMA_LOCAL(u32 *, object, "$17");
    s32 clear;
#ifndef OFFROAD_HOST_TEST
    u32 reserved[3];
#endif
    for (clear=0xB0; clear>=0; clear-=16)
        *(u32 *)((unsigned long)D_8006E19C + clear) = 0;
    i=0;
    func_80044410();
    func_80040E60();
    if (total>0) {
        cache=D_8006E19C;
        objects=D_80096A50;
        cursor=initial;
        do {
            DMA_LOCAL(u32, argument, "$4");
            DMA_LOCAL(u32, cached, "$3");
            id=*cursor;
            func_80040E84(id);
            offset=id*16;
            argument=*(u32 *)(offset+(unsigned long)D_8006E190);
            DMA_KEEP(argument); DMA_NOP();
            object=func_80044598(argument);
            if (!*(u32 *)(offset+(unsigned long)D_8006E19C)) {
                u32 loaded=func_80040DE8(*(u32 *)(offset+(unsigned long)D_8006E194),
                                       (u32 *)(offset+(unsigned long)cache));
                *(u32 *)(offset+(unsigned long)D_8006E198)=loaded;
            }
            object[19]=*(u32 *)(offset+(unsigned long)D_8006E198);
            cursor++;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : : : "memory");
#endif
            cached=*(u32 *)(offset+(unsigned long)D_8006E19C);
            object[6]=((u32)i<<16)|0x2000;
            object[8]=0;
            object[7]=id;
            object[20]=cached;
            *objects++=object;
            i++;
        } while(i<total);
    }
    func_80040E60();
    {
        DMA_LOCAL(s32, limit, "$17")=4;
        DMA_LOCAL(u32 *, extra, "$16");
        if (total<4) limit=total;
        i=0;
        if (limit>0) {
            extra=D_8006D9E8;
            do {
                u32 argument=*extra++;
                i++;
                func_80040E84(argument);
            } while(i<limit);
        }
    }
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
