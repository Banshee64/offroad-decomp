/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gTrackSections, *gStepSection;
extern s32 TrackSectionStep(u32 *, s32, s32);

/* Step from section index to the section holding (x, z), coordinates
 * truncated (TrackSectionStep), and return that section's id. */
u32 TrackSectionAt(float x, float z, s32 index)
{
    TrackSectionStep(gTrackSections + index * 4, (s32)x, (s32)z);
    return gStepSection[1];
}
