/* kmc-flags: -g */
/* Allocate descriptor state and publish its first object values; null on exhaustion. */
#include "offroad_dma_matching.h"
extern u32 gAnimFreeList,gAnimActiveList;
u32 AnimStart(u32 *object,u32 *descriptor)
{
    u32 *entry=(u32 *)(unsigned long)gAnimFreeList;
    u32 next;
    u32 result;
    if(!entry){result=0;goto done;}
    next=entry[0];
    entry[3]=0;entry[1]=(u32)(unsigned long)object;
    entry[4]=(u32)(unsigned long)descriptor;entry[0]=gAnimActiveList;
    entry[2]=descriptor[1];object[21]=descriptor[2];
    gAnimActiveList=(u32)(unsigned long)entry;gAnimFreeList=next;
    if(entry[2]&0x10000000){
        object[23]=descriptor[2]|0x60000000;
        entry[3]++;
        entry[2]=descriptor[3];object[21]=descriptor[4];
    }
    result=(u32)(unsigned long)entry;
done:
    return result;
}
