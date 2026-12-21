/* Race camera: follow modes, keyframes, easing and ground checks
 * (0x80004420-0x80006EE4).
 * Part of the camera object 0x80004420-0x80007760. CameraStartKeyTrack
 * (0x80006EE4) and CameraStartDemo (0x80007088) stay in src/c_targets: they
 * store gCameraEasing, gCameraKeyIndex and gCameraKeyClock as volatile
 * scalars, and the functions here need them as plain arrays. camera_start.c
 * holds the rest of the object. */
/* module: 0x80004420 0x80006EE4 */
/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_draw.h"
#include "offroad_racer.h"
#include "offroad_race.h"
#include "offroad_types.h"
#include "offroad_names.h"
#include "offroad_track.h"
#include "offroad_scene.h"
#include "offroad_collision.h"

extern void (*gCameraModeFuncs[])(void);
extern s32 gCameraEasing[];
extern s32 gCameraRacer[];
extern float CameraNitroPullback(void);
extern s32 gCameraKeyIndex[], gCameraKeyClock[];
extern float FloatRecipSafe(float);
extern CameraParams *gCameraPresets[];
extern void CameraLoadParams(CameraParams *, s32);
extern void CameraUpdateFollower(void);
extern s32 gStartTime;
extern CameraParams gCameraPreset2;
extern CameraParams gCameraPreset0;
extern s32 gLinkSlot;
extern void CameraEaseKeyParams(CameraParams *);
extern Racer gCameraFollower[];
extern CameraParams gCameraPreset11; /* gCameraPresets[11] */
extern s32 AngleAtan2(float, float);
extern CameraKeyTrack gCameraKeysMode6;
extern CameraKeyTrack gCameraKeysMode7;
extern s32 gCameraTrackDist[];
extern u32 gPlayerSectionId[];
extern struct RacerPath *gCurPath;
extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 gCameraPrevPos[];
extern s32 gCameraRoadHeading[];
extern void PathSelectCurrent(Racer *);
extern void PathUpdateProgress(Racer *);
extern float PathRoadFraction(Racer *);
extern void CameraUpdateRoadClear(void);
extern s32 *gCameraModeDistAdj[];
extern s32 *gCameraModePitchAdj[];
extern float gCameraProbeOffset;
extern u8 gCameraGroundNormal[];
extern s32 gCameraGroundHit[];
extern CameraParams gCameraPreset5;

/* Per-frame camera task for the view in the task (player): run the view's camera mode
   function, rebuild its inverse view matrix and cache the sine/cosine of its yaw. */
void CameraTask(void)
{
    s32 view = TASK_CTX(PlayerTask)->player;

    gCameraView = view;
    gCamera = &gCameras[view];
    gCameraModeFuncs[gCameraMode[view]]();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    gCameraYawSin[gCameraView] = AngleSinCos(gCamera->angle[1], &gCameraYawCos[gCameraView]);
    TaskSetNext(TASK_CTX(PlayerTask)->callback, 1);
}

/* Update and return the current player's gCameraNitroPull zoom: grows by 57.6
   up to 576 while the followed racer's 0x2BC timer runs and gNitroCamFrames
   frames remain (counting it down once at the limit), otherwise shrinks
   by 76.8 towards 0. Always 0 in two-player games or camera mode 0. */
float CameraNitroPullback(void)
{
    if (gCameraMode[gCameraView] == 0 || gNumPlayers == 2) {
        return 0.0f;
    }
    if (gRacers[gPlayerRacers[gCameraView]].nitroTimer != 0 && gNitroCamFrames > 0) {
        if (gCameraNitroPull[gCameraView] < 576.0f) {
            gCameraNitroPull[gCameraView] += 57.6f;
        } else {
            gNitroCamFrames--;
        }
    } else if (0.0f < gCameraNitroPull[gCameraView]) {
        gCameraNitroPull[gCameraView] -= 76.8f;
    }
    return gCameraNitroPull[gCameraView];
}

