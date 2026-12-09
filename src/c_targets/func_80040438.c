/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gCollFaceCacheCount, gCollFaceStride;
extern void CollFindFaceCached(u32, u32);
void CollFindFace24Cached(u32 argument)
{
    u32 mode = gCollFaceCacheCount;
    gCollFaceStride = 24;
    CollFindFaceCached(argument, mode);
}
