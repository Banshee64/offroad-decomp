#include "offroad_dma_matching.h"
extern u32 *D_80106000;
extern u32 D_8015E638,D_80105EE0,D_80105D80,D_80088298,D_80100130,D_800969AC;
extern char D_800877E8[],D_800877F0[];
extern float D_8006D9A8;
extern void func_8002FB10(s32),func_80030B00(u32,u32,u32,u32),func_8002FDD0(s32,s32,char *),func_80043EBC(u32,s32);
void func_80033438(void)
{
    if((s32)D_80106000[5]>0) {
        DMA_LOCAL(float, scale, "$f0");
        func_8002FB10(1);
        {
        DMA_LOCAL(u32 *, context, "$2")=D_80106000;
        DMA_LOCAL(u32, x, "$4");
        DMA_LOCAL(u32, y, "$5");
        DMA_LOCAL(u32, mask, "$3");
        DMA_LOCAL(u32, text, "$7");
        DMA_LOCAL(u32, value, "$6");
        DMA_LOCAL(u32, flags, "$2");
        DMA_KEEP(context);scale=0.8125f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(scale) : "memory");
#endif
        x=D_8015E638;y=D_80105EE0;mask=D_80105D80;text=D_80088298;
        value=context[6];flags=D_80100130;
        D_8006D9A8=scale;
        D_80100130=flags|mask;
        DMA_KEEP(x);DMA_KEEP(y);DMA_KEEP(value);DMA_KEEP(text);DMA_NOP();
        func_80030B00(x,y,value,text);
        }
        func_8002FB10(0);
        {
        DMA_LOCAL(s32, x, "$4")=366;
        DMA_LOCAL(u32, flags, "$2")=D_80100130;
        DMA_KEEP(x);DMA_KEEP(flags);scale=1.5f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(scale) : "memory");
#endif
        D_80100130=flags|4;
        D_8006D9A8=scale;
        func_8002FDD0(x,114,D_800877E8);
        }
        func_8002FDD0(366,166,D_800877F0);
        {
        DMA_LOCAL(u32 *, context, "$6")=D_80106000;
        DMA_LOCAL(u32, flags, "$3")=D_80100130;
        DMA_LOCAL(u32, delta, "$5");
        DMA_LOCAL(u32, timer, "$4");
        DMA_KEEP(context);DMA_KEEP(flags);scale=1.0f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(scale) : "memory");
#endif
        delta=D_800969AC;timer=context[5];
        D_80100130=flags&~4u;
        D_8006D9A8=scale;
        timer-=delta;context[5]=timer;
        if((s32)timer<0) context[5]=0;
        }
    }
    func_80043EBC(D_80106000[1],1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
