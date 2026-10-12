#include "offroad_dma_matching.h"
extern volatile s32 D_8006DA10;
extern u32 D_80102058, D_801001BC[], D_801001AC[], D_8010389C[];
extern u32 *D_8012C270;
u32 func_8003E2C8(u32 id, u32 now)
{
    DMA_LOCAL(s32, initial, "$2") = D_8006DA10;
#ifndef OFFROAD_HOST_TEST
    u32 reserved;
#endif
    s32 i = 0;
    if (initial > 0) {
        u32 period = D_80102058;
        s32 count = initial;
        u32 *limits = D_801001BC, *biases = D_801001AC, *starts = D_8010389C;
        do {
            s32 elapsed = now - *starts;
            if (elapsed < 0) elapsed = (u32)elapsed + period;
            elapsed = (u32)elapsed - *biases;
            if ((s32)*limits >= elapsed) break;
            limits++; biases++; i++; starts++;
        } while (i < count);
        if (i < D_8006DA10) {
            u32 *object = D_8012C270;
            u32 key = (id << 16) | 0x8000;
            while (object) {
                if (key == object[6]) return (u32)(unsigned long)object;
                object = (u32 *)(unsigned long)object[0];
            }
        }
    }
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=m"(reserved));
#endif
    SCHEDULER_RETURN_BARRIER(id);
    return id;
}
SCHEDULER_RETURN_TAIL();
