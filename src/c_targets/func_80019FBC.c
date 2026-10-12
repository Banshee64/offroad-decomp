/* Start or extend timed model state, preserving the post-sound callback rereads. */
#include "offroad_dma_matching.h"
extern void func_80048410(u32),func_80046A50(u32 *,u32);
extern float func_8001A0E0(u32 *,float);
extern u32 D_80094968;
void func_80019FBC(u32 *object)
{
    u32 timer;
    if(object[0]&2)func_80048410(111);
    object[0]=(object[0]|0x1000)&~0x10000000u;
    object[178]--;
    timer=object[175];
    if(!timer){
        float a,b,c;
        DMA_LOCAL(u32,duration,"$2");
        DMA_LOCAL(float,constant,"$f0");
        duration=object[0];
        duration&=0x1000000;DMA_KEEP(duration);
        if(!duration)duration=180;else duration=360;
        object[175]=duration;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : : "memory");
#endif
        a=((float *)object)[182];constant=0.67f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(constant) : "memory");
#endif
        a+=constant;
        b=((float *)object)[180];constant=0.3f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(constant) : "memory");
#endif
        b+=constant;
        c=((float *)object)[183];constant=0.15f;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop" : : "f"(constant) : "memory");
#endif
        c-=constant;
        ((float *)object)[182]=a;
        ((float *)object)[180]=b;
        ((float *)object)[183]=c;
        ((float *)object)[181]=func_8001A0E0(object,39.11111068725586f);
    }else object[175]=timer+((object[0]&0x1000000)?360:180);
    func_80046A50(object,object[175]);
    D_80094968=15;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
