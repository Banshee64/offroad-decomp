/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 *gTrackSections, *D_8015E5CC;
extern s32 TrackSectionStep(u32 *, s32, s32);

/* Query a 16-byte record with truncated X/Z; return word 1 of the result
 * block, read after the call. */
u32 TrackSectionAt(float x, float z, s32 index)
{
    TrackSectionStep(gTrackSections + index * 4, (s32)x, (s32)z);
    return D_8015E5CC[1];
}
