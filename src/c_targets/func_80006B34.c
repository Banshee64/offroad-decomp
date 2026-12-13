/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gCameraView;
extern Racer gCameraFollower[];
extern u8 gCameraGroundNormal[];
extern s32 gCameraGroundCell[];
extern s32 gCameraGroundHit[];
extern void CollGroundHeightSkip(s32, s32, s32, void *, s32 *, s32 *);
extern void CollGroundHeight(s32, s32, s32, void *, s32 *, s32 *);

/* b and c are passed through unchanged to the callee. */
void CameraProbeGround(s32 unused, s32 b, s32 c)
{
    s32 i = gCameraView;
    float t = gCameraFollower[i].laneTarget;

    if (t < 0.0f) {
        CollGroundHeightSkip(i, b, c, gCameraGroundNormal, &gCameraGroundCell[i], &gCameraGroundHit[i]);
    } else if (t > 1.0f) {
        CollGroundHeightSkip(i, b, c, gCameraGroundNormal, &gCameraGroundCell[i], &gCameraGroundHit[i]);
    } else {
        CollGroundHeight(i, b, c, gCameraGroundNormal, &gCameraGroundCell[i], &gCameraGroundHit[i]);
    }
}
