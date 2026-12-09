/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern OffroadDmaRequestQueue gDmaQueueHigh, gDmaQueue;
extern OffroadDmaRequest * volatile gDmaCurrent;
extern u8 gDmaMesgQueue[], gDmaRecvMesg[];
extern s32 func_800623F0(void *, void *, s32);

void DmaThread(void *argument)
{
    OffroadDmaRequestQueue *high = &gDmaQueueHigh;
    OffroadDmaRequestQueue *normal = &gDmaQueue;
    (void)argument;
    for (;;) {
        OffroadDmaRequestQueue *queue;
        func_800623F0(gDmaMesgQueue, gDmaRecvMesg, 1);
        gDmaCurrent->flags |= OFFROAD_DMA_DONE;
        if (high->head) queue = high;
        else if (normal->head) queue = normal;
        else goto empty;
        DmaStart(DmaQueuePopFront(queue));
        continue;
empty:
        gDmaCurrent = 0;
    }
}
