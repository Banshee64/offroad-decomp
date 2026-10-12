#include "offroad_dma_matching.h"
void func_8004EB38(OffroadDmaRequestQueue *queue, OffroadDmaRequest *first, u32 stride, u32 count)
{
    s32 mask = func_80061B70();
    DMA_LOCAL(OffroadDmaRequestQueue *, saved_queue, "$16");
    DMA_LOCAL(OffroadDmaRequest *, saved_first, "$18");
    DMA_LOCAL(u32, saved_count, "$17");
    DMA_LOCAL(OffroadDmaRequest *, node, "$5");
    DMA_LOCAL(u32, left, "$7");
    OffroadDmaRequest *previous;
    func_80061DA0(1);
    saved_queue = queue;
    saved_first = first;
    saved_count = count;
    DMA_KEEP(saved_queue);
    DMA_KEEP(saved_first);
    DMA_KEEP(saved_count);
    node = saved_first;
    if (!saved_count) {
        DMA_KEEP(saved_count);
        saved_queue->head = 0;
        saved_queue->tail = 0;
    } else {
        DMA_KEEP(saved_count);
        left = saved_count - 1;
        DMA_KEEP(node);
        saved_queue->head = node;
        node->prev = 0;
        while (left) {
            previous = node;
            DMA_KEEP(node);
            node = (OffroadDmaRequest *)((u8 *)node + stride);
            left--;
            node->prev = previous;
            previous->next = node;
        }
        node->next = 0;
        saved_queue->tail = node;
    }
    func_80061DA0(mask);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
