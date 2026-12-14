/* Prop collision for a racer (9,140 bytes): first the posts flagged
 * gObjFlagRound (round footprint, then the two-triangle test of the car's
 * footprint, push-out and sounds/sparks), then the fences (line segments
 * tested against the car's corners in two passes). Matching notes:
 * - The car-footprint corners are read through gCollPoints, not as word symbols:
 *   gCollPoints[2].x etc. (one object): the shared base register changes
 *   loop 1's movables so 1.0 stays inline and 0.15/31.288889 are hoisted.
 * - RandSignedA takes no arguments (random sample); a stray argument
 *   left a redundant `move a0` in a jal slot.
 * - Header: `count = *cursor++; cursor += 2; prop = (TrackItem *)(cursor + 1); ...;
 *   i = *cursor - i;` (retail cursor += 12, prop = cursor + 4, load *cursor into a temp).
 *   Loop 2's header advances cursor by 3 after count (prop = base + 28; the old
 *   draft used + 32) and sums its second count in its own local b2, so b
 *   is block-local and takes v1, leaving a0 to cursor.
 * - The sound search is a goto-written list walk: as a for loop its refs
 *   are weighted by loop depth and pobj outranks kind for s0 (retail kind
 *   s0, pobj s1).
 * - Radius test through len (`len = radius; len += D; len *= len;`), as
 *   in loop 2.
 * - |gCollTmp2| in the corner passes: the then-arm reads E4 into t first
 *   and takes |E8| through a pass-local variable (e8a / e8c), the else-arm
 *   through e8b; this gives retail's E8 load register and copy.
 * - Pass 2's first arm is `if (DOT >= 0.0f) goto hit; continue;` (the
 *   conditional jump around the continue is not inverted), as in
 *   8000DA7C's `goto hit`; `if (gCollTmp3 > gCollTmp2)` loads EC first.
 * - gCollTmp18 is a conditional expression of the two FloatRecipSafe
 *   calls: one more RTL insn in loop 1 makes the int-truncated allocation
 *   priorities of 0.15 and 31.288889 tie, so 0.15 gets f28 as retail.
 */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_collision.h"
#include "offroad_object.h"


extern s32 *gCollSectionProps;
extern u32 gObjFlagRound;
extern u32 gObjFlagBreakable;
extern u32 gLow16Mask;
extern float gCollRadius;
extern SceneModel *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern RacerVec3 gCollPoints[4];
extern RacerVec3 gCollPosFix;
extern RacerVec3 gCollVelDelta;
extern RacerVec3 gCollRelVel;
extern RacerVec3 gCollSpinImpulse;
extern float gCollTmp0, gCollTmp1, gCollTmp2, gCollTmp3;
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gPathEdgeA;
extern s32 gCollSection;
extern s32 gNumPlayers;
extern s32 gTrackSectionCount;
extern s32 gWindowBackEndId[];
extern s32 gWindowBackCount[];
extern s32 gWindowAheadCount[];
extern SceneObject *gPropObjList;
extern s32 gPropHitSounds[];
extern SceneObject *gCollObj;
extern s32 gHitEffectTemplate;
extern s32 gProp9HitTemplate;
extern s32 gFrameTicks;
extern RacerVec3 *gXformVertsPtr;
extern RacerVec3 *gSubXformVertsPtr;
extern float *gScratchMtx;
extern float *gCollPropMtxPtr;
extern float *gCollRacerMtx;
extern s32 gTrack;
extern float FloatRecipSafe(float);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern s32 AngleAtan2(float, float);
extern void MtxEuler(s32 *, float *);
extern void MtxRotateVecs(RacerVec3 *, float *, RacerVec3 *, s32);
extern SceneObject *ObjSpawnDropAt(s32 *, s32, void *);
extern s32 SoundPlayAtPlayerBody(s32, SceneObject *, s32);
extern void RacerHitObjStub(SceneObject *, Racer *);
extern void RacerStartRecovery(Racer *, s32);
extern float RandSignedA(void);
extern void RacerStartSpinOut(Racer *, s32);
extern float func_8005D190(float);
extern float sqrtf(float);

#define DOT (gCollPoints[0].x * gCollPoints[1].x + gCollPoints[0].z * gCollPoints[1].z)

/* Collide the racer at `pos` with the solid track props: first the props
   flagged gObjFlagRound (round posts, tested against the car's footprint),
   then the fences (line segments tested against the car's corners). */
