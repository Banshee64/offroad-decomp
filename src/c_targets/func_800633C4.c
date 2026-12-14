#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alAdpcmPull(void);
extern void alLoadParam(void);
extern void *alHeapDBAlloc(void *, int, ALHeap *, int, int);

/*
 * alLoadNew: ADPCM load filter: decoder state and loop state from the heap and a
 * DMA callback from dmaNew.
 */
void alLoadNew(ALLoadFilter *f, ALDMANew dmaNew, ALHeap *hp) {
    alFilterNew(f, alAdpcmPull, alLoadParam, AL_ADPCM);
    f->state = alHeapDBAlloc(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->lstate = alHeapDBAlloc(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->dma = dmaNew(&f->dmaState);
    f->lastsam = 0;
    f->first = 1;
    f->memin = 0;
}
