/* The header reads the six section counts through one walking pointer and
 * computes prop from it before the total is read in place (`left = *p -
 * left`), which is how retail allocates and schedules them. gCollVelDelta/C4 are
 * one struct global (stores through r alias them), the task selection calls
 * TaskCreateRaw in both arms, and the tag is written lap | 0x8000 | left << 24. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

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
    u8 unk0[0x14];
    float height;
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
    s32 unk20;
} Prop; /* 0x24 bytes */

typedef struct PropObj PropObj;
struct PropObj {
    u8 unk0[4];
    PropObj *next;
    u8 unk8[0x14 - 0x8];
    u32 flags;
    s32 tag;
    u32 kind;
    u8 unk20[0x58 - 0x20];
    struct Task *task;
};

typedef struct Task {
    u8 unk0[0x14];
    PropObj *sound;
    s32 owner;
} Task;

typedef struct {
    u8 unk0[0x60];
    float grip;
} Tyre;

typedef struct {
    u32 flags;
    u8 unk4[0x6C - 0x4];
    Tyre *tyre;
    u8 unk70[0x7C - 0x70];
    float vx;
    u8 unk80[0x84 - 0x80];
    float vz;
    float bx;
    u8 unk8C[0x90 - 0x8C];
    float bz;
    u8 unk94[0xF8 - 0x94];
    s32 id;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
} Racer;

extern s32 *gCollSectionProps;
extern u32 gPropKnockedBits[];
extern float gCollRadiusSq;
extern Bounds *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern Vec3f gCollPoints[4];
extern Vec3f gCollVelDelta; /* push-back velocity */
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern s32 gCollSection;
extern s32 gNumPlayers;
extern s32 gTrackSectionCount;
extern s32 gWindowBackEndId[];
extern s32 gWindowBackCount[];
extern s32 gWindowAheadCount[];
extern PropObj *gPropObjList;
extern u32 gObjFlagHasTask;
extern u32 gLow16Mask;
extern s32 gPropHitSounds[];
extern s32 gCollObj;
extern float FloatRecipSafe(float);
extern Task *TaskCreateRaw(void (*)(void), u32);
extern void PropFallAngledTask(void);
extern void PropFallTask(void);
extern void PropMarkKnocked(u32, u32);
extern void RumbleRacerShort(Racer *);
extern s32 SoundPlayAtPlayerBody(s32, s32, s32);

/* Test the racer at `pos` against the track props: a prop whose collision
   bit is clear, within reach and not below the car, inside the car's
   footprint (the rotated bounds corners split into two triangles) is hit.
   A hit pushes the racer back, starts the prop's sound task (or marks the
   prop) and plays the prop's crash sound for the player. Returns 4 on a
   hit, else 0. */
s32 RacerCollideLooseProps(Racer *r, Vec3f *pos)
{
    s32 *p;
    Prop *prop;
    Model *model;
    PropObj *pobj;
    Task *task;
    s32 result;
    s32 ready;
    s32 n1;
    s32 n2;
    s32 n3;
    s32 count;
    s32 left;
    s32 id;
    s32 j;
    s32 d;
    u32 tag;
    float dx;
    float dz;
    float k;

    result = 0;
    ready = 0;
    p = gCollSectionProps;
    left = *p++;
    n1 = *p++;
    n2 = *p++;
    n3 = *p++;
    count = *p++;
    p++;
    prop = (Prop *)(p + 1);
    left += n1;
    left += n2;
    left += n3;
    prop += left;
    left = *p - left;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & 0x04000000) {
            model = ((Model **)prop->model)[2];
        } else {
            model = prop->model;
        }
        id = (s16)(prop->ident >> 16);
        left--;
        if (gPropKnockedBits[(u32)id >> 5] & (1 << (id & 0x1F))) {
            continue;
        }
        dz = prop->z - pos->z;
        dx = prop->x - pos->x;
        if (dz * dz + dx * dx >= gCollRadiusSq) {
            continue;
        }
        if (prop->y + model->height < pos->y) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->x1 * 1.25f * gCollYawCos + gCollBounds->z1 * 1.1f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->x1 * 1.25f * -gCollYawSin + gCollBounds->z1 * 1.1f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->x0 * 1.25f * gCollYawCos + gCollBounds->z1 * 1.1f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->x0 * 1.25f * -gCollYawSin + gCollBounds->z1 * 1.1f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->x0 * 1.25f * gCollYawCos + gCollBounds->z0 * 1.1f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->x0 * 1.25f * -gCollYawSin + gCollBounds->z0 * 1.1f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->x1 * 1.25f * gCollYawCos + gCollBounds->z0 * 1.1f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->x1 * 1.25f * -gCollYawSin + gCollBounds->z0 * 1.1f * gCollYawCos;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            ready = 1;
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
                continue;
            }
        }
        k = (2.25f - r->tyre->grip) * -0.15f;
        result = 4;
        gCollTmp14 = k;
        if (r->boosted != 0) {
            gCollTmp14 = k * 0.5f;
        }
        gCollVelDelta.x = r->vx * gCollTmp14;
        gCollVelDelta.z = r->vz * gCollTmp14;
        r->vx += gCollVelDelta.x;
        r->vz += gCollVelDelta.z;
        tag = (gCollSection << 16) | 0x8000 | (left << 24);
        left = 0;
        r->bx = gCollVelDelta.x;
        r->bz = gCollVelDelta.z;
        for (j = 0; j < gNumPlayers; j++) {
            d = gCollSection - gWindowBackEndId[j];
            d = (d < 0) ? d + gTrackSectionCount : d;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= d) {
                left = j + 1;
                break;
            }
        }
        if (left != 0) {
            for (pobj = gPropObjList; pobj != 0; pobj = pobj->next) {
                if (pobj->tag == tag) {
                    break;
                }
            }
            if (pobj != 0) {
                if (pobj->flags & 4) {
                    task = TaskCreateRaw(PropFallTask, 0x2800);
                } else {
                    task = TaskCreateRaw(PropFallAngledTask, 0x2800);
                }
                if (task != 0) {
                    gPropKnockedBits[(u32)id >> 5] |= 1 << (id & 0x1F);
                    task->sound = pobj;
                    task->owner = r->id;
                    pobj->task = task;
                    pobj->flags |= gObjFlagHasTask;
                } else {
                    PropMarkKnocked(prop->ident, r->id);
                }
                if (r->flags & 2) {
                    id = pobj->kind & gLow16Mask;
                    if ((u32)id < 13) {
                        RumbleRacerShort(r);
                        SoundPlayAtPlayerBody(gPropHitSounds[id], gCollObj, 0xFF);
                    }
                }
                continue;
            }
        }
        PropMarkKnocked(prop->ident, r->id);
    }
    return result;
}
