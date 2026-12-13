/* kmc-flags: -g */
/* Walks a collision cell's item list (after the six count words) and returns
   the first surface height CollShapeHeightAny finds for a flagged item whose
   radius covers (x, z). The induction pointer is &item->z because z is the
   last field read. A second item pointer p holds the list base and then the current item for the radius
   read; that extra use orders the count loads as in retail. */
#include "offroad_track.h"

extern TrackSection *gTrackSections;
extern float CollShapeHeightAny(float, float, TrackItem *, s32);

/* Test (x, z) against the flag-0x200 items of track section *index (items
   after six count words); return the first CollShapeHeightAny hit, or the
   0x007FFFFF "no hit" value. */
float CollSectionItemsHeight(float x, float z, s32 *index, s32 arg)
{
    TrackSectionData *entry = gTrackSections[*index].data;
    s32 *counts = entry->groupCount;
    s32 skip = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    s32 n = counts[6] - skip;
    TrackItem *item;
    TrackItem *p;
    float r;

    /* the items follow the six group counts and itemCount */
    p = entry->items;
    item = p + skip;
    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;

            dx = x - item->pos.x;
            dx *= dx;
            p = item;
            r = p->model->radius;
            r *= r;
            dz = z - item->pos.z;
            dz *= dz;
            if (dz + dx <= r) {
                float result = CollShapeHeightAny(x, z, item, arg);

                if (result != 1.17549421e-38f) {
                    return result;
                }
            }
        }
        item++;
    }
    return 1.17549421e-38f;
}
