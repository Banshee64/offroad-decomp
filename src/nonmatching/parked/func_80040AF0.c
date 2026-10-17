/* Parked non-matching draft (2026-10-17): asm_diff 210 (from 220). The
 * induction pointer is &item->z because z is the last field read (loop.c
 * builds the giv base from the last-found giv); `entry += 68` reuses the
 * entry register. Left: retail adds the first four counts before loading
 * the last three; a do-while(0) barrier after the sums gives that, so retail
 * has a block or line boundary there. */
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
    Item80040AF0 *item;

    entry += 68;
    item = (Item80040AF0 *)entry + skip;
    while (n-- > 0) {
        if (item->flags & 0x200) {
            float dx;
            float dz;
            float r;

            dx = x - item->x;
            dx *= dx;
            r = *item->radius;
            r *= r;
            dz = z - item->z;
            dz *= dz;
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
