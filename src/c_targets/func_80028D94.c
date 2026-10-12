#include "offroad_dma_matching.h"
extern u32 D_8007F95C, D_8007F96C;
extern void func_80043FBC(s32, s32), func_80043FF0(void);
extern s32 func_80006C10(u32);
extern u32 *func_80004248(u32 *);
/* Third argument is the o32 integer-register representation of float 1.0. */
extern void func_800475D4(u32, u32, u32);
void func_80028D94(u32 *context, u32 *object)
{
    u32 *owner;
    s32 distance;
    do {
        func_80043FBC(0, 1);
        if (!(object[5] & D_8007F95C)) continue;
        distance = func_80006C10(object[8]);
        if ((s32)context[6] >= distance) break;
    } while (1);
    owner = func_80004248(object);
    object[5] &= ~D_8007F96C;
    if (owner) owner[2] &= 0x7FFFFFFF;
    if (context[7]) {
        DMA_LOCAL(u32, code, "$4") = context[7];
        DMA_LOCAL(u32, level, "$5") = context[8] & 255;
        DMA_LOCAL(u32, scale, "$6");
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "$6");
#endif
        scale = 0x3F800000;
        DMA_KEEP(code); DMA_KEEP(level); DMA_KEEP(scale);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
        func_800475D4(code, level, scale);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set move");
#endif
    }
    object[22] = 0;
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