/* Camera follow step for the current view slot: eases the pitch, yaw, roll,
   distance and height record toward the target (0.6 and 0.3 for height
   and distance), blends the camera angles, clamps the pitch in 1P modes 1
   and 2, rebuilds the view matrix and places the eye behind the target.
   The delta updates run height, pitch, yaw, dist, roll; the slot address is
   `base + gCameraView` through a local base, which emits the symbol load
   before the index shift (so it takes v0, as in retail). */

void CameraFollow(CameraParams *target)
{
    s32 *moving;
    s32 *base;
    s32 dpitch;
    s32 dyaw;
    s32 droll;
    float dheight;
    float ddist;
    float back;
    float angle;
    Racer *racer;

    base = gCameraEasing;
    moving = base + gCameraView;
    if (*moving != 0) {
        dpitch = target->pitch - gCameraSmoothed[gCameraView].pitch;
        dyaw = target->yaw - gCameraSmoothed[gCameraView].yaw;
        dheight = (target->height - gCameraSmoothed[gCameraView].height) * 0.6f;
        droll = target->roll - gCameraSmoothed[gCameraView].roll;
        ddist = (target->dist - gCameraSmoothed[gCameraView].dist) * 0.3f;
        gCameraSmoothed[gCameraView].height += dheight;
        gCameraSmoothed[gCameraView].pitch += dpitch;
        gCameraSmoothed[gCameraView].yaw += dyaw;
        gCameraSmoothed[gCameraView].dist += ddist;
        gCameraSmoothed[gCameraView].roll += droll;
        *moving = (s32)dheight | (s32)ddist | dpitch | dyaw | droll;
    } else {
        gCameraSmoothed[gCameraView].height = target->height;
        gCameraSmoothed[gCameraView].dist = target->dist;
        gCameraSmoothed[gCameraView].pitch = target->pitch;
        gCameraSmoothed[gCameraView].yaw = target->yaw;
        gCameraSmoothed[gCameraView].roll = target->roll;
    }
    racer = &gRacers[gCameraRacer[gCameraView]];
    if (racer->flags & 0x30) {
        dpitch = 0;
        droll = 0;
        dyaw = 0;
    } else {
        dpitch = ((gCameraSmoothed[gCameraView].pitch + gCameraTargets[gCameraView]->angle[0]) - gCamera->angle[0]) * target->followRate[0];
        droll = ((gCameraSmoothed[gCameraView].roll + gCameraTargets[gCameraView]->angle[2]) - gCamera->angle[2]) * target->followRate[2];
        dyaw = ((gCameraSmoothed[gCameraView].yaw + gCameraTargets[gCameraView]->angle[1]) - gCamera->angle[1]) * target->followRate[1];
    }
    angle = (gCamera->angle[0] + dpitch) * target->blend[0] + (1.0f - target->blend[0]) * gCameraSmoothed[gCameraView].pitch;
    gCamera->angle[0] = MathAngleFromFloat(&angle);
    angle = (gCamera->angle[2] + droll) * target->blend[2] + (1.0f - target->blend[2]) * gCameraSmoothed[gCameraView].roll;
    gCamera->angle[2] = MathAngleFromFloat(&angle);
    angle = (gCamera->angle[1] + dyaw) * target->blend[1] + (1.0f - target->blend[1]) * gCameraSmoothed[gCameraView].yaw;
    gCamera->angle[1] = MathAngleFromFloat(&angle);
    if (!(racer->flags & 0x30) && (u32)(gCameraMode[gCameraView] - 1) < 2 && gNumPlayers < 2) {
        if (gCamera->angle[0] > target->pitch) {
            gCamera->angle[0] = target->pitch;
        }
    }
    MtxEuler(gCamera->angle, gScratchMtx->m);
    back = gCameraSmoothed[gCameraView].dist + CameraNitroPullback();
    gCamera->eye.x = gScratchMtx->m[0][1] * gCameraSmoothed[gCameraView].height - gScratchMtx->m[0][2] * back + gCameraTargets[gCameraView]->pos.x;
    gCamera->eye.y = gScratchMtx->m[1][1] * gCameraSmoothed[gCameraView].height - gScratchMtx->m[1][2] * back + gCameraTargets[gCameraView]->pos.y;
    gCamera->eye.z = gScratchMtx->m[2][1] * gCameraSmoothed[gCameraView].height - gScratchMtx->m[2][2] * back + gCameraTargets[gCameraView]->pos.z;
}

