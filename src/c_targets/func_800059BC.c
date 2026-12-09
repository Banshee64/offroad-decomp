/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk0[0x4];
    s32 count;
    Vec3f *points;
    u8 unkC[0x3C - 0xC];
    s32 *distances;
    s32 base;
} Path;

typedef struct {
    s32 angle[3];
    float mtx[4][3];
    Vec3f eye;
} Camera; /* 0x48 bytes */

/* View of gCameraFollower (D_80096AA0, a racer-shaped 0x2F4-byte record)
   starting at its +0x34 section field; member names follow the racer. */
typedef struct {
    u32 section;
    Path *path;
    s32 prevPathPoint;
    s32 pathPoint;
    u8 unk10[0x1C - 0x10];
    s32 pathDist;
    u8 unk20[0x2F4 - 0x20];
} Record80096AD4;

extern s32 gCameraView;
extern s32 gNumPaths;
extern Path **gPaths;
extern Camera *gCamera;
extern Record80096AD4 D_80096AD4[];
extern s32 gPathDirection;
extern s32 gCameraTrackDist[];
extern u32 gPlayerSectionId[];

/* Find the path node (1 .. count - 3, over all gNumPaths paths) nearest
   to gCamera's eye x/z and make it the current view's pathPoint, with
   prevPathPoint one step back (or forward when gPathDirection is not 1).
   Then set the view's pathDist from the path's table and copy it to
   gCameraTrackDist. */
void CameraSnapFollower(void)
{
    float best = 99999997952.0f;
    s32 k;
    Path *bestPath = 0;
    s32 j;
    float dx;
    float dz;
    float d;
    Path *path;
    s32 count = gNumPaths;

    for (k = 0; k < count; k++) {
        path = gPaths[k];
        for (j = 1; j < path->count - 2; j++) {
            dx = gCamera->eye.x - path->points[j].x;
            dz = gCamera->eye.z - path->points[j].z;
            d = dx * dx + dz * dz;
            if (d < best) {
                D_80096AD4[gCameraView].pathPoint = j;
                best = d;
                bestPath = path;
            }
        }
    }
    D_80096AD4[gCameraView].path = bestPath;
    if (gPathDirection == 1) {
        D_80096AD4[gCameraView].prevPathPoint = D_80096AD4[gCameraView].pathPoint - 1;
    } else {
        D_80096AD4[gCameraView].prevPathPoint = D_80096AD4[gCameraView].pathPoint + 1;
    }
    gCameraTrackDist[gCameraView] = D_80096AD4[gCameraView].pathDist =
        bestPath->distances[D_80096AD4[gCameraView].prevPathPoint] + bestPath->base;
    D_80096AD4[gCameraView].section = gPlayerSectionId[gCameraView];
}
