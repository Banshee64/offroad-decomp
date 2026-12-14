/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_collision.h"
#include "offroad_object.h"

extern float (**gRacerMtxPtrs)[4];
extern float *gScratchMtx;
extern SceneModel *gCollBounds;
extern TrackSection *gTrackSections;
extern SceneObject *gCollObj;
extern RacerVec3 gCollPoints[4];
extern TrackXZ gEdgeOffset;
extern TrackXZ gEdgeDir;
extern TrackXZ gEdgeNormal;
extern float gCollTmp0;
extern float gCollTmp1;
extern float gCollTmp14;
extern float gCollYawSin;
extern float gCollYawCos;
extern s32 gCollSection;
extern s32 gHitEffectTemplate;
extern s32 gEdgeScrapeSounds[];
extern s32 TrackEdgeTest(Racer *, TrackXZ **, TrackXZ *, TrackXZ *, TrackXZ *);
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);
extern s32 MathAngleFromFloat(float *);
extern void MtxEuler(s32 *, float *);
extern void RacerStartRecovery(Racer *, s32);
extern SceneObject *ObjSpawnDropAt(s32 *, s32, SceneObject *);
extern s32 RacerPlayerIndex(Racer *);

/* Keep the racer off the track edge: project the four bounds corners
   (rotated by the car-type matrix) onto the edge normal of the racer's
   path segment; when a corner crosses the edge, push the car back, bleed
   speed along the edge, turn the car away and record the scrape. Returns
   0 when the car is clear of the edge, else 2. */
