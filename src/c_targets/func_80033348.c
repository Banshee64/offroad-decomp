#include "offroad_dma_matching.h"
extern s32 D_80082734;
extern volatile u32 D_8009615C,D_800D4264,D_8012C268,D_80101F58,D_8012C2E0;
extern void func_80048410(s32),func_80048408(s32,u32);
s32 func_80033348(void)
{
    DMA_LOCAL(s32, mode, "$4")=D_80082734;
    SCHEDULER_RESULT(s32,result);
    DMA_LOCAL(u32, total, "$2");
    if(mode) goto alternate;
    DMA_KEEP(mode);
    total=D_8009615C;
    DMA_KEEP(total);
    result=(s32)total < (s32)D_800D4264;
    DMA_KEEP(result);
    if(result) goto rejected;
    if(mode) {
alternate:
        func_80048410(0x6C);
    } else {
        DMA_LOCAL(u32, remaining, "$3")=D_8012C268;
        DMA_KEEP(mode);
        DMA_KEEP(remaining);
        remaining-=D_800D4264;
        D_8012C268=remaining;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        DMA_NOP();
        if((s32)remaining<0) {
            DMA_LOCAL(u32, secondary, "$2")=D_80101F58;
            D_8012C268=0;
            D_80101F58=secondary+remaining;
        }
        func_80048410(0x6A);
        D_8009615C=D_8012C268+D_80101F58;
    }
    func_80048408(0xF5,D_8012C268);
    func_80048408(0xF6,D_8012C2E0);
    func_80048408(0xF7,D_80101F58);
    result=1;
    goto done;
rejected:
    result=0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
