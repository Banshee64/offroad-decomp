/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCameraView;
extern u8 D_80096AF8[]; /* float field of 0x2F4-byte records */
extern u8 D_80088070[];
extern s32 D_801001DC[];
extern s32 D_800969B8[];
extern void CollGroundHeightSkip(s32, s32, s32, void *, s32 *, s32 *);
extern void CollGroundHeight(s32, s32, s32, void *, s32 *, s32 *);

/* b and c are passed through unchanged to the callee. */
void CameraProbeGround(s32 unused, s32 b, s32 c)
{
    s32 i = gCameraView;
    float t = *(float *)(D_80096AF8 + i * 0x2F4);

    if (t < 0.0f) {
        CollGroundHeightSkip(i, b, c, D_80088070, &D_801001DC[i], &D_800969B8[i]);
    } else if (t > 1.0f) {
        CollGroundHeightSkip(i, b, c, D_80088070, &D_801001DC[i], &D_800969B8[i]);
    } else {
        CollGroundHeight(i, b, c, D_80088070, &D_801001DC[i], &D_800969B8[i]);
    }
}
