#include "offroad_dma_matching.h"
extern s32 D_80096A34;
extern u32 *D_8006EB00[];
extern s32 func_80046814(s32);
extern u32 *func_80044510(u32 *);
extern u32 *func_8003C080(u32 *, u32 *, u32 *, s32, u32);
void func_8003BC50(u32 *object, s32 slot)
{
    if (object[slot * 26 + 70] & 0xC0000000) {
        u32 *owner = (u32 *)(unsigned long)object[4];
        if (D_80096A34 < 90) {
            s32 choice = func_80046814(4);
            u32 *created;
            if (choice >= 4) choice = 3;
            {
                u32 *template = D_8006EB00[choice];
                DMA_KEEP(template);
                DMA_NOP();
                created = func_80044510(template);
            }
            if (created) func_8003C080(created, object, owner, slot, 32);
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
