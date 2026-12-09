/* Trackside object collisions. Keys: spark pieces and their motion tasks
 * use the same Obj/Task types as the objects; the task motion is written
 * through a float pointer (stores invalidate the scalar globals, so they are
 * reloaded); the per-kind tables are const (their loads may move above the
 * motion stores); `kind` also holds the lap byte and the count/angle in the
 * boxed-object path; the +/-0.5 rounding is an if/else with a store per arm. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sound.h"

#define NULL 0
typedef signed char s8;

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float radius;
    float x0, y0, z0;
    float x1, y1, z1;
} Model;

typedef struct {
    float unk00;
    float x1;
    float y0;
    float z0;
    float x0;
    float y1;
    float z1;
} Bounds;


typedef struct Obj Obj;

typedef struct {
    s32 x, y, z;
} Rot;

typedef struct {
    u8 unk0[0xC];
    s32 timer;
    u8 unk10[0x14 - 0x10];
    Obj *obj;
    float motion[6];
    s32 landSound;
    s32 landVolume;
} Task;

struct Obj {
    u8 unk0[4];
    Obj *next;
    s32 unk8;
    u8 unkC[0x14 - 0xC];
    u32 flags;
    u32 tag;
    s32 kind;
    s32 unk20;
    u8 unk24[0x30 - 0x24];
    Vec3f pos;
    Rot rot;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    Model *model;
    Task *task;
    s32 unk5C;
};

typedef struct {
    u8 unk0[0x1C];
    s32 kind;
} Skid;

typedef struct {
    u8 unk0[0x60];
    float grip;
} Tyre;

typedef struct {
    u8 unk0[0x40];
    s32 yaw;
} Camera;

typedef struct {
    u32 flags;
    s32 kind;
    u8 unk8[0x4C - 0x8];
    Skid *skid;
    u8 unk50[0x6C - 0x50];
    Tyre *tyre;
    Vec3f pos;
    Vec3f vel;
    Vec3f bump;
    u8 unk94[0x98 - 0x94];
    float yaw;
    u8 unk9C[0xF0 - 0x9C];
    float speed;
    u8 unkF4[0xF8 - 0xF4];
    s32 heading;
    u8 unkFC[0x2C0 - 0xFC];
    s32 boosted;
} Racer;

extern Obj *gTrackObjList;
extern s32 *gSectionObjCounts;
extern s32 gCollSection;
extern float gCollRadius;
extern float *gScratchMtx;
extern Vec3f *gXformVertsPtr;
extern Vec3f *gSubXformVertsPtr;
extern float *gCollRacerMtx;
extern const float gTruckFrontSphereZ[];
extern const float gTruckRearSphereZ[];
extern const float gTruckFrontRadius[];
extern const float gTruckRearRadius[];
extern u32 gObjFlagRound;
extern u32 gLow16Mask;
extern u32 gObjFlagActive;
extern u32 gObjFlagHasTask;
extern u32 gObjFlagHasAnim;
extern Bounds *gCollBounds;
extern Camera *gCollObj;
extern float gCollYawCos;
extern float gCollYawSin;
extern Vec3f gCollPoints[4];
extern Vec3f gCollVelDelta;
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp14, gCollTmp15;
extern const s8 gTumbleObjAttachByKind[];
extern const s32 gTumbleObjHitSounds[];
extern const s32 gTumbleObjLandSounds[];
extern const s32 gBounceObjLandSounds[];
extern const s32 gBounceObjHitSounds[];
extern const s32 gBreakObjHitSounds[];
extern const s32 gBreakDebrisLandSounds[];
extern const float gBreakObjDragByKind[];
extern const float gBounceObjDragByKind[];
extern s32 *gObjBreakDebris[];
extern s32 gObjSheetData[];
extern s32 gObjSheetTexels[];
extern s32 gObjSheetPalettes[];
extern s32 D_801EC91C;
extern s32 gHitEffectTemplate;
extern Vec3f *gThrowVelPtr;
extern s32 gPathObjKnocked;
extern s32 gFrameTicks;
extern void MtxEuler(Rot *, float *);
extern void MtxRotateVecs(Vec3f *, float *, Vec3f *, s32);
extern float VecArrayMaxAbsY(Vec3f *, s32);
extern float VecArrayMaxAbsX(Vec3f *, s32);
extern float VecArrayMaxAbsZ(Vec3f *, s32);
extern float FloatRecipSafe(float);
extern Skid *ObjCloneAttached(Obj *);
extern void RacerAttachWheelObj(Racer *, s32);
extern void SoundPlayAtRacer(s32, Racer *, s32);
extern Obj *ObjCloneFrom(s32 *, s32, Obj *);
extern void AnimStop(Obj *);
extern void TaskRestartRaw(Task *, void (*)(void));
extern Task *TaskCreateRaw(void (*)(void), s32);
extern void RumbleRacerShort(Racer *);
extern float AngleSinCos(s32, float *);
extern float RandSigned(void);
extern float RandSignedA(void);
extern float ObjKnockSpinRate(float *, float, float, float, float);
extern void func_80007AB0(Obj *, Racer *);
extern void RacerStartRecovery(Racer *, s32);
extern void RacerStartFlip(Racer *, s32, s32);
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);
extern Obj *ObjAlloc(s32);
extern void ObjAdd(Obj *);
extern void ObjFree(Obj *);
extern s32 RacerPlayerIndex(Racer *);
extern void ObjTumbleTask(void);
extern void ObjBounce75Task(void);
extern void ObjBounce50Task(void);

/* Collide the racer at `pos` with the trackside objects of this lap: boxed
   objects are tested in their own frame, the others against the car's
   footprint. A hit knocks the object away (or breaks it into pieces) and
   slows the racer. Returns 0x20 or 0x10 for the last hit, else 0. */
