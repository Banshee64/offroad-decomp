/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float unk34;
    float z;
    u8 unk3C[0x54 - 0x3C];
    s32 unk54;
} Body;

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollObjHeightYaw(float, float, Body *, s32, s32, u32);
extern void CollObjMeshHeight(float, float, Body *, s32, s32, Body *, s32);
extern void CollObjHeightRotated(float, float, Body *, s32, s32, Body *, u32);

/* Body variant of CollContactHeight: dispatch the point test on the body's
   flags word (0x14). */
void CollObjContactHeight(float x, float z, Body *body, s32 key, s32 arg4)
{
    u32 flags = body->flags;
    s32 n;

    gCollNormalOut = key;
    gCollPointOut = arg4;
    if (flags & 8) {
        CollObjHeightYaw(x, z, body, key, arg4, flags);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        n = body->unk54;
        CollObjMeshHeight(body->x - x, body->z - z, body, key, arg4, body, n);
    } else {
        CollObjHeightRotated(x, z, body, key, arg4, body, flags);
    }
}
