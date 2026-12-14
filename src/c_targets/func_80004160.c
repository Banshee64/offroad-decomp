/* kmc-flags: -g */
/* Chain the 200 20-byte AnimState records of gAnimPool into the free list (last one ends it) and empty the active list. */
#include "offroad_dma_matching.h"
extern u8 gAnimPool[],D_801032CC[]; /* D_801032CC: the last entry, gAnimPool+3980 (through the parent GCC reuses the address register and drops retail's second lui) */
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
