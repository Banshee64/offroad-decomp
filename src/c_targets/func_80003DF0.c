/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x40];
    s32 pathPoint;
    u8 pad44[0x70 - 0x44];
    Vec3f pos;
    Vec3f vel;
    u8 pad88[0x2F4 - 0x88];
} Racer; /* 0x2F4 bytes */

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);

void RacerVelTowardPath(Racer *racer)
{
    s32 index = racer->pathPoint + 3;

    gXformVertsPtr->x = (gPathEdgeA[index].x + gPathEdgeB[index].x) * 0.5f - racer->pos.x;
    gXformVertsPtr->z = (gPathEdgeA[index].z + gPathEdgeB[index].z) * 0.5f - racer->pos.z;
    racer->vel.x = AngleSinCosLerp(AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z), &racer->vel.z) * 31.288889f;
    racer->vel.z *= 31.288889f;
}
