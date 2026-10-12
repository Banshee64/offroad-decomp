/* Accumulate four group bits from three eight-byte lookup entries per group. */
#include "offroad_dma_matching.h"
extern u32 D_8006E2A0[];
void func_80037E3C(u32 *flags,u32 key)
{
    s32 group=0,base;
    DMA_LOCAL(u32,one,"$10");
    key&=255;
    one=1;
    base=0;
    do {
        s32 i=0,offset;
        u32 bit=one<<group;
        offset=base;
        do {
            if(*(u32 *)((u8 *)D_8006E2A0+offset)==key)*flags|=bit;
            i++;offset+=8;
        }while(i<3);
        group++;base+=24;
    }while(group<4);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
