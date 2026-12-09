/* kmc-flags: -g */
#include "offroad_types.h"
/* Flag and submit every queued command entry, then empty the queue. */
extern u32 gTextQuadCount, gTextQuads[];
extern void GfxDrawSprite(u32 *);
void TextFlushBatch(void)
{
    u32 *command = gTextQuads;
    while (--gTextQuadCount != (u32)-1) {
        command[0] |= 0x200;
        GfxDrawSprite(command);
        command += 15;
    }
    gTextQuadCount = 0;
}
