/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gTrackSections, *gStepSection;
extern s32 TrackSectionStep(u32 *, s32, s32);

/* TrackSectionAt for an object: step from section index to the section holding
   the object's x and z (words 12 and 14) and return that section's id. */
u32 TrackObjSectionAt(float *object, s32 index)
{
    u32 result;
    u32 *base;
    u32 *record;
    float x, z;
    s32 ix, iz;
    /* Select one neighboring record, then return its ID, not its address. */
    base = gTrackSections;
    index = (u32)index << 4;
    x = object[12];
    z = object[14];
    record = (u32 *)((unsigned long)base + (u32)index);
    ix = (s32)x;
    iz = (s32)z;
    TrackSectionStep(record, ix, iz);
    result = gStepSection[1];
    return result;
}
