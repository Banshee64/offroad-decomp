/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern void CollShapeHeightMesh(s32, s32, s32 *, s32, s32);

/* Set gCollNormalOut and run CollShapeHeightMesh on shape, local when its
 * flags bit 0 is set. x and z pass through as raw float bits. */
void CollShapeHeightMeshCall(s32 x, s32 z, s32 *shape, s32 normalOut)
{
    s32 bit = *shape & 1;

    gCollNormalOut = normalOut;
    CollShapeHeightMesh(x, z, shape, normalOut, bit);
}
