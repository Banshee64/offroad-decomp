/* kmc-flags: -g */
#include "offroad_scene.h"

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollObjHeightYaw(float, float, SceneObject *, s32, s32, u32);
extern void CollObjMeshHeight(float, float, SceneObject *, s32, s32, SceneObject *, s32);
extern void CollObjHeightRotated(float, float, SceneObject *, s32, s32, SceneObject *, u32);

/* Body variant of CollContactHeight: dispatch the point test on the body's
   flags word (0x14). */
void CollObjContactHeight(float x, float z, SceneObject *body, s32 key, s32 arg4)
{
    u32 flags = body->flags;
    s32 n;

    gCollNormalOut = key;
    gCollPointOut = arg4;
    if (flags & 8) {
        CollObjHeightYaw(x, z, body, key, arg4, flags);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        n = (s32)body->model;
        CollObjMeshHeight(body->pos.x - x, body->pos.z - z, body, key, arg4, body, n);
    } else {
        CollObjHeightRotated(x, z, body, key, arg4, body, flags);
    }
}
