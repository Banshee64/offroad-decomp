/* DMA request queues (0x8004E8E0-0x8004EBF0).
 * One retail object: a pad word follows it. */
/* module: 0x8004E8E0 0x8004EBF0 */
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

/* Remove and return the first request of a DMA queue (0 when it is empty). */
OffroadDmaRequest *DmaQueuePopFront(OffroadDmaRequestQueue *queue)
{
    OffroadDmaRequest *node;
    OffroadDmaRequest * returned;
    s32 restore;
    s32 mask = osGetIntMask();
    osSetIntMask(1);
    returned = DmaQueueRemove(queue, queue->head);
    restore = mask;
    node = returned;
    osSetIntMask(restore);
    return node;
}

/* Remove and return the last request of a DMA queue (0 when it is empty). */
OffroadDmaRequest *DmaQueuePopBack(OffroadDmaRequestQueue *queue)
{
    OffroadDmaRequest *node;
    OffroadDmaRequest * returned;
    s32 restore;
    s32 mask = osGetIntMask();
    osSetIntMask(1);
    returned = DmaQueueRemove(queue, queue->tail);
    restore = mask;
    node = returned;
    osSetIntMask(restore);
    return node;
}

/* Link count requests, stride bytes apart, into a doubly linked queue with
   interrupts disabled. */
void DmaQueueInitArray(OffroadDmaRequestQueue *queue, OffroadDmaRequest *first, u32 stride, u32 count)
{
    s32 mask = osGetIntMask();
    OffroadDmaRequest *node;
    OffroadDmaRequest *previous;
    u32 i;

    osSetIntMask(1);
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
    osSetIntMask(mask);
}
