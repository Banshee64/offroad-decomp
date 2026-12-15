/* kmc-flags: -g */
#include "offroad_collision.h"

/* Set gCollNormalOut and run CollShapeHeightMesh on shape, local when its
 * flags bit 0 is set. x and z pass through as raw float bits. */
float CollShapeHeightMeshCall(float x, float z, TrackItem *shape, float *normalOut)
{
    s32 bit = shape->flags & 1;

    gCollNormalOut = normalOut;
    return CollShapeHeightMesh(x, z, shape, normalOut, bit);
}
