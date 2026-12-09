/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern void CollShapeHeightMesh(s32, s32, s32 *, s32, s32);

void CollShapeHeightMeshCall(s32 a, s32 b, s32 *flags, s32 d)
{
    s32 bit = *flags & 1;

    gCollNormalOut = d;
    CollShapeHeightMesh(a, b, flags, d, bit);
}
