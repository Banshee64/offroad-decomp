/* kmc-flags: -g */
#include "offroad_draw.h"
#include "offroad_os.h"

/* gSPSegment: G_MOVEWORD (0xBC) to G_MW_SEGMENT (6) at offset segment * 4. */
#define SEGMENT_COMMAND(pkt, segment, base)                                  \
    {                                                                        \
        DrawGfxCmd *_g = (pkt);                                              \
        _g->w0 = 0xBC000006 | ((segment) * 4 << 8);                          \
        _g->w1 = (base);                                                     \
    }

extern volatile s32 gFbDrawing;
extern u8 rspbootTextEnd[], rspbootTextStart[];

/* Point segments 1 and 2 at the current and the other gFramebuffers buffer
   (G_MOVEWORD/G_MW_SEGMENT), then fill in the graphics task for the given
   slot's display list. */
void GfxPrepareTask(s32 index)
{
    DrawGfxCmd *commands = (DrawGfxCmd *)(unsigned long)gGfxLists[index].start;

    SEGMENT_COMMAND(commands++, 1, gFramebuffers[gFbDrawing].address - 0x80000000U);
    SEGMENT_COMMAND(commands++, 2, gFramebuffers[gFbDrawing ^ 1].address - 0x80000000U);
    gGfxTask.ucodeBootSize = rspbootTextEnd - rspbootTextStart;
    gGfxTask.dataPtr = (void *)(unsigned long)gGfxLists[index].start;
    gGfxTask.dataSize = gGfxLists[index].length;
    gGfxTask.outputBuffSize = (void *)&gDmaCurrent; /* the output buffer ends at gDmaCurrent */
}

void AudioErrorStub(void) {}
