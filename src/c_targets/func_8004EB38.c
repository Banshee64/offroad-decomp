/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_dma_matching.h"

/* Link count requests, stride bytes apart, into a doubly linked queue with
   interrupts disabled. */
void DmaQueueInitArray(OffroadDmaRequestQueue *queue, OffroadDmaRequest *first, u32 stride, u32 count)
{
    s32 mask = func_80061B70();
    OffroadDmaRequest *node;
    OffroadDmaRequest *previous;
    u32 i;

    func_80061DA0(1);
    if (count == 0) {
        queue->head = 0;
        queue->tail = 0;
    } else {
        queue->head = first;
        first->prev = 0;
        node = first;
        for (i = count - 1; i != 0; i--) {
            previous = node;
            node = (OffroadDmaRequest *)((u8 *)node + stride);
            node->prev = previous;
            previous->next = node;
        }
        node->next = 0;
        queue->tail = node;
    }
    func_80061DA0(mask);
}
