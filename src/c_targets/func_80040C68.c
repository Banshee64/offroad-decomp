/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern u32 **gObjActiveSentinel;
extern s32 D_8007F9B8;
extern u32 TrackSectionAt(float, float, s32);

/* Refresh *key for (x, z), then pick the listed node within its radius and
   key distance < 2 whose value in word 10 + slot is smallest. */
s32 ObjFindNearestAt(float x, float z, s32 *key, u32 **out, s32 unused, s32 slot)
{
    u32 *node;
    s32 best;
    s32 found = 0;

    *key = TrackSectionAt(x, z, *key);
    *out = 0;
    best = 0x7FFFFFFF;
    node = (u32 *)gObjActiveSentinel; /* list sentinel; its word 0 is the first node */
    for (node = (u32 *)node[0]; node != 0; node = (u32 *)node[0]) {
        s32 diff;
        float dx;
        float dz;
        float r;

        if (!(node[5] & 0x300)) {
            continue;
        }
        if (D_8007F9B8 != 0x8000 && (node[6] & 1)) {
            continue;
        }
        diff = *key - ((u8 *)node)[0x19];
        if (diff < 0) {
            diff = ((u8 *)node)[0x19] - *key;
        }
        if (diff >= 2) {
            continue;
        }
        dx = x - ((float *)node)[12];
        dx *= dx;
        dz = z - ((float *)node)[14];
        dz *= dz;
        r = *(float *)node[21];
        r *= r;
        if (dz + dx <= r && (s32)node[slot + 10] < best) {
            best = node[slot + 10];
            *out = node;
            found = 1;
        }
    }
    return found;
}
