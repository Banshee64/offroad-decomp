/* libaudio: func_8005C3C0. One retail object (heapalloc.o in the SDK archive). */
/* module: 0x8005C3C0 0x8005C410 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* alHeapDBAlloc: 16-byte aligned bump allocation; 0 when the heap is full. */
void *alHeapDBAlloc(u8 *file, s32 line, ALHeap *heap, s32 count, s32 size) {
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
