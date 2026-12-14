/* kmc-flags: -g */
#include "offroad_dma_matching.h"
/* Push node on the back of a DMA request queue, with interrupts masked. */
OffroadDmaRequest *DmaQueuePushBack(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask;
    OffroadDmaRequest *tail;
    if (node) {
        mask = osGetIntMask();
        osSetIntMask(1);
        node->next = 0;
        tail = queue->tail;
        node->prev = tail;
        if (tail) queue->tail->next = node;
        else queue->head = node;
        queue->tail = node;
        osSetIntMask(mask);
    }
    return node;
}
