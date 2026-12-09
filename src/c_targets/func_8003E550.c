/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightRot(float, float, s32 *, s32, s32 *);
extern void CollShapeHeightLocal(float, float, s32 *, s32, s32 *, s32);

/* Record the query point, then test it against record: flag 1 records
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
void CollShapeHeight(float x, float y, s32 *record, s32 d)
{
    s32 flag = record[0];

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flag & 1) {
        s32 n = record[1];
        CollShapeHeightLocal(((float *)record)[5] - x, ((float *)record)[7] - y, record, d, record, n);
    } else {
        CollShapeHeightRot(x, y, record, d, record);
    }
}
