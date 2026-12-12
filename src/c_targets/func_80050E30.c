/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

extern char gAudioDmaNotDoneMsg[];
extern s32 osRecvMesg(void *, void **, s32);
extern void AudioReportError(char *, s32, s32);
extern void alLink(ALLink *, ALLink *);
extern void alUnlink(ALLink *);

#define sDmaNotDone gAudioDmaNotDoneMsg /* "DMANOTDONE" */

/* __clearAudioDMA: retire DMA buffers unused for more than the frame lag. */
void AudioClearDma(void)
{
    u32 i;
    void *iomsg;
    AudioDmaBuffer *dmaPtr, *nextPtr;

    for (i = 0; i < gAudioNumDmas; i++) {
        if (osRecvMesg(gAudioDmaQueue, &iomsg, 0) == -1) {
            AudioReportError(sDmaNotDone, 0, 0);
        }
    }
    dmaPtr = gAudioDmaState.firstUsed;
    while (dmaPtr) {
        nextPtr = (AudioDmaBuffer *)dmaPtr->node.next;
        if (dmaPtr->lastFrame + gAudioDmaLag < gAudioFrame) {
            if (gAudioDmaState.firstUsed == dmaPtr) {
                gAudioDmaState.firstUsed = (AudioDmaBuffer *)dmaPtr->node.next;
            }
            alUnlink((ALLink *)dmaPtr);
            if (gAudioDmaState.firstFree) {
                alLink((ALLink *)dmaPtr, (ALLink *)gAudioDmaState.firstFree);
            } else {
                gAudioDmaState.firstFree = dmaPtr;
                dmaPtr->node.next = 0;
                dmaPtr->node.prev = 0;
            }
        }
        dmaPtr = nextPtr;
    }
    gAudioNumDmas = 0;
    gAudioFrame++;
}
