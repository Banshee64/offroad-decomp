/* kmc-flags: -g */
#include "offroad_types.h"

/* One RSP display-list command (gbi Gfx words). */
typedef struct DisplayCommand {
    u32 w0;
    u32 w1;
} DisplayCommand;

/* gbi commands without parameters: gDPFullSync (0xE9), gSPEndDisplayList (0xB8). */
#define NO_PARAM_COMMAND(pkt, command)                                       \
    {                                                                        \
        DisplayCommand *_g = (pkt);                                          \
        _g->w0 = (u32)(command) << 24;                                       \
        _g->w1 = 0;                                                          \
    }

extern DisplayCommand *gDisplayListHead;
extern volatile s32 gGfxBufferIndex;
extern u32 D_80103AE0;
extern u32 gGfxLists[][5];
extern volatile s32 gGfxListReady;
extern void VideoKick(void);

/* Close the frame's display list and record its length for the current slot. */
void GfxEndList(void)
{
    u32 length;

    D_80103AE0++;
    NO_PARAM_COMMAND(gDisplayListHead++, 0xE9);
    NO_PARAM_COMMAND(gDisplayListHead++, 0xB8);
    length = (u32)(unsigned long)gDisplayListHead - gGfxLists[gGfxBufferIndex][0];
    gGfxLists[gGfxBufferIndex][2] = length;
    gGfxListReady = gGfxBufferIndex;
    gGfxBufferIndex = -1;
    VideoKick();
}
