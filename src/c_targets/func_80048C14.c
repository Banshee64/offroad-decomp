/* kmc-flags: -g */
#include "offroad_track.h"
extern u8 gSectionFlags[];
extern TrackSection *gTrackSections;
extern void TrackSpawnSection(TrackSectionData *, s32);
/* Spawn the objects of every section that entered a window (flag 2 without
   flag 1), and mark every windowed section loaded (flags = 1). The section
   address is an integer sum, offset first: &gTrackSections[i] puts the base
   first and changes three words. */
void TrackLoadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 2) {
            if (!(flags & 1)) {
                TrackSection *section;
                section = (TrackSection *)((unsigned long)(i * 16) + (unsigned long)gTrackSections);
                TrackSpawnSection(section->data, section->id);
            }
            gSectionFlags[i] = 1;
        }
    }
}
