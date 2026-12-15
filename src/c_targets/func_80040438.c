/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_scene.h"
#include "offroad_collision.h"
/* Find the face under the probe in model with 24-byte faces, trying the
 * cached face offsets first. */
s32 CollFindFace24Cached(SceneModel *model)
{
    u32 cacheCount = gCollFaceCacheCount;
    gCollFaceStride = 24;
    return CollFindFaceCached(model, cacheCount);
}
