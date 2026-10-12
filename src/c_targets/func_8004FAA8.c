#include "offroad_scheduler_matching.h"
#include "offroad_dma_matching.h"

extern void * volatile D_800849F4, * volatile D_800849F8;
extern void * volatile D_800971A8, * volatile D_800971B0;
extern volatile s32 D_8012C518, D_801067CC, D_800849F0, D_80000300;
extern u32 D_800971AC[];
extern void (* volatile D_80088390)(void);
extern void func_8004FBD0(void), func_8004FE60(void);
extern void *func_8005DB30(void), *func_800509CC(void);

void func_8004FAA8(void)
{
    void *pending = D_800849F4;
    void *frame;
    s32 index;
    if (pending) {
        D_800849F8 = pending;
        D_800849F4 = 0;
        DMA_NOP();
        func_8004FBD0();
    }
    frame = func_8005DB30();
    if (frame == D_800971A8) index = 0;
    else index = frame == D_800971B0 ? 1 : -1;
    if (index != D_8012C518) {
        if (D_8012C518 >= 0) D_800971AC[D_8012C518 * 2] = 1;
        D_8012C518 = index;
        D_801067CC = -1;
        DMA_NOP();
        func_8004FE60();
    }
    if (D_800849F0) D_800849F4 = func_800509CC();
    if (D_80000300) {
        void (*callback)(void) = D_80088390;
        if (callback) callback();
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
