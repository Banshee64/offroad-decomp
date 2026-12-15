/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* Body variant of CollContactHeight: dispatch the point test on the body's
   flags word (0x14). */
float CollObjContactHeight(float x, float z, SceneObject *body, float *key, float *pointOut)
{
    u32 flags = body->flags;
    float result;
    s32 model;

    gCollNormalOut = key;
    gCollPointOut = pointOut;
    if (flags & 8) {
        return CollObjHeightYaw(x, z, body, key, pointOut, flags);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = (s32)body->model;
        result = CollObjMeshHeight(body->pos.x - x, body->pos.z - z, body, key, pointOut, body, (float *)model); /* the model, read as words */
    } else {
        result = CollObjHeightRotated(x, z, body, key, pointOut, body, flags);
    }
    return result;
}
