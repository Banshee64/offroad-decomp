#include "offroad_dma_matching.h"

extern void * volatile D_800849FC, * volatile D_800849F8;
extern volatile s32 D_800963A8, D_8012C220, D_80096998;
extern volatile u16 D_80094A64, D_800904B8;
extern u32 D_800971AC[];
extern u32 D_80084A0C;
extern u8 D_80084A08[];
extern void func_8005DAC0(void *), func_8004FE8C(void *);
extern void func_8004FEC4(s32);

void func_8004FBD0(void)
{
    DMA_LOCAL(void *, task, "$4");
    DMA_LOCAL(s32, slot, "$2");
    DMA_LOCAL(u32 *, state, "$16");
    s32 i;
    DMA_LOCAL(u32, offset, "$3");
    if (D_800849FC) goto done;
    task = D_800849F8;
    DMA_KEEP(task);
    if (task) {
        slot = D_800963A8;
        DMA_KEEP(slot);
        D_800849FC = task;
        D_800849F8 = 0;
        if (slot >= 0) {
            D_80094A64 = 1;
            D_800904B8 = 0;
            DMA_NOP();
            func_8005DAC0(task);
        } else {
            D_800904B8 = 1;
            DMA_NOP();
            func_8004FE8C(task);
        }
        goto done;
    }
    if (!D_80094A64) goto search;
    {
        D_80094A64 = 0;
        DMA_NOP();
        goto launch;
    }
available:
    DMA_KEEP(offset);
    *(u32 *)((u8 *)D_800971AC + offset) = 0;
    __asm__ volatile("" ::: "memory");
    D_800963A8 = D_80096998;
    D_8012C220 = i;
    D_80096998 = -1;
    {
        s32 selected = D_800963A8;
        state = &D_80084A0C;
        DMA_KEEP(state);
        *state = 0;
        func_8004FEC4(selected);
    }
launch:
    {
        DMA_LOCAL(void *, entry, "$4");
        entry = D_80084A08;
        DMA_KEEP(entry);
        DMA_NOP();
        func_8004FE8C(entry);
    }
    goto done;
search:
    DMA_KEEP(task);
    if (D_8012C220 < 0 && D_800963A8 < 0) {
        s32 ready = D_80096998;
        i = 0;
        if (ready < 0) goto done;
        for (offset = 0; i < 2; i++, offset += 8) {
            DMA_KEEP(offset);
            if (*(u32 *)((u8 *)D_800971AC + offset)) goto available;
        }
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
