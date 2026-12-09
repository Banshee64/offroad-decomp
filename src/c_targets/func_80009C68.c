/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk00[0x44];
    s32 surface;
    u8 unk48[0x68 - 0x48];
} Wheel; /* 0x68 bytes */

typedef struct {
    u32 flags;
    u32 type;
    s32 index;
    u8 unkC[0x34 - 0xC];
    s32 cell;
    u8 unk38[0x3C - 0x38];
    s32 lane;
    u8 unk40[0x70 - 0x40];
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    float pushX;
    u8 unk8C[0x90 - 0x8C];
    float pushZ;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xA4 - 0x9C];
    float yawRate;
    u8 unkA8[0xE8 - 0xA8];
    float unkE8;
    u8 unkEC[0xF0 - 0xEC];
    float speed;
    u8 unkF4[0xFC - 0xF4];
    float scrape;
    u8 unk100[0x108 - 0x100];
    s32 airTime;
    s32 corner;
    u8 unk110[0x124 - 0x110];
    Wheel wheel[4];
} Racer;

typedef struct {
    float unk00;
    float x1;
    float unk08;
    float z0;
    float x0;
    float y;
    float z1;
} Bounds;

typedef struct {
    u32 flags;
    u8 unk4[0xC];
} Cell;

typedef struct {
    u8 unk0[0x18];
    float vx;
    float vy;
    float vz;
} Debris;

typedef struct {
    u8 unk0[0x18];
    s32 tag;
    u8 unk1C[0x30 - 0x1C];
    float x;
    float y;
    float z;
    u8 unk3C[0x58 - 0x3C];
    Debris *debris;
} Spark;

typedef struct {
    u8 unk0[0x3C];
    s32 unk3C;
    s32 yaw;
} Camera;

extern float (**gRacerMtxPtrs)[4];
extern float *gScratchMtx;
extern Bounds *gCollBounds;
extern Cell *gTrackSections;
extern Camera *gCollObj;
extern Vec3f gCollPoints[4];
extern Vec2f gEdgeOffset;
extern Vec2f gEdgeDir;
extern Vec2f gEdgeNormal;
extern float gCollTmp0;
extern float gCollTmp1;
extern float gCollTmp14;
extern float gCollYawSin;
extern float gCollYawCos;
extern s32 gCollSection;
extern s32 gHitEffectTemplate;
extern s32 gEdgeScrapeSounds[];
extern s32 TrackEdgeTest(Racer *, Vec2f **, Vec2f *, Vec2f *, Vec2f *);
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(s32 *, float *);
extern void RacerStartRecovery(Racer *, s32);
extern Spark *ObjCloneFrom(s32 *, s32, Camera *);
extern s32 RacerPlayerIndex(Racer *);

/* Keep the racer off the track edge: project the four bounds corners
   (rotated by the car-type matrix) onto the edge normal of the racer's
   path segment; when a corner crosses the edge, push the car back, bleed
   speed along the edge, turn the car away and record the scrape. Returns
   0 when the car is clear of the edge, else 2. */
