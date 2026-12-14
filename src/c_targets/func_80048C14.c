/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSectionFlags[];
extern u32 *gTrackSections;
extern void TrackSpawnSection(u32, u32);
/* Spawn the objects of every section that entered a window (flag 2 without
   flag 1), and mark every windowed section loaded (flags = 1). */
void TrackLoadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 2) {
            if (!(flags & 1)) {
                u32 * record;
                record = (u32 *)((unsigned long)(i * 16) + (unsigned long)gTrackSections);
                TrackSpawnSection(record[3], record[1]);
            }
            gSectionFlags[i] = 1;
        }
    }
}