s32 RacerCollideProps(Racer *racer, RacerVec3 *pos)
{
    float reach;
    float e8c;
    float e8a;
    float e8b;
    float blend2;
    float blend;
    s32 count;
    s32 *cursor;
    s32 kind;
    SceneModel *model;
    SceneObject *pobj;
    s32 result;
    SceneTask *debris; /* the hit effect's motion task */
    RacerVec3 *vert;
    s32 ready;
    SceneObject *spark;
    float dz;
    s32 n1;
    s32 n2;
    TrackItem *prop;
    s32 i;
    s32 j;
    s32 d;
    s32 angle;
    s32 b;
    s32 b2;
    u32 tag;
    float dx;
    s32 hits;
    float len;
    float scale;
    float t;

    result = 0;
    ready = 0;
    cursor = gCollSectionProps;
    i = *cursor++;
    b = *cursor++;
    d = *cursor++;
    count = *cursor++;
    cursor += 2;
    prop = (TrackItem *)(cursor + 1);
    i += b;
    i += d;
    prop += i;
    i = *cursor - i;
    for (count--; count != -1; prop++, count--) {
        i--;
        if (!(prop->flags & gObjFlagRound)) {
            continue;
        }
        dz = prop->pos.z - pos->z;
        model = prop->model;
        dx = prop->pos.x - pos->x;
        len = model->radius;
        len += gCollRadius;
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->min.y * 1.5f > prop->pos.y + model->max.y) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->min.x * gCollYawCos + gCollBounds->max.z * 0.95f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->min.x * -gCollYawSin + gCollBounds->max.z * 0.95f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->max.x * gCollYawCos + gCollBounds->max.z * 0.95f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->max.x * -gCollYawSin + gCollBounds->max.z * 0.95f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->max.x * gCollYawCos + gCollBounds->min.z * 0.95f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->max.x * -gCollYawSin + gCollBounds->min.z * 0.95f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->min.x * gCollYawCos + gCollBounds->min.z * 0.95f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->min.x * -gCollYawSin + gCollBounds->min.z * 0.95f * gCollYawCos;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            ready = 1;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            if (gCollTmp6 == 0.0f) {
                gCollTmp17 = FloatRecipSafe(gCollTmp8);
            } else {
                gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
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
            gCollTmp18 = (gCollTmp12 == 0.0f) ? FloatRecipSafe(gCollTmp10) : FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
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
                continue;
            }
        }
        result = 8;
        if (racer->speed < 70.4f) {
            gCollVelDelta.x = -((racer->vel.x < 0.0f ? -racer->vel.x : racer->vel.x) * 0.15f + 31.288889f) * AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z);
            gCollVelDelta.z = gCollVelDelta.z * -((racer->vel.z < 0.0f ? -racer->vel.z : racer->vel.z) * 0.15f + 31.288889f);
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
        } else {
            if (racer->roadPos < 0.5f) {
                dx = gPathEdgeB[racer->pathPoint].x - pos->x;
                dz = gPathEdgeB[racer->pathPoint].z - pos->z;
            } else {
                dx = gPathEdgeA[racer->pathPoint].x - pos->x;
                dz = gPathEdgeA[racer->pathPoint].z - pos->z;
            }
            gCollVelDelta.x = AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z) * 70.4f;
            gCollVelDelta.z *= 70.4f;
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            if (racer->angVel.y >= 0.0f) {
                racer->angVel.y = 0.36f;
            } else {
                racer->angVel.y = -0.36f;
            }
            RacerStartSpinOut(racer, 1);
        }
        tag = (gCollSection << 16) | 0x8000 | (i << 24);
        i = 0;
        for (j = 0; j < gNumPlayers; j++) {
            d = gCollSection - gWindowBackEndId[j];
            d = (d < 0) ? d + gTrackSectionCount : d;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= d) {
                i = j + 1;
                break;
            }
        }
        if (i != 0) {
            pobj = gPropObjList;
            if (pobj != 0) {
            find:
                if (pobj->tag != tag) {
                    pobj = pobj->listNext;
                    if (pobj != 0) {
                        goto find;
                    }
                }
            }
            if (pobj != 0) {
                kind = pobj->kind & gLow16Mask;
                if (racer->flags & 2) {
                    if ((u32)kind < 13) {
                        SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                    }
                    if (racer->flags & 2) {
                        spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, pobj);
                        if (spark != 0) {
                            spark->tag = (gCollSection << 16) | 0x8000;
                            debris = spark->task;
                            if (debris != 0) {
                                debris->vel[0] = racer->vel.x * 0.9f;
                                debris->vel[1] = racer->vel.y * 0.9f;
                                debris->vel[2] = racer->vel.z * 0.9f;
                            }
                        }
                    }
                }
                if (kind == 9) {
                    spark = ObjSpawnDropAt(&gProp9HitTemplate, gCollSection, pobj);
                    if (spark != 0) {
                        spark->pos.y += 96.0f;
                        debris = spark->task;
                        if (debris != 0) {
                            debris->vel[0] = racer->vel.x * 0.8f;
                            debris->vel[1] = 7.822222f;
                            debris->vel[2] = racer->vel.z * 0.8f;
                            spark->pos.x += gFrameTicks * debris->vel[0];
                            spark->pos.y += gFrameTicks * debris->vel[1];
                            spark->pos.z += gFrameTicks * debris->vel[2];
                        }
                    }
                }
                if (!(prop->flags & gObjFlagBreakable)) {
                    RacerHitObjStub(pobj, racer);
                }
            }
        }
        racer->vel.x += gCollVelDelta.x;
        racer->vel.z += gCollVelDelta.z;
        racer->accel.x = gCollVelDelta.x;
        racer->accel.z = gCollVelDelta.z;
        if ((gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z) < 1529.679f) {
            RacerStartRecovery(racer, 0x1E);
        } else if (racer->flags & 2) {
            SoundPlayInOwnSlot(RandSignedA() > 0.0f ? 0x501 : 0x525);
        }
    }

    ready = 0;
    cursor = gCollSectionProps;
    i = *cursor++;
    b2 = *cursor++;
    n2 = *cursor++;
    count = *cursor++;
    cursor += 3;
    prop = (TrackItem *)cursor;
    i += b2;
    i += n2;
    prop += i;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & gObjFlagRound) {
            continue;
        }
        len = prop->pos.x;
        reach = prop->pos.z;
        dx = len - racer->pos.x;
        dz = reach - racer->pos.z;
        if (dx * racer->vel.x + dz * racer->vel.z < 0.0f) {
            continue;
        }
        dx = len - pos->x;
        len = prop->model->max.x * 0.9f;
        len += gCollRadius;
        dz = reach - pos->z;
        if (gTrack == 1) {
            len *= 1.2f;
        }
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->min.y * 1.5f > prop->pos.y + prop->model->max.y) {
            continue;
        }
        if (!ready) {
            gXformVertsPtr[0].x = gCollBounds->max.x;
            gXformVertsPtr[0].y = 0.0f;
            gXformVertsPtr[0].z = gCollBounds->max.z;
            gXformVertsPtr[1].x = gCollBounds->min.x;
            gXformVertsPtr[1].y = 0.0f;
            gXformVertsPtr[1].z = gCollBounds->max.z;
            gXformVertsPtr[2].x = gCollBounds->max.x;
            gXformVertsPtr[2].y = 0.0f;
            gXformVertsPtr[2].z = gCollBounds->min.z;
            gXformVertsPtr[3].x = gCollBounds->min.x;
            gXformVertsPtr[3].y = 0.0f;
            gXformVertsPtr[3].z = gCollBounds->min.z;
            MtxEuler(gCollObj->angle, gScratchMtx);
            ready = 1;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx, gSubXformVertsPtr, 4);
        }
        if ((prop->flags & 1) || gTrack == 1) {
            gCollPoints[3].x = prop->model->min.x + prop->pos.x;
            gCollPoints[3].z = prop->model->min.z + prop->pos.z;
            gCollPoints[2].x = prop->model->max.x + prop->pos.x;
            gCollPoints[2].z = prop->model->max.z + prop->pos.z;
        } else {
            s32 ang[3];

            ang[0] = 0;
            ang[1] = prop->yaw;
            ang[2] = 0;
            MtxEuler(ang, gCollPropMtxPtr);
            gCollPoints[3].x = prop->model->min.x * gCollPropMtxPtr[0] + prop->model->min.y * gCollPropMtxPtr[1] + prop->pos.x;
            gCollPoints[3].z = prop->model->min.x * gCollPropMtxPtr[8] + prop->model->min.y * gCollPropMtxPtr[9] + prop->pos.z;
            gCollPoints[2].x = prop->model->max.x * gCollPropMtxPtr[0] + prop->model->min.y * gCollPropMtxPtr[1] + prop->pos.x;
            gCollPoints[2].z = prop->model->max.x * gCollPropMtxPtr[8] + prop->model->min.y * gCollPropMtxPtr[9] + prop->pos.z;
        }
        gCollPoints[0].x = gCollPoints[2].x - gCollPoints[3].x;
        gCollPoints[0].z = gCollPoints[2].z - gCollPoints[3].z;
        scale = FloatRecipSafe(prop->model->max.x - prop->model->min.x);
        gCollPoints[0].x *= scale;
        gCollPoints[0].z *= scale;
        hits = 0;
        n1 = -1;
        gCollPoints[1].x = gCollObj->pos.x - gCollPoints[3].x;
        gCollPoints[1].z = gCollObj->pos.z - gCollPoints[3].z;
        gCollTmp15 = scale;
        gCollVelDelta.x = 0.0f;
        gCollVelDelta.z = 0.0f;
        gCollSpinImpulse.x = 0.0f;
        gCollSpinImpulse.y = 0.0f;
        gCollSpinImpulse.z = 0.0f;
        gCollTmp2 = -1.0f;
        gCollTmp0 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
        for (i = 0; i < 2; i++) {
            vert = &gSubXformVertsPtr[i];
            gCollPoints[1].x = vert->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = vert->z + pos->z - gCollPoints[3].z;
            gCollTmp1 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
            if ((gCollTmp1 < 0.0f) != (gCollTmp0 < 0.0f)) {
                if (DOT <= 0.0f && gTrack != 1) {
                    gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[3].z;
                    if (!(DOT >= 0.0f)) {
                        gCollPoints[1].x = vert->x + pos->x - gCollPoints[2].x;
                        gCollPoints[1].z = vert->z + pos->z - gCollPoints[2].z;
                        if (!(DOT >= 0.0f)) {
                            gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[3].x;
                            gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[3].z;
                            if (!(DOT <= 0.0f)) {
                                gCollPoints[1].x = (vert + 2)->x + pos->x - gCollPoints[2].x;
                                gCollPoints[1].z = (vert + 2)->z + pos->z - gCollPoints[2].z;
                            }
                        }
                        continue;
                    }
                }
                gCollTmp1 = (gCollTmp1 < 0.0f) ? -gCollTmp1 : gCollTmp1;
                if (gCollTmp2 < gCollTmp1) {
                    gCollTmp2 = gCollTmp1;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            gCollRelVel.x = racer->vel.x + gSubXformVertsPtr[n1].z * racer->angVel.y + gSubXformVertsPtr[n1].y * racer->angVel.z;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = racer->vel.z - gSubXformVertsPtr[n1].x * racer->angVel.y - gSubXformVertsPtr[n1].y * racer->angVel.x;
            angle = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - angle < 0) {
                b -= 0x80000000;
            }
            gCollPoints[1].x = AngleSinCosLerp(b + 0x40000000, &gCollPoints[1].z);
            if (!((gCollTmp14 = gCollRelVel.x * gCollPoints[1].x + gCollRelVel.z * gCollPoints[1].z) > 0.0f)) {
                result = 8;
                hits++;
                if ((gCollTmp1 < 0.0f) != (gCollTmp2 < 0.0f)) {
                    t = gCollTmp1;
                    e8a = gCollTmp2;
                    if (e8a < 0.0f) {
                        e8a = -e8a;
                    }
                    gCollTmp2 = e8a;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t + gCollTmp2;
                } else {
                    t = gCollTmp2 - gCollTmp1;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t;
                    e8b = gCollTmp2;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    gCollTmp2 = e8b;
                }
                gCollPosFix.x = gCollTmp2 * gCollPoints[1].x;
                gCollPosFix.z = gCollTmp2 * gCollPoints[1].z;
                gCollTmp3 = gCollTmp2;
                if (racer->flags & 2) {
                    spark = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, gCollObj);
                    if (spark != 0) {
                        spark->tag = (gCollSection << 16) | 0x8000;
                        spark->pos.x = gSubXformVertsPtr[n1].x + gCollPosFix.x;
                        spark->pos.y = gSubXformVertsPtr[n1].y;
                        spark->pos.z = gSubXformVertsPtr[n1].z + gCollPosFix.z;
                        debris = spark->task;
                        if (debris != 0) {
                            debris->vel[0] = racer->vel.x * 0.9f;
                            debris->vel[1] = racer->vel.y * 0.9f;
                            debris->vel[2] = racer->vel.z * 0.9f;
                        }
                    }
                }
                gCollTmp4 = gCollPoints[1].x * 23.466667f;
                gCollTmp5 = gCollPoints[1].z * 23.466667f;
                gCollPoints[1].x *= -gCollTmp14;
                gCollPoints[1].z *= -gCollTmp14;
                len = sqrtf(gCollRelVel.x * gCollRelVel.x + gCollRelVel.z * gCollRelVel.z);
                gCollTmp14 = len * 0.0036525426f;
                if (gCollTmp14 > 1.0f) {
                    gCollTmp14 = 1.0f;
                }
                blend = (1.0f - gCollTmp14) * 0.25f + 0.15f;
                gCollRelVel.x = (gCollPoints[1].x + gCollPoints[1].x + gCollRelVel.x) * blend + gCollTmp4;
                gCollRelVel.z = (gCollPoints[1].z + gCollPoints[1].z + gCollRelVel.z) * blend + gCollTmp5;
                gCollVelDelta.x += gCollRelVel.x;
                gCollVelDelta.z += gCollRelVel.z;
                gCollPoints[1].x = gCollRelVel.x * gCollRacerMtx[0] + gCollRelVel.z * gCollRacerMtx[8];
                gCollPoints[1].y = gCollRelVel.x * gCollRacerMtx[1] + gCollRelVel.z * gCollRacerMtx[9];
                gCollPoints[1].z = gCollRelVel.x * gCollRacerMtx[2] + gCollRelVel.z * gCollRacerMtx[10];
                gCollSpinImpulse.x += (gCollPoints[1].y * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].y) * racer->params->bodyMass * racer->params->invInertiaX;
                gCollTmp14 = blend;
                gCollSpinImpulse.y += (gCollPoints[1].x * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaY;
                gCollSpinImpulse.z += (gCollPoints[1].x * gXformVertsPtr[n1].y - gCollPoints[1].y * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaZ;
            }
        }
        n1 = -1;
        gCollTmp2 = -1.0f;
        for (i = 2; i < 4; i++) {
            vert = &gSubXformVertsPtr[i];
            gCollPoints[1].x = vert->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = vert->z + pos->z - gCollPoints[3].z;
            gCollTmp1 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
            if ((gCollTmp1 < 0.0f) != (gCollTmp0 < 0.0f)) {
                if (DOT <= 0.0f) {
                    gCollPoints[1].x = (&gSubXformVertsPtr[i ^ 1])->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (&gSubXformVertsPtr[i ^ 1])->z + pos->z - gCollPoints[3].z;
                    if (DOT >= 0.0f) {
                        goto hit;
                    }
                    continue;
                } else {
                    gCollPoints[1].x = vert->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = vert->z + pos->z - gCollPoints[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (vert - 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (vert - 2)->z + pos->z - gCollPoints[3].z;
                    if (DOT <= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (vert - 2)->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = (vert - 2)->z + pos->z - gCollPoints[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                }
            hit:
                gCollTmp1 = (gCollTmp1 < 0.0f) ? -gCollTmp1 : gCollTmp1;
                if (gCollTmp2 < gCollTmp1) {
                    gCollTmp2 = gCollTmp1;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            gCollRelVel.x = racer->vel.x + gSubXformVertsPtr[n1].z * racer->angVel.y + gSubXformVertsPtr[n1].y * racer->angVel.z;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = racer->vel.z - gSubXformVertsPtr[n1].x * racer->angVel.y - gSubXformVertsPtr[n1].y * racer->angVel.x;
            angle = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - angle < 0) {
                b -= 0x80000000;
            }
            gCollPoints[3].x = AngleSinCosLerp(b + 0x40000000, &gCollPoints[3].z);
            if (!((gCollTmp14 = gCollRelVel.x * gCollPoints[3].x + gCollRelVel.z * gCollPoints[3].z) > 0.0f)) {
                result = 0x200;
                hits++;
                if ((gCollTmp1 < 0.0f) != (gCollTmp2 < 0.0f)) {
                    t = gCollTmp1;
                    e8c = gCollTmp2;
                    if (e8c < 0.0f) {
                        e8c = -e8c;
                    }
                    gCollTmp2 = e8c;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t + gCollTmp2;
                } else {
                    t = gCollTmp2 - gCollTmp1;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    gCollTmp1 = t;
                    e8b = gCollTmp2;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    gCollTmp2 = e8b;
                }
                if (gCollTmp3 > gCollTmp2) {
                    gCollPosFix.x = gCollTmp2 * gCollPoints[3].x;
                    gCollPosFix.z = gCollTmp2 * gCollPoints[3].z;
                }
                gCollPoints[1].x = -gCollTmp14 * gCollPoints[3].x;
                gCollPoints[1].z = -gCollTmp14 * gCollPoints[3].z;
                len = sqrtf(gCollRelVel.x * gCollRelVel.x + gCollRelVel.z * gCollRelVel.z);
                gCollTmp14 = len * 0.0036525426f;
                if (gCollTmp14 > 1.0f) {
                    gCollTmp14 = 1.0f;
                }
                blend2 = (1.0f - gCollTmp14) * 0.25f + 0.15f;
                gCollRelVel.x = (gCollPoints[1].x + gCollPoints[1].x + gCollRelVel.x) * blend2 + gCollPoints[3].x * 23.466667f;
                gCollRelVel.z = (gCollPoints[1].z + gCollPoints[1].z + gCollRelVel.z) * blend2 + gCollPoints[3].z * 23.466667f;
                gCollVelDelta.x += gCollRelVel.x;
                gCollVelDelta.z += gCollRelVel.z;
                gCollPoints[3].x = gCollRelVel.x * gCollRacerMtx[0] + gCollRelVel.z * gCollRacerMtx[8];
                gCollPoints[3].y = gCollRelVel.x * gCollRacerMtx[1] + gCollRelVel.z * gCollRacerMtx[9];
                gCollPoints[3].z = gCollRelVel.x * gCollRacerMtx[2] + gCollRelVel.z * gCollRacerMtx[10];
                gCollSpinImpulse.x += (gCollPoints[3].y * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].y) * racer->params->bodyMass * racer->params->invInertiaX;
                gCollTmp14 = blend2;
                gCollSpinImpulse.y += (gCollPoints[3].x * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaY;
                gCollSpinImpulse.z += (gCollPoints[3].x * gXformVertsPtr[n1].y - gCollPoints[3].y * gXformVertsPtr[n1].x) * racer->params->bodyMass * racer->params->invInertiaZ;
            }
        }
        if (hits != 0) {
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            racer->pos.x += gCollPosFix.x;
            racer->pos.z += gCollPosFix.z;
            if (gCollSpinImpulse.y > 0.15f) {
                gCollSpinImpulse.y = 0.15f;
            } else if (gCollSpinImpulse.y < -0.15f) {
                gCollSpinImpulse.y = -0.15f;
            }
            racer->angVel.x += gCollSpinImpulse.x * 0.15f;
            racer->angVel.y += gCollSpinImpulse.y * 0.2f;
            racer->angVel.z += gCollSpinImpulse.z * 0.15f;
            if (racer->flags & 2) {
                kind = prop->kind & gLow16Mask;
                if ((u32)kind < 13) {
                    SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                }
            }
            racer->vel.x += gCollVelDelta.x;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.z = gCollVelDelta.z;
            if (racer->roadPos < 0.5f) {
                dx = gPathEdgeB[racer->pathPoint + 3].x;
                dz = gPathEdgeB[racer->pathPoint + 3].z;
                racer->angVel.y = -0.36f;
            } else {
                dx = gPathEdgeA[racer->pathPoint + 3].x;
                dz = gPathEdgeA[racer->pathPoint + 3].z;
                racer->angVel.y = 0.36f;
            }
            angle = AngleAtan2Lerp(dx - racer->pos.x, dz - racer->pos.z);
            gCollTmp0 = racer->speed * 0.33f + 31.288889f;
            racer->vel.x = gCollTmp0 * AngleSinCosLerp(angle, &racer->vel.z);
            racer->vel.z = racer->vel.z * gCollTmp0;
            break;
        }
    }
    return result;
}