/* Advance the current player's keyframe track: step to the next key when
   the clock passes its time (wrapping at `count`), then interpolate the
   gCameraKeyParams record between the current and next keys and advance the
   clock by gFrameTicks. dist and height are interpolated through the s32 delta as
   well, so they step in whole units (as in retail). */
void CameraKeyframeStep(CameraKeyTrack *track)
{
    s32 *times = track->times;
    s32 *durations = track->durations;
    s32 key;
    CameraParams *from;
    CameraParams *to;
    s32 elapsed;
    float fraction;
    s32 delta;

    if (gCameraKeyClock[gCameraView] >= times[gCameraKeyIndex[gCameraView]]) {
        gCameraKeyIndex[gCameraView]++;
    }
    if (gCameraKeyIndex[gCameraView] == track->count) {
        gCameraKeyClock[gCameraView] -= times[gCameraKeyIndex[gCameraView] - 1];
        gCameraKeyIndex[gCameraView] = 0;
    }
    key = gCameraKeyIndex[gCameraView];
    from = track->keys[key];
    to = track->keys[key + 1];
    if (key > 0) {
        elapsed = gCameraKeyClock[gCameraView] - times[key - 1];
    } else {
        elapsed = gCameraKeyClock[gCameraView];
    }
    fraction = (float)elapsed * FloatRecipSafe((float)durations[gCameraKeyIndex[gCameraView]]);
    delta = (s32)((float)(to->pitch - from->pitch) * fraction);
    gCameraKeyParams[gCameraView].pitch = from->pitch + delta;
    delta = (s32)((float)(to->yaw - from->yaw) * fraction);
    gCameraKeyParams[gCameraView].yaw = from->yaw + delta;
    delta = (s32)((float)(to->roll - from->roll) * fraction);
    gCameraKeyParams[gCameraView].roll = from->roll + delta;
    delta = (s32)((to->dist - from->dist) * fraction);
    gCameraKeyParams[gCameraView].dist = from->dist + delta;
    delta = (s32)((to->height - from->height) * fraction);
    gCameraKeyParams[gCameraView].height = from->height + delta;
    gCameraKeyClock[gCameraView] += gFrameTicks;
}

/* Apply the current player's mode: modes 1 and 2 use CameraAdjustToRoad, anything
   else CameraLoadParams(..., 1); then refresh the player's record. */
void CameraModeFollow(void)
{
    switch (gCameraMode[gCameraView]) {
    case 1:
    case 2:
        CameraAdjustToRoad(gCameraPresets[gCameraMode[gCameraView]]);
        break;
    default:
        CameraLoadParams(gCameraPresets[gCameraMode[gCameraView]], 1);
        break;
    }
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}

/* Ease the current player's gCameraKeyParams record 5% of the way towards
   `target`, field by field. */
