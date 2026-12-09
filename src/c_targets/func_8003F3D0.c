/* kmc-flags: -g */
#include "offroad_scene.h"

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollObjMeshHeight(float, float, SceneObject *, s32, s32, SceneObject *, s32);
extern void CollObjHeightRotated(float, float, SceneObject *, s32, s32, SceneObject *, s32);

/* Like CollContactHeightNoMesh for the model-backed shapes: store the probe point,
 * then either sample the shape's own surface (flag 1, relative to the
 * shape position) or the world surface through CollObjHeightRotated. */
void CollObjHeightNoYaw(float x, float y, SceneObject *obj, s32 d, s32 e)
{
    s32 flags = obj->flags;

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    gCollPointOut = e;
    if (flags & 1) {
        s32 n = (s32)obj->model;

        CollObjMeshHeight(obj->pos.x - x, obj->pos.z - y, obj, d, e, obj, n);
    } else {
        CollObjHeightRotated(x, y, obj, d, e, obj, flags);
    }
}
