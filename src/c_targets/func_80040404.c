/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gCollFaceCacheCount, gCollFaceStride;
extern void CollFindFaceCached(u32, u32);
/* Find the face under the probe in model with 28-byte faces, trying the
 * cached face offsets first. */
void CollFindFace28Cached(u32 model)
{
    u32 cacheCount = gCollFaceCacheCount;
    gCollFaceStride = 28;
    CollFindFaceCached(model, cacheCount);
}
