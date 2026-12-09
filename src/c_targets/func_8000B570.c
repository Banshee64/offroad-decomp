/* Prop collision for a racer (9,140 bytes): first the posts flagged
 * gObjFlagRound (round footprint, then the two-triangle test of the car's
 * footprint, push-out and sounds/sparks), then the fences (line segments
 * tested against the car's corners in two passes). Matching notes:
 * - The car-footprint corners D_80088148/D_80088150/... are read as
 *   gCollPoints[2].x etc. (one object): the shared base register changes
 *   loop 1's movables so 1.0 stays inline and 0.15/31.288889 are hoisted.
 * - RandSignedA takes no arguments (random sample); a stray argument
 *   left a redundant `move a0` in a jal slot.
 * - Header: `count = *p++; p += 2; prop = (Prop *)(p + 1); ...;
 *   i = *p - i;` (retail p += 12, prop = p + 4, load *p into a temp).
 *   Loop 2's header advances p by 3 after count (prop = base + 28; the old
 *   draft used + 32) and sums its second count in its own local b2, so b
 *   is block-local and takes v1, leaving a0 to p.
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

typedef struct {
    float x;
    float y;
    float z;
} Vec3f;

typedef struct {
    float radius;
    float x0;
    float y0;
    float z0;
    float x1;
    float height;
    float z1;
} Model;

typedef struct {
    u32 flags;
    Model *model;
    s32 unk8;
    s32 ident;
    s32 unk10;
    float x;
    float y;
    float z;
    s32 rotY;
} Prop; /* 0x24 bytes */

typedef struct {
    float unk00;
    float x1;
    float y;
    float z0;
    float x0;
    float unk14;
    float z1;
} Bounds;

typedef struct Debris {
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

typedef struct PropObj PropObj;
struct PropObj {
    u8 unk0[4];
    PropObj *next;
    u8 unk8[0x18 - 0x8];
    s32 tag;
    u32 kind;
};

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
    s32 unk3C;
} Camera;

typedef struct {
    u8 unk0[0x64];
    float inertia;
    u8 unk68[0x6C - 0x68];
    float ix;
    u8 unk70[0x74 - 0x70];
    float iy;
    u8 unk78[0x7C - 0x78];
    float iz;
} Tyre;

typedef struct {
    u32 flags;
    u8 unk4[0x40 - 0x4];
    s32 node;
    u8 unk44[0x5C - 0x44];
    float side;
    u8 unk60[0x6C - 0x60];
    Tyre *tyre;
    float x;
    float y;
    float z;
    float vx;
    float vy;
    float vz;
    float pushX;
    u8 unk8C[0x90 - 0x8C];
    float pushZ;
    u8 unk94[0xA0 - 0x94];
    float spinX;
    float spinY;
    float spinZ;
    u8 unkAC[0xF0 - 0xAC];
    float speed;
} Racer;

extern s32 *gCollSectionProps;
extern u32 gObjFlagRound;
extern u32 gObjFlagBreakable;
extern u32 gLow16Mask;
extern float gCollRadius;
extern Bounds *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern Vec3f gCollPoints[4];
extern float D_8008813C, D_80088144, D_80088148, D_80088150, D_80088154, D_8008815C;
extern Vec3f gCollPosFix;
extern Vec3f gCollVelDelta;
extern Vec3f gCollRelVel;
extern Vec3f gCollSpinImpulse;
extern float gCollTmp0, gCollTmp1, gCollTmp2, gCollTmp3;
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gCollSection;
extern s32 gNumPlayers;
extern s32 gTrackSectionCount;
extern s32 gWindowBackEndId[];
extern s32 gWindowBackCount[];
extern s32 gWindowAheadCount[];
extern PropObj *gPropObjList;
extern s32 gPropHitSounds[];
extern Camera *gCollObj;
extern s32 gHitEffectTemplate;
extern s32 D_801EC8B8;
extern s32 gFrameTicks;
extern Vec3f *gXformVertsPtr;
extern Vec3f *gSubXformVertsPtr;
extern float *gScratchMtx;
extern float *gCollPropMtxPtr;
extern float *gCollRacerMtx;
extern s32 gTrack;
extern float FloatRecipSafe(float);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);
extern s32 AngleAtan2(float, float);
extern void MtxEuler(s32 *, float *);
extern void MtxRotateVecs(Vec3f *, float *, Vec3f *, s32);
extern Spark *ObjCloneFrom(s32 *, s32, void *);
extern s32 SoundPlayAtPlayerBody(s32, Camera *, s32);
extern void func_80007AB0(PropObj *, Racer *);
extern void RacerStartRecovery(Racer *, s32);
extern float RandSignedA(void);
extern void RacerStartSpinOut(Racer *, s32);
extern float func_8005D190(float);
extern float sqrtf(float);

