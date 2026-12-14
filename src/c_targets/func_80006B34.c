/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gCameraView;
extern Racer gCameraFollower[];
extern u8 gCameraGroundNormal[];
extern s32 gCameraGroundCell[];
extern s32 gCameraGroundHit[];
extern void CollGroundHeightSkip(s32, s32, s32, void *, s32 *, s32 *);
extern void CollGroundHeight(s32, s32, s32, void *, s32 *, s32 *);

/* Ground probe for the current view: CollGroundHeightSkip when the camera follower is off the road (laneTarget outside 0..1), else CollGroundHeight. x and z arrive in f12/f14 and reach the callee untouched (callers declare it float (float, float, s32 *)); b is passed on unread, cell is the cached cell pointer. */
void CameraProbeGround(s32 unused, s32 b, s32 cell)
{
    s32 view = gCameraView;
    float lane = gCameraFollower[view].laneTarget;

    if (lane < 0.0f) {
        CollGroundHeightSkip(view, b, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    } else if (lane > 1.0f) {
        CollGroundHeightSkip(view, b, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    } else {
        CollGroundHeight(view, b, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    }
}
