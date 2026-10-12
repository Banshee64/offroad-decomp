/* Initialize four 0x68-byte slots and enable the companion flag. */
#include "offroad_dma_matching.h"
void func_8004094C(u32 *object, u32 value)
{
    DMA_LOCAL(s32, i, "$6");
    DMA_LOCAL(u32 *, slot, "$3");
    DMA_LOCAL(u32, sentinel, "$7");
    i = 0;
    sentinel = 0xFFFFFFFFu;
    slot = object + 0x160 / 4;
    do {
        u32 companion = object[0x4C / 4];
        i++;
        slot[4] = 0;
        slot[6] = sentinel;
        slot[0] = value;
        slot[3] = companion;
        DMA_KEEP(slot);
        slot += 0x68 / 4;
    } while (i < 4);
    object[0] |= 0x02000000u;
}
