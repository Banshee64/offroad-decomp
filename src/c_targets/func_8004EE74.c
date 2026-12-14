/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_audio.h"
extern volatile OffroadDmaRequest *volatile gDmaCurrent;
extern u32 gDmaStopped;
extern u8 gDmaIoMesg[], gDmaMesgQueue[];
extern void osWritebackDCache(void *, u32), osWritebackDCacheAll(void);
extern void osInvalDCache(void *, u32), osInvalICache(void *, u32);
extern s32 osPiStartDma(void *, s32, s32, u32, void *, u32, void *);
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
            osPiStartDma(gDmaIoMesg, 0, ((OffroadDmaRequest *)request)->flags & 1,
                         ((OffroadDmaRequest *)request)->romAddr,
                         ((OffroadDmaRequest *)request)->dramAddr,
                         ((OffroadDmaRequest *)request)->size, gDmaMesgQueue);
    }
}
