/* kmc-flags: -g */
/* Acquire the first pending buffer when none is selected, then publish its state. */
#include "offroad_dma_matching.h"
extern volatile s32 gGfxBufferIndex;
extern u32 D_800971D0,D_80096374,gFrameParity,gDisplayListHead;
extern u32 gGfxLists[],D_80105EBC[],D_80105EC0[];
s32 GfxBeginList(void)
{
    s32 index=0;
    u32 offset;
    if(gGfxBufferIndex<0)goto search;
    goto selected;
found:
    *(u32 *)((u8 *)D_80105EBC+offset)=0;
    gGfxBufferIndex=index;
selected:
    {
        u32 first=gGfxBufferIndex,second=gGfxBufferIndex;
        u32 buffer;
        D_80096374=D_800971D0;
        buffer=gGfxLists[first*5];
        D_80105EC0[second*5]=gFrameParity;
        gDisplayListHead=buffer;
        return 0;
    }
search:
    offset=0;
    do {
        if(*(u32 *)((u8 *)D_80105EBC+offset))goto found;
        index++;offset+=20;
    }while(index<2);
    return -1;
}
