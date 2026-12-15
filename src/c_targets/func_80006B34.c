/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_camera.h"
#include "offroad_collision.h"
extern Racer gCameraFollower[];
extern u8 gCameraGroundNormal[];
extern s32 gCameraGroundHit[];

/* Ground probe for the current view: CollGroundHeightSkip when the camera follower is off the road (laneTarget outside 0..1), else CollGroundHeight, returning its ground height at x/z. cell is the caller's cached cell. */
float CameraProbeGround(float x, float z, s32 *cell)
{
    s32 view = gCameraView;
    float lane = gCameraFollower[view].laneTarget;
    float height;

    if (lane < 0.0f) {
        height = CollGroundHeightSkip(x, z, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    } else if (lane > 1.0f) {
        height = CollGroundHeightSkip(x, z, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    } else {
        height = CollGroundHeight(x, z, cell, gCameraGroundNormal, &gCameraGroundCell[view], &gCameraGroundHit[view]);
    }
    return height;
}
