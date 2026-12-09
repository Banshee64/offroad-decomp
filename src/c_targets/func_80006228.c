/* Camera height/pitch update (2,316 bytes): blends the yaw target from the
 * racer's lane, then probes the ground under three points of the camera
 * (CameraProbeGround) and eases the pitch towards the nearest clearance.
 * Matching notes:
 * - k (the probe's cached cell, passed by address) is seeded from the
 *   racer's cell in its own local n: retail loads it early into a0 and
 *   stores it to k's stack slot just before the first probe. The old draft
 *   never initialised k.
 * - The truncated camera distance goes through the loop counter i
 *   (`i = gCameraProbeOffset;` then `m[2] * i`): retail's mfc1/mtc1 pair uses the
 *   loop counter's register a2, and with i global the index temporaries
 *   take retail's a1/a3/v1.
 * - h = c - gCameraProbeOffset with c loaded early (before the gCameraTerrainFlags reset)
 *   in its own local and gCameraProbeOffset read again: the separate temporaries
 *   give retail's f22/f20, and with only two refs h is the register
 *   reload spills (f30 spill, h in s5) instead of y1.
 * - The final 0.2/0.5 scale has its own local sc (f2), not g (f12).
 * - Statement order of the probe set-up block and the declaration order
 *   (pseudo numbers, allocation ties) come from dependency-checked
 *   searches; a host differential test (2,000 seeds) shows the same
 *   behaviour as the draft with k initialised. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
} CamRecord; /* 44 bytes */

typedef struct {
    u8 unk0[0x44];
    u32 flags;
    u8 unk48[0x68 - 0x48];
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0x34 - 0x4];
    s32 section;
    u8 unk38[0x58 - 0x38];
    float lane;
    u8 unk5C[0x124 - 0x5C];
    Wheel wheel[4];
    u8 unk2C4[0x2F4 - 0x2C4];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

typedef struct {
    u8 unk0[0x1C];
    s32 unk1C;
    u8 unk20[0x40 - 0x20];
    s32 unk40;
} Object;

typedef struct {
    u8 unk0[0xC];
    u32 flags;
} Surface;

typedef struct {
    u8 unk0[0x3C];
    float x;
    float y;
    float z;
} Camera;

extern s32 gCameraView;
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern Racer gCameraFollower[];
extern s32 gCameraRoadHeading[];
extern Object *gCameraTargets[];
extern u32 gCameraTerrainFlags[];
extern Cell *gTrackSections;
extern float gCameraRoadWidth[];
extern CamRecord gCameraTarget[];
extern s32 gCameraEasing[];
extern s32 gCameraMode[];
extern s32 *gCameraModeAdjValue[];
extern float *gScratchMtx;
extern float gCameraProbeOffset;
extern Camera *gCamera;
extern Surface *gCameraGroundCell[];
extern float gCameraPitchDist[];
extern s32 gTrack;
extern void CameraLoadParams(CamRecord *, s32);
extern s32 AngleAtan2Lerp(float, float);
extern float CameraProbeGround(float, float, s32 *);

void CameraAdjustToRoad(CamRecord *src)
{
    float c;
    s32 target;
    float dz;
    Racer *r;
    s32 k;
    float z2;
    s32 base;
    s32 i;
    float dx;
    float dist;
    float g;
    float t;
    float y1;
    float cx;
    float cy;
    float sc;
    float *m;
    float y2;
    float x2;
    s32 *table;
    float dy;
    s32 n;
    float cz;
    float h;

    CameraLoadParams(src, 0);
    r = &gRacers[gPlayerRacers[gCameraView]];
    base = gCameraRoadHeading[gCameraView];
    if ((r->flags | gCameraFollower[gCameraView].flags) & 0x100) {
        base -= 0x80000000;
    }
    target = src->unk4;
    base -= gCameraTargets[gCameraView]->unk40;
    if ((gCameraTerrainFlags[gCameraView] |= gTrackSections[gCameraFollower[gCameraView].section].flags & 2) == 0) {
        r = &gRacers[gPlayerRacers[gCameraView]];
        for (i = 0; i < 4; i++) {
            gCameraTerrainFlags[gCameraView] |= r->wheel[i].flags;
        }
    }
    if (gCameraTerrainFlags[gCameraView] != 0) {
        g = gCameraFollower[gCameraView].lane;
        if (g <= 0.5f) {
            t = g - 0.15f;
            k = AngleAtan2Lerp(t * gCameraRoadWidth[gCameraView], gCameraTarget[gCameraView].unkC);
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
            t = g - 0.85f;
            k = AngleAtan2Lerp(t * gCameraRoadWidth[gCameraView], gCameraTarget[gCameraView].unkC);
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
    target = (s32)((float)(target - gCameraTarget[gCameraView].unk4) * 0.05f);
    if (target > 0x038E38E5) {
        target = 0x038E38E5;
    } else if (target < -0x038E38E5) {
        target = -0x038E38E5;
    }
    gCameraTarget[gCameraView].unk4 += target;
    target = src->value;
    table = gCameraModeAdjValue[gCameraMode[gCameraView]];
    if (table != 0) {
        target += table[gCameraTargets[gCameraView]->unk1C];
    }
    n = gCameraFollower[gCameraView].section;
    i = gCameraProbeOffset;
    c = gCameraTarget[gCameraView].unkC;
    m = gScratchMtx;
    h = c - gCameraProbeOffset;
    gCameraTerrainFlags[gCameraView] = 0;
    cx = gCamera->x - m[1] * 215.00002f + m[2] * i;
    cz = gCamera->z - m[9] * 215.00002f + m[10] * i;
    dy = m[4] * 268.8f;
    cy = gCamera->y - m[5] * 215.00002f + m[6] * i;
    dz = m[8] * 268.8f;
    dx = m[0] * 268.8f;
    target -= gCameraTarget[gCameraView].value;
    y1 = cy + dy;
    x2 = cx - dx;
    k = n;
    y2 = cy - dy;
    z2 = cz - dz;
    t = CameraProbeGround(cx + dx, cz + dz, &k);
    dist = 9000.0f;
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->flags & 0xFF0000;
        if (y1 - t < dist) {
            dist = y1 - t;
        }
    }
    t = CameraProbeGround(cx, cz, &k);
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->flags & 0xFF0000;
        if (cy - t < dist) {
            dist = cy - t;
        }
    }
    t = CameraProbeGround(x2, z2, &k);
    if (t != 1.1754942e-38f) {
        gCameraTerrainFlags[gCameraView] |= gCameraGroundCell[gCameraView]->flags & 0xFF0000;
        if (y2 - t < dist) {
            dist = y2 - t;
        }
    }
    dist -= 32.0f;
    if (dist + 64.0f < gCameraPitchDist[gCameraView]) {
        if ((gTrackSections[r->section].flags & 2) && gTrack == 0) {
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
    base = AngleAtan2Lerp(dist, h);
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
    gCameraTarget[gCameraView].value += (s32)(target * sc);
}
