/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_audio.h"
extern OffroadDmaRequestQueue gDmaQueueHigh, gDmaQueue;
extern OffroadDmaRequest * volatile gDmaCurrent;
extern u8 gDmaMesgQueue[], gDmaRecvMesg[];
extern s32 osRecvMesg(void *, void *, s32);

/* DMA thread (thread 3): on each PI completion message mark the current request
   done and start the next one, high-priority queue first, or go idle. */
void DmaThread(void *argument)
{
    OffroadDmaRequestQueue *high = &gDmaQueueHigh;
    OffroadDmaRequestQueue *normal = &gDmaQueue;
    (void)argument;
    for (;;) {
        OffroadDmaRequestQueue *queue;
        osRecvMesg(gDmaMesgQueue, gDmaRecvMesg, 1);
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
