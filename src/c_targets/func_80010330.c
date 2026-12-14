/* kmc-flags: -g */
#include "offroad_track.h"

extern SceneObject *D_801067BC; /* pickup objects */
extern Racer *gRacersByPlace[];
extern s32 gNumRacers;
extern s32 gCollSection;
extern float gCollRadiusSq;
extern SceneModel *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern u32 gLow16Mask;
extern RacerVec3 gCollPoints[4];
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern float FloatRecipSafe(float);
extern void RewardGive(Racer *, u32, s32);
extern void ObjFree(SceneObject *);

/* Pickup collection: for each pickup in the racer's section (within one of
   gCollSection) and near the racer, tests the pickup position against the
   car's footprint, built once per call as two triangles of the rotated
   bounds corners (scaled up for flag 2), using barycentric coordinates.
   A hit gives the pickup to the racer and frees it; pickups behind the last
   racer's section are freed (OBJ_SECTION, the tag's section byte). */
void RacerCollectPickups(Racer *racer)
{
    SceneObject *pickup;
    SceneObject *next;
    s32 ready;
    s32 sectionGap;
    float dx;
    float dz;
    float sx;
    float sz;

    if (racer->flags & 0x20) {
        return;
    }
    pickup = D_801067BC;
    ready = 0;
    while (pickup != 0) {
        next = pickup->listNext;
        if (OBJ_SECTION(pickup) >= gRacersByPlace[gNumRacers - 1]->section - 1) {
            sectionGap = OBJ_SECTION(pickup);
            sectionGap -= gCollSection;
            if (sectionGap < 0) {
                sectionGap = gCollSection - OBJ_SECTION(pickup);
            }
            if (sectionGap < 2) {
                dz = pickup->pos.z - racer->pos.z;
                dx = pickup->pos.x - racer->pos.x;
                if (!(dz * dz + dx * dx >= gCollRadiusSq)) {
                    if (!ready) {
                        ready = 1;
                        sx = 1.75f;
                        sz = 1.4f;
                        if (racer->flags & 2) {
                            sx = 2.0125f;
                            sz = 1.6099999f;
                        }
                        gCollPoints[0].x = sx * gCollBounds->min.x * gCollYawCos + sz * gCollBounds->max.z * gCollYawSin;
                        gCollPoints[0].z = sx * gCollBounds->min.x * -gCollYawSin + sz * gCollBounds->max.z * gCollYawCos;
                        gCollPoints[1].x = sx * gCollBounds->max.x * gCollYawCos + sz * gCollBounds->max.z * gCollYawSin;
                        gCollPoints[1].z = sx * gCollBounds->max.x * -gCollYawSin + sz * gCollBounds->max.z * gCollYawCos;
                        gCollPoints[2].x = sx * gCollBounds->max.x * gCollYawCos + sz * gCollBounds->min.z * gCollYawSin;
                        gCollPoints[2].z = sx * gCollBounds->max.x * -gCollYawSin + sz * gCollBounds->min.z * gCollYawCos;
                        gCollPoints[3].x = sx * gCollBounds->min.x * gCollYawCos + sz * gCollBounds->min.z * gCollYawSin;
                        gCollPoints[3].z = sx * gCollBounds->min.x * -gCollYawSin + sz * gCollBounds->min.z * gCollYawCos;
                        gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
                        gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
                        gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
                        gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
                        if (gCollTmp6 != 0.0f) {
                            gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                        } else {
                            gCollTmp17 = FloatRecipSafe(gCollTmp8);
                        }
                        if (gCollTmp8 == 0.0f) {
                            gCollTmp16 = FloatRecipSafe(gCollTmp6);
                        } else {
                            gCollTmp16 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                        }
                        gCollTmp10 = gCollPoints[3].x - gCollPoints[2].x;
                        gCollTmp11 = gCollPoints[3].z - gCollPoints[2].z;
                        gCollTmp12 = gCollPoints[1].x - gCollPoints[2].x;
                        gCollTmp13 = gCollPoints[1].z - gCollPoints[2].z;
                        if (gCollTmp10 != 0.0f) {
                            gCollTmp19 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
                        } else {
                            gCollTmp19 = FloatRecipSafe(gCollTmp12);
                        }
                        if (gCollTmp12 == 0.0f) {
                            gCollTmp18 = FloatRecipSafe(gCollTmp10);
                        } else {
                            gCollTmp18 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
                        }
                    }
                    gCollTmp4 = dx - gCollPoints[0].x;
                    gCollTmp5 = dz - gCollPoints[0].z;
                    if (gCollTmp6 == 0.0f) {
                        gCollTmp15 = gCollTmp4 * gCollTmp17;
                    } else {
                        gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp17;
                    }
                    if (gCollTmp8 == 0.0f) {
                        gCollTmp14 = gCollTmp4 * gCollTmp16;
                    } else {
                        gCollTmp14 = (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5) * gCollTmp16;
                    }
                    if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                        gCollTmp4 = dx - gCollPoints[2].x;
                        gCollTmp5 = dz - gCollPoints[2].z;
                        if (gCollTmp10 == 0.0f) {
                            gCollTmp15 = gCollTmp4 * gCollTmp19;
                        } else {
                            gCollTmp15 = (gCollTmp5 * gCollTmp10 - gCollTmp4 * gCollTmp11) * gCollTmp19;
                        }
                        if (gCollTmp12 == 0.0f) {
                            gCollTmp14 = gCollTmp4 * gCollTmp18;
                        } else {
                            gCollTmp14 = (gCollTmp13 * gCollTmp4 - gCollTmp12 * gCollTmp5) * gCollTmp18;
                        }
                        if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                            goto skip;
                        }
                    }
                    RewardGive(racer, pickup->kind & gLow16Mask, 1);
                    ObjFree(pickup);
                }
            }
        } else {
            ObjFree(pickup);
        }
    skip:
        pickup = next;
    }
}
