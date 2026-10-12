#include "offroad_dma_matching.h"
extern u32 D_8006E658, D_80103B78, D_80097088, D_8006EA20[], D_8006EA58[], D_8007F9B0;
extern u32 *func_8003BDAC(u32 *, u32 *, u32);
extern void func_800448E8(u32 *);
extern float func_8004239C(s32, float *);
u32 *func_8003BE78(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    DMA_LOCAL(u32 *, part, "$18");
    u32 *entry;
    DMA_LOCAL(float, a, "$f4");
    DMA_LOCAL(float, b, "$f2");
    DMA_LOCAL(float, scale, "$f0");
    DMA_LOCAL(u32 *, argument, "$5") = owner;
    DMA_LOCAL(u32, offset, "$2") = slot * 104 + 280;
    part = (u32 *)((unsigned char *)model + offset);
    DMA_KEEP(part);
    entry = func_8003BDAC(object, argument, flags);
    object[18] = D_8006E658;
    {
        u32 index = part[18];
        u32 palette = D_80103B78;
        u32 image = D_80097088;
        u32 offset = D_8006EA20[index];
        u32 mode;
        object[20] = palette;
        object[19] = image + offset;
        mode = D_8006EA58[part[18]];
        object[23] = mode;
        if (mode != 255) object[23] = mode | 0x60000000;
    }
    entry[2] = (u32)(unsigned long)part;
    entry[3] = 0; entry[4] = 0; entry[5] = 0; entry[9] = 0;
    if (owner[5] & D_8007F9B0) {
        object[6] |= 4;
        func_800448E8(object);
    } else {
        u32 offset = slot * 20 + 128;
        DMA_KEEP(offset);
        object[4] = (u32)(unsigned long)owner + offset;
    }
    a = func_8004239C(model[62], &((float *)entry)[8]);
    ((float *)entry)[6] = a;
    if (object[6] & 1) {
        scale = -10.56f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(scale) : "0"(scale));
#endif
        a *= scale;
        b = ((float *)entry)[8] * scale;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(b) : "0"(b));
#endif
        entry[7] = 0;
    } else if (object[6] & 2) {
        scale = -28.8f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(scale) : "0"(scale));
#endif
        a *= scale;
        b = ((float *)entry)[8] * scale;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(b) : "0"(b));
#endif
        scale = 5.94f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(scale) : "0"(scale));
#endif
        ((float *)entry)[7] = scale;
    } else {
        scale = -28.8f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(scale) : "0"(scale));
#endif
        a *= scale;
        b = ((float *)entry)[8] * scale;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=f"(b) : "0"(b));
#endif
        scale = 9.68f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : "=f"(scale) : "0"(scale));
#endif
        ((float *)entry)[7] = scale;
    }
    ((float *)entry)[6] = a;
    ((float *)entry)[8] = b;
    SCHEDULER_RETURN_BARRIER(entry);
    return entry;
}
SCHEDULER_RETURN_TAIL();
