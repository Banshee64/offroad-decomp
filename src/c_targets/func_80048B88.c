/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSectionFlags[];
extern u32 *gTrackSections;
extern void ObjFreeTagged(u32, u32);
/* Free the objects of every section that is loaded (flag 1) but no longer in a
   window (flag 2), and clear its flags. */
void TrackUnloadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 1) {
            if (!(flags & 2)) {
                u32 * base;
                u32 *record;
                base = gTrackSections;
                record = (u32 *)((unsigned long)(i * 16) + (unsigned long)base);
                ObjFreeTagged((record[1] << 16) | 0x8000, 0x00ff8000);
                gSectionFlags[i] = 0;
            }
        }
    }
}
