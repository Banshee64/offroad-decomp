#include "offroad_dma_matching.h"
extern s32 func_800469E0(u32 *);
extern void func_8004DC50(s32, s32, s32, s32, s32, s32, s32, s32, s32);
void func_80046AD4(u32 *object)
{
    DMA_LOCAL(s32, handle, "$5") = func_800469E0(object);
    if (handle != -1) {
        s32 value = (s32)object[0x104 / 4];
        if (value >= 16) {
            DMA_LOCAL(s32, bounded, "$6") = value - 15;
            DMA_LOCAL(s32, limit, "$3");
            DMA_KEEP(bounded);
            limit = 150;
            if (bounded < 151) {
                limit = bounded;
                DMA_KEEP(limit);
            }
            bounded = limit;
            DMA_KEEP(bounded);
            {
                s32 rounded = bounded;
                if (bounded < 0) rounded = bounded + 7;
                func_8004DC50(handle, 60, (s16)((rounded >> 3) + 2), 3, 1, 1, 1, 4, 4);
            }
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
