/* Parked non-matching draft (2026-10-12): asm_diff penalty 220.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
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

extern u8 *D_80103AFC;
extern float func_8003E4B8(float, float, Item80040AF0 *, s32);

/* Test (x, z) against the flag-0x200 items of track section *index (items
   after six count words); return the first func_8003E4B8 hit, or the
   0x007FFFFF "no hit" value. */
float func_80040AF0(float x, float z, s32 *index, s32 arg)
{
    u8 *entry = *(u8 **)(D_80103AFC + *index * 16 + 12);
    s32 *counts = (s32 *)(entry + 40);
    s32 skip = counts[0] + counts[1] + counts[2] + counts[3] + counts[4] + counts[5];
    s32 n = counts[6] - skip;
    Item80040AF0 *item = (Item80040AF0 *)(entry + 68) + skip;

    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;
            float r;

            dx = x - item->x;
            dx *= dx;
            dz = z - item->z;
            dz *= dz;
            r = *item->radius;
            r *= r;
            if (dz + dx <= r) {
                float result = func_8003E4B8(x, z, item, arg);

                if (result != 1.17549421e-38f) {
                    return result;
                }
            }
        }
        item++;
    }
    return 1.17549421e-38f;
}
