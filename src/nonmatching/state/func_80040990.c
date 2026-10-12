/* Retain a referenced companion while an associated slot is active; otherwise
 * release it and clear all matching slot references. */
#include "offroad_dma_matching.h"
extern void func_8004C4AC(u32 *);
void func_80040990(u32 *object)
{
    u32 *companion = (u32 *)(unsigned long)object[19];
    u32 *parent = (u32 *)(unsigned long)companion[2];
    DMA_LOCAL(u32 *, slot, "$3");
    DMA_LOCAL(u32 *, cleanup, "$4");
    DMA_LOCAL(s32, i, "$5");
    DMA_LOCAL(u32, mask, "$6");
    DMA_LOCAL(u32, sentinel, "$3");
    i = 0;
    mask = 0x80000000u;
    slot = object;
    for (; i < 4;) {
        u32 linked = slot[0x16C / 4];
        i++;
        if (linked == (u32)(unsigned long)companion &&
            (slot[0x118 / 4] & mask)) {
            ((float *)companion)[12] = ((float *)parent)[12];
            ((float *)companion)[13] = ((float *)parent)[13];
            ((float *)companion)[14] = ((float *)parent)[14];
            companion[15] = parent[15];
            companion[16] = parent[16];
            companion[17] = parent[17];
            goto done;
        }
        slot += 0x68 / 4;
    }
    {
        u32 flags = object[0];
        DMA_KEEP(flags);
        object[0] = flags & 0xFDFFFFFFu;
    }
    func_8004C4AC(companion);
    i = 0;
    sentinel = 0xFFFFFFFFu;
    cleanup = object;
    cleanup[19] = 0;
    for (; i < 4;) {
        u32 linked = cleanup[0x16C / 4];
        i++;
        if (linked == (u32)(unsigned long)companion) {
            cleanup[0x16C / 4] = 0;
            cleanup[0x178 / 4] = sentinel;
        }
        DMA_KEEP(cleanup);
        cleanup += 0x68 / 4;
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
