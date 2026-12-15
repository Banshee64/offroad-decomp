/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_track.h"

/* Step from section index to the section holding (x, z), coordinates
 * truncated (TrackSectionStep), and return that section's id. */
s32 TrackSectionAt(float x, float z, s32 index)
{
    TrackSectionStep(gTrackSections + index, (s32)x, (s32)z);
    return gStepSection->id;
}
