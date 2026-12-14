/* kmc-flags: -g */
/* Try cached face offsets first, then every face of the model from the
   captured base. `words` is retail's second copy of the model pointer
   (move s6,s3 at entry, lw 40(s6) after the cache loop). */
#include "offroad_scene.h"
extern u32 *gCollFaceCache;
extern u32 gCollFaceStride, gCollHitFaceOffset;
extern s32 CollPointInFace(u8 *, float *, float);

s32 CollFindFaceCached(SceneModel *model, s32 count)
{
    SceneModel *words;
    u32 offset, i, remaining;
    u8 *base;

    words = model;
    base = model->faces;
    if (count > 0) {
        remaining = count - 1;
        i = 0;
        do {
            offset = gCollFaceCache[i];
            if ((s32)offset >= 0 && CollPointInFace((u8 *)model->faces + offset, model->verts, 0.0f) == 1) goto found;
            remaining--;
            i++;
        } while ((s32)remaining >= 0);
    }
    remaining = words->lastFace;
    offset = 0;
    do {
        if (CollPointInFace(base + offset, model->verts, 1.0f) == 1) goto found;
        offset += gCollFaceStride;
    } while ((s32)--remaining >= 0);
    return 0;
found: /* shared tail of both searches */
    gCollHitFaceOffset = offset;
    return 1;
}
