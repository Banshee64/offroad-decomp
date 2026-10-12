#include "offroad_dma_matching.h"
extern s32 D_801A9DC8[];
extern s32 *D_801037B8;
extern float D_8006D9A8;
u32 func_80030DC0(unsigned char *text)
{
    DMA_LOCAL(u32, byte, "$2")=*text;
    DMA_LOCAL(u32, total, "$6")=0;
    DMA_LOCAL(s32, character, "$5");
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=r"(byte) : "0"(byte));
#endif
    character=byte << 24;
    text++;
    if(character) {
        DMA_LOCAL(s32 *, map, "$8")=D_801A9DC8;
        DMA_LOCAL(s32 *, metrics, "$7")=D_801037B8;
        DMA_LOCAL(float, scale, "$f4")=D_8006D9A8;
        DMA_LOCAL(float, bias, "$f6")=1.5f;
        do {
            float width;
            DMA_LOCAL(s32, offset, "$2");
            DMA_NOP();
            offset=character >> 22;
            DMA_KEEP(offset);
            width=scale*(float)metrics[*(s32 *)(offset+(unsigned long)map)*2+1]+bias;
            byte=*text++;
#ifndef OFFROAD_HOST_TEST
            __asm__("" : "=r"(byte) : "0"(byte));
#endif
            character=byte << 24;
            total+=(s32)width;
        } while(character);
    }
    return total;
}
