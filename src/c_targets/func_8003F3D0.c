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
void CollObjHeightNoYaw(float x, float z, SceneObject *obj, s32 normalOut, s32 pointOut)
{
    s32 flags = obj->flags;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        s32 model = (s32)obj->model;

        CollObjMeshHeight(obj->pos.x - x, obj->pos.z - z, obj, normalOut, pointOut, obj, model);
    } else {
        CollObjHeightRotated(x, z, obj, normalOut, pointOut, obj, flags);
    }
}
