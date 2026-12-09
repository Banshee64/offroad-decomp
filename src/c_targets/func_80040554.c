/* kmc-flags: -g */
/* Try cached offsets first, then the inclusive range from the captured base.
   `words` is retail's second copy of the object pointer (move s6,s3 at
   entry, lw 40(s6) after the cache loop). */
#include "offroad_types.h"
extern u32 *gCollFaceCache;
extern u32 gCollFaceStride, gCollHitFaceOffset;
extern s32 CollPointInFace(u32, u32, float);

s32 CollFindFaceCached(u32 *object, s32 count)
{
    u32 *words;
    u32 offset, i, remaining, base;

    words = object;
    base = object[11];
    if (count > 0) {
        remaining = count - 1;
        i = 0;
        do {
            offset = gCollFaceCache[i];
            if ((s32)offset >= 0 && CollPointInFace(object[11] + offset, object[8], 0.0f) == 1) goto found;
            remaining--;
            i++;
        } while ((s32)remaining >= 0);
    }
    remaining = words[10];
    offset = 0;
    do {
        if (CollPointInFace(base + offset, object[8], 1.0f) == 1) goto found;
        offset += gCollFaceStride;
    } while ((s32)--remaining >= 0);
    return 0;
found:
    gCollHitFaceOffset = offset;
    return 1;
}
