typedef struct ALHeap {
    unsigned char *base;
    unsigned char *cur;
    int len;
} ALHeap;

void *func_8005C3C0(void *file, int line, ALHeap *heap, int count, int size) {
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
