/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_collision.h"

/* Object version of CollItemHeightYawEntry: set the collision outputs and
 * run CollObjHeightYaw with the object's flags word. x and z pass
 * through as raw float bits. */
float CollObjHeightYawEntry(float x, float z, SceneObject *object, float *normalOut, float *pointOut)
{
    s32 flags = object->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    return CollObjHeightYaw(x, z, object, normalOut, pointOut, flags);
}
