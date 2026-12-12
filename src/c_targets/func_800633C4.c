#include "offroad_names.h"
typedef struct {
    unsigned char *base;
    unsigned char *cur;
    int len;
} SemanticAudioHeap;
typedef void *(*SemanticDmaFactory)(void **);
typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    void *state;
    void *loop_state;
    int loop[3];
    void *table;
    int book_size;
    SemanticDmaFactory dma;
    void *dma_state;
    int sample;
    int last_sample;
    int first;
    int memory_input;
} SemanticLoadFilter;
extern void alFilterNew(void *, void *, void *, int);
extern void alAdpcmPull(void);
extern void alLoadParam(void);
extern void *func_8005C3C0(void *, int, SemanticAudioHeap *, int, int);
void alLoadNew(SemanticLoadFilter *filter, SemanticDmaFactory dma_new,
                   SemanticAudioHeap *heap) {
    alFilterNew(filter, alAdpcmPull, alLoadParam, 0);
    filter->state = func_8005C3C0(0, 0, heap, 1, 0x20);
    filter->loop_state = func_8005C3C0(0, 0, heap, 1, 0x20);
    filter->dma = dma_new(&filter->dma_state);
    filter->last_sample = 0;
    filter->first = 1;
    filter->memory_input = 0;
}
