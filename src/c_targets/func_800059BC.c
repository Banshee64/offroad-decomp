/* kmc-flags: -g */
#include "offroad_camera.h"
#include "offroad_track.h"

typedef TrackPath Path;

extern s32 gCameraView;
extern s32 gNumPaths;
extern Path **gPaths;
extern Camera *gCamera;
extern Racer gCameraFollower[];
extern s32 gPathDirection;
extern s32 gCameraTrackDist[];
extern u32 gPlayerSectionId[];

/* Find the path node (1 .. count - 3, over all gNumPaths paths) nearest
   to gCamera's eye x/z and make it the current view's pathPoint, with
   prevPathPoint one step back (or forward when gPathDirection is not 1).
   Then set the view's pathDist from the path's table and copy it to
   gCameraTrackDist. The record updated is the view's gCameraFollower entry. */
void CameraSnapFollower(void)
{
    float best = 99999997952.0f;
    s32 k;
    Path *bestPath = 0;
    s32 j;
    float dx;
    float dz;
    float distSq;
    Path *path;
    s32 count = gNumPaths;

    for (k = 0; k < count; k++) {
        path = gPaths[k];
        for (j = 1; j < path->count - 2; j++) {
            dx = gCamera->eye.x - path->left[j].x;
            dz = gCamera->eye.z - path->left[j].z;
            distSq = dx * dx + dz * dz;
            if (distSq < best) {
                gCameraFollower[gCameraView].pathPoint = j;
                best = distSq;
                bestPath = path;
            }
        }
    }
    gCameraFollower[gCameraView].path = bestPath;
    if (gPathDirection == 1) {
        gCameraFollower[gCameraView].prevPathPoint = gCameraFollower[gCameraView].pathPoint - 1;
    } else {
        gCameraFollower[gCameraView].prevPathPoint = gCameraFollower[gCameraView].pathPoint + 1;
    }
    gCameraTrackDist[gCameraView] = gCameraFollower[gCameraView].pathDist =
        bestPath->dist[gCameraFollower[gCameraView].prevPathPoint] + bestPath->baseDist;
    gCameraFollower[gCameraView].section = gPlayerSectionId[gCameraView];
}
