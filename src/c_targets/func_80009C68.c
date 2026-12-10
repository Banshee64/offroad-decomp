/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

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

extern float (**gRacerMtxPtrs)[4];
extern float *gScratchMtx;
extern Bounds *gCollBounds;
extern Cell *gTrackSections;
extern SceneObject *gCollObj;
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
extern Spark *ObjCloneFrom(s32 *, s32, SceneObject *);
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

    r->edgeCorner = -1;
    r->flags &= ~0x40000;
    lane = r->prevPathPoint;
    if (TrackEdgeTest(r, &path, &gEdgeOffset, &gEdgeDir, &gEdgeNormal) == 0) {
    clear:
        r->edgeClearTime++;
        return 0;
    }
    gCollTmp1 = -(gEdgeNormal.x * r->vel.x + gEdgeNormal.z * r->vel.z);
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
    if (r->wheel[best].terrainFlags != 0 || (gTrackSections[r->section].flags & 2)) {
        if (gCollTmp1 > 46.933334f) {
            gCollTmp1 = 46.933334f;
        }
        r->vel.x += gCollTmp1 * gEdgeNormal.x;
        r->vel.z += gCollTmp1 * gEdgeNormal.z;
    } else {
        f = gCollTmp1 * 0.1f;
        r->vel.x += f * gEdgeNormal.x;
        r->vel.z += f * gEdgeNormal.z;
        if ((r->grip[0] += 0.2f) > 1.0f) {
            r->grip[0] = 1.0f;
        }
    }
    if (best < 2 || (r->wheel[best].terrainFlags == 0 && r->forwardSpeed > 0.0f)) {
        if ((gCollTmp0 = r->accel.x * AngleSinCosLerp(ang, &gCollTmp1)) > 0.0f) {
            r->vel.x -= gCollTmp0;
        }
        if ((gCollTmp0 = r->accel.z * gCollTmp1) > 0.0f) {
            r->vel.z -= gCollTmp0;
        }
    } else if (r->forwardSpeed < 0.0f) {
        r->vel.x *= 0.7f;
        r->vel.z *= 0.7f;
    } else {
        gCollTmp0 = r->speed * 0.02f * AngleSinCosLerp(ang, &gCollTmp1);
        if (gCollTmp0 * r->vel.x > 0.0f) {
            r->vel.x -= gCollTmp0;
        }
        gCollTmp0 = r->speed * 0.02f * gCollTmp1;
        if (gCollTmp0 * r->vel.z > 0.0f) {
            r->vel.z -= gCollTmp0;
        }
    }
    if (n >= 2) {
        gEdgeOffset.x = -second * gEdgeNormal.x;
        gEdgeOffset.z = -second * gEdgeNormal.z;
        r->pos.x += gEdgeOffset.x;
        r->pos.z += gEdgeOffset.z;
        r->accel.x += gEdgeOffset.x;
        r->accel.z += gEdgeOffset.z;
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
    d -= MathAngleFromFloat(&r->angle[1]);
    if (d >= 0 ? d > 0x20000000 : -d > 0x20000000) {
        d >>= 2;
    }
    if (best < 2) {
        sign = 1.0f;
        if (best == 0) {
            sign = -1.0f;
        }
        if ((sign < 0.0f) != (r->angVel.y < 0.0f)) {
            r->angVel.y = 0.0f;
            r->angle[1] += d * 0.33f;
            gCollObj->angle[1] = MathAngleFromFloat(&r->angle[1]);
        }
        gCollTmp0 = -(gEdgeNormal.x * gCollYawSin + gEdgeNormal.z * gCollYawCos);
        if (gCollTmp0 > 0.7071f) {
            gCollTmp14 = r->vel.x * r->vel.x + r->vel.z * r->vel.z;
            if (gCollTmp14 < 550.68445f) {
                RacerStartRecovery(r, 0x3C);
            }
        }
    }
    MtxEuler(&gCollObj->angle[0], gScratchMtx);
    gEdgeOffset.x = (gCollPoints[best].x * m[0][0] + gCollPoints[best].z * m[0][2]) - (gCollPoints[best].x * gScratchMtx[0] + gCollPoints[best].z * gScratchMtx[2]);
    gEdgeOffset.z = (gCollPoints[best].x * m[2][0] + gCollPoints[best].z * m[2][2]) - (gCollPoints[best].x * gScratchMtx[8] + gCollPoints[best].z * gScratchMtx[10]);
    if ((gCollTmp0 = min * -0.1f) > 8.0f) {
        gCollTmp0 = 8.0f;
    }
    min += gCollTmp0;
    gEdgeOffset.x -= min * gEdgeNormal.x;
    gEdgeOffset.z -= min * gEdgeNormal.z;
    r->pos.x += gEdgeOffset.x;
    r->pos.z += gEdgeOffset.z;
    r->accel.x += gEdgeOffset.x;
    r->accel.z += gEdgeOffset.z;
    if (r->edgeClearTime < 10 && (d >= 0 ? d <= 0x038E38E4 : -d <= 0x038E38E4)) {
        r->flags |= 0x40000;
    }
    r->edgeCorner = best;
    if ((r->flags & 2) && r->speed > 5.866667f) {
        if (r->wheel[best].terrainFlags != 0) {
            gCollTmp0 = r->vel.x * AngleSinCosLerp(ang, &gCollTmp1);
            gCollTmp1 = gCollTmp1 * r->vel.z;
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
                        debris->vx = r->vel.x * 0.9f;
                        debris->vy = r->vel.y * 0.9f;
                        debris->vz = r->vel.z * 0.9f;
                    }
                }
            }
            if (best < 2 && !(r->flags & 0x40000)) {
                SoundPlayForPlayer(gEdgeScrapeSounds[r->wheel[best].terrainFlags], RacerPlayerIndex(r));
            }
        }
    }
    r->edgeClearTime = 0;
    return 2;
}
