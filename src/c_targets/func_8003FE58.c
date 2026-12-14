/* kmc-flags: -g */
#include "offroad_scene.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern void CollObjHeightYaw(s32, s32, SceneObject *, s32, s32, s32);

/* Object version of CollItemHeightYawEntry: set the collision outputs and
 * run CollObjHeightYaw with the object's flags word. x and z pass
 * through as raw float bits. */
void CollObjHeightYawEntry(s32 x, s32 z, SceneObject *object, s32 normalOut, s32 pointOut)
{
    s32 flags = object->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    CollObjHeightYaw(x, z, object, normalOut, pointOut, flags);
}
