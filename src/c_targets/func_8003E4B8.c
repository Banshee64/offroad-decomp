/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightMesh(float, float, s32 *, s32, s32);
extern void CollShapeHeightRot(float, float, s32 *, s32, s32 *);
extern void CollShapeHeightLocal(float, float, s32 *, s32, s32 *, s32);

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
void CollShapeHeightAny(float x, float y, s32 *record, s32 d)
{
    s32 flags = record[0];
    s32 n;

    gCollNormalOut = d;
    if (flags & 8) {
        CollShapeHeightMesh(x, y, record, d, flags & 1);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flags & 1) {
        n = record[1];
        CollShapeHeightLocal(((float *)record)[5] - x, ((float *)record)[7] - y, record, d, record, n);
    } else {
        CollShapeHeightRot(x, y, record, d, record);
    }
}
