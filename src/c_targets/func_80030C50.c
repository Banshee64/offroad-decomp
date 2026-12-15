/* kmc-flags: -g */
#include "offroad_draw.h"
/* Flag and submit every queued text quad, then empty the queue. */
extern DrawBlit gTextQuads[];
void TextFlushBatch(void)
{
    DrawBlit *command = gTextQuads;
    while (--gTextQuadCount != -1) {
        command->flags |= 0x200;
        GfxDrawSprite(command);
        command++;
    }
    gTextQuadCount = 0;
}
