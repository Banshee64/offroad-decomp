/* kmc-flags: -g */
#include "offroad_dma_matching.h"
/* Unlink node from a DMA request queue with interrupts masked; returns it, or 0
   when the queue is empty. */
OffroadDmaRequest *DmaQueueRemove(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask = osGetIntMask();
    osSetIntMask(1);
    /* A nonempty queue requires a valid member; retail does not check node membership. */
    if (queue->head) {
        if (node->prev) node->prev->next = node->next;
        else queue->head = node->next;
        if (node->next) node->next->prev = node->prev;
        else queue->tail = node->prev;
        node->next = 0;
        node->prev = 0;
    } else node = 0;
    osSetIntMask(mask);
    return node;
}
