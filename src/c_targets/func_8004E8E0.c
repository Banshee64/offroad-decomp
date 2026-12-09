/* kmc-flags: -g */
#include "offroad_dma_matching.h"
OffroadDmaRequest *DmaQueuePushFront(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask;
    OffroadDmaRequest *head;
    if (node) {
        mask = func_80061B70();
        func_80061DA0(1);
        node->prev = 0;
        head = queue->head;
        node->next = head;
        if (head) queue->head->prev = node;
        else queue->tail = node;
        queue->head = node;
        func_80061DA0(mask);
    }
    return node;
}