s32 RacerCollideEdge(Racer *racer, RacerVec3 *pos)
{
    TrackXZ *path;
    float (*mtx)[4];
    SceneObject *spark;
    SceneTask *debris; /* the hit effect's motion task */
    s32 fromPoint;
    s32 ang;
    s32 i;
    s32 n;
    s32 best;
    s32 turn;
    float min;
    float second;
    float push;
    float sign;

    racer->edgeCorner = -1;
    racer->flags &= ~0x40000;
    fromPoint = racer->prevPathPoint;
    if (TrackEdgeTest(racer, &path, &gEdgeOffset, &gEdgeDir, &gEdgeNormal) == 0) {
    clear:
        racer->edgeClearTime++;
        return 0;
    }
    gCollTmp1 = -(gEdgeNormal.x * racer->vel.x + gEdgeNormal.z * racer->vel.z);
    if (gCollTmp1 < 0.0f) {
        goto clear; /* shared tail: separate copies do not match */
    }
    ang = AngleAtan2Lerp(gEdgeDir.x, gEdgeDir.z);
    gCollTmp0 = gEdgeDir.x * gCollYawSin + gEdgeDir.z * gCollYawCos;
    if (gCollTmp0 < 0.0f) {
        ang -= 0x80000000;
    }
    mtx = gRacerMtxPtrs[racer->index];
    gCollPoints[0].x = gCollBounds->max.x;
    gCollPoints[0].z = gCollBounds->max.z;
    gCollPoints[1].x = gCollBounds->min.x;
    gCollPoints[1].z = gCollBounds->max.z;
    gCollPoints[2].x = gCollBounds->max.x;
    gCollPoints[2].z = gCollBounds->min.z;
    gCollPoints[3].x = gCollBounds->min.x;
    gCollPoints[3].z = gCollBounds->min.z;
    n = 0;
    min = 0.0f;
    second = min;
    for (i = 0; i < 4; i++) {
        gEdgeOffset.x = gCollPoints[i].x * mtx[0][0] + gCollPoints[i].z * mtx[0][2] + pos->x - path[fromPoint].x;
        gEdgeOffset.z = gCollPoints[i].x * mtx[2][0] + gCollPoints[i].z * mtx[2][2] + pos->z - path[fromPoint].z;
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
        goto clear; /* shared tail: separate copies do not match */
    }
    if (racer->wheel[best].terrainFlags != 0 || (gTrackSections[racer->section].flags & 2)) {
        if (gCollTmp1 > 46.933334f) {
            gCollTmp1 = 46.933334f;
        }
        racer->vel.x += gCollTmp1 * gEdgeNormal.x;
        racer->vel.z += gCollTmp1 * gEdgeNormal.z;
    } else {
        push = gCollTmp1 * 0.1f;
        racer->vel.x += push * gEdgeNormal.x;
        racer->vel.z += push * gEdgeNormal.z;
        if ((racer->grip[0] += 0.2f) > 1.0f) {
            racer->grip[0] = 1.0f;
        }
    }
    if (best < 2 || (racer->wheel[best].terrainFlags == 0 && racer->forwardSpeed > 0.0f)) {
        if ((gCollTmp0 = racer->accel.x * AngleSinCosLerp(ang, &gCollTmp1)) > 0.0f) {
            racer->vel.x -= gCollTmp0;
        }
        if ((gCollTmp0 = racer->accel.z * gCollTmp1) > 0.0f) {
            racer->vel.z -= gCollTmp0;
        }
    } else if (racer->forwardSpeed < 0.0f) {
        racer->vel.x *= 0.7f;
        racer->vel.z *= 0.7f;
    } else {
        gCollTmp0 = racer->speed * 0.02f * AngleSinCosLerp(ang, &gCollTmp1);
        if (gCollTmp0 * racer->vel.x > 0.0f) {
            racer->vel.x -= gCollTmp0;
        }
        gCollTmp0 = racer->speed * 0.02f * gCollTmp1;
        if (gCollTmp0 * racer->vel.z > 0.0f) {
            racer->vel.z -= gCollTmp0;
        }
    }
    if (n >= 2) {
        gEdgeOffset.x = -second * gEdgeNormal.x;
        gEdgeOffset.z = -second * gEdgeNormal.z;
        racer->pos.x += gEdgeOffset.x;
        racer->pos.z += gEdgeOffset.z;
        racer->accel.x += gEdgeOffset.x;
        racer->accel.z += gEdgeOffset.z;
        min -= second;
    }
    if (best >= 0) {
        if (best < 2) {
            gEdgeOffset.x = gCollPoints[best + 2].x * mtx[0][0] + gCollPoints[best + 2].z * mtx[0][2];
            gEdgeOffset.z = gCollPoints[best + 2].x * mtx[2][0] + gCollPoints[best + 2].z * mtx[2][2];
            gEdgeOffset.x = gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] - min * gEdgeNormal.x - gEdgeOffset.x;
            gEdgeOffset.z = gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] - min * gEdgeNormal.z - gEdgeOffset.z;
        } else if (best < 4) {
            gEdgeOffset.x = gCollPoints[best - 2].x * mtx[0][0] + gCollPoints[best - 2].z * mtx[0][2];
            gEdgeOffset.z = gCollPoints[best - 2].x * mtx[2][0] + gCollPoints[best - 2].z * mtx[2][2];
            gEdgeOffset.x = gEdgeOffset.x - (gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] - min * gEdgeNormal.x);
            gEdgeOffset.z = gEdgeOffset.z - (gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] - min * gEdgeNormal.z);
        }
    }
    turn = AngleAtan2Lerp(gEdgeOffset.x, gEdgeOffset.z);
    turn -= MathAngleFromFloat(&racer->angle[1]);
    if (turn >= 0 ? turn > 0x20000000 : -turn > 0x20000000) {
        turn >>= 2;
    }
    if (best < 2) {
        sign = 1.0f;
        if (best == 0) {
            sign = -1.0f;
        }
        if ((sign < 0.0f) != (racer->angVel.y < 0.0f)) {
            racer->angVel.y = 0.0f;
            racer->angle[1] += turn * 0.33f;
            gCollObj->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        }
        gCollTmp0 = -(gEdgeNormal.x * gCollYawSin + gEdgeNormal.z * gCollYawCos);
        if (gCollTmp0 > 0.7071f) {
            gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z;
            if (gCollTmp14 < 550.68445f) {
                RacerStartRecovery(racer, 0x3C);
            }
        }
    }
    MtxEuler(&gCollObj->angle[0], gScratchMtx);
    gEdgeOffset.x = (gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2]) - (gCollPoints[best].x * gScratchMtx[0] + gCollPoints[best].z * gScratchMtx[2]);
    gEdgeOffset.z = (gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2]) - (gCollPoints[best].x * gScratchMtx[8] + gCollPoints[best].z * gScratchMtx[10]);
    if ((gCollTmp0 = min * -0.1f) > 8.0f) {
        gCollTmp0 = 8.0f;
    }
    min += gCollTmp0;
    gEdgeOffset.x -= min * gEdgeNormal.x;
    gEdgeOffset.z -= min * gEdgeNormal.z;
    racer->pos.x += gEdgeOffset.x;
    racer->pos.z += gEdgeOffset.z;
    racer->accel.x += gEdgeOffset.x;
    racer->accel.z += gEdgeOffset.z;
    if (racer->edgeClearTime < 10 && (turn >= 0 ? turn <= 0x038E38E4 : -turn <= 0x038E38E4)) {
        racer->flags |= 0x40000;
    }
    racer->edgeCorner = best;
    if ((racer->flags & 2) && racer->speed > 5.866667f) {
        if (racer->wheel[best].terrainFlags != 0) {
            gCollTmp0 = racer->vel.x * AngleSinCosLerp(ang, &gCollTmp1);
            gCollTmp1 = gCollTmp1 * racer->vel.z;
            gCollTmp0 = gCollTmp0 * gCollTmp0 + gCollTmp1 * gCollTmp1;
            if (gCollTmp0 > 3915.9783f) {
                spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, gCollObj);
                if (spark != 0) {
                    spark->tag = (gCollSection << 16) | 0x8000;
                    spark->pos.x = gCollPoints[best].x * mtx[0][0] + gCollPoints[best].z * mtx[0][2] + pos->x - min * gEdgeNormal.x;
                    spark->pos.y = gCollPoints[best].x * mtx[1][0] + gCollPoints[best].z * mtx[1][2] + pos->y;
                    spark->pos.z = gCollPoints[best].x * mtx[2][0] + gCollPoints[best].z * mtx[2][2] + pos->z - min * gEdgeNormal.z;
                    debris = spark->task;
                    if (debris != 0) {
                        debris->vel[0] = racer->vel.x * 0.9f;
                        debris->vel[1] = racer->vel.y * 0.9f;
                        debris->vel[2] = racer->vel.z * 0.9f;
                    }
                }
            }
            if (best < 2 && !(racer->flags & 0x40000)) {
                SoundPlayForPlayer(gEdgeScrapeSounds[racer->wheel[best].terrainFlags], RacerPlayerIndex(racer));
            }
        }
    }
    racer->edgeClearTime = 0;
    return 2;
}
