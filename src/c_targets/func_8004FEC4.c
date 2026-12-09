/* kmc-flags: -g */
#include "offroad_types.h"

/* One RSP display-list command (gbi Gfx words). */
typedef struct DisplayCommand {
    u32 w0;
    u32 w1;
} DisplayCommand;

/* gSPSegment: G_MOVEWORD (0xBC) to G_MW_SEGMENT (6) at offset segment * 4. */
#define SEGMENT_COMMAND(pkt, segment, base)                                  \
    {                                                                        \
        DisplayCommand *_g = (pkt);                                          \
        _g->w0 = 0xBC000006 | ((segment) * 4 << 8);                          \
        _g->w1 = (base);                                                     \
    }

extern u32 gGfxLists[][5], gFramebuffers[][2];
extern volatile s32 gFbDrawing;
extern u8 D_80069D70[], D_80069CA0[], gDmaCurrent[];
extern OffroadOSTask gGfxTask;

/* Point segments 1 and 2 at the current and the other gFramebuffers buffer
   (G_MOVEWORD/G_MW_SEGMENT), then fill in the graphics task for the given
   slot's display list. */
void GfxPrepareTask(s32 index)
{
    DisplayCommand *commands = (DisplayCommand *)(unsigned long)gGfxLists[index][0];

    SEGMENT_COMMAND(commands++, 1, gFramebuffers[gFbDrawing][0] - 0x80000000U);
    SEGMENT_COMMAND(commands++, 2, gFramebuffers[gFbDrawing ^ 1][0] - 0x80000000U);
    gGfxTask.ucodeBootSize = D_80069D70 - D_80069CA0;
    gGfxTask.dataPtr = (void *)(unsigned long)gGfxLists[index][0];
    gGfxTask.dataSize = gGfxLists[index][2];
    gGfxTask.outputBuffSize = gDmaCurrent;
}

void AudioErrorStub(void) {}
