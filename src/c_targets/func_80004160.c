/* kmc-flags: -g */
/* Initialize the 200-entry, 20-byte descriptor-state free list. */
#include "offroad_dma_matching.h"
extern u8 gAnimPool[],D_801032CC[];
extern u32 gAnimFreeList,gAnimActiveList;
void AnimInitPool(void)
{
    u32 next=(u32)(unsigned long)D_801032CC;
    s32 offset=3960;
    do {
        *(u32 *)(gAnimPool+offset)=next;
        offset-=20;next-=20;
    }while(offset>=0);
    *(u32 *)D_801032CC=0;
    gAnimFreeList=(u32)(unsigned long)gAnimPool;
    gAnimActiveList=0;
}
