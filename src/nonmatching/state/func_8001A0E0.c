/* Evaluate model-state scaling; the model coefficient is reread after the call. */
#include "offroad_dma_matching.h"
extern u32 D_80095994,D_8015E630;
extern float func_80042A30(float);
float func_8001A0E0(u32 *object,float input)
{
    u32 *owner=(u32 *)(unsigned long)object[4];
    u32 *physics;
    DMA_LOCAL(float,constant,"$f0")=13.962634086608887f;
    float base;
    DMA_LOCAL(float,value,"$f12");
    DMA_LOCAL(float,argument,"$f4");
    union {float f;u32 u;} input_bits;
    DMA_LOCAL(u32,raw,"$5");
    DMA_LOCAL(float,result,"$f0");
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "f"(constant));
#endif
    base=((float *)owner)[31];
    physics=(u32 *)(unsigned long)object[27];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : : "r"(physics));
#endif
    base*=constant;
    constant=((float *)physics)[35];
    input_bits.f=input;raw=input_bits.u;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(raw),"=f"(constant) : "0"(raw),"1"(constant));
#endif
    input_bits.u=raw;
    argument=input_bits.f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(argument) : "0"(argument));
#endif
    value=argument*constant;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=f"(value) : "0"(value));
#endif
    value*=((float *)object)[181];
    D_80095994=(u32)(unsigned long)physics;
    D_8015E630=(u32)(unsigned long)owner;
    result=func_80042A30(value+base);
    result=(((float *)object)[181]*base)*result;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set noreorder" : : "f"(result));
#endif
    return result;
}
SCHEDULER_RETURN_TAIL();
