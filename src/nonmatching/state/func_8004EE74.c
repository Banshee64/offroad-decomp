#include "offroad_dma_matching.h"
extern volatile OffroadDmaRequest *volatile D_800849E0;
extern u32 D_8012C208;
extern u8 D_80103950[], D_80105EE8[];
extern void func_80061E40(void *, u32), func_80061EC0(void);
extern void func_80061BD0(void *, u32), func_80061C80(void *, u32);
extern s32 func_800613C0(void *, s32, s32, u32, void *, u32, void *);
void func_8004EE74(volatile OffroadDmaRequest *request)
{
    DMA_LOCAL(void *, address, "$4");
    DMA_LOCAL(u32, size, "$5");
    D_800849E0 = request;
    DMA_NOP();
    if (request) {
        if (request->flags & 1) {
            if (request->flags & 2) {
                address = request->dramAddr; size = request->size;
                DMA_KEEP(address); DMA_KEEP(size);
                DMA_NOP();
                func_80061E40(address, size);
            }
        } else {
            if (request->flags & 2) {
                func_80061EC0();
                address = request->dramAddr; size = request->size;
                DMA_KEEP(address); DMA_KEEP(size);
                DMA_NOP();
                func_80061BD0(address, size);
            }
            if (request->flags & 4) {
                address = request->dramAddr; size = request->size;
                DMA_KEEP(address); DMA_KEEP(size);
                DMA_NOP();
                func_80061C80(address, size);
            }
        }
        if (!D_8012C208)
            func_800613C0(D_80103950, 0, ((OffroadDmaRequest *)request)->flags & 1,
                         ((OffroadDmaRequest *)request)->romAddr,
                         ((OffroadDmaRequest *)request)->dramAddr,
                         ((OffroadDmaRequest *)request)->size, D_80105EE8);
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
