#include "offroad_dma_matching.h"
extern volatile u32 D_8009615C,D_800D4264,D_8012C2E0,D_8012C268,D_80101F58;
extern u32 *D_80082730,*D_80106000,D_80097168[];
extern s16 D_8006DA14;
extern void func_80048410(s32),func_80048408(s32,u32),func_80047668(s32);
s32 func_80033584(void)
{
    SCHEDULER_RESULT(s32,result);
    u32 available=D_8009615C;
    u32 cost=D_800D4264;
    if((s32)available < (s32)cost) goto rejected;
    {
        DMA_LOCAL(u32, value, "$2")=D_8012C2E0;
        DMA_LOCAL(u32, remainder, "$4");
        DMA_KEEP(value);remainder=value-cost;
        D_8012C2E0=remainder;DMA_NOP();
        if((s32)remainder<0) {
            DMA_LOCAL(u32, previous, "$2")=D_8012C268;
            DMA_LOCAL(u32, whole, "$3");
            DMA_KEEP(previous);whole=previous-1;
            D_8012C268=whole;DMA_NOP();
            if((s32)whole<0) {
                u32 other=D_80101F58;
                D_8012C268=0;
                D_80101F58=other+whole;
            }
            value=remainder+D_80082730[5];
            DMA_KEEP(value);D_8012C2E0=value;
        }
    }
    func_80048410(0x6A);
    {
        DMA_LOCAL(u32 *, parameters, "$3")=D_80082730;
        DMA_LOCAL(u32, whole, "$5")=D_8012C268;
        DMA_LOCAL(u32, other, "$2")=D_80101F58;
        DMA_LOCAL(u32, multiplier, "$3")=parameters[5];
        DMA_LOCAL(u32, total, "$2")=(whole+other)*multiplier;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop\n\tnop" : "=r"(total) : "0"(total) : "memory");
#endif
        D_8009615C=total+D_8012C2E0;
        DMA_KEEP(whole);
        func_80048408(0xF5,whole);
    }
    func_80048408(0xF6,D_8012C2E0);
    func_80048408(0xF7,D_80101F58);
    func_80048410(0x6D);
    D_80097168[D_8006DA14]+=20;
    func_80047668(0x43B);
    {
        u32 *child=(u32 *)(unsigned long)D_80106000[6];
        if(child) child[5]=0;
    }
    result=1;
    goto done;
rejected:
    result=0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
