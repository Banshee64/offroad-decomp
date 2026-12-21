/* DMA reads and the DMA thread (0x8004EBF0-0x8004EF70).
 * One retail object: a pad word follows it. */
/* module: 0x8004EBF0 0x8004EF70 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_dma_matching.h"
#include "offroad_audio.h"

typedef struct {
    u32 romAddr;
    u32 dramAddr;
    s32 size;
    u32 flags;
} DmaTransfer;

extern OffroadDmaRequest gDmaRequests[];
extern DmaTransfer gDmaReadState;
extern OffroadDmaRequest *DmaSubmit(OffroadDmaRequest *);
extern OffroadDmaRequestQueue gDmaQueue, gDmaQueueHigh;
extern void osWritebackDCacheAll(void);

/* Split a ROM-to-RAM transfer into 0x6000-byte requests, submitting each one;
   unless flag 0x20 is set, wait until the last request reports completion.
   Returns the nonzero 0x20 flag or the completion bit. */
s32 DmaRead(u32 romAddr, u32 dramAddr, s32 size, u32 flags)
{
    OffroadDmaRequest *request = gDmaRequests;
    s32 chunk;
    s32 result;

    gDmaReadState.romAddr = romAddr;
    gDmaReadState.dramAddr = dramAddr;
    gDmaReadState.size = size;
    gDmaReadState.flags = flags & ~0x20;
    for (;;) {
        chunk = gDmaReadState.size;
        if (chunk > 0x6000) chunk = 0x6000;
        request->romAddr = gDmaReadState.romAddr;
        request->dramAddr = (void *)gDmaReadState.dramAddr;
        request->size = chunk;
        request->flags = gDmaReadState.flags;
        DmaSubmit(request);
        gDmaReadState.size -= chunk;
        if (gDmaReadState.size == 0) break;
        request++;
        gDmaReadState.romAddr += chunk;
        gDmaReadState.dramAddr += chunk;
    }
    result = flags & 0x20;
    if (!result) {
        do {
            result = request->flags & 0x8000;
        } while (!result);
    }
    return result;
}

/* Submit a DMA request: clear its done bit, then queue it (the high-priority
   queue for flag 8, at the front for flag 0x10) or, when no transfer is
   running, start it at once. */
OffroadDmaRequest *DmaSubmit(OffroadDmaRequest *request)
{
    OffroadDmaRequestQueue *queue = &gDmaQueue;
    s32 mask;
    OffroadDmaRequest * result;
    if (request->flags & 8) queue = &gDmaQueueHigh;
    /* Clear completion before entering the protected submit/queue section. */
    request->flags &= ~0x8000U;
    mask = osGetIntMask();
    osSetIntMask(1);
    if (gDmaCurrent) {
        if (request->flags & 0x10) DmaQueuePushFront(queue, request);
        else DmaQueuePushBack(queue, request);
        osSetIntMask(mask);
        result = request;
    } else {
        osSetIntMask(mask);
        DmaStart(request);
        result = request;
    }
    return result;
}

/* DMA thread (thread 3): on each PI completion message mark the current request
   done and start the next one, high-priority queue first, or go idle. */
void DmaThread(void *argument)
{
    OffroadDmaRequestQueue *high = &gDmaQueueHigh;
    OffroadDmaRequestQueue *normal = &gDmaQueue;
    (void)argument;
    for (;;) {
        osRecvMesg(&gDmaMesgQueue, &gDmaRecvMesg, 1);
        gDmaCurrent->flags |= OFFROAD_DMA_DONE;
        if (high->head) {
            DmaStart(DmaQueuePopFront(high));
        } else if (normal->head) {
            DmaStart(DmaQueuePopFront(normal));
        } else {
            gDmaCurrent = 0;
        }
    }
}

/* Start a DMA request (0 only clears gDmaCurrent): write back or invalidate the
   caches its flags ask for, then osPiStartDma unless DMA is stopped (pre-NMI). */
void DmaStart(volatile OffroadDmaRequest *request)
{
    void * address;
    u32 size;
    gDmaCurrent = request;
    if (request) {
        if (request->flags & 1) {
            if (request->flags & 2) {
                address = request->dramAddr; size = request->size;
                osWritebackDCache(address, size);
            }
        } else {
            if (request->flags & 2) {
                osWritebackDCacheAll();
                address = request->dramAddr; size = request->size;
                osInvalDCache(address, size);
            }
            if (request->flags & 4) {
                address = request->dramAddr; size = request->size;
                osInvalICache(address, size);
            }
        }
        if (!gDmaStopped)
            osPiStartDma(&gDmaIoMesg, 0, ((OffroadDmaRequest *)request)->flags & 1,
                         ((OffroadDmaRequest *)request)->romAddr,
                         ((OffroadDmaRequest *)request)->dramAddr,
                         ((OffroadDmaRequest *)request)->size, &gDmaMesgQueue);
    }
}
