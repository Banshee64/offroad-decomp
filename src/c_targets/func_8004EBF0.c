#include "offroad_dma_matching.h"
extern OffroadDmaRequest D_80106020[];
extern u32 D_80088368[4];
#ifdef OFFROAD_HOST_TEST
/* The retail symbol aliases the third word of the shared transfer state. */
#define D_80088370 D_80088368[2]
#else
extern u32 D_80088370;
#endif
s32 func_8004EBF0(u32 source, u32 destination, u32 size, u32 flags)
{
    OffroadDmaRequest *request = D_80106020;
    DMA_LOCAL(u32 *, state, "$2") = D_80088368;
    DMA_LOCAL(u32 *, remaining, "$17");
    DMA_LOCAL(u32, chunk, "$16");
    DMA_LOCAL(OffroadDmaRequest *, argument, "$4");
    DMA_LOCAL(volatile u32 *, record_flags, "$18");
    SCHEDULER_RESULT(s32, result);
    remaining = state + 2;
    record_flags = &request->flags;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(record_flags));
#else
    (void)record_flags;
#endif
    DMA_KEEP(state);
    state[0] = source;
    D_80088368[1] = destination;
    D_80088370 = size;
    D_80088368[3] = flags & ~0x20U;
    for (;;) {
        /* Signed clamping and the unconditional first submission are retail behavior. */
        chunk = *remaining;
        if ((s32)chunk > 0x6000) chunk = 0x6000;
        request->romAddr = remaining[-2];
        request->dramAddr = (void *)(unsigned long)remaining[-1];
        request->size = chunk;
        result = remaining[1];
        argument = request;
        DMA_KEEP(argument);
        request->flags = result;
        DMA_NOP();
        func_8004ECF8(argument);
        *remaining -= chunk;
        if (!*remaining) break;
        request++;
        remaining[-2] += chunk;
        remaining[-1] += chunk;
    }
    result = flags & 0x20;
    if (!result) {
        /* Completion is published externally; the wrapper waits on the final request. */
        do { result = *(volatile u32 *)&request->flags & 0x8000; } while (!result);
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
