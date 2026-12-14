/* kmc-flags: -g */
#include "offroad_dma_matching.h"
/* Remove and return the last request of a DMA queue (0 when it is empty). */
OffroadDmaRequest *DmaQueuePopBack(OffroadDmaRequestQueue *queue)
{
    OffroadDmaRequest *node;
    OffroadDmaRequest * returned;
    s32 restore;
    s32 mask = osGetIntMask();
    osSetIntMask(1);
    returned = DmaQueueRemove(queue, queue->tail);
    restore = mask;
    node = returned;
    osSetIntMask(restore);
    return node;
}
