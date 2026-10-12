#include "offroad_dma_matching.h"
OffroadDmaRequest *func_8004E9E0(OffroadDmaRequestQueue *queue, OffroadDmaRequest *node)
{
    s32 mask = func_80061B70();
    func_80061DA0(1);
    /* A nonempty queue requires a valid member; retail does not check node membership. */
    if (queue->head) {
        if (node->prev) node->prev->next = node->next;
        else queue->head = node->next;
        if (node->next) node->next->prev = node->prev;
        else queue->tail = node->prev;
        node->next = 0;
        node->prev = 0;
    } else node = 0;
    func_80061DA0(mask);
    SCHEDULER_RETURN_BARRIER(node);
    return node;
}
SCHEDULER_RETURN_TAIL();
