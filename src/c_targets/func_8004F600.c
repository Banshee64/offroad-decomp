/* kmc-flags: -g */
#include "offroad_gfx.h"
#include "offroad_os.h"

extern volatile s32 gGfxBufferIndex;
extern u32 gGfxListsSubmitted;
extern volatile s32 gGfxListReady;
extern void VideoKick(void);

/* Close the frame's display list and record its length for the current slot. */
void GfxEndList(void)
{
    u32 length;

    gGfxListsSubmitted++;
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    length = (u32)(unsigned long)gDisplayListHead - gGfxLists[gGfxBufferIndex].start;
    gGfxLists[gGfxBufferIndex].length = length;
    gGfxListReady = gGfxBufferIndex;
    gGfxBufferIndex = -1;
    VideoKick();
}
