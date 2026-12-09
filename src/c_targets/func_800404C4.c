/* kmc-flags: -g */
/* Search an inclusive candidate range; record the winning offset. */
#include "offroad_types.h"
extern u32 gCollFaceStride, gCollHitFaceOffset;
extern s32 CollPointInFace(u32, u32, float);
s32 CollFindFace(u32 *object)
{
    s32 remaining = object[10];
    u32 base = object[11];
    u32 offset = 0;
    do {
        if (CollPointInFace(base + offset, object[8], -1.0f) == 1) {
            gCollHitFaceOffset = offset;
            return 1;
        }
        offset += gCollFaceStride;
    } while (--remaining >= 0);
    return 0;
}
