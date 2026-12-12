/* kmc-flags: -g */
#include "offroad_draw.h"

/* gbi commands without parameters: gDPFullSync (0xE9), gSPEndDisplayList (0xB8). */
#define NO_PARAM_COMMAND(pkt, command)                                       \
    {                                                                        \
        DrawGfxCmd *_g = (pkt);                                              \
        _g->w0 = (u32)(command) << 24;                                       \
        _g->w1 = 0;                                                          \
    }

extern DrawGfxCmd *gDisplayListHead;
extern volatile s32 gGfxBufferIndex;
extern u32 gGfxListsSubmitted;
extern u32 gGfxLists[][5];
extern volatile s32 gGfxListReady;
extern void VideoKick(void);

/* Close the frame's display list and record its length for the current slot. */
void GfxEndList(void)
{
    u32 length;

    gGfxListsSubmitted++;
    NO_PARAM_COMMAND(gDisplayListHead++, 0xE9);
    NO_PARAM_COMMAND(gDisplayListHead++, 0xB8);
    length = (u32)(unsigned long)gDisplayListHead - gGfxLists[gGfxBufferIndex][0];
    gGfxLists[gGfxBufferIndex][2] = length;
    gGfxListReady = gGfxBufferIndex;
    gGfxBufferIndex = -1;
    VideoKick();
}
