/* kmc-flags: -g */
#include "offroad_dma_matching.h"
/* Push node on the front of a DMA request queue, with interrupts masked. */
OffroadDmaRequest *DmaQueuePushFront(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask;
    OffroadDmaRequest *head;
    if (node) {
        mask = osGetIntMask();
        osSetIntMask(1);
        node->prev = 0;
        head = queue->head;
        node->next = head;
        if (head) queue->head->prev = node;
        else queue->tail = node;
        queue->head = node;
        osSetIntMask(mask);
    }
    return node;
}
