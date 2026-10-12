#include "offroad_dma_matching.h"
extern OffroadDmaRequestQueue D_8008837C, D_80088384;
extern volatile OffroadDmaRequest *volatile D_800849E0;
OffroadDmaRequest *func_8004ECF8(OffroadDmaRequest *request)
{
    OffroadDmaRequestQueue *queue = &D_8008837C;
    s32 mask;
    SCHEDULER_RESULT(OffroadDmaRequest *, result);
    if (request->flags & 8) queue = &D_80088384;
    /* Clear completion before entering the protected submit/queue section. */
    request->flags &= ~0x8000U;
    DMA_NOP();
    mask = func_80061B70();
    func_80061DA0(1);
    if (D_800849E0) {
        if (request->flags & 0x10) func_8004E8E0(queue, request);
        else func_8004E960(queue, request);
        func_80061DA0(mask);
        result = request;
    } else {
        func_80061DA0(mask);
        func_8004EE74(request);
        result = request;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
