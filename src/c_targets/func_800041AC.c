/* kmc-flags: -g */
/* Start an animation script on an object: take an AnimState from the free list, put it on the active list and set the first model (an alpha op first is applied and skipped). Returns the state, 0 when the pool is empty. */
#include "offroad_dma_matching.h"
extern u32 gAnimFreeList,gAnimActiveList;
u32 AnimStart(u32 *object,u32 *script)
{
    u32 *entry=(u32 *)(unsigned long)gAnimFreeList;
    u32 next;
    u32 result;
    if(!entry){result=0;goto done;}
    next=entry[0];
    entry[3]=0;entry[1]=(u32)(unsigned long)object;
    entry[4]=(u32)(unsigned long)script;entry[0]=gAnimActiveList;
    entry[2]=script[1];object[21]=script[2];
    gAnimActiveList=(u32)(unsigned long)entry;gAnimFreeList=next;
    if(entry[2]&0x10000000){
        object[23]=script[2]|0x60000000;
        entry[3]++;
        entry[2]=script[3];object[21]=script[4];
    }
    result=(u32)(unsigned long)entry;
done:
    return result;
}
