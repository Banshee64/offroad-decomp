/* Prop collision for a racer (9,140 bytes): first the posts flagged
 * D_8007F988 (round footprint, then the two-triangle test of the car's
 * footprint, push-out and sounds/sparks), then the fences (line segments
 * tested against the car's corners in two passes). Matching notes:
 * - The car-footprint corners D_80088148/D_80088150/... are read as
 *   D_80088130[2].x etc. (one object): the shared base register changes
 *   loop 1's movables so 1.0 stays inline and 0.15/31.288889 are hoisted.
 * - RandSignedA takes no arguments (random sample); a stray argument
 *   left a redundant `move a0` in a jal slot.
 * - Header: `count = *p++; p += 2; prop = (Prop *)(p + 1); ...;
 *   i = *p - i;` (retail p += 12, prop = p + 4, load *p into a temp).
 *   Loop 2's header advances p by 3 after count (prop = base + 28; the old
 *   draft used + 32) and sums its second count in its own local b2, so b
 *   is block-local and takes v1, leaving a0 to p.
 * - The sound search is a goto-written list walk: as a for loop its refs
 *   are weighted by loop depth and snd outranks kind for s0 (retail kind
 *   s0, snd s1).
 * - Radius test through len (`len = radius; len += D; len *= len;`), as
 *   in loop 2.
 * - |D_800880E8| in the corner passes: the then-arm reads E4 into t first
 *   and takes |E8| through a pass-local variable (e8a / e8c), the else-arm
 *   through e8b; this gives retail's E8 load register and copy.
 * - Pass 2's first arm is `if (DOT >= 0.0f) goto hit; continue;` (the
 *   conditional jump around the continue is not inverted), as in
 *   8000DA7C's `goto hit`; `if (D_800880EC > D_800880E8)` loads EC first.
 * - D_80088128 is a conditional expression of the two FloatRecipSafe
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

typedef struct Sound Sound;
struct Sound {
    u8 unk0[4];
    Sound *next;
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
extern u32 D_8007F988;
extern u32 D_8007F984;
extern u32 D_8007F954;
extern float gCollRadius;
extern Bounds *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern Vec3f D_80088130[4];
extern float D_8008813C, D_80088144, D_80088148, D_80088150, D_80088154, D_8008815C;
extern Vec3f D_800880B0;
extern Vec3f D_800880BC;
extern Vec3f D_800880C8;
extern Vec3f D_800880D4;
extern float D_800880E0, D_800880E4, D_800880E8, D_800880EC;
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088108, D_8008810C, D_80088110, D_80088114;
extern float D_80088118, D_8008811C;
extern float D_80088120, D_80088124, D_80088128, D_8008812C;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 gCollSection;
extern s32 gNumPlayers;
extern s32 D_80102058;
extern s32 gWindowBackEndId[];
extern s32 gWindowBackCount[];
extern s32 gWindowAheadCount[];
extern Sound *D_800970B4;
extern s32 D_80086A30[];
extern Camera *gCollObj;
extern s32 D_801EC9C4;
extern s32 D_801EC8B8;
extern s32 gFrameTicks;
extern Vec3f *D_8007F87C;
extern Vec3f *D_8007F880;
extern float *gScratchMtx;
extern float *D_8007F8B8;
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
extern void func_80007AB0(Sound *, Racer *);
extern void RacerStartRecovery(Racer *, s32);
extern float RandSignedA(void);
extern void RacerStartSpinOut(Racer *, s32);
extern float func_8005D190(float);
extern float sqrtf(float);

#define DOT (D_80088130[0].x * D_80088130[1].x + D_80088130[0].z * D_80088130[1].z)

/* Collide the racer at `pos` with the solid track props: first the props
   flagged D_8007F988 (round posts, tested against the car's footprint),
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
    Sound *snd;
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
        if (!(prop->flags & D_8007F988)) {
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
            D_80088130[0].x = gCollBounds->x1 * gCollYawCos + gCollBounds->z1 * 0.95f * gCollYawSin;
            D_80088130[0].z = gCollBounds->x1 * -gCollYawSin + gCollBounds->z1 * 0.95f * gCollYawCos;
            D_80088130[1].x = gCollBounds->x0 * gCollYawCos + gCollBounds->z1 * 0.95f * gCollYawSin;
            D_80088130[1].z = gCollBounds->x0 * -gCollYawSin + gCollBounds->z1 * 0.95f * gCollYawCos;
            D_80088130[2].x = gCollBounds->x0 * gCollYawCos + gCollBounds->z0 * 0.95f * gCollYawSin;
            D_80088130[2].z = gCollBounds->x0 * -gCollYawSin + gCollBounds->z0 * 0.95f * gCollYawCos;
            D_80088130[3].x = gCollBounds->x1 * gCollYawCos + gCollBounds->z0 * 0.95f * gCollYawSin;
            D_80088130[3].z = gCollBounds->x1 * -gCollYawSin + gCollBounds->z0 * 0.95f * gCollYawCos;
            D_800880F8 = D_80088130[1].x - D_80088130[0].x;
            D_800880FC = D_80088130[1].z - D_80088130[0].z;
            ready = 1;
            D_80088100 = D_80088130[3].x - D_80088130[0].x;
            D_80088104 = D_80088130[3].z - D_80088130[0].z;
            if (D_800880F8 == 0.0f) {
                D_80088124 = FloatRecipSafe(D_80088100);
            } else {
                D_80088124 = FloatRecipSafe(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            }
            if (D_80088100 == 0.0f) {
                D_80088120 = FloatRecipSafe(D_800880F8);
            } else {
                D_80088120 = FloatRecipSafe(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            }
            D_80088108 = D_80088130[3].x - D_80088130[2].x;
            D_8008810C = D_80088130[3].z - D_80088130[2].z;
            D_80088110 = D_80088130[1].x - D_80088130[2].x;
            D_80088114 = D_80088130[1].z - D_80088130[2].z;
            if (D_80088108 != 0.0f) {
                D_8008812C = FloatRecipSafe(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
            } else {
                D_8008812C = FloatRecipSafe(D_80088110);
            }
            D_80088128 = (D_80088110 == 0.0f) ? FloatRecipSafe(D_80088108) : FloatRecipSafe(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
        }
        D_800880F0 = dx - D_80088130[0].x;
        D_800880F4 = dz - D_80088130[0].z;
        if (D_800880F8 == 0.0f) {
            D_8008811C = D_800880F0 * D_80088124;
        } else {
            D_8008811C = (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088124;
        }
        if (D_80088100 == 0.0f) {
            D_80088118 = D_800880F0 * D_80088120;
        } else {
            D_80088118 = (D_80088104 * D_800880F0 - D_80088100 * D_800880F4) * D_80088120;
        }
        if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
            D_800880F0 = dx - D_80088130[2].x;
            D_800880F4 = dz - D_80088130[2].z;
            if (D_80088108 == 0.0f) {
                D_8008811C = D_800880F0 * D_8008812C;
            } else {
                D_8008811C = (D_800880F4 * D_80088108 - D_800880F0 * D_8008810C) * D_8008812C;
            }
            if (D_80088110 == 0.0f) {
                D_80088118 = D_800880F0 * D_80088128;
            } else {
                D_80088118 = (D_80088114 * D_800880F0 - D_80088110 * D_800880F4) * D_80088128;
            }
            if (D_8008811C < 0.0f || D_80088118 < 0.0f || D_8008811C > 1.0f || D_80088118 > 1.0f) {
                continue;
            }
        }
        result = 8;
        if (r->speed < 70.4f) {
            D_800880BC.x = -((r->vx < 0.0f ? -r->vx : r->vx) * 0.15f + 31.288889f) * AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &D_800880BC.z);
            D_800880BC.z = D_800880BC.z * -((r->vz < 0.0f ? -r->vz : r->vz) * 0.15f + 31.288889f);
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
        } else {
            if (r->side < 0.5f) {
                dx = gPathEdgeB[r->node].x - pos->x;
                dz = gPathEdgeB[r->node].z - pos->z;
            } else {
                dx = gPathEdgeA[r->node].x - pos->x;
                dz = gPathEdgeA[r->node].z - pos->z;
            }
            D_800880BC.x = AngleSinCosLerp(AngleAtan2Lerp(dx, dz), &D_800880BC.z) * 70.4f;
            D_800880BC.z *= 70.4f;
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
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
            d = (d < 0) ? d + D_80102058 : d;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= d) {
                i = j + 1;
                break;
            }
        }
        if (i != 0) {
            snd = D_800970B4;
            if (snd != 0) {
            find:
                if (snd->tag != tag) {
                    snd = snd->next;
                    if (snd != 0) {
                        goto find;
                    }
                }
            }
            if (snd != 0) {
                kind = snd->kind & D_8007F954;
                if (r->flags & 2) {
                    if ((u32)kind < 13) {
                        SoundPlayAtPlayerBody(D_80086A30[kind], gCollObj, 0xFF);
                    }
                    if (r->flags & 2) {
                        spark = ObjCloneFrom(&D_801EC9C4, gCollSection, snd);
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
                    spark = ObjCloneFrom(&D_801EC8B8, gCollSection, snd);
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
                if (!(prop->flags & D_8007F984)) {
                    func_80007AB0(snd, r);
                }
            }
        }
        r->vx += D_800880BC.x;
        r->vz += D_800880BC.z;
        r->pushX = D_800880BC.x;
        r->pushZ = D_800880BC.z;
        if ((D_80088118 = r->vx * r->vx + r->vz * r->vz) < 1529.679f) {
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
        if (prop->flags & D_8007F988) {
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
            D_8007F87C[0].x = gCollBounds->x0;
            D_8007F87C[0].y = 0.0f;
            D_8007F87C[0].z = gCollBounds->z1;
            D_8007F87C[1].x = gCollBounds->x1;
            D_8007F87C[1].y = 0.0f;
            D_8007F87C[1].z = gCollBounds->z1;
            D_8007F87C[2].x = gCollBounds->x0;
            D_8007F87C[2].y = 0.0f;
            D_8007F87C[2].z = gCollBounds->z0;
            D_8007F87C[3].x = gCollBounds->x1;
            D_8007F87C[3].y = 0.0f;
            D_8007F87C[3].z = gCollBounds->z0;
            MtxEuler(&gCollObj->unk3C, gScratchMtx);
            ready = 1;
            MtxRotateVecs(D_8007F87C, gScratchMtx, D_8007F880, 4);
        }
        if ((prop->flags & 1) || gTrack == 1) {
            D_80088130[3].x = prop->model->x0 + prop->x;
            D_80088130[3].z = prop->model->z0 + prop->z;
            D_80088130[2].x = prop->model->x1 + prop->x;
            D_80088130[2].z = prop->model->z1 + prop->z;
        } else {
            s32 ang[3];

            ang[0] = 0;
            ang[1] = prop->rotY;
            ang[2] = 0;
            MtxEuler(ang, D_8007F8B8);
            D_80088130[3].x = prop->model->x0 * D_8007F8B8[0] + prop->model->y0 * D_8007F8B8[1] + prop->x;
            D_80088130[3].z = prop->model->x0 * D_8007F8B8[8] + prop->model->y0 * D_8007F8B8[9] + prop->z;
            D_80088130[2].x = prop->model->x1 * D_8007F8B8[0] + prop->model->y0 * D_8007F8B8[1] + prop->x;
            D_80088130[2].z = prop->model->x1 * D_8007F8B8[8] + prop->model->y0 * D_8007F8B8[9] + prop->z;
        }
        D_80088130[0].x = D_80088130[2].x - D_80088130[3].x;
        D_80088130[0].z = D_80088130[2].z - D_80088130[3].z;
        scale = FloatRecipSafe(prop->model->x1 - prop->model->x0);
        D_80088130[0].x *= scale;
        D_80088130[0].z *= scale;
        hits = 0;
        n1 = -1;
        D_80088130[1].x = gCollObj->x - D_80088130[3].x;
        D_80088130[1].z = gCollObj->z - D_80088130[3].z;
        D_8008811C = scale;
        D_800880BC.x = 0.0f;
        D_800880BC.z = 0.0f;
        D_800880D4.x = 0.0f;
        D_800880D4.y = 0.0f;
        D_800880D4.z = 0.0f;
        D_800880E8 = -1.0f;
        D_800880E0 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
        for (i = 0; i < 2; i++) {
            c = &D_8007F880[i];
            D_80088130[1].x = c->x + pos->x - D_80088130[3].x;
            D_80088130[1].z = c->z + pos->z - D_80088130[3].z;
            D_800880E4 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
            if ((D_800880E4 < 0.0f) != (D_800880E0 < 0.0f)) {
                if (DOT <= 0.0f && gTrack != 1) {
                    D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[3].z;
                    if (!(DOT >= 0.0f)) {
                        D_80088130[1].x = c->x + pos->x - D_80088130[2].x;
                        D_80088130[1].z = c->z + pos->z - D_80088130[2].z;
                        if (!(DOT >= 0.0f)) {
                            D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[3].x;
                            D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[3].z;
                            if (!(DOT <= 0.0f)) {
                                D_80088130[1].x = (c + 2)->x + pos->x - D_80088130[2].x;
                                D_80088130[1].z = (c + 2)->z + pos->z - D_80088130[2].z;
                            }
                        }
                        continue;
                    }
                }
                D_800880E4 = (D_800880E4 < 0.0f) ? -D_800880E4 : D_800880E4;
                if (D_800880E8 < D_800880E4) {
                    D_800880E8 = D_800880E4;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            D_800880C8.x = r->vx + D_8007F880[n1].z * r->spinY + D_8007F880[n1].y * r->spinZ;
            D_800880E4 = (D_80088130[0].x * dz - D_80088130[0].z * dx) * D_8008811C;
            D_800880C8.z = r->vz - D_8007F880[n1].x * r->spinY - D_8007F880[n1].y * r->spinX;
            a = AngleAtan2(D_800880C8.x, D_800880C8.z);
            b = AngleAtan2(D_80088130[0].x, D_80088130[0].z);
            if (b - a < 0) {
                b -= 0x80000000;
            }
            D_80088130[1].x = AngleSinCosLerp(b + 0x40000000, &D_80088130[1].z);
            if (!((D_80088118 = D_800880C8.x * D_80088130[1].x + D_800880C8.z * D_80088130[1].z) > 0.0f)) {
                result = 8;
                hits++;
                if ((D_800880E4 < 0.0f) != (D_800880E8 < 0.0f)) {
                    t = D_800880E4;
                    e8a = D_800880E8;
                    if (e8a < 0.0f) {
                        e8a = -e8a;
                    }
                    D_800880E8 = e8a;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t + D_800880E8;
                } else {
                    t = D_800880E8 - D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t;
                    e8b = D_800880E8;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    D_800880E8 = e8b;
                }
                D_800880B0.x = D_800880E8 * D_80088130[1].x;
                D_800880B0.z = D_800880E8 * D_80088130[1].z;
                D_800880EC = D_800880E8;
                if (r->flags & 2) {
                    spark = ObjCloneFrom(&D_801EC9C4, gCollSection, gCollObj);
                    if (spark != 0) {
                        spark->tag = (gCollSection << 16) | 0x8000;
                        spark->x = D_8007F880[n1].x + D_800880B0.x;
                        spark->y = D_8007F880[n1].y;
                        spark->z = D_8007F880[n1].z + D_800880B0.z;
                        debris = spark->debris;
                        if (debris != 0) {
                            debris->vx = r->vx * 0.9f;
                            debris->vy = r->vy * 0.9f;
                            debris->vz = r->vz * 0.9f;
                        }
                    }
                }
                D_800880F0 = D_80088130[1].x * 23.466667f;
                D_800880F4 = D_80088130[1].z * 23.466667f;
                D_80088130[1].x *= -D_80088118;
                D_80088130[1].z *= -D_80088118;
                len = sqrtf(D_800880C8.x * D_800880C8.x + D_800880C8.z * D_800880C8.z);
                D_80088118 = len * 0.0036525426f;
                if (D_80088118 > 1.0f) {
                    D_80088118 = 1.0f;
                }
                blend = (1.0f - D_80088118) * 0.25f + 0.15f;
                D_800880C8.x = (D_80088130[1].x + D_80088130[1].x + D_800880C8.x) * blend + D_800880F0;
                D_800880C8.z = (D_80088130[1].z + D_80088130[1].z + D_800880C8.z) * blend + D_800880F4;
                D_800880BC.x += D_800880C8.x;
                D_800880BC.z += D_800880C8.z;
                D_80088130[1].x = D_800880C8.x * gCollRacerMtx[0] + D_800880C8.z * gCollRacerMtx[8];
                D_80088130[1].y = D_800880C8.x * gCollRacerMtx[1] + D_800880C8.z * gCollRacerMtx[9];
                D_80088130[1].z = D_800880C8.x * gCollRacerMtx[2] + D_800880C8.z * gCollRacerMtx[10];
                D_800880D4.x += (D_80088130[1].y * D_8007F87C[n1].z - D_80088130[1].z * D_8007F87C[n1].y) * r->tyre->inertia * r->tyre->ix;
                D_80088118 = blend;
                D_800880D4.y += (D_80088130[1].x * D_8007F87C[n1].z - D_80088130[1].z * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iy;
                D_800880D4.z += (D_80088130[1].x * D_8007F87C[n1].y - D_80088130[1].y * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        n1 = -1;
        D_800880E8 = -1.0f;
        for (i = 2; i < 4; i++) {
            c = &D_8007F880[i];
            D_80088130[1].x = c->x + pos->x - D_80088130[3].x;
            D_80088130[1].z = c->z + pos->z - D_80088130[3].z;
            D_800880E4 = D_80088130[0].z * D_80088130[1].x - D_80088130[0].x * D_80088130[1].z;
            if ((D_800880E4 < 0.0f) != (D_800880E0 < 0.0f)) {
                if (DOT <= 0.0f) {
                    D_80088130[1].x = (&D_8007F880[i ^ 1])->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (&D_8007F880[i ^ 1])->z + pos->z - D_80088130[3].z;
                    if (DOT >= 0.0f) {
                        goto hit;
                    }
                    continue;
                } else {
                    D_80088130[1].x = c->x + pos->x - D_80088130[2].x;
                    D_80088130[1].z = c->z + pos->z - D_80088130[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                    D_80088130[1].x = (c - 2)->x + pos->x - D_80088130[3].x;
                    D_80088130[1].z = (c - 2)->z + pos->z - D_80088130[3].z;
                    if (DOT <= 0.0f) {
                        continue;
                    }
                    D_80088130[1].x = (c - 2)->x + pos->x - D_80088130[2].x;
                    D_80088130[1].z = (c - 2)->z + pos->z - D_80088130[2].z;
                    if (DOT >= 0.0f) {
                        continue;
                    }
                }
            hit:
                D_800880E4 = (D_800880E4 < 0.0f) ? -D_800880E4 : D_800880E4;
                if (D_800880E8 < D_800880E4) {
                    D_800880E8 = D_800880E4;
                    n1 = i;
                }
            }
        }
        if (n1 >= 0) {
            D_800880C8.x = r->vx + D_8007F880[n1].z * r->spinY + D_8007F880[n1].y * r->spinZ;
            D_800880E4 = (D_80088130[0].x * dz - D_80088130[0].z * dx) * D_8008811C;
            D_800880C8.z = r->vz - D_8007F880[n1].x * r->spinY - D_8007F880[n1].y * r->spinX;
            a = AngleAtan2(D_800880C8.x, D_800880C8.z);
            b = AngleAtan2(D_80088130[0].x, D_80088130[0].z);
            if (b - a < 0) {
                b -= 0x80000000;
            }
            D_80088130[3].x = AngleSinCosLerp(b + 0x40000000, &D_80088130[3].z);
            if (!((D_80088118 = D_800880C8.x * D_80088130[3].x + D_800880C8.z * D_80088130[3].z) > 0.0f)) {
                result = 0x200;
                hits++;
                if ((D_800880E4 < 0.0f) != (D_800880E8 < 0.0f)) {
                    t = D_800880E4;
                    e8c = D_800880E8;
                    if (e8c < 0.0f) {
                        e8c = -e8c;
                    }
                    D_800880E8 = e8c;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t + D_800880E8;
                } else {
                    t = D_800880E8 - D_800880E4;
                    if (t < 0.0f) {
                        t = -t;
                    }
                    D_800880E4 = t;
                    e8b = D_800880E8;
                    if (e8b < 0.0f) {
                        e8b = -e8b;
                    }
                    D_800880E8 = e8b;
                }
                if (D_800880EC > D_800880E8) {
                    D_800880B0.x = D_800880E8 * D_80088130[3].x;
                    D_800880B0.z = D_800880E8 * D_80088130[3].z;
                }
                D_80088130[1].x = -D_80088118 * D_80088130[3].x;
                D_80088130[1].z = -D_80088118 * D_80088130[3].z;
                len = sqrtf(D_800880C8.x * D_800880C8.x + D_800880C8.z * D_800880C8.z);
                D_80088118 = len * 0.0036525426f;
                if (D_80088118 > 1.0f) {
                    D_80088118 = 1.0f;
                }
                blend2 = (1.0f - D_80088118) * 0.25f + 0.15f;
                D_800880C8.x = (D_80088130[1].x + D_80088130[1].x + D_800880C8.x) * blend2 + D_80088130[3].x * 23.466667f;
                D_800880C8.z = (D_80088130[1].z + D_80088130[1].z + D_800880C8.z) * blend2 + D_80088130[3].z * 23.466667f;
                D_800880BC.x += D_800880C8.x;
                D_800880BC.z += D_800880C8.z;
                D_80088130[3].x = D_800880C8.x * gCollRacerMtx[0] + D_800880C8.z * gCollRacerMtx[8];
                D_80088130[3].y = D_800880C8.x * gCollRacerMtx[1] + D_800880C8.z * gCollRacerMtx[9];
                D_80088130[3].z = D_800880C8.x * gCollRacerMtx[2] + D_800880C8.z * gCollRacerMtx[10];
                D_800880D4.x += (D_80088130[3].y * D_8007F87C[n1].z - D_80088130[3].z * D_8007F87C[n1].y) * r->tyre->inertia * r->tyre->ix;
                D_80088118 = blend2;
                D_800880D4.y += (D_80088130[3].x * D_8007F87C[n1].z - D_80088130[3].z * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iy;
                D_800880D4.z += (D_80088130[3].x * D_8007F87C[n1].y - D_80088130[3].y * D_8007F87C[n1].x) * r->tyre->inertia * r->tyre->iz;
            }
        }
        if (hits != 0) {
            D_800880BC.x -= r->vx;
            D_800880BC.z -= r->vz;
            r->x += D_800880B0.x;
            r->z += D_800880B0.z;
            if (D_800880D4.y > 0.15f) {
                D_800880D4.y = 0.15f;
            } else if (D_800880D4.y < -0.15f) {
                D_800880D4.y = -0.15f;
            }
            r->spinX += D_800880D4.x * 0.15f;
            r->spinY += D_800880D4.y * 0.2f;
            r->spinZ += D_800880D4.z * 0.15f;
            if (r->flags & 2) {
                kind = prop->ident & D_8007F954;
                if ((u32)kind < 13) {
                    SoundPlayAtPlayerBody(D_80086A30[kind], gCollObj, 0xFF);
                }
            }
            r->vx += D_800880BC.x;
            r->vz += D_800880BC.z;
            r->pushX = D_800880BC.x;
            r->pushZ = D_800880BC.z;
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
            D_800880E0 = r->speed * 0.33f + 31.288889f;
            r->vx = D_800880E0 * AngleSinCosLerp(a, &r->vz);
            r->vz = r->vz * D_800880E0;
            break;
        }
    }
    return result;
}
