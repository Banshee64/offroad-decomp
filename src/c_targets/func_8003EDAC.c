/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    s32 unk4;
    u8 unk8[0x14 - 0x8];
    float x;
    float unk18;
    float z;
} Shape;

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollItemHeightYaw(float, float, Shape *, s32, s32, u32);
extern void CollContactHeightLocal(float, float, Shape *, s32, s32, Shape *, s32);
extern void CollContactHeightRot(float, float, Shape *, s32, s32, Shape *);

/* Test point (x, z) against `shape` by its kind: flag 8 shapes via
   CollItemHeightYaw, flag 1 shapes relative to their origin via CollContactHeightLocal,
   the rest via CollContactHeightRot. Records the query in gCollNormalOut/gCollPointOut
   and the point in gCollProbeX/gCollProbeZ. */
void CollContactHeight(float x, float z, Shape *shape, s32 key, s32 arg4)
{
    u32 flags = shape->flags;
    s32 n;

    gCollNormalOut = key;
    gCollPointOut = arg4;
    if (flags & 8) {
        CollItemHeightYaw(x, z, shape, key, arg4, flags);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        n = shape->unk4;
        CollContactHeightLocal(shape->x - x, shape->z - z, shape, key, arg4, shape, n);
    } else {
        CollContactHeightRot(x, z, shape, key, arg4, shape);
    }
}