void CameraEaseKeyParams(CameraParams *target)
{
    gCameraKeyParams[gCameraView].pitch += (target->pitch - gCameraKeyParams[gCameraView].pitch) * 0.05f;
    gCameraKeyParams[gCameraView].yaw += (target->yaw - gCameraKeyParams[gCameraView].yaw) * 0.05f;
    gCameraKeyParams[gCameraView].roll += (target->roll - gCameraKeyParams[gCameraView].roll) * 0.05f;
    gCameraKeyParams[gCameraView].height += (target->height - gCameraKeyParams[gCameraView].height) * 0.05f;
    gCameraKeyParams[gCameraView].dist += (target->dist - gCameraKeyParams[gCameraView].dist) * 0.05f;
    gCameraKeyParams[gCameraView].blend[0] += (target->blend[0] - gCameraKeyParams[gCameraView].blend[0]) * 0.05f;
    gCameraKeyParams[gCameraView].blend[1] += (target->blend[1] - gCameraKeyParams[gCameraView].blend[1]) * 0.05f;
    gCameraKeyParams[gCameraView].blend[2] += (target->blend[2] - gCameraKeyParams[gCameraView].blend[2]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[0] += (target->followRate[0] - gCameraKeyParams[gCameraView].followRate[0]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[1] += (target->followRate[1] - gCameraKeyParams[gCameraView].followRate[1]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[2] += (target->followRate[2] - gCameraKeyParams[gCameraView].followRate[2]) * 0.05f;
}

/* Camera setup by race progress: in the first half (gRaceTimeLeft below
   half of gStartTime) ease towards the gCameraPreset2 preset (tracking via
   CameraAdjustToRoad in the first quarter, else CameraLoadParams); afterwards
   use the gCameraPreset0 preset, rotated by a fixed angle depending on the
   track's gLinkSlotMask bit, and copy it to the gCameraKeyParams target. */
void CameraModeTimeSplit(void)
{
    if (gRaceTimeLeft < gStartTime / 2) {
        gCameraEasing[gCameraView] = 1;
        CameraEaseKeyParams(&gCameraPreset2);
        if (gRaceTimeLeft < gStartTime / 4) {
            CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
        } else {
            CameraLoadParams(&gCameraKeyParams[gCameraView], 1);
        }
    } else {
        gCameraTarget[gCameraView] = gCameraPreset0;
        if (gLinkDisabled == 0) {
            if (gLinkSlot & 1) {
                if (gLinkSlotMask & (1 << (gLinkSlot - 1))) {
                    gCameraTarget[gCameraView].yaw += 0xEFA4FA49;
                }
            } else if (gLinkSlotMask & (1 << (gLinkSlot + 1))) {
                gCameraTarget[gCameraView].yaw += 0x105B05B7;
            }
        }
        gCameraKeyParams[gCameraView] = gCameraTarget[gCameraView];
    }
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}

/* Camera modes 10 and 11 for the current player: mode 10 aims at the
   player's object and switches to mode 11 once player 1's racer is more than
   1280 ahead of the camera follower, seeding the gCameraKeyParams target; mode 11 eases towards the
   mode's preset. Then CameraUpdateFollower. */
void CameraModeWaitChase(void)
{
    s32 gap;

    switch (gCameraMode[gCameraView]) {
    case 10:
        gCamera->angle[1] = AngleAtan2Lerp(gCameraTargets[gCameraView]->pos.x - gCamera->eye.x,
                                          gCameraTargets[gCameraView]->pos.z - gCamera->eye.z);
        gap = gRacers[gPlayerRacers[0]].progress - gCameraFollower[gCameraView].progress;
        if (gap <= 1280) {
            break;
        }
        gCameraEasing[gCameraView] = 1;
        gCameraMode[gCameraView] = 11;
        gCameraKeyParams[gCameraView].pitch = gCamera->angle[0];
        gCameraKeyParams[gCameraView].yaw = gCameraTargets[gCameraView]->angle[1] - gCamera->angle[1];
        gCameraKeyParams[gCameraView].roll = 0;
        gCameraKeyParams[gCameraView].height = 0.0f;
        gCameraKeyParams[gCameraView].dist = gap;
        gCameraKeyParams[gCameraView].blend[0] = gCameraPreset11.blend[0];
        gCameraKeyParams[gCameraView].blend[1] = gCameraPreset11.blend[1];
        gCameraKeyParams[gCameraView].blend[2] = gCameraPreset11.blend[2];
        gCameraKeyParams[gCameraView].followRate[0] = gCameraPreset11.followRate[0];
        gCameraKeyParams[gCameraView].followRate[1] = gCameraPreset11.followRate[1];
        gCameraKeyParams[gCameraView].followRate[2] = gCameraPreset11.followRate[2];
    case 11:
        CameraEaseKeyParams(gCameraPresets[gCameraMode[gCameraView]]);
        CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
        CameraFollow(&gCameraTarget[gCameraView]);
        break;
    }
    CameraUpdateFollower();
}

/* Camera mode: aim the pitch down at the target from the mode's height and
   distance, then follow. */
void CameraModeAutoPitch(void)
{
    gCameraTarget[gCameraView].pitch = -AngleAtan2(gCameraTarget[gCameraView].height, gCameraTarget[gCameraView].dist);
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}

/* Mode 6: keyframed params (gCameraKeysMode6) adjusted to the road, then
   follow gCameraTarget. */
void CameraModeKeyRoad(void)
{
    CameraKeyframeStep(&gCameraKeysMode6);
    CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}

/* Camera mode 7: play the gCameraKeysMode7 keyframe track as the target, follow
   it and keep the road clearance 9000 above its height. */
void CameraModeKeyframe(void)
{
    CameraKeyframeStep(&gCameraKeysMode7);
    gCameraTarget[gCameraView] = gCameraKeyParams[gCameraView];
    CameraFollow(&gCameraTarget[gCameraView]);
    gCameraRoadClearance[gCameraView] = gCameraTarget[gCameraView].height + 9000.0f;
}

/* Empty stub. */
void CameraModeNone(void)
{
}

/* Find the path node (1 .. count - 3, over all gNumPaths paths) nearest
   to gCamera's eye x/z and make it the current view's pathPoint, with
   prevPathPoint one step back (or forward when gPathDirection is not 1).
   Then set the view's pathDist from the path's table and copy it to
   gCameraTrackDist. The record updated is the view's gCameraFollower entry. */
void CameraSnapFollower(void)
{
    float best = 99999997952.0f;
    s32 k;
    TrackPath *bestPath = 0;
    s32 j;
    float dx;
    float dz;
    float distSq;
    TrackPath *path;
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

/* Interpolate a height between the view's current path nodes
   (prevPathPoint/pathPoint) using the gPathEdgeA and gPathEdgeB node pairs,
   then ease the view's gCameraRoadClearance entry 33% towards gCamera's
   eye height minus it. */
void CameraUpdateRoadClear(void)
{
    s32 from = gCameraFollower[gCameraView].prevPathPoint;
    s32 to = gCameraFollower[gCameraView].pathPoint;
    s32 *dist = gCurPath->dist;
    float inv = FloatRecipSafe((float)(dist[to] - dist[from]));
    float hFrom;
    float hTo;
    float height;

    hFrom = gCameraFollower[gCameraView].roadPos * (gPathEdgeB[from].y - gPathEdgeA[from].y) + gPathEdgeA[from].y;
    hTo = gCameraFollower[gCameraView].roadPos * (gPathEdgeB[to].y - gPathEdgeA[to].y) + gPathEdgeA[to].y;
    height = (float)(gCameraFollower[gCameraView].progress - gCameraFollower[gCameraView].pathDist) * inv * (hTo - hFrom) + hFrom;
    gCameraRoadClearance[gCameraView] = gCameraRoadClearance[gCameraView] * 0.67f + (gCamera->eye.y - height) * 0.33f;
}

/* Refresh the current player's camera record from the camera: position,
   velocity since last frame (gCameraPrevPos), angles, path state (via
   PathSelectCurrent/80000A94/800004C0/8000067C), distance and lookup key,
   then remember the camera position for the next frame. */
void CameraUpdateFollower(void)
{
    gCameraFollower[gCameraView].flags = 12;
    gCameraFollower[gCameraView].index = -1;
    gCameraFollower[gCameraView].pos = gCamera->eye;
    gCameraFollower[gCameraView].vel.x = gCamera->eye.x - gCameraPrevPos[gCameraView].x;
    gCameraFollower[gCameraView].vel.y = gCamera->eye.y - gCameraPrevPos[gCameraView].y;
    gCameraFollower[gCameraView].vel.z = gCamera->eye.z - gCameraPrevPos[gCameraView].z;
    gCameraFollower[gCameraView].angle[0] = gCamera->angle[0];
    gCameraFollower[gCameraView].angle[1] = gCamera->angle[1];
    gCameraFollower[gCameraView].angle[2] = gCamera->angle[2];
    PathSelectCurrent(&gCameraFollower[gCameraView]);
    PathUpdateProgress(&gCameraFollower[gCameraView]);
    gCameraFollower[gCameraView].roadPos = PathRoadFraction(&gCameraFollower[gCameraView]);
    gCameraFollower[gCameraView].laneTarget = PathRoadFractionEx(&gCameraFollower[gCameraView], &gCameraRoadWidth[gCameraView], &gCameraRoadHeading[gCameraView]);
    gCameraTrackDist[gCameraView] = gCameraFollower[gCameraView].pathDist;
    gCameraFollower[gCameraView].section = TrackSectionAt(gCamera->eye.x, gCamera->eye.z,
                                               gCameraFollower[gCameraView].section);
    if (gCameraFollower[gCameraView].flags & 0x100) {
        gWindowForward[gCameraView] = gPathDirection ^ 1;
    } else {
        gWindowForward[gCameraView] = gPathDirection;
    }
    CameraUpdateRoadClear();
    gCameraPrevPos[gCameraView] = gCamera->eye;
}

/* Copy src into the current player's record (gCameraView), adding the
   per-kind offsets from gCameraModeDistAdj (to dist) and, when `withPitchYaw` is
   set, gCameraModePitchAdj (to pitch) for the player's gCameraMode entry; the
   tables are indexed by the followed object's kind. */
void CameraLoadParams(CameraParams *src, s32 withPitchYaw)
{
    s32 *table;
    float dist;
    s32 pitch;

    gCameraTarget[gCameraView].height = src->height;
    gCameraTarget[gCameraView].roll = src->roll;
    gCameraTarget[gCameraView].blend[0] = src->blend[0];
    gCameraTarget[gCameraView].blend[1] = src->blend[1];
    gCameraTarget[gCameraView].blend[2] = src->blend[2];
    gCameraTarget[gCameraView].followRate[0] = src->followRate[0];
    gCameraTarget[gCameraView].followRate[1] = src->followRate[1];
    gCameraTarget[gCameraView].followRate[2] = src->followRate[2];
    gCameraTarget[gCameraView].dist = dist = src->dist;
    table = gCameraModeDistAdj[gCameraMode[gCameraView]];
    if (table != 0) {
        gCameraTarget[gCameraView].dist = dist + (float)table[gCameraTargets[gCameraView]->kind];
    }
    if (withPitchYaw) {
        gCameraTarget[gCameraView].yaw = src->yaw;
        gCameraTarget[gCameraView].pitch = pitch = src->pitch;
        table = gCameraModePitchAdj[gCameraMode[gCameraView]];
        if (table != 0) {
            gCameraTarget[gCameraView].pitch = pitch + table[gCameraTargets[gCameraView]->kind];
        }
    }
}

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
    mtx = gScratchMtx->m[0];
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

/* Distance of a progress value ahead of the camera: progress minus gCameraTrackDist[0]; with two players (gNumPlayers == 2), the
   smaller of that and progress minus gCameraTrackDist[1]. `best = gap` is written in both
   arms: one copy before the branch is propagated away, but per-arm copies
   keep `gap` and `best` apart (retail's move in the bne delay slot). */

s32 CameraProgressDelta(s32 progress)
{
    s32 gap = progress - gCameraTrackDist[0];
    s32 best;

    if (gNumPlayers == 2) {
        best = gap;
        progress -= gCameraTrackDist[1];
        if (progress < best) {
            best = progress;
        }
    } else {
        best = gap;
    }
    return best;
}

/* Reset both players' state records and per-player tables. */
void CameraResetAll(void)
{
    s32 i;
    Camera *cam;

    for (i = 0; i < 2; i++) {
        cam = &gCameras[i];
        cam->eye.x = 0;
        cam->eye.z = 0;
        cam->eye.y = 1280.0f;
        cam->angle[1] = 0;
        cam->angle[0] = 0xFD27D27C;
        cam->angle[2] = 0;
        gCameraMode[i] = 1;
        gCameraModeChoice[i] = 1;
        gCamera = cam;
        gCameraSmoothed[i] = *gCameraPresets[gCameraMode[i]];
        gCameraTarget[i] = gCameraPreset5;
        gCameraKeyParams[i] = gCameraPreset5;
        gCameraTrackDist[i] = 0;
        gCameraPitchDist[i] = 0;
        gCameraGroundCell[i] = 0;
        gCameraGroundHit[i] = -1;
        gCameraTerrainFlags[i] = 0;
        gCameraNitroPull[i] = 0;
        gCameraTargets[i] = 0;
        gCameraRacer[i] = 0;
        gCameraEasing[i] = 0;
        gCameraRoadClearance[i] = 0;
        gNitroCamFrames = 0;
        gCameraPrevPos[i] = gCamera->eye;
    }
}
