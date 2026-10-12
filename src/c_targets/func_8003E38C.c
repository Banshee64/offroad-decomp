#include "offroad_dma_matching.h"
extern s32 D_8006DA10;
extern u32 D_80102058,D_8010389C[],D_801001AC[],D_801001BC[];
extern u32 D_8007F85C,D_8007F860,D_8007F868;
/* Returns the input ID when unresolved, otherwise a cached or linked address. */
u32 func_8003E38C(u32 *object,s32 id,u32 position,u32 hint)
{
    DMA_LOCAL(u32,node,"$12")=hint;
    DMA_LOCAL(u32,result,"$13")=(u32)id;
    s32 i;
    u32 delta;
    DMA_LOCAL(u32,tag,"$5");
    DMA_LOCAL(u32,flags,"$7");
    DMA_LOCAL(u32,first,"$3");
    DMA_LOCAL(u32,second,"$2");
    SCHEDULER_RESULT(u32,output);
    if((s32)hint<0){
        flags=(s32)((s16 *)(unsigned long)hint)[12];
        if(flags==result){result=hint;goto done;}
    }
    for(i=0;i<D_8006DA10;i++){
        delta=position-D_8010389C[i];
        if((s32)delta<0)delta+=D_80102058;
        delta-=D_801001AC[i];
        if((s32)D_801001BC[i]>=(s32)delta)break;
    }
    if(i==D_8006DA10)goto done;
    second=(u32)id<<16;
    flags=object[0];
    first=flags&0x100;
    DMA_KEEP(first);
    tag=second|0x8000;
    if(first)node=D_8007F85C;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : : "$2");
#endif
    second=flags&0x200;
    DMA_KEEP(second);
    if(second)node=D_8007F860;
    if(first)goto search;
    if(second)goto search;
    node=D_8007F868;
search:
    do {
        flags=((u32 *)(unsigned long)node)[1];node=flags;
        if(!flags)goto done;
    }while(((u32 *)(unsigned long)node)[6]!=tag);
    flags=((u32 *)(unsigned long)node)[5];
    result=node;
    second=flags&0x800;
    if(second){
        result=((u32 *)(unsigned long)node)[2];
        if((s32)result<0)goto done;
        result=node;
    }
done:
    output=result;
    SCHEDULER_RETURN_BARRIER(output);
    return output;
}
SCHEDULER_RETURN_TAIL();
