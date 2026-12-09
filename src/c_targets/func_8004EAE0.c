/* kmc-flags: -g */
#include "offroad_dma_matching.h"
OffroadDmaRequest *DmaQueuePopBack(OffroadDmaRequestQueue *queue)
{
    OffroadDmaRequest *node;
    OffroadDmaRequest * returned;
    s32 restore;
    s32 mask = func_80061B70();
    func_80061DA0(1);
    returned = DmaQueueRemove(queue, queue->tail);
    restore = mask;
    node = returned;
    func_80061DA0(restore);
    return node;
}
