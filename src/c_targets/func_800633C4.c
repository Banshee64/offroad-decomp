#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alAdpcmPull(void);
extern void alLoadParam(void);
extern void *func_8005C3C0(void *, int, ALHeap *, int, int);

void alLoadNew(ALLoadFilter *f, ALDMANew dmaNew, ALHeap *hp) {
    alFilterNew(f, alAdpcmPull, alLoadParam, AL_ADPCM);
    f->state = func_8005C3C0(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->lstate = func_8005C3C0(0, 0, hp, 1, sizeof(ADPCM_STATE));
    f->dma = dmaNew(&f->dmaState);
    f->lastsam = 0;
    f->first = 1;
    f->memin = 0;
}
