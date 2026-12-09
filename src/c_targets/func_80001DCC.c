/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk0[0x20];
    float steer;
    u8 unk24[0x40 - 0x24];
    s32 index;
    u8 unk44[0x58 - 0x44];
    float lane;
    u8 unk5C[0x60 - 0x5C];
    s32 unk60;
    u8 unk64[0x70 - 0x64];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x98 - 0x7C];
    float heading;
    u8 unk9C[0xF0 - 0x9C];
    float speed;
} Racer;

typedef struct {
    u8 unk0[0x44];
    s32 *dist;
} Course;

extern s32 D_8006BFC8[];
extern s32 D_80087FE4;
extern s32 D_80087FE8;
extern s32 D_80087FEC;
extern float D_80087FF0;
extern float D_80087FF4;
extern float D_80087FF8;
extern float D_80087FFC;
extern float D_80088000;
extern float D_80088004;
extern Vec3f *D_80088008;
extern Vec3f *D_8008800C;
extern Vec3f D_80088010;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern Course *gCurPath;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);
extern s32 MathAngleFromFloat(float *);

/* AI steering: averages the offset to the racing line over a speed-dependent
   number of path points ahead (gPathEdgeA/gPathEdgeB blended by r->lane),
   then eases r->steer toward the signed square of the heading error.
   The two named locals (right, start) are what reproduce retail's register
   choice in the loop setup. */
void AiSteer(Racer *r)
{
    s32 i;
    s32 k;
    Vec3f *right;
    s32 start;
    Vec3f *sum;
    float scale;
    float sq;

    D_80087FE8 = r->speed * 0.0340904f;
    if (D_80087FE8 > 7) {
        D_80087FE8 = 7;
    }
    D_80087FF0 = 0.0f;
    start = D_8006BFC8[D_80087FE8];
    D_80087FEC = start;
    D_80087FE8++;
    D_80088000 = 1.0f - r->lane;
    D_80088004 = r->lane;
    right = gPathEdgeB;
    sum = &D_80088010;
    sum->x = 0.0f;
    sum->z = 0.0f;
    D_8008800C = right;
    D_80088008 = gPathEdgeA;
    for (i = 0; i < D_80087FE8; i++) {
        k = r->index + i + D_80087FEC;
        D_80088010.x += (D_80088000 * D_80088008[k].x + D_80088004 * D_8008800C[k].x) - r->x;
        D_80088010.z += (D_80088000 * D_80088008[k].z + D_80088004 * D_8008800C[k].z) - r->z;
        D_80087FE4 = k;
        D_80087FF4 = gCurPath->dist[k];
        if (i == 0) {
            D_80087FF8 = D_80087FF4;
        } else {
            D_80087FF0 += D_80087FF4 - D_80087FF8;
        }
    }
    scale = FloatRecipSafe(D_80087FE8);
    D_80088010.x *= scale;
    D_80088010.z *= scale;
    r->unk60 = D_80087FF0 * scale;
    D_80088008 = &gPathEdgeA[r->index] + 1;
    D_8008800C = &gPathEdgeB[r->index] + 1;
    D_80088010.x = D_80088010.x * 0.55f + ((D_80088000 * D_80088008->x + D_80088004 * D_8008800C->x) - r->x) * 0.45f;
    D_80088010.z = D_80088010.z * 0.55f + ((D_80088000 * D_80088008->z + D_80088004 * D_8008800C->z) - r->z) * 0.45f;
    D_80087FFC = AngleAtan2Lerp(D_80088010.x, D_80088010.z) - MathAngleFromFloat(&r->heading);
    scale = D_80087FFC * 8.679926e-9f;
    sq = (scale < 0.0f) ? scale * -scale : scale * scale;
    r->steer += (sq - r->steer) * 0.33f;
    if (r->steer > 1.0f) {
        r->steer = 1.0f;
    } else if (r->steer < -1.0f) {
        r->steer = -1.0f;
    }
}
