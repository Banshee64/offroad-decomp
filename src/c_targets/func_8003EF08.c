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
extern void CollContactHeightLocal(float, float, Shape *, s32, s32, Shape *, s32);
extern void CollContactHeightRot(float, float, Shape *, s32, s32, Shape *);

/* Like CollContactHeight without the flag-8 case. Note: retail reads the
   flags through a pointer that is never initialised (it uses whatever is
   in v0 on entry); `unset` reproduces that. */
void CollContactHeightNoMesh(float x, float z, Shape *shape, s32 key, s32 arg4)
{
    Shape *unset;
    u32 flags = unset->flags;
    s32 n;

    gCollNormalOut = key;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = arg4;
    if (flags & 1) {
        n = shape->unk4;
        CollContactHeightLocal(shape->x - x, shape->z - z, shape, key, arg4, shape, n);
    } else {
        CollContactHeightRot(x, z, shape, key, arg4, shape);
    }
}
