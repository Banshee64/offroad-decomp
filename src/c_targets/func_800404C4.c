/* kmc-flags: -g */
/* Search the model's faces (0..lastFace) for the point; record the winning face offset. */
#include "offroad_scene.h"
extern u32 gCollFaceStride, gCollHitFaceOffset;
extern s32 CollPointInFace(u8 *, float *, float);
s32 CollFindFace(SceneModel *model)
{
    s32 remaining = model->lastFace;
    u8 *base = model->faces;
    u32 offset = 0;
    do {
        if (CollPointInFace(base + offset, model->verts, -1.0f) == 1) {
            gCollHitFaceOffset = offset;
            return 1;
        }
        offset += gCollFaceStride;
    } while (--remaining >= 0);
    return 0;
}
