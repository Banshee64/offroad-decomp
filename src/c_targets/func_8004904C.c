/* kmc-flags: -g */
#include "offroad_track.h"
extern TrackSection *gTrackSections, *gStepSection;

/* The section data's edge list is {count, count x {x0, z0, x1, z1}} for the
   forward edges, then the same for the backward edges.  If (x, z) is on the
   inner side of an edge, gStepSection moves to the neighbouring section
   (or the wrap section gTrackSections when the section's flag says so) and the
   direction is returned; otherwise gStepSection = record and 0 is returned.
   The gotos keep retail's block order: the exits sit after the main return
   and share the wrap/found tails (structured guards and if/else exits do
   not match). */
s32 TrackSectionStep(TrackSection *record, s32 x, s32 z)
{
    s32 *cursor;
    TrackSection *selected;
    s32 x0, z0;
    s32 remaining;
    s32 delta;
    float dx, dz;
    float product;
    float zero;
    s32 count;

    cursor = (s32 *)record->data;
    x0 = *cursor++;
    remaining = x0 - 1;
    count = x0;
    x0 = *cursor;
    if (count == 0) goto backward_edges;
    if (remaining < 0) goto backward_edges;
    {
        zero = 0.0f;
        do {
            s32 x1, z1;

            cursor++;
            z0 = *cursor;
            delta = x - x0;
            cursor++;
            x1 = *cursor++;
            z1 = *cursor;
            dx = delta;
            delta = z - z0;
            z0 -= z1;
            dz = z0;
            product = dz * dx;
            x0 = x1 - x0;
            dx = x0;
            dz = delta;
            dz = dx * dz + product;
            cursor++;
            if (zero <= dz) goto forward;
            x0 = *cursor;
        } while (--remaining >= 0);
    }
backward_edges:
    x0--;
    remaining = x0;
    if (x0 >= 0) {
        cursor++;
        x0 = *cursor;
        zero = 0.0f;
        do {
            s32 x1, z1;

            cursor++;
            z0 = *cursor;
            delta = x - x0;
            cursor++;
            x1 = *cursor++;
            z1 = *cursor;
            dx = delta;
            delta = z - z0;
            z0 -= z1;
            dz = z0;
            product = dz * dx;
            x0 = x1 - x0;
            dx = x0;
            dz = delta;
            dz = dx * dz + product;
            cursor++;
            if (zero <= dz) goto backward;
            x0 = *cursor;
        } while (--remaining >= 0);
    }
    gStepSection = record;
    return 0;

backward:
    x0 = -1;
    if (record->flags & 1) goto wrap;
    selected = record - 1;
    goto found;
forward:
    x0 = 1;
    if ((s32)record->flags < 0) goto wrap;
    selected = record + 1;
    goto found;
wrap:
    selected = gTrackSections;
found:
    gStepSection = selected;
    return x0;
}