s32 RacerCollideObjects(Racer *r, Vec3f *pos)
{
    s32 count;
    s32 ready;
    Obj *next;
    Obj *obj;
    Obj *o;
    Task *task;
    float *m;
    s32 *p;
    s32 *tmpl;
    s32 result;
    s32 kind;
    s32 n;
    s32 i;
    float dx, dz;
    float e;
    float hx;
    float rad;

    obj = gTrackObjList;
    count = gSectionObjCounts[gCollSection];
    ready = 0;
    result = 0;
    for (; count != 0 && obj != NULL; obj = next) {
        next = obj->next;
        kind = (obj->tag >> 16) & 0xFF;
        if (kind != gCollSection) {
            continue;
        }
        count--;
        if (obj->flags & 0x01000000) {
            continue;
        }
        dz = obj->pos.z - pos->z;
        dx = obj->pos.x - pos->x;
        rad = gCollRadius + obj->model->radius;
        if (dz * dz + dx * dx >= rad * rad) {
            continue;
        }
        MtxEuler(&obj->rot, gScratchMtx);
        if (obj->flags & gObjFlagRound) {
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckFrontSphereZ[r->kind] * gCollRacerMtx[2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckFrontSphereZ[r->kind] * gCollRacerMtx[6];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckFrontSphereZ[r->kind] * gCollRacerMtx[10];
            e = gTruckFrontRadius[r->kind];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[0] + gXformVertsPtr->y * gScratchMtx[4] + gXformVertsPtr->z * gScratchMtx[8];
            if (!(gCollTmp4 > obj->model->x1 + e || gCollTmp4 < obj->model->x0 - e)) {
                gCollTmp4 = gXformVertsPtr->x * gScratchMtx[1] + gXformVertsPtr->y * gScratchMtx[5] + gXformVertsPtr->z * gScratchMtx[9];
                if (!(gCollTmp4 > obj->model->y1 + e || gCollTmp4 < obj->model->y0 - e)) {
                    gCollTmp4 = gXformVertsPtr->x * gScratchMtx[2] + gXformVertsPtr->y * gScratchMtx[6] + gXformVertsPtr->z * gScratchMtx[10];
                    if (gCollTmp4 <= obj->model->z1 + e && gCollTmp4 >= obj->model->z0 - e) {
                        goto hit;
                    }
                }
            }
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckRearSphereZ[r->kind] * gCollRacerMtx[2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckRearSphereZ[r->kind] * gCollRacerMtx[6];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckRearSphereZ[r->kind] * gCollRacerMtx[10];
            e = gTruckRearRadius[r->kind];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[0] + gXformVertsPtr->y * gScratchMtx[4] + gXformVertsPtr->z * gScratchMtx[8];
            if (gCollTmp4 > obj->model->x1 + e || gCollTmp4 < obj->model->x0 - e) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[1] + gXformVertsPtr->y * gScratchMtx[5] + gXformVertsPtr->z * gScratchMtx[9];
            if (gCollTmp4 > obj->model->y1 + e || gCollTmp4 < obj->model->y0 - e) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[2] + gXformVertsPtr->y * gScratchMtx[6] + gXformVertsPtr->z * gScratchMtx[10];
            if (gCollTmp4 > obj->model->z1 + e || gCollTmp4 < obj->model->z0 - e) {
                continue;
            }
        } else {
            gXformVertsPtr[0].x = obj->model->x0;
            gXformVertsPtr[0].y = obj->model->y0;
            gXformVertsPtr[0].z = obj->model->z0;
            gXformVertsPtr[1].x = obj->model->x1;
            gXformVertsPtr[1].y = obj->model->y0;
            gXformVertsPtr[1].z = obj->model->z0;
            gXformVertsPtr[2].x = obj->model->x1;
            gXformVertsPtr[2].y = obj->model->y0;
            gXformVertsPtr[2].z = obj->model->z1;
            gXformVertsPtr[3].x = obj->model->x0;
            gXformVertsPtr[3].y = obj->model->y0;
            gXformVertsPtr[3].z = obj->model->z1;
            gXformVertsPtr[4].x = obj->model->x0;
            gXformVertsPtr[4].y = obj->model->y1;
            gXformVertsPtr[4].z = obj->model->z0;
            gXformVertsPtr[5].x = obj->model->x1;
            gXformVertsPtr[5].y = obj->model->y1;
            gXformVertsPtr[5].z = obj->model->z0;
            gXformVertsPtr[6].x = obj->model->x1;
            gXformVertsPtr[6].y = obj->model->y1;
            gXformVertsPtr[6].z = obj->model->z1;
            gXformVertsPtr[7].x = obj->model->x0;
            gXformVertsPtr[7].y = obj->model->y1;
            gXformVertsPtr[7].z = obj->model->z1;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx, gSubXformVertsPtr, 8);
            hx = VecArrayMaxAbsY(gSubXformVertsPtr, 8);
            if (pos->y + gCollBounds->y0 > obj->pos.y + hx) {
                continue;
            }
            if (obj->pos.y - hx > pos->y + gCollBounds->y1) {
                continue;
            }
            hx = VecArrayMaxAbsX(gSubXformVertsPtr, 8);
            e = VecArrayMaxAbsZ(gSubXformVertsPtr, 8);
            if (!ready) {
                gCollPoints[0].x = gCollBounds->x1 * 1.25f * gCollYawCos + gCollBounds->z1 * 1.1f * gCollYawSin;
                gCollPoints[0].z = gCollBounds->x1 * 1.25f * -gCollYawSin + gCollBounds->z1 * 1.1f * gCollYawCos;
                gCollPoints[1].x = gCollBounds->x0 * 1.25f * gCollYawCos + gCollBounds->z1 * 1.1f * gCollYawSin;
                gCollPoints[1].z = gCollBounds->x0 * 1.25f * -gCollYawSin + gCollBounds->z1 * 1.1f * gCollYawCos;
                gCollPoints[2].x = gCollBounds->x0 * 1.25f * gCollYawCos + gCollBounds->z0 * 1.1f * gCollYawSin;
                gCollPoints[2].z = gCollBounds->x0 * 1.25f * -gCollYawSin + gCollBounds->z0 * 1.1f * gCollYawCos;
                gCollPoints[3].x = gCollBounds->x1 * 1.25f * gCollYawCos + gCollBounds->z0 * 1.1f * gCollYawSin;
                ready = 1;
                gCollPoints[3].z = gCollBounds->x1 * 1.25f * -gCollYawSin + gCollBounds->z0 * 1.1f * gCollYawCos;
            }
            gCollTmp4 = dx - gCollPoints[0].x;
            gCollTmp5 = dz - gCollPoints[0].z;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            switch ((u32)(gCollObj->yaw + 0x20000000) >> 30) {
            case 0:
                gCollTmp4 += hx;
                gCollTmp5 -= e;
                gCollTmp6 += 2.0f * hx;
                gCollTmp9 -= 2.0f * e;
                break;
            case 1:
                gCollTmp4 -= hx;
                gCollTmp5 -= e;
                gCollTmp7 -= 2.0f * e;
                gCollTmp8 -= 2.0f * hx;
                break;
            case 2:
                gCollTmp4 -= hx;
                gCollTmp5 += e;
                gCollTmp6 -= 2.0f * hx;
                gCollTmp9 += 2.0f * e;
                break;
            default:
                gCollTmp4 += hx;
                gCollTmp5 += e;
                gCollTmp7 += 2.0f * e;
                gCollTmp8 += 2.0f * hx;
                break;
            }
            gCollTmp14 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp14;
            gCollTmp14 = gCollTmp14 * (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5);
            if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                gCollTmp4 = dx - gCollPoints[2].x;
                gCollTmp5 = dz - gCollPoints[2].z;
                gCollTmp6 = gCollPoints[3].x - gCollPoints[2].x;
                gCollTmp7 = gCollPoints[3].z - gCollPoints[2].z;
                gCollTmp8 = gCollPoints[1].x - gCollPoints[2].x;
                gCollTmp9 = gCollPoints[1].z - gCollPoints[2].z;
                switch ((u32)(gCollObj->yaw + 0x20000000) >> 30) {
                case 0:
                    gCollTmp4 -= hx;
                    gCollTmp5 += e;
                    gCollTmp6 -= 2.0f * hx;
                    gCollTmp9 += 2.0f * e;
                    break;
                case 1:
                    gCollTmp4 += hx;
                    gCollTmp5 += e;
                    gCollTmp7 += 2.0f * e;
                    gCollTmp8 += 2.0f * hx;
                    break;
                case 2:
                    gCollTmp4 += hx;
                    gCollTmp5 -= e;
                    gCollTmp6 += 2.0f * hx;
                    gCollTmp9 -= 2.0f * e;
                    break;
                default:
                    gCollTmp4 -= hx;
                    gCollTmp5 -= e;
                    gCollTmp7 -= 2.0f * e;
                    gCollTmp8 -= 2.0f * hx;
                    break;
                }
                gCollTmp14 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
                gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp14;
                gCollTmp14 = gCollTmp14 * (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5);
                if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                    continue;
                }
            }
        }
    hit:
        kind = obj->kind & gLow16Mask;
        if (obj->flags & gObjFlagRound) {
            if ((r->flags & 0x100000) && gTumbleObjAttachByKind[kind] != 0) {
                r->skid = ObjCloneAttached(obj);
                if (r->skid != NULL) {
                    r->skid->kind = 2;
                    RacerAttachWheelObj(r, 2);
                    continue;
                }
            }
            SoundPlayAtRacer(gTumbleObjHitSounds[kind], r, 0xFF);
            result = 0x20;
            if (r->flags & 2) {
                o = ObjCloneFrom(&gHitEffectTemplate, gCollSection, obj);
                if (o != NULL) {
                    o->tag = (gCollSection << 16) | 0x8000;
                    o->pos.x = r->pos.x + dx * 0.25f;
                    o->pos.y = r->pos.y;
                    o->pos.z = r->pos.z + dz * 0.25f;
                    task = o->task;
                    if (task != NULL) {
                        task->motion[0] = r->vel.x * 0.9f;
                        task->motion[1] = r->vel.y * 0.9f;
                        task->motion[2] = r->vel.z * 0.9f;
                    }
                }
            }
            if (obj->flags & 0x400000) {
                if (obj->flags & gObjFlagHasAnim) {
                    AnimStop(obj);
                    obj->flags &= ~gObjFlagHasAnim;
                }
                if ((obj->flags & gObjFlagHasTask) && (task = obj->task) != NULL) {
                    TaskRestartRaw(task, ObjTumbleTask);
                    task->timer = 0x2800;
                } else {
                    task = TaskCreateRaw(ObjTumbleTask, 0x2800);
                    RumbleRacerShort(r);
                }
                if (task != NULL) {
                    obj->task = task;
                    obj->flags |= gObjFlagHasTask;
                    task->obj = obj;
                    m = task->motion;
                    gCollTmp5 = AngleSinCos(r->heading, &gCollTmp4);
                    gCollTmp14 = RandSigned() * 0.5f;
                    if (gCollTmp14 < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                    gCollTmp15 = r->tyre->grip * 0.5f;
                    m[0] = r->vel.x * gCollTmp15 + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                    m[1] = r->speed * 0.1f + 22.0f;
                    m[2] = r->vel.z * gCollTmp15 + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                    if (kind == 1 && gPathObjKnocked == 0) {
                        gThrowVelPtr->x = r->vel.x * 0.5f + gCollTmp5 * 15.644444f;
                        gThrowVelPtr->y = m[1];
                        gThrowVelPtr->z = r->vel.z * 0.5f + gCollTmp4 * 15.644444f;
                        gPathObjKnocked = kind;
                    }
                    m[3] = RandSigned() * 47721860.0f;
                    m[5] = 0.0f;
                    gCollTmp6 = obj->pos.y - pos->y;
                    m[4] = 2.0f * ObjKnockSpinRate(m, dx, gCollTmp6, dz, obj->model->radius);
                    task->landSound = gTumbleObjLandSounds[kind];
                    task->landVolume = 0xFF;
                    obj->pos.x += gFrameTicks * m[0];
                    obj->pos.y += gFrameTicks * m[1];
                    obj->pos.z += gFrameTicks * m[2];
                    RumbleRacerShort(r);
                }
            } else {
                func_80007AB0(obj, r);
            }
            if (r->speed > 125.155556f) {
                gCollTmp15 = r->tyre->grip - 1.0f;
                gCollTmp14 = gCollTmp15 * 0.15f + 0.5f;
                gCollVelDelta.x = gCollTmp14 * r->vel.x;
                gCollVelDelta.z = gCollTmp14 * r->vel.z;
                gCollTmp14 = (r->yaw - obj->rot.y) * 8.381903e-08f;
                gCollTmp14 = (gCollTmp14 < 0.0f) ? -gCollTmp14 : gCollTmp14;
                if (!(obj->flags & 0x400000) || (r->boosted == 0 && !(gCollTmp14 < 25.0f))) {
                    gCollTmp14 = 0.03f - gCollTmp15 * 0.015f;
                    r->vel.y = gCollTmp14 * r->speed + 24.750002f;
                    kind = r->speed * 0.009131356f;
                    if (kind > 2) {
                        kind = 2;
                    } else if (kind <= 0) {
                        kind = 1;
                    }
                    RacerStartFlip(r, -kind, 2);
                }
            } else {
                kind = AngleAtan2Lerp(dx, dz);
                if (r->boosted != 0) {
                    gCollTmp14 = 0.15f;
                } else {
                    gCollTmp14 = 0.0f;
                }
                gCollTmp14 -= (r->tyre->grip - 1.0f) * 0.15f;
                gCollVelDelta.y = -(gCollTmp14 * r->speed + 31.288889f);
                gCollVelDelta.x = gCollVelDelta.y * AngleSinCosLerp(kind, &gCollVelDelta.z);
                gCollVelDelta.z *= gCollVelDelta.y;
            }
            gCollVelDelta.x -= r->vel.x;
            gCollVelDelta.z -= r->vel.z;
            r->vel.x += gCollVelDelta.x;
            r->vel.z += gCollVelDelta.z;
            r->bump.x = gCollVelDelta.x;
            r->bump.z = gCollVelDelta.z;
            if (!(obj->flags & 0x400000)) {
                gCollTmp14 = r->vel.x * r->vel.x + r->vel.z * r->vel.z;
                if (gCollTmp14 < 978.99457f) {
                    RacerStartRecovery(r, 30);
                }
            }
        } else if (obj->flags & 0x400000) {
            if (kind == 11 && (obj->flags & gObjFlagActive)) {
                SoundPlay(0x93);
            } else {
                SoundPlayAtRacer(gBreakObjHitSounds[kind], r, 0xFF);
            }
            p = gObjBreakDebris[kind];
            n = *p++;
            for (i = 0; i < n; i++) {
                tmpl = (s32 *)*p++;
                o = ObjCloneFrom(tmpl, gCollSection, obj);
                if (o == NULL) {
                    continue;
                }
                if (tmpl == &D_801EC91C) {
                    o->unk5C = 0x60002090;
                }
                o->pos.y += 96.0f;
                if (r->flags & 0x100000) {
                    o->pos.y += 48.0f;
                }
                if (kind == 21) {
                    o->unk4C += 0x20;
                }
                if (kind == 30) {
                    o->unk4C += 0x20;
                }
                task = o->task;
                if (task == NULL) {
                    continue;
                }
                task->motion[0] = r->vel.x;
                task->motion[1] = 7.822222f;
                task->motion[2] = r->vel.z;
                if (i != 0) {
                    task->motion[0] += 2.0f * RandSignedA() * 7.822222f;
                    task->motion[1] += RandSignedA() * 7.822222f;
                    task->motion[2] += 2.0f * RandSignedA() * 7.822222f;
                }
                o->pos.x += gFrameTicks * 1.5f * task->motion[0];
                o->pos.y += gFrameTicks * task->motion[1];
                o->pos.z += gFrameTicks * 1.5f * task->motion[2];
            }
            for (i = *p++, n = *p++; i != 0; i--) {
                o = ObjAlloc(*p++);
                if (o == NULL) {
                    continue;
                }
                o->pos = obj->pos;
                o->rot = obj->rot;
                o->unk8 = obj->unk8;
                o->unk20 = obj->unk20;
                o->tag = obj->tag;
                o->unk48 = gObjSheetData[n];
                o->unk4C = gObjSheetTexels[n];
                o->unk50 = gObjSheetPalettes[n];
                if (kind == 21) {
                    o->unk4C += 0x20;
                }
                o->flags |= 0x01001000;
                ObjAdd(o);
                gSectionObjCounts[gCollSection]++;
                task = TaskCreateRaw(ObjBounce75Task, 0x2800);
                RumbleRacerShort(r);
                if (task == NULL) {
                    continue;
                }
                o->task = task;
                o->flags |= gObjFlagHasTask;
                task->obj = o;
                m = task->motion;
                gCollTmp5 = AngleSinCos(r->heading, &gCollTmp4);
                gCollTmp14 = RandSigned();
                if (gCollTmp14 < 0.0f) {
                    gCollTmp14 = (gCollTmp14 * gCollTmp14 - 1.5f) * 7.822222f;
                } else {
                    gCollTmp14 = (1.5f - gCollTmp14 * gCollTmp14) * 7.822222f;
                }
                m[0] = r->vel.x + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                m[1] = 33.0f;
                if (r->vel.y > 0.0f) {
                    m[1] = r->vel.y + 33.0f;
                }
                m[2] = r->vel.z + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                m[3] = RandSigned() * 59652324.0f;
                m[4] = RandSigned() * 59652324.0f;
                m[5] = RandSigned() * 59652324.0f;
                if (i == 1) {
                    task->landSound = gBreakDebrisLandSounds[kind];
                    task->landVolume = 0xFF;
                } else {
                    task->landSound = 0;
                    task->landVolume = 0;
                }
                o->pos.x += gFrameTicks * m[0];
                o->pos.y += gFrameTicks * m[1];
                o->pos.z += gFrameTicks * m[2];
            }
            gCollTmp14 = gBreakObjDragByKind[kind] * (2.25f - r->tyre->grip);
            result = 0x10;
            if (r->boosted != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = r->vel.x * gCollTmp14;
            gCollVelDelta.y = r->vel.y * gCollTmp14;
            gCollVelDelta.z = r->vel.z * gCollTmp14;
            r->vel.x += gCollVelDelta.x;
            r->vel.y += gCollVelDelta.y;
            r->vel.z += gCollVelDelta.z;
            r->bump.x = gCollVelDelta.x;
            r->bump.y = gCollVelDelta.y;
            r->bump.z = gCollVelDelta.z;
            ObjFree(obj);
        } else {
            if (r->flags & 2) {
                if (obj->flags & 0x800000) {
                    o = ObjCloneFrom(&gHitEffectTemplate, gCollSection, obj);
                    if (o != NULL) {
                        o->tag = (gCollSection << 16) | 0x8000;
                        task = o->task;
                        if (task != NULL) {
                            task->motion[0] = r->vel.x * 0.9f;
                            task->motion[1] = r->vel.y * 0.9f;
                            task->motion[2] = r->vel.z * 0.9f;
                        }
                    }
                }
                SoundPlayScaledForPlayer(gBounceObjHitSounds[kind], 0xFF, 1.0f, RacerPlayerIndex(r));
            }
            if ((obj->flags & gObjFlagHasTask) && (task = obj->task) != NULL) {
                TaskRestartRaw(task, ObjBounce50Task);
                task->timer = 0x2800;
            } else {
                task = TaskCreateRaw(ObjBounce50Task, 0x2800);
            }
            if (task != NULL) {
                obj->task = task;
                obj->flags |= gObjFlagHasTask;
                task->obj = obj;
                m = task->motion;
                gCollTmp5 = AngleSinCos(r->heading, &gCollTmp4);
                m[0] = r->vel.x + gCollTmp5 * 7.822222f;
                m[1] = r->speed * 0.25f + 11.0f;
                if (m[1] > 66.0f) {
                    m[1] = 66.0f;
                }
                m[2] = r->vel.z + gCollTmp4 * 7.822222f;
                if (obj->flags & 0x800000) {
                    m[0] *= 0.6f;
                    m[1] *= 0.6f;
                    m[2] *= 0.6f;
                    if ((gCollTmp14 = RandSigned()) < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                } else {
                    gCollTmp14 = RandSigned() * 7.822222f;
                }
                m[0] += gCollTmp14 * gCollTmp4;
                m[2] += gCollTmp14 * gCollTmp5;
                m[3] = RandSigned() * 35791396.0f;
                m[5] = RandSigned() * 35791396.0f;
                gCollTmp6 = (obj->pos.y - pos->y) * 0.25f;
                m[4] = ObjKnockSpinRate(m, dx * 0.25f, gCollTmp6, dz * 0.25f, obj->model->radius);
                task->landSound = gBounceObjLandSounds[kind];
                task->landVolume = 0xFF;
                obj->pos.x += gFrameTicks * m[0];
                obj->pos.y += gFrameTicks * m[1];
                obj->pos.z += gFrameTicks * m[2];
            }
            gCollTmp14 = gBounceObjDragByKind[kind] * (2.25f - r->tyre->grip);
            result = 0x10;
            if (r->boosted != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = r->vel.x * gCollTmp14;
            gCollVelDelta.y = r->vel.y * gCollTmp14;
            gCollVelDelta.z = r->vel.z * gCollTmp14;
            r->vel.x += gCollVelDelta.x;
            r->vel.y += gCollVelDelta.y;
            r->vel.z += gCollVelDelta.z;
            r->bump.x = gCollVelDelta.x;
            r->bump.y = gCollVelDelta.y;
            r->bump.z = gCollVelDelta.z;
        }
    }
    return result;
}
