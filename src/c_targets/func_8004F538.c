/* kmc-flags: -g */
/* Start a frame's display list: claim the first free list buffer if none is selected (-1 if none is free), record the frame parity and point gDisplayListHead at the buffer. The gotos keep retail's block order (selected-buffer block before the search loop); if/loop forms put the search first. */
#include "offroad_dma_matching.h"
#include "offroad_gfx.h"
#include "offroad_race.h"
extern volatile s32 gGfxBufferIndex;
extern u32 D_800971D0,D_80096374; /* D_80096374 = D_800971D0 is their only use */
s32 GfxBeginList(void)
{
    s32 index=0;
    if(gGfxBufferIndex<0)goto search;
    goto selected;
found:
    gGfxLists[index].free=0;
    gGfxBufferIndex=index;
selected:
    {
        u32 first=gGfxBufferIndex,second=gGfxBufferIndex;
        u32 buffer;
        D_80096374=D_800971D0;
        buffer=gGfxLists[first].start;
        gGfxLists[second].parity=gFrameParity;
        gDisplayListHead=(Gfx *)buffer;
        return 0;
    }
search:
    do {
        if(gGfxLists[index].free)goto found;
        index++;
    }while(index<2);
    return -1;
}
