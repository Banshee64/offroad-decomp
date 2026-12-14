/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern void CollObjHeightYaw(s32, s32, s32 *, s32, s32, s32);

/* Object version of CollItemHeightYawEntry: set the collision outputs and
 * run CollObjHeightYaw with the object's flags word (word 5). x and z pass
 * through as raw float bits. */
void CollObjHeightYawEntry(s32 x, s32 z, s32 *record, s32 normalOut, s32 pointOut)
{
    s32 flags = record[5];

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    CollObjHeightYaw(x, z, record, normalOut, pointOut, flags);
}
