/* kmc-flags: -g */
#include "offroad_track.h"
extern TrackSection *gTrackSections, *gStepSection;
extern s32 TrackSectionStep(TrackSection *, s32, s32);

/* TrackSectionAt for an object: step from section index to the section holding
   the object's x and z and return that section's id. */
u32 TrackObjSectionAt(SceneObject *object, s32 index)
{
    u32 result;
    TrackSection *base;
    TrackSection *record;
    float x, z;
    s32 ix, iz;
    /* Select one neighboring record, then return its ID, not its address. */
    base = gTrackSections;
    index = (u32)index << 4;
    x = object->pos.x;
    z = object->pos.z;
    record = (TrackSection *)((unsigned long)base + (u32)index);
    ix = (s32)x;
    iz = (s32)z;
    TrackSectionStep(record, ix, iz);
    result = gStepSection->id;
    return result;
}
