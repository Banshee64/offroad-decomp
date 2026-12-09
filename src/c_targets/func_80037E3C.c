/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* Accumulate four group bits from three eight-byte lookup entries per group. */
#include "offroad_dma_matching.h"
extern u32 gAiTruckChances[];
void AiTruckGroupMark(u32 *flags,u32 key)
{
    s32 group=0,base;
    u32 one;
    key&=255;
    one=1;
    base=0;
    do {
        s32 i=0,offset;
        u32 bit=one<<group;
        offset=base;
        do {
            if(*(u32 *)((u8 *)gAiTruckChances+offset)==key)*flags|=bit;
            i++;offset+=8;
        }while(i<3);
        group++;base+=24;
    }while(group<4);
}
