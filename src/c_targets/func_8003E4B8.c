/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 unk4;
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
} Shape;

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightMesh(float, float, Shape *, s32, s32);
extern void CollShapeHeightRot(float, float, Shape *, s32, Shape *);
extern void CollShapeHeightLocal(float, float, Shape *, s32, Shape *, s32);

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
void CollShapeHeightAny(float x, float y, Shape *record, s32 d)
{
    s32 flags = record->flags;
    s32 n;

    gCollNormalOut = d;
    if (flags & 8) {
        CollShapeHeightMesh(x, y, record, d, flags & 1);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flags & 1) {
        n = record->unk4;
        CollShapeHeightLocal(record->x - x, record->z - y, record, d, record, n);
    } else {
        CollShapeHeightRot(x, y, record, d, record);
    }
}
