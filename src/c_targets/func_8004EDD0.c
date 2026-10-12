#include "offroad_dma_matching.h"
extern OffroadDmaRequestQueue D_80088384, D_8008837C;
extern OffroadDmaRequest * volatile D_800849E0;
extern u8 D_80105EE8[], D_80100134[];
extern s32 func_800623F0(void *, void *, s32);

void func_8004EDD0(void *argument)
{
    OffroadDmaRequestQueue *high = &D_80088384;
    OffroadDmaRequestQueue *normal = &D_8008837C;
    (void)argument;
    for (;;) {
        OffroadDmaRequestQueue *queue;
        func_800623F0(D_80105EE8, D_80100134, 1);
        D_800849E0->flags |= OFFROAD_DMA_DONE;
        if (high->head) queue = high;
        else if (normal->head) queue = normal;
        else goto empty;
        DMA_KEEP(queue);
        func_8004EE74(func_8004EA88(queue));
        continue;
empty:
        D_800849E0 = 0;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
    }
}
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
