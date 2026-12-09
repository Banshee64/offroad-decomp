/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

/* Part of a 0x2F4-byte per-player record; the true record start is
   unknown, so this view begins at the first field used here. */
typedef struct {
    s32 from;
    s32 to;
    u8 unk8[0x14 - 0x8];
    s32 unk14;
    s32 unk18;
    float unk1C;
    float blend;
    u8 unk24[0x2F4 - 0x24];
} Record80096ADC;

extern s32 gCameraView;
extern Record80096ADC D_80096ADC[];
extern u8 *gCurPath;
extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern float gCameraRoadClearance[];
extern u8 *gCamera;
extern float FloatRecipSafe(float);

/* Interpolate a height between the player's current path nodes (from/to)
   using the gPathEdgeA and gPathEdgeB node pairs, then ease the player's
   gCameraRoadClearance entry 33% towards field 0x40 of gCamera minus it. */
void CameraUpdateRoadClear(void)
{
    s32 from = D_80096ADC[gCameraView].from;
    s32 to = D_80096ADC[gCameraView].to;
    s32 *dist = *(s32 **)(gCurPath + 0x3C);
    float inv = FloatRecipSafe((float)(dist[to] - dist[from]));
    float hFrom;
    float hTo;
    float h;

    hFrom = D_80096ADC[gCameraView].blend * (gPathEdgeB[from].y - gPathEdgeA[from].y) + gPathEdgeA[from].y;
    hTo = D_80096ADC[gCameraView].blend * (gPathEdgeB[to].y - gPathEdgeA[to].y) + gPathEdgeA[to].y;
    h = (float)(D_80096ADC[gCameraView].unk18 - D_80096ADC[gCameraView].unk14) * inv * (hTo - hFrom) + hFrom;
    gCameraRoadClearance[gCameraView] = gCameraRoadClearance[gCameraView] * 0.67f + (*(float *)(gCamera + 0x40) - h) * 0.33f;
}
