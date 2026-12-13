/* kmc-flags: -g */
/* Acquire the first pending buffer when none is selected, then publish its state. */
#include "offroad_dma_matching.h"
extern volatile s32 gGfxBufferIndex;
extern u32 D_800971D0,D_80096374,gFrameParity,gDisplayListHead; /* D_80096374 = D_800971D0 is their only use */
extern u32 gGfxLists[][5]; /* {start, ?, length, free, frame parity} */
s32 GfxBeginList(void)
{
    s32 index=0;
    if(gGfxBufferIndex<0)goto search;
    goto selected;
found:
    gGfxLists[index][3]=0;
    gGfxBufferIndex=index;
selected:
    {
        u32 first=gGfxBufferIndex,second=gGfxBufferIndex;
        u32 buffer;
        D_80096374=D_800971D0;
        buffer=gGfxLists[first][0];
        gGfxLists[second][4]=gFrameParity;
        gDisplayListHead=buffer;
        return 0;
    }
search:
    do {
        if(gGfxLists[index][3])goto found;
        index++;
    }while(index<2);
    return -1;
}
