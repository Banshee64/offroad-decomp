/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern volatile OffroadDmaRequest *volatile gDmaCurrent;
extern u32 gDmaStopped;
extern u8 gDmaIoMesg[], gDmaMesgQueue[];
extern void func_80061E40(void *, u32), func_80061EC0(void);
extern void func_80061BD0(void *, u32), func_80061C80(void *, u32);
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
                func_80061E40(address, size);
            }
        } else {
            if (request->flags & 2) {
                func_80061EC0();
                address = request->dramAddr; size = request->size;
                func_80061BD0(address, size);
            }
            if (request->flags & 4) {
                address = request->dramAddr; size = request->size;
                func_80061C80(address, size);
            }
        }
        if (!gDmaStopped)
            func_800613C0(gDmaIoMesg, 0, ((OffroadDmaRequest *)request)->flags & 1,
                         ((OffroadDmaRequest *)request)->romAddr,
                         ((OffroadDmaRequest *)request)->dramAddr,
                         ((OffroadDmaRequest *)request)->size, gDmaMesgQueue);
    }
}
