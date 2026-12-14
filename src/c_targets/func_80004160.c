/* kmc-flags: -g */
/* Chain the 200 20-byte AnimState records of gAnimPool into the free list (last one ends it) and empty the active list. Retail walks the pool by byte offset (an index or pointer walk compiles differently). */
#include "offroad_object.h"
extern AnimState gAnimPool[],D_801032CC[]; /* D_801032CC: the last entry, gAnimPool[199] (through the parent GCC reuses the address register and drops retail's second lui) */
extern AnimState *gAnimFreeList,*gAnimActiveList;
void AnimInitPool(void)
{
    AnimState *next=D_801032CC;
    s32 offset=3960;
    do {
        ((AnimState *)((u8 *)gAnimPool+offset))->next=next;
        offset-=20;next--;
    }while(offset>=0);
    D_801032CC->next=0;
    gAnimFreeList=gAnimPool;
    gAnimActiveList=0;
}
