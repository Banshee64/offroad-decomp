/* kmc-flags: -g */
#include "offroad_dma_matching.h"
OffroadDmaRequest *DmaQueuePushBack(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask;
    OffroadDmaRequest *tail;
    if (node) {
        mask = func_80061B70();
        func_80061DA0(1);
        node->next = 0;
        tail = queue->tail;
        node->prev = tail;
        if (tail) queue->tail->next = node;
        else queue->head = node;
        queue->tail = node;
        func_80061DA0(mask);
    }
    return node;
}
