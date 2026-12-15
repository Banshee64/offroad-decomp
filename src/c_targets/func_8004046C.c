/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_collision.h"


/* Configure the scan stride used by the shared context-processing helper. */
s32 CollFindFace28(SceneModel *model) {
    gCollFaceStride = 0x1C;
    return CollFindFace(model);
}

