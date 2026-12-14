#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alHeapDBAlloc: 16-byte aligned bump allocation; 0 when the heap is full. */
void *alHeapDBAlloc(void *file, int line, ALHeap *heap, int count, int size) {
    unsigned int bytes = (count * size + 0xF) & ~0xF;
    unsigned char *ptr = heap->cur;
    unsigned char *next = ptr + bytes;
    void *result = 0;

    if (heap->base + heap->len >= next) {
        result = ptr;
        heap->cur = next;
    }

    return result;
}
