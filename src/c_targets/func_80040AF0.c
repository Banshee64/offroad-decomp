/* kmc-flags: -g */
/* Walks a collision cell's item list (after the six count words) and returns
   the first surface height CollShapeHeightAny finds for a flagged item whose
   radius covers (x, z). The induction pointer is &item->z because z is the
   last field read; `entry += 68` reuses the entry register. A second item
   pointer p holds the list base and then the current item for the radius
   read; that extra use orders the count loads as in retail. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    float *radius;
    u8 unk8[12];
    float x;
    float unk18;
    float z;
    u8 unk20[4];
} Item80040AF0; /* 36 bytes */

extern u8 *gTrackSections;
extern float CollShapeHeightAny(float, float, Item80040AF0 *, s32);

/* Test (x, z) against the flag-0x200 items of track section *index (items
   after six count words); return the first CollShapeHeightAny hit, or the
   0x007FFFFF "no hit" value. */
float CollSectionItemsHeight(float x, float z, s32 *index, s32 arg)
{
    u8 *entry = *(u8 **)(gTrackSections + *index * 16 + 12);
    s32 *counts = (s32 *)(entry + 40);
    s32 skip = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    s32 n = counts[6] - skip;
    Item80040AF0 *item;
    Item80040AF0 *p;
    float r;

    entry += 68;
    p = (Item80040AF0 *)entry;
    item = p + skip;
    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;

            dx = x - item->x;
            dx *= dx;
            p = item;
            r = *p->radius;
            r *= r;
            dz = z - item->z;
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