s32 RacerCollideEdge(Racer *r, Vec3f *pos)
{
    Vec2f *path;
    float (*m)[4];
    Spark *spark;
    Debris *debris;
    s32 lane;
    s32 ang;
    s32 i;
    s32 n;
    s32 best;
    s32 d;
    float min;
    float second;
    float f;
    float sign;

    r->corner = -1;
    r->flags &= ~0x40000;
    lane = r->lane;
    if (TrackEdgeTest(r, &path, &gEdgeOffset, &gEdgeDir, &gEdgeNormal) == 0) {
    clear:
        r->airTime++;
        return 0;
    }
    gCollTmp1 = -(gEdgeNormal.x * r->vx + gEdgeNormal.z * r->vz);
    if (gCollTmp1 < 0.0f) {
        goto clear;
    }
    ang = AngleAtan2Lerp(gEdgeDir.x, gEdgeDir.z);
    gCollTmp0 = gEdgeDir.x * gCollYawSin + gEdgeDir.z * gCollYawCos;
    if (gCollTmp0 < 0.0f) {
        ang -= 0x80000000;
    }
    m = gRacerMtxPtrs[r->index];
    gCollPoints[0].x = gCollBounds->x0;
    gCollPoints[0].z = gCollBounds->z1;
    gCollPoints[1].x = gCollBounds->x1;
    gCollPoints[1].z = gCollBounds->z1;
    gCollPoints[2].x = gCollBounds->x0;
    gCollPoints[2].z = gCollBounds->z0;
    gCollPoints[3].x = gCollBounds->x1;
    gCollPoints[3].z = gCollBounds->z0;
    n = 0;
    min = 0.0f;
    second = min;
    for (i = 0; i < 4; i++) {
        gEdgeOffset.x = gCollPoints[i].x * m[0][0] + gCollPoints[i].z * m[0][2] + pos->x - path[lane].x;
        gEdgeOffset.z = gCollPoints[i].x * m[2][0] + gCollPoints[i].z * m[2][2] + pos->z - path[lane].z;
        gCollTmp0 = gEdgeNormal.x * gEdgeOffset.x + gEdgeNormal.z * gEdgeOffset.z;
        gCollPoints[i].y = gCollTmp0;
        if (gCollTmp0 < 0.0f) {
            n++;
            if (gCollTmp0 < min) {
                second = min;
                min = gCollTmp0;
                best = i;
            } else if (gCollTmp0 < second) {
                second = gCollTmp0;
            }
        }
    }
    if (n == 0) {
        goto clear;
    }
    if (r->wheel[best].surface != 0 || (gTrackSections[r->cell].flags & 2)) {
        if (gCollTmp1 > 46.933334f) {
            gCollTmp1 = 46.933334f;
        }
        r->vx += gCollTmp1 * gEdgeNormal.x;
        r->vz += gCollTmp1 * gEdgeNormal.z;
    } else {
        f = gCollTmp1 * 0.1f;
        r->vx += f * gEdgeNormal.x;
        r->vz += f * gEdgeNormal.z;
        if ((r->scrape += 0.2f) > 1.0f) {
            r->scrape = 1.0f;
        }
    }
    if (best < 2 || (r->wheel[best].surface == 0 && r->unkE8 > 0.0f)) {
        if ((gCollTmp0 = r->pushX * AngleSinCosLerp(ang, &gCollTmp1)) > 0.0f) {
            r->vx -= gCollTmp0;
        }
        if ((gCollTmp0 = r->pushZ * gCollTmp1) > 0.0f) {
            r->vz -= gCollTmp0;
        }
    } else if (r->unkE8 < 0.0f) {
        r->vx *= 0.7f;
        r->vz *= 0.7f;
    } else {
        gCollTmp0 = r->speed * 0.02f * AngleSinCosLerp(ang, &gCollTmp1);
        if (gCollTmp0 * r->vx > 0.0f) {
            r->vx -= gCollTmp0;
        }
        gCollTmp0 = r->speed * 0.02f * gCollTmp1;
        if (gCollTmp0 * r->vz > 0.0f) {
            r->vz -= gCollTmp0;
        }
    }
    if (n >= 2) {
        gEdgeOffset.x = -second * gEdgeNormal.x;
        gEdgeOffset.z = -second * gEdgeNormal.z;
        r->x += gEdgeOffset.x;
        r->z += gEdgeOffset.z;
        r->pushX += gEdgeOffset.x;
        r->pushZ += gEdgeOffset.z;
        min -= second;
    }
    if (best >= 0) {
        if (best < 2) {
            gEdgeOffset.x = gCollPoints[best + 2].x * m[0][0] + gCollPoints[best + 2].z * m[0][2];
            gEdgeOffset.z = gCollPoints[best + 2].x * m[2][0] + gCollPoints[best + 2].z * m[2][2];
            gEdgeOffset.x = gCollPoints[best].x * m[0][0] + gCollPoints[best].z * m[0][2] - min * gEdgeNormal.x - gEdgeOffset.x;
            gEdgeOffset.z = gCollPoints[best].x * m[2][0] + gCollPoints[best].z * m[2][2] - min * gEdgeNormal.z - gEdgeOffset.z;
        } else if (best < 4) {
            gEdgeOffset.x = gCollPoints[best - 2].x * m[0][0] + gCollPoints[best - 2].z * m[0][2];
            gEdgeOffset.z = gCollPoints[best - 2].x * m[2][0] + gCollPoints[best - 2].z * m[2][2];
            gEdgeOffset.x = gEdgeOffset.x - (gCollPoints[best].x * m[0][0] + gCollPoints[best].z * m[0][2] - min * gEdgeNormal.x);
            gEdgeOffset.z = gEdgeOffset.z - (gCollPoints[best].x * m[2][0] + gCollPoints[best].z * m[2][2] - min * gEdgeNormal.z);
        }
    }
    d = AngleAtan2Lerp(gEdgeOffset.x, gEdgeOffset.z);
    d -= MathAngleFromFloat(&r->yaw);
    if (d >= 0 ? d > 0x20000000 : -d > 0x20000000) {
        d >>= 2;
    }
    if (best < 2) {
        sign = 1.0f;
        if (best == 0) {
            sign = -1.0f;
        }
        if ((sign < 0.0f) != (r->yawRate < 0.0f)) {
            r->yawRate = 0.0f;
            r->yaw += d * 0.33f;
            gCollObj->yaw = MathAngleFromFloat(&r->yaw);
        }
        gCollTmp0 = -(gEdgeNormal.x * gCollYawSin + gEdgeNormal.z * gCollYawCos);
        if (gCollTmp0 > 0.7071f) {
            gCollTmp14 = r->vx * r->vx + r->vz * r->vz;
            if (gCollTmp14 < 550.68445f) {
                RacerStartRecovery(r, 0x3C);
            }
        }
    }
    MtxEuler(&gCollObj->unk3C, gScratchMtx);
    gEdgeOffset.x = (gCollPoints[best].x * m[0][0] + gCollPoints[best].z * m[0][2]) - (gCollPoints[best].x * gScratchMtx[0] + gCollPoints[best].z * gScratchMtx[2]);
    gEdgeOffset.z = (gCollPoints[best].x * m[2][0] + gCollPoints[best].z * m[2][2]) - (gCollPoints[best].x * gScratchMtx[8] + gCollPoints[best].z * gScratchMtx[10]);
    if ((gCollTmp0 = min * -0.1f) > 8.0f) {
        gCollTmp0 = 8.0f;
    }
    min += gCollTmp0;
    gEdgeOffset.x -= min * gEdgeNormal.x;
    gEdgeOffset.z -= min * gEdgeNormal.z;
    r->x += gEdgeOffset.x;
    r->z += gEdgeOffset.z;
    r->pushX += gEdgeOffset.x;
    r->pushZ += gEdgeOffset.z;
    if (r->airTime < 10 && (d >= 0 ? d <= 0x038E38E4 : -d <= 0x038E38E4)) {
        r->flags |= 0x40000;
    }
    r->corner = best;
    if ((r->flags & 2) && r->speed > 5.866667f) {
        if (r->wheel[best].surface != 0) {
            gCollTmp0 = r->vx * AngleSinCosLerp(ang, &gCollTmp1);
            gCollTmp1 = gCollTmp1 * r->vz;
            gCollTmp0 = gCollTmp0 * gCollTmp0 + gCollTmp1 * gCollTmp1;
            if (gCollTmp0 > 3915.9783f) {
                spark = ObjCloneFrom(&gHitEffectTemplate, gCollSection, gCollObj);
                if (spark != 0) {
                    spark->tag = (gCollSection << 16) | 0x8000;
                    spark->x = gCollPoints[best].x * m[0][0] + gCollPoints[best].z * m[0][2] + pos->x - min * gEdgeNormal.x;
                    spark->y = gCollPoints[best].x * m[1][0] + gCollPoints[best].z * m[1][2] + pos->y;
                    spark->z = gCollPoints[best].x * m[2][0] + gCollPoints[best].z * m[2][2] + pos->z - min * gEdgeNormal.z;
                    debris = spark->debris;
                    if (debris != 0) {
                        debris->vx = r->vx * 0.9f;
                        debris->vy = r->vy * 0.9f;
                        debris->vz = r->vz * 0.9f;
                    }
                }
            }
            if (best < 2 && !(r->flags & 0x40000)) {
                SoundPlayForPlayer(gEdgeScrapeSounds[r->wheel[best].surface], RacerPlayerIndex(r));
            }
        }
    }
    r->airTime = 0;
    return 2;
}