#define DOT (gCollPoints[0].x * gCollPoints[1].x + gCollPoints[0].z * gCollPoints[1].z)

/* Collide the racer at `pos` with the solid track props: first the props
   flagged gObjFlagRound (round posts, tested against the car's footprint),
   then the fences (line segments tested against the car's corners). */
s32 RacerCollideProps(Racer *r, Vec3f *pos)
{
    float reach;
    float e8c;
    float e8a;
    float e8b;
    float blend2;
    float blend;
    s32 count;
    s32 *p;
    s32 kind;
    Model *model;
    PropObj *pobj;
    s32 result;
    Debris *debris;
    Vec3f *c;
    s32 ready;
    Spark *spark;
    float dz;
    s32 n1;
    s32 n2;
    Prop *prop;
    s32 i;
    s32 j;
    s32 d;
    s32 a;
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
    p = gCollSectionProps;
    i = *p++;
    b = *p++;
    d = *p++;
    count = *p++;
    p += 2;
    prop = (Prop *)(p + 1);
    i += b;
    i += d;
    prop += i;
    i = *p - i;
    for (count--; count != -1; prop++, count--) {
        i--;
        if (!(prop->flags & gObjFlagRound)) {
            continue;
        }
        dz = prop->z - pos->z;
        model = prop->model;
        dx = prop->x - pos->x;
        len = model->radius;
        len += gCollRadius;
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->y * 1.5f > prop->y + model->height) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->x1 * gCollYawCos + gCollBounds->z1 * 0.95f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->x1 * -gCollYawSin + gCollBounds->z1 * 0.95f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->x0 * gCollYawCos + gCollBounds->z1 * 0.95f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->x0 * -gCollYawSin + gCollBounds->z1 * 0.95f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->x0 * gCollYawCos + gCollBounds->z0 * 0.95f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->x0 * -gCollYawSin + gCollBounds->z0 * 0.95f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->x1 * gCollYawCos + gCollBounds->z0 * 0.95f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->x1 * -gCollYawSin + gCollBounds->z0 * 0.95f * gCollYawCos;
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
        if (r->speed < 70.4f) {
            gCollVelDelta.x = -((r->vx < 0.0f ? -r->vx : r->vx) * 0.15f + 31.288889f) * AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z);
            gCollVelDelta.z = gCollVelDelta.z * -((r->vz < 0.0f ? -r->vz : r->vz) * 0.15f + 31.288889f);
            gCollVelDelta.x -= r->vx;
            gCollVelDelta.z -= r->vz;
        } else {
            if (r->side < 0.5f) {
                dx = gPathEdgeB[r->node].x - pos->x;
                dz = gPathEdgeB[r->node].z - pos->z;
            } else {
                dx = gPathEdgeA[r->node].x - pos->x;
                dz = gPathEdgeA[r->node].z - pos->z;
            }
            gCollVelDelta.x = AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &gCollVelDelta.z) * 70.4f;
            gCollVelDelta.z *= 70.4f;
            gCollVelDelta.x -= r->vx;
            gCollVelDelta.z -= r->vz;
            if (r->spinY >= 0.0f) {
                r->spinY = 0.36f;
            } else {
                r->spinY = -0.36f;
            }
            RacerStartSpinOut(r, 1);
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
                    pobj = pobj->next;
                    if (pobj != 0) {
                        goto find;
                    }
                }
            }
            if (pobj != 0) {
                kind = pobj->kind & gLow16Mask;
                if (r->flags & 2) {
                    if ((u32)kind < 13) {
                        SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                    }
                    if (r->flags & 2) {
                        spark = ObjCloneFrom(&gHitEffectTemplate, gCollSection, pobj);
                        if (spark != 0) {
                            spark->tag = (gCollSection << 16) | 0x8000;
                            debris = spark->debris;
                            if (debris != 0) {
                                debris->vx = r->vx * 0.9f;
                                debris->vy = r->vy * 0.9f;
                                debris->vz = r->vz * 0.9f;
                            }
                        }
                    }
                }
                if (kind == 9) {
                    spark = ObjCloneFrom(&D_801EC8B8, gCollSection, pobj);
                    if (spark != 0) {
                        spark->y += 96.0f;
                        debris = spark->debris;
                        if (debris != 0) {
                            debris->vx = r->vx * 0.8f;
                            debris->vy = 7.822222f;
                            debris->vz = r->vz * 0.8f;
                            spark->x += gFrameTicks * debris->vx;
                            spark->y += gFrameTicks * debris->vy;
                            spark->z += gFrameTicks * debris->vz;
                        }
                    }
                }
                if (!(prop->flags & gObjFlagBreakable)) {
                    func_80007AB0(pobj, r);
                }
            }
        }
        r->vx += gCollVelDelta.x;
        r->vz += gCollVelDelta.z;
        r->pushX = gCollVelDelta.x;
        r->pushZ = gCollVelDelta.z;
        if ((gCollTmp14 = r->vx * r->vx + r->vz * r->vz) < 1529.679f) {
            RacerStartRecovery(r, 0x1E);
        } else if (r->flags & 2) {
            SoundPlayInOwnSlot(RandSignedA() > 0.0f ? 0x501 : 0x525);
        }
    }

    ready = 0;
    p = gCollSectionProps;
    i = *p++;
    b2 = *p++;
    n2 = *p++;
    count = *p++;
    p += 3;
    prop = (Prop *)p;
    i += b2;
    i += n2;
    prop += i;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & gObjFlagRound) {
            continue;
        }
        len = prop->x;
        reach = prop->z;
        dx = len - r->x;
        dz = reach - r->z;
        if (dx * r->vx + dz * r->vz < 0.0f) {
            continue;
        }
        dx = len - pos->x;
        len = prop->model->x1 * 0.9f;
        len += gCollRadius;
        dz = reach - pos->z;
        if (gTrack == 1) {
            len *= 1.2f;
        }
        len *= len;
        if (len <= dz * dz + dx * dx) {
            continue;
        }
        if (pos->y + gCollBounds->y * 1.5f > prop->y + prop->model->height) {
            continue;
        }
        if (!ready) {
            gXformVertsPtr[0].x = gCollBounds->x0;
            gXformVertsPtr[0].y = 0.0f;
            gXformVertsPtr[0].z = gCollBounds->z1;
            gXformVertsPtr[1].x = gCollBounds->x1;
            gXformVertsPtr[1].y = 0.0f;
            gXformVertsPtr[1].z = gCollBounds->z1;
            gXformVertsPtr[2].x = gCollBounds->x0;
            gXformVertsPtr[2].y = 0.0f;
            gXformVertsPtr[2].z = gCollBounds->z0;
            gXformVertsPtr[3].x = gCollBounds->x1;
            gXformVertsPtr[3].y = 0.0f;
            gXformVertsPtr[3].z = gCollBounds->z0;
            MtxEuler(&gCollObj->unk3C, gScratchMtx);
            ready = 1;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx, gSubXformVertsPtr, 4);
        }
        if ((prop->flags & 1) || gTrack == 1) {
            gCollPoints[3].x = prop->model->x0 + prop->x;
            gCollPoints[3].z = prop->model->z0 + prop->z;
            gCollPoints[2].x = prop->model->x1 + prop->x;
            gCollPoints[2].z = prop->model->z1 + prop->z;
        } else {
            s32 ang[3];

            ang[0] = 0;
            ang[1] = prop->rotY;
            ang[2] = 0;
            MtxEuler(ang, gCollPropMtxPtr);
            gCollPoints[3].x = prop->model->x0 * gCollPropMtxPtr[0] + prop->model->y0 * gCollPropMtxPtr[1] + prop->x;
            gCollPoints[3].z = prop->model->x0 * gCollPropMtxPtr[8] + prop->model->y0 * gCollPropMtxPtr[9] + prop->z;
            gCollPoints[2].x = prop->model->x1 * gCollPropMtxPtr[0] + prop->model->y0 * gCollPropMtxPtr[1] + prop->x;
            gCollPoints[2].z = prop->model->x1 * gCollPropMtxPtr[8] + prop->model->y0 * gCollPropMtxPtr[9] + prop->z;
        }
        gCollPoints[0].x = gCollPoints[2].x - gCollPoints[3].x;
        gCollPoints[0].z = gCollPoints[2].z - gCollPoints[3].z;
        scale = FloatRecipSafe(prop->model->x1 - prop->model->x0);
        gCollPoints[0].x *= scale;
        gCollPoints[0].z *= scale;
        hits = 0;
        n1 = -1;
        gCollPoints[1].x = gCollObj->x - gCollPoints[3].x;
        gCollPoints[1].z = gCollObj->z - gCollPoints[3].z;
        gCollTmp15 = scale;
        gCollVelDelta.x = 0.0f;
        gCollVelDelta.z = 0.0f;
        gCollSpinImpulse.x = 0.0f;
        gCollSpinImpulse.y = 0.0f;
        gCollSpinImpulse.z = 0.0f;
        gCollTmp2 = -1.0f;
        gCollTmp0 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
        for (i = 0; i < 2; i++) {
            c = &gSubXformVertsPtr[i];
            gCollPoints[1].x = c->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = c->z + pos->z - gCollPoints[3].z;
            gCollTmp1 = gCollPoints[0].z * gCollPoints[1].x - gCollPoints[0].x * gCollPoints[1].z;
            if ((gCollTmp1 < 0.0f) != (gCollTmp0 < 0.0f)) {
                if (DOT <= 0.0f && gTrack != 1) {
                    gCollPoints[1].x = (c + 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (c + 2)->z + pos->z - gCollPoints[3].z;
                    if (!(DOT >= 0.0f)) {
                        gCollPoints[1].x = c->x + pos->x - gCollPoints[2].x;
                        gCollPoints[1].z = c->z + pos->z - gCollPoints[2].z;
                        if (!(DOT >= 0.0f)) {
                            gCollPoints[1].x = (c + 2)->x + pos->x - gCollPoints[3].x;
                            gCollPoints[1].z = (c + 2)->z + pos->z - gCollPoints[3].z;
                            if (!(DOT <= 0.0f)) {
                                gCollPoints[1].x = (c + 2)->x + pos->x - gCollPoints[2].x;
                                gCollPoints[1].z = (c + 2)->z + pos->z - gCollPoints[2].z;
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
            gCollRelVel.x = r->vx + gSubXformVertsPtr[n1].z * r->spinY + gSubXformVertsPtr[n1].y * r->spinZ;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = r->vz - gSubXformVertsPtr[n1].x * r->spinY - gSubXformVertsPtr[n1].y * r->spinX;
            a = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - a < 0) {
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
                if (r->flags & 2) {
                    spark = ObjCloneFrom(&gHitEffectTemplate, gCollSection, gCollObj);
                    if (spark != 0) {
                        spark->tag = (gCollSection << 16) | 0x8000;
                        spark->x = gSubXformVertsPtr[n1].x + gCollPosFix.x;
                        spark->y = gSubXformVertsPtr[n1].y;
                        spark->z = gSubXformVertsPtr[n1].z + gCollPosFix.z;
                        debris = spark->debris;
                        if (debris != 0) {
                            debris->vx = r->vx * 0.9f;
                            debris->vy = r->vy * 0.9f;
                            debris->vz = r->vz * 0.9f;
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
                gCollSpinImpulse.x += (gCollPoints[1].y * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].y) * r->tyre->inertia * r->tyre->ix;
                gCollTmp14 = blend;
                gCollSpinImpulse.y += (gCollPoints[1].x * gXformVertsPtr[n1].z - gCollPoints[1].z * gXformVertsPtr[n1].x) * r->tyre->inertia * r->tyre->iy;
                gCollSpinImpulse.z += (gCollPoints[1].x * gXformVertsPtr[n1].y - gCollPoints[1].y * gXformVertsPtr[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        n1 = -1;
        gCollTmp2 = -1.0f;
        for (i = 2; i < 4; i++) {
            c = &gSubXformVertsPtr[i];
            gCollPoints[1].x = c->x + pos->x - gCollPoints[3].x;
            gCollPoints[1].z = c->z + pos->z - gCollPoints[3].z;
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
                    gCollPoints[1].x = c->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = c->z + pos->z - gCollPoints[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (c - 2)->x + pos->x - gCollPoints[3].x;
                    gCollPoints[1].z = (c - 2)->z + pos->z - gCollPoints[3].z;
                    if (DOT <= 0.0f) {
                        continue;
                    }
                    gCollPoints[1].x = (c - 2)->x + pos->x - gCollPoints[2].x;
                    gCollPoints[1].z = (c - 2)->z + pos->z - gCollPoints[2].z;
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
            gCollRelVel.x = r->vx + gSubXformVertsPtr[n1].z * r->spinY + gSubXformVertsPtr[n1].y * r->spinZ;
            gCollTmp1 = (gCollPoints[0].x * dz - gCollPoints[0].z * dx) * gCollTmp15;
            gCollRelVel.z = r->vz - gSubXformVertsPtr[n1].x * r->spinY - gSubXformVertsPtr[n1].y * r->spinX;
            a = AngleAtan2(gCollRelVel.x, gCollRelVel.z);
            b = AngleAtan2(gCollPoints[0].x, gCollPoints[0].z);
            if (b - a < 0) {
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
                gCollSpinImpulse.x += (gCollPoints[3].y * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].y) * r->tyre->inertia * r->tyre->ix;
                gCollTmp14 = blend2;
                gCollSpinImpulse.y += (gCollPoints[3].x * gXformVertsPtr[n1].z - gCollPoints[3].z * gXformVertsPtr[n1].x) * r->tyre->inertia * r->tyre->iy;
                gCollSpinImpulse.z += (gCollPoints[3].x * gXformVertsPtr[n1].y - gCollPoints[3].y * gXformVertsPtr[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        if (hits != 0) {
            gCollVelDelta.x -= r->vx;
            gCollVelDelta.z -= r->vz;
            r->x += gCollPosFix.x;
            r->z += gCollPosFix.z;
            if (gCollSpinImpulse.y > 0.15f) {
                gCollSpinImpulse.y = 0.15f;
            } else if (gCollSpinImpulse.y < -0.15f) {
                gCollSpinImpulse.y = -0.15f;
            }
            r->spinX += gCollSpinImpulse.x * 0.15f;
            r->spinY += gCollSpinImpulse.y * 0.2f;
            r->spinZ += gCollSpinImpulse.z * 0.15f;
            if (r->flags & 2) {
                kind = prop->ident & gLow16Mask;
                if ((u32)kind < 13) {
                    SoundPlayAtPlayerBody(gPropHitSounds[kind], gCollObj, 0xFF);
                }
            }
            r->vx += gCollVelDelta.x;
            r->vz += gCollVelDelta.z;
            r->pushX = gCollVelDelta.x;
            r->pushZ = gCollVelDelta.z;
            if (r->side < 0.5f) {
                dx = gPathEdgeB[r->node + 3].x;
                dz = gPathEdgeB[r->node + 3].z;
                r->spinY = -0.36f;
            } else {
                dx = gPathEdgeA[r->node + 3].x;
                dz = gPathEdgeA[r->node + 3].z;
                r->spinY = 0.36f;
            }
            a = AngleAtan2Lerp(dx - r->x, dz - r->z);
            gCollTmp0 = r->speed * 0.33f + 31.288889f;
            r->vx = gCollTmp0 * AngleSinCosLerp(a, &r->vz);
            r->vz = r->vz * gCollTmp0;
            break;
        }
    }
    return result;
}
