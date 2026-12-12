/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern volatile OffroadDmaRequest *volatile gDmaCurrent;
extern u32 gDmaStopped;
extern u8 gDmaIoMesg[], gDmaMesgQueue[];
extern void osWritebackDCache(void *, u32), osWritebackDCacheAll(void);
extern void func_80061BD0(void *, u32), osInvalICache(void *, u32);
extern s32 func_800613C0(void *, s32, s32, u32, void *, u32, void *);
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
                func_80061BD0(address, size);
            }
            if (request->flags & 4) {
                address = request->dramAddr; size = request->size;
                osInvalICache(address, size);
            }
        }
        if (!gDmaStopped)
            func_800613C0(gDmaIoMesg, 0, ((OffroadDmaRequest *)request)->flags & 1,
                         ((OffroadDmaRequest *)request)->romAddr,
                         ((OffroadDmaRequest *)request)->dramAddr,
                         ((OffroadDmaRequest *)request)->size, gDmaMesgQueue);
    }
}
