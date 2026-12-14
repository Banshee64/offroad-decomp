/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern void CollItemHeightYaw(s32, s32, s32 *, s32, s32, s32);

/* Set the collision outputs and run CollItemHeightYaw on the record with its
 * flags word (word 0). x and z pass through as raw float bits. */
void CollItemHeightYawEntry(s32 x, s32 z, s32 *record, s32 normalOut, s32 pointOut)
{
    s32 flags = record[0];

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    CollItemHeightYaw(x, z, record, normalOut, pointOut, flags);
}
