/* Camera height/pitch update (2,316 bytes): blends the yaw target from the
 * racer's lane, then probes the ground under three points of the camera
 * (CameraProbeGround) and eases the pitch towards the nearest clearance.
 * Matching notes:
 * - k (the probe's cached cell, passed by address) is seeded from the
 *   racer's cell in its own local startCell: retail loads it early into a0 and
 *   stores it to k's stack slot just before the first probe. The old draft
 *   never initialised k.
 * - The truncated camera distance goes through the loop counter i
 *   (`i = gCameraProbeOffset;` then `mtx[2] * i`): retail's mfc1/mtc1 pair uses the
 *   loop counter's register a2, and with i global the index temporaries
 *   take retail's a1/a3/v1.
 * - reach = camDist - gCameraProbeOffset with camDist loaded early (before the gCameraTerrainFlags reset)
 *   in its own local and gCameraProbeOffset read again: the separate temporaries
 *   give retail's f22/f20, and with only two refs reach is the register
 *   reload spills (f30 spill, reach in s5) instead of y1.
 * - The final 0.2/0.5 scale has its own local sc (f2), not lane (f12).
 * - goto near/far: retail has one copy of each lane clamp tail, entered
 *   from both arms (writing the tails out in each arm does not match).
 * - Statement order of the probe set-up block and the declaration order
 *   (pseudo numbers, allocation ties) come from dependency-checked
 *   searches; a host differential test (2,000 seeds) shows the same
 *   behaviour as the draft with k initialised. */
/* kmc-flags: -g */
#include "offroad_camera.h"
#include "offroad_track.h"

extern s32 gCameraView;
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern Racer gCameraFollower[];
extern s32 gCameraRoadHeading[];
extern SceneObject *gCameraTargets[];
extern u32 gCameraTerrainFlags[];
extern TrackSection *gTrackSections;
extern float gCameraRoadWidth[];
extern CameraParams gCameraTarget[];
extern s32 gCameraEasing[];
extern s32 gCameraMode[];
extern s32 *gCameraModePitchAdj[];
extern float *gScratchMtx;
extern float gCameraProbeOffset;
extern Camera *gCamera;
extern TrackItem *gCameraGroundCell[]; /* CameraProbeGround's ground item */
extern float gCameraPitchDist[];
extern s32 gTrack;
extern void CameraLoadParams(CameraParams *, s32);
extern s32 AngleAtan2Lerp(float, float);
extern float CameraProbeGround(float, float, s32 *);

void CameraAdjustToRoad(CameraParams *src)
{
    float camDist;
    s32 target;
    float dz;
    Racer *racer;
    s32 k;
    float z2;
    s32 base;
    s32 i;
    float dx;
    float dist;
    float lane;
    float t;
    float y1;
    float cx;
    float cy;
    float sc;
    float *mtx;
    float y2;
    float x2;
    s32 *table;
    float dy;
    s32 startCell;
    float cz;
    float reach;

    CameraLoadParams(src, 0);
    racer = &gRacers[gPlayerRacers[gCameraView]];
    base = gCameraRoadHeading[gCameraView];
    if ((racer->flags | gCameraFollower[gCameraView].flags) & 0x100) {
        base -= 0x80000000;
    }
    target = src->yaw;
    base -= gCameraTargets[gCameraView]->angle[1];
    if ((gCameraTerrainFlags[gCameraView] |= gTrackSections[gCameraFollower[gCameraView].section].flags & 2) == 0) {
        racer = &gRacers[gPlayerRacers[gCameraView]];
        for (i = 0; i < 4; i++) {
            gCameraTerrainFlags[gCameraView] |= racer->wheel[i].terrainFlags;
        }
    }
    if (gCameraTerrainFlags[gCameraView] != 0) {
        lane = gCameraFollower[gCameraView].laneTarget;
        if (lane <= 0.5f) {
            t = lane - 0.15f;
            k = AngleAtan2Lerp(t * gCameraRoadWidth[gCameraView], gCameraTarget[gCameraView].dist);
            if (gCameraFollower[gCameraView].flags & 0x100) {
                k = -k;
                goto far;
            }
        near:
            base += k;
            if (base < target) {
                gCameraEasing[gCameraView] = 0;
                target = base;
            }
        } else {
            t = lane - 0.85f;
            k = AngleAtan2Lerp(t * gCameraRoadWidth[gCameraView], gCameraTarget[gCameraView].dist);
            if (gCameraFollower[gCameraView].flags & 0x100) {
                k = -k;
                goto near;
            }
        far:
            base += k;
            if (target < base) {
                target = base;
            }
        }
    }
    target = (s32)((float)(target - gCameraTarget[gCameraView].yaw) * 0.05f);
    if (target > 0x038E38E5) {
        target = 0x038E38E5;
    } else if (target < -0x038E38E5) {
        target = -0x038E38E5;
    }
    gCameraTarget[gCameraView].yaw += target;
    target = src->pitch;
    table = gCameraModePitchAdj[gCameraMode[gCameraView]];
    if (table != 0) {
        target += table[gCameraTargets[gCameraView]->kind];
    }
    startCell = gCameraFollower[gCameraView].section;
    i = gCameraProbeOffset;
    camDist = gCameraTarget[gCameraView].dist;
    mtx = gScratchMtx;
    reach = camDist - gCameraProbeOffset;
    gCameraTerrainFlags[gCameraView] = 0;
    cx = gCamera->eye.x - mtx[1] * 215.00002f + mtx[2] * i;
    cz = gCamera->eye.z - mtx[9] * 215.00002f + mtx[10] * i;
    dy = mtx[4] * 268.8f;
    cy = gCamera->eye.y - mtx[5] * 215.00002f + mtx[6] * i;
    dz = mtx[8] * 268.8f;
    dx = mtx[0] * 268.8f;
    target -= gCameraTarget[gCameraView].pitch;
    y1 = cy + dy;
    x2 = cx - dx;
    k = startCell;
    y2 = cy - dy;
    z2 = cz - dz;
    t = CameraProbeGround(cx + dx, cz + dz, &k);
    dist = 9000.0f;
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->kind & 0xFF0000;
        if (y1 - t < dist) {
            dist = y1 - t;
        }
    }
    t = CameraProbeGround(cx, cz, &k);
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->kind & 0xFF0000;
        if (cy - t < dist) {
            dist = cy - t;
        }
    }
    t = CameraProbeGround(x2, z2, &k);
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->kind & 0xFF0000;
        if (y2 - t < dist) {
            dist = y2 - t;
        }
    }
    dist -= 32.0f;
    if (dist + 64.0f < gCameraPitchDist[gCameraView]) {
        if ((gTrackSections[racer->section].flags & 2) && gTrack == 0) {
            if (gCameraMode[gCameraView] == 2) {
                dist = gCameraPitchDist[gCameraView] - 960.0f;
            } else if (gCameraMode[gCameraView] == 1) {
                dist = gCameraPitchDist[gCameraView] - 480.0f;
            } else {
                dist = gCameraPitchDist[gCameraView] - 64.0f;
            }
        } else {
            dist = gCameraPitchDist[gCameraView] - 64.0f;
        }
    }
    gCameraPitchDist[gCameraView] = dist;
    base = AngleAtan2Lerp(dist, reach);
    if (base < (s32)0xE0000000) {
        base = 0xE0000000;
    }
    if (base < target) {
        target = base;
    }
    sc = 0.2f;
    if (gCameraEasing[gCameraView] != 0) {
        sc = 0.5f;
    }
    gCameraTarget[gCameraView].pitch += (s32)(target * sc);
}
