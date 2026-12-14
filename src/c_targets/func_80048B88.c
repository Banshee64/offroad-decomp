/* kmc-flags: -g */
#include "offroad_track.h"
extern u8 gSectionFlags[];
extern TrackSection *gTrackSections;
extern void ObjFreeTagged(u32, u32);
/* Free the objects of every section that is loaded (flag 1) but no longer in a
   window (flag 2), and clear its flags. The section address is formed as
   offset + base in integers: retail adds in that order (&base[i] swaps it). */
void TrackUnloadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 1) {
            if (!(flags & 2)) {
                TrackSection *base;
                TrackSection *record;
                base = gTrackSections;
                record = (TrackSection *)(i * sizeof(TrackSection) + (u32)base);
                ObjFreeTagged((record->id << 16) | 0x8000, 0x00ff8000);
                gSectionFlags[i] = 0;
            }
        }
    }
}
