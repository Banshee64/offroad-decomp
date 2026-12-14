/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern OffroadDmaRequestQueue gDmaQueue, gDmaQueueHigh;
extern volatile OffroadDmaRequest *volatile gDmaCurrent;
/* Submit a DMA request: clear its done bit, then queue it (the high-priority
   queue for flag 8, at the front for flag 0x10) or, when no transfer is
   running, start it at once. */
OffroadDmaRequest *DmaSubmit(OffroadDmaRequest *request)
{
    OffroadDmaRequestQueue *queue = &gDmaQueue;
    s32 mask;
    OffroadDmaRequest * result;
    if (request->flags & 8) queue = &gDmaQueueHigh;
    /* Clear completion before entering the protected submit/queue section. */
    request->flags &= ~0x8000U;
    mask = osGetIntMask();
    osSetIntMask(1);
    if (gDmaCurrent) {
        if (request->flags & 0x10) DmaQueuePushFront(queue, request);
        else DmaQueuePushBack(queue, request);
        osSetIntMask(mask);
        result = request;
    } else {
        osSetIntMask(mask);
        DmaStart(request);
        result = request;
    }
    return result;
}
