/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 unk4;
    u8 pad8[0xC];
    float x;
    u8 pad18[0x4];
    float z;
} CollShape;

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightRot(float, float, CollShape *, s32, CollShape *);
extern void CollShapeHeightLocal(float, float, CollShape *, s32, CollShape *, s32);

/* Record the query point, then test it against shape: flag 1 shapes
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
void CollShapeHeight(float x, float y, CollShape *shape, s32 d)
{
    s32 flag = shape->flags;

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flag & 1) {
        s32 n = shape->unk4;
        CollShapeHeightLocal(shape->x - x, shape->z - y, shape, d, shape, n);
    } else {
        CollShapeHeightRot(x, y, shape, d, shape);
    }
}
