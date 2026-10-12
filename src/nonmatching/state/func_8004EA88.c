#include "offroad_dma_matching.h"
OffroadDmaRequest *func_8004EA88(OffroadDmaRequestQueue *queue)
{
    OffroadDmaRequest *node;
    DMA_LOCAL(OffroadDmaRequest *, returned, "$2");
    DMA_LOCAL(s32, restore, "$4");
    s32 mask = func_80061B70();
    func_80061DA0(1);
    returned = func_8004E9E0(queue, queue->head);
    restore = mask;
    DMA_KEEP(restore);
    node = returned;
    func_80061DA0(restore);
    SCHEDULER_RETURN_BARRIER(node);
    return node;
}
SCHEDULER_RETURN_TAIL();
