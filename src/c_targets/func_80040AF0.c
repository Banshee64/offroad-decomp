/* kmc-flags: -g */
/* Walks a collision cell's item list (after the six count words) and returns
   the first surface height CollShapeHeightAny finds for a flagged item whose
   radius covers (x, z). The induction pointer is &item->z because z is the
   last field read. A second item pointer `cursor` holds the list base and
   then the current item for the radius read; that extra use orders the count loads as in retail. */
#include "offroad_track.h"

extern TrackSection *gTrackSections;
extern float CollShapeHeightAny(float, float, TrackItem *, s32);

/* Test (x, z) against the flag-0x200 items of track section *index (items
   after six count words); return the first CollShapeHeightAny hit, or
   1.17549421e-38f (FLT_MIN) for no hit. */
float CollSectionItemsHeight(float x, float z, s32 *index, s32 normalOut)
{
    TrackSectionData *entry = gTrackSections[*index].data;
    s32 *counts = entry->groupCount;
    s32 skip = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    s32 n = counts[6] - skip;
    TrackItem *item;
    TrackItem *cursor;
    float radiusSq;

    /* the items follow the six group counts and itemCount */
    cursor = entry->items;
    item = cursor + skip;
    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;

            dx = x - item->pos.x;
            dx *= dx;
            cursor = item;
            radiusSq = cursor->model->radius;
            radiusSq *= radiusSq;
            dz = z - item->pos.z;
            dz *= dz;
            if (dz + dx <= radiusSq) {
                float result = CollShapeHeightAny(x, z, item, normalOut);

                if (result != 1.17549421e-38f) {
                    return result;
                }
            }
        }
        item++;
    }
    return 1.17549421e-38f;
}
