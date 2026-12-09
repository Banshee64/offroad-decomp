/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern OffroadDmaRequestQueue gDmaQueue, gDmaQueueHigh;
extern volatile OffroadDmaRequest *volatile gDmaCurrent;
OffroadDmaRequest *DmaSubmit(OffroadDmaRequest *request)
{
    OffroadDmaRequestQueue *queue = &gDmaQueue;
    s32 mask;
    OffroadDmaRequest * result;
    if (request->flags & 8) queue = &gDmaQueueHigh;
    /* Clear completion before entering the protected submit/queue section. */
    request->flags &= ~0x8000U;
    mask = func_80061B70();
    func_80061DA0(1);
    if (gDmaCurrent) {
        if (request->flags & 0x10) DmaQueuePushFront(queue, request);
        else DmaQueuePushBack(queue, request);
        func_80061DA0(mask);
        result = request;
    } else {
        func_80061DA0(mask);
        DmaStart(request);
        result = request;
    }
    return result;
}
