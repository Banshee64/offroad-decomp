/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x14];
    s32 flags;
    u8 pad18[0x18];
    float pos[3];
    u8 pad3C[0x18];
    s32 model;
} SceneObj;

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollObjMeshHeight(float, float, SceneObj *, s32, s32, SceneObj *, s32);
extern void CollObjHeightRotated(float, float, SceneObj *, s32, s32, SceneObj *, s32);

/* Like CollContactHeightNoMesh for the model-backed shapes: store the probe point,
 * then either sample the shape's own surface (flag 1, relative to the
 * shape position) or the world surface through CollObjHeightRotated. */
void CollObjHeightNoYaw(float x, float y, SceneObj *obj, s32 d, s32 e)
{
    s32 flags = obj->flags;

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    gCollPointOut = e;
    if (flags & 1) {
        s32 n = obj->model;

        CollObjMeshHeight(obj->pos[0] - x, obj->pos[2] - y, obj, d, e, obj, n);
    } else {
        CollObjHeightRotated(x, y, obj, d, e, obj, flags);
    }
}
