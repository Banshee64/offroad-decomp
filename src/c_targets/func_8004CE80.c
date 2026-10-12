#include "offroad_dma_matching.h"
extern u32 D_8010227C[], D_801067C4[], D_8007F974;
extern u32 *D_80105F18[];
extern void func_80043FBC(s32, s32), func_80043FF0(void);
void func_8004CE80(u32 index)
{
    DMA_LOCAL(u32 *, base, "$2") = D_8010227C;
    DMA_LOCAL(u32, offset, "$3");
    u32 *first;
    u32 *second;
    offset = index << 2;
    first = (u32 *)(offset + (unsigned long)base);
    base = D_801067C4;
    second = (u32 *)(offset + (unsigned long)base);
    do {
        func_80043FBC(0, 1);
        if (*first) goto done;
    } while (*second);
    D_80105F18[index][5] |= D_8007F974;
done:
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
