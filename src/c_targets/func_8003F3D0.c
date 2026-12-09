/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollObjMeshHeight(float, float, s32 *, s32, s32, s32 *, s32);
extern void CollObjHeightRotated(float, float, s32 *, s32, s32, s32 *, s32);

/* Like CollContactHeightNoMesh for the model-backed shapes: store the probe point,
 * then either sample the shape's own surface (flag 1, relative to the
 * shape position) or the world surface through CollObjHeightRotated. */
void CollObjHeightNoYaw(float x, float y, s32 *record, s32 d, s32 e)
{
    s32 flags = record[5];

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    gCollPointOut = e;
    if (flags & 1) {
        s32 n = record[21];

        CollObjMeshHeight(((float *)record)[12] - x, ((float *)record)[14] - y, record, d, e, record, n);
    } else {
        CollObjHeightRotated(x, y, record, d, e, record, flags);
    }
}
