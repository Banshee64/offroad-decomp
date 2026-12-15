/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_collision.h"


/* Alternate scan stride for the shared context-processing helper. */
s32 CollFindFace24(SceneModel *model) {
    gCollFaceStride = 0x18;
    return CollFindFace(model);
}

