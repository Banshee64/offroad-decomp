/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x70 - 0x4];
    float x;
    float y;
    float z;
} Racer;

typedef struct {
    u8 unk0[0x34];
    s32 lap;
} Leader;

typedef struct Pickup Pickup;
struct Pickup {
    u8 unk0[0x4];
    Pickup *next;
    u8 unk8[0x19 - 0x8];
    u8 lap;
    u8 unk1A[0x1C - 0x1A];
    u32 kind;
    u8 unk20[0x30 - 0x20];
    float x;
    float y;
    float z;
};

typedef struct {
    float unk00;
    float x1;
    float unk08;
    float z0;
    float x0;
    float y;
    float z1;
} Bounds;

extern Pickup *D_801067BC;
extern Leader *gRacersByPlace[];
extern s32 gNumRacers;
extern s32 gCollSection;
extern float gCollRadiusSq;
extern Bounds *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern u32 gLow16Mask;
extern Vec3f gCollPoints[4];
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern float FloatRecipSafe(float);
extern void RewardGive(Racer *, u32, s32);
extern void ObjFree(Pickup *);

/* Pickup collection: for each pickup on the racer's lap (within one lap of
   gCollSection) and near the racer, tests the pickup position against the
   car's footprint, built once per call as two triangles of the rotated
   bounds corners (scaled up for flag 2), using barycentric coordinates.
   A hit gives the pickup to the racer and frees it; pickups behind the last
   racer's lap are freed. */
void RacerCollectPickups(Racer *r)
{
    Pickup *o;
    Pickup *next;
    s32 ready;
    s32 d;
    float dx;
    float dz;
    float sx;
    float sz;

    if (r->flags & 0x20) {
        return;
    }
    o = D_801067BC;
    ready = 0;
    while (o != 0) {
        next = o->next;
        if (o->lap >= gRacersByPlace[gNumRacers - 1]->lap - 1) {
            d = o->lap;
            d -= gCollSection;
            if (d < 0) {
                d = gCollSection - o->lap;
            }
            if (d < 2) {
                dz = o->z - r->z;
                dx = o->x - r->x;
                if (!(dz * dz + dx * dx >= gCollRadiusSq)) {
                    if (!ready) {
                        ready = 1;
                        sx = 1.75f;
                        sz = 1.4f;
                        if (r->flags & 2) {
                            sx = 2.0125f;
                            sz = 1.6099999f;
                        }
                        gCollPoints[0].x = sx * gCollBounds->x1 * gCollYawCos + sz * gCollBounds->z1 * gCollYawSin;
                        gCollPoints[0].z = sx * gCollBounds->x1 * -gCollYawSin + sz * gCollBounds->z1 * gCollYawCos;
                        gCollPoints[1].x = sx * gCollBounds->x0 * gCollYawCos + sz * gCollBounds->z1 * gCollYawSin;
                        gCollPoints[1].z = sx * gCollBounds->x0 * -gCollYawSin + sz * gCollBounds->z1 * gCollYawCos;
                        gCollPoints[2].x = sx * gCollBounds->x0 * gCollYawCos + sz * gCollBounds->z0 * gCollYawSin;
                        gCollPoints[2].z = sx * gCollBounds->x0 * -gCollYawSin + sz * gCollBounds->z0 * gCollYawCos;
                        gCollPoints[3].x = sx * gCollBounds->x1 * gCollYawCos + sz * gCollBounds->z0 * gCollYawSin;
                        gCollPoints[3].z = sx * gCollBounds->x1 * -gCollYawSin + sz * gCollBounds->z0 * gCollYawCos;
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
                    RewardGive(r, o->kind & gLow16Mask, 1);
                    ObjFree(o);
                }
            }
        } else {
            ObjFree(o);
        }
    skip:
        o = next;
    }
}
