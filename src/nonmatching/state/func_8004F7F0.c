#include "offroad_dma_matching.h"
extern void *volatile D_800849FC;
extern s16 D_800904B8;
extern volatile u16 D_80094A64;
extern volatile s32 D_800963A8;
extern u32 D_80105EBC[];
extern u8 D_80084A08[];
extern s32 func_8005DAE0(void *);
extern void func_8004FE8C(void *), func_8004FE60(void);

void func_8004F7F0(void)
{
    if (D_800849FC) {
        DMA_LOCAL(s32, activeKind, "$2");
        activeKind = D_800904B8;
        DMA_KEEP(activeKind);
        if (activeKind) {
            D_800849FC = 0;
            DMA_NOP();
            goto notify;
        }
        {
            DMA_LOCAL(void *, task, "$4");
            task = D_80084A08;
            DMA_KEEP(task);
            DMA_NOP();
            if (!func_8005DAE0(task)) {
                D_80094A64 = 0;
                D_80105EBC[D_800963A8 * 5] = 1;
                __asm__ volatile("" ::: "memory");
                D_800963A8 = -1;
            }
            task = D_800849FC;
            DMA_KEEP(task);
            DMA_NOP();
            func_8004FE8C(task);
        }
        D_800904B8 = 1;
        DMA_NOP();
        goto done;
    }
    D_80105EBC[D_800963A8 * 5] = 1;
    __asm__ volatile("" ::: "memory");
    D_800963A8 = -1;
notify:
    func_8004FE60();
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
