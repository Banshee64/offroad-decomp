/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* Like CollContactHeightNoMesh for the model-backed shapes: store the probe point,
 * then either sample the shape's own surface (flag 1, relative to the
 * shape position) or the world surface through CollObjHeightRotated. */
float CollObjHeightNoYaw(float x, float z, SceneObject *obj, float *normalOut, float *pointOut)
{
    s32 flags = obj->flags;
    float result;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        s32 model = (s32)obj->model;

        result = CollObjMeshHeight(obj->pos.x - x, obj->pos.z - z, obj, normalOut, pointOut, obj, (float *)model); /* the model, read as words */
    } else {
        result = CollObjHeightRotated(x, z, obj, normalOut, pointOut, obj, flags);
    }
    return result;
}
