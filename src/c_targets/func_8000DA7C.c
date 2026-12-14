/* Trackside object collisions. Keys: spark pieces and their motion tasks
 * use the same SceneObject/SceneTask types; the task motion is written
 * through a float pointer (stores invalidate the scalar globals, so they are
 * reloaded); the per-kind tables are const (their loads may move above the
 * motion stores); `kind` also holds the lap byte and the count/angle in the
 * boxed-object path; the +/-0.5 rounding is an if/else with a store per arm. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sound.h"
#include "offroad_collision.h"
#include "offroad_object.h"

#define NULL 0
typedef signed char s8;

typedef struct {
    s32 x, y, z;
} Rot;


extern SceneObject *gTrackObjList;
extern s32 *gSectionObjCounts;
extern s32 gCollSection;
extern float gCollRadius;
extern float *gScratchMtx;
extern RacerVec3 *gXformVertsPtr;
extern RacerVec3 *gSubXformVertsPtr;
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
extern SceneModel *gCollBounds;
extern SceneObject *gCollObj;
extern float gCollYawCos;
extern float gCollYawSin;
extern RacerVec3 gCollPoints[4];
extern RacerVec3 gCollVelDelta;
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
extern s32 gObjSheetPaletteTables[];
extern s32 gObjSheetPaletteBases[];
extern s32 gObjSheetImageBases[];
extern s32 gFxPuffTemplate;
extern s32 gHitEffectTemplate;
extern RacerVec3 *gThrowVelPtr;
extern s32 gPathObjKnocked;
extern s32 gFrameTicks;
extern void MtxEuler(s32 *, float *);
extern void MtxRotateVecs(RacerVec3 *, float *, RacerVec3 *, s32);
extern float VecArrayMaxAbsY(RacerVec3 *, s32);
extern float VecArrayMaxAbsX(RacerVec3 *, s32);
extern float VecArrayMaxAbsZ(RacerVec3 *, s32);
extern float FloatRecipSafe(float);
extern SceneObject *ObjCloneAttached(SceneObject *);
extern void RacerAttachWheelObj(Racer *, s32);
extern void SoundPlayAtRacer(s32, Racer *, s32);
extern SceneObject *ObjSpawnDropAt(s32 *, s32, SceneObject *);
extern void AnimStop(SceneObject *);
extern void TaskRestartRaw(SceneTask *, void (*)(void));
extern SceneTask *TaskCreateRaw(void (*)(void), s32);
extern void RumbleRacerShort(Racer *);
extern float AngleSinCos(s32, float *);
extern float RandSigned(void);
extern float RandSignedA(void);
extern float ObjKnockSpinRate(float *, float, float, float, float);
extern void RacerHitObjStub(SceneObject *, Racer *);
extern void RacerStartRecovery(Racer *, s32);
extern void RacerStartFlip(Racer *, s32, s32);
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);
extern SceneObject *ObjAlloc(s32);
extern void ObjAdd(SceneObject *);
extern void ObjFree(SceneObject *);
extern s32 RacerPlayerIndex(Racer *);
extern void ObjTumbleTask(void);
extern void ObjBounce75Task(void);
extern void ObjBounce50Task(void);

/* Collide the racer at `pos` with the trackside objects of this lap: boxed
   objects are tested in their own frame, the others against the car's
   footprint. A hit knocks the object away (or breaks it into pieces) and
   slows the racer. Returns 0x20 or 0x10 for the last hit, else 0. */
s32 RacerCollideObjects(Racer *racer, RacerVec3 *pos)
{
    s32 count;
    s32 ready;
    SceneObject *next;
    SceneObject *obj;
    SceneObject *piece;
    SceneTask *task;
    float *motion;
    s32 *debrisList;
    s32 *tmpl;
    s32 result;
    s32 kind;
    s32 n;
    s32 i;
    float dx, dz;
    float extent;
    float hx;
    float rad;

    obj = gTrackObjList;
    count = gSectionObjCounts[gCollSection];
    ready = 0;
    result = 0;
    for (; count != 0 && obj != NULL; obj = next) {
        next = obj->listNext;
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
        MtxEuler(obj->angle, gScratchMtx);
        if (obj->flags & gObjFlagRound) {
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx[2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx[6];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckFrontSphereZ[racer->truck] * gCollRacerMtx[10];
            extent = gTruckFrontRadius[racer->truck];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[0] + gXformVertsPtr->y * gScratchMtx[4] + gXformVertsPtr->z * gScratchMtx[8];
            if (!(gCollTmp4 > obj->model->max.x + extent || gCollTmp4 < obj->model->min.x - extent)) {
                gCollTmp4 = gXformVertsPtr->x * gScratchMtx[1] + gXformVertsPtr->y * gScratchMtx[5] + gXformVertsPtr->z * gScratchMtx[9];
                if (!(gCollTmp4 > obj->model->max.y + extent || gCollTmp4 < obj->model->min.y - extent)) {
                    gCollTmp4 = gXformVertsPtr->x * gScratchMtx[2] + gXformVertsPtr->y * gScratchMtx[6] + gXformVertsPtr->z * gScratchMtx[10];
                    if (gCollTmp4 <= obj->model->max.z + extent && gCollTmp4 >= obj->model->min.z - extent) {
                        goto hit;
                    }
                }
            }
            gXformVertsPtr->x = pos->x - obj->pos.x + gTruckRearSphereZ[racer->truck] * gCollRacerMtx[2];
            gXformVertsPtr->y = pos->y - obj->pos.y + gTruckRearSphereZ[racer->truck] * gCollRacerMtx[6];
            gXformVertsPtr->z = pos->z - obj->pos.z + gTruckRearSphereZ[racer->truck] * gCollRacerMtx[10];
            extent = gTruckRearRadius[racer->truck];
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[0] + gXformVertsPtr->y * gScratchMtx[4] + gXformVertsPtr->z * gScratchMtx[8];
            if (gCollTmp4 > obj->model->max.x + extent || gCollTmp4 < obj->model->min.x - extent) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[1] + gXformVertsPtr->y * gScratchMtx[5] + gXformVertsPtr->z * gScratchMtx[9];
            if (gCollTmp4 > obj->model->max.y + extent || gCollTmp4 < obj->model->min.y - extent) {
                continue;
            }
            gCollTmp4 = gXformVertsPtr->x * gScratchMtx[2] + gXformVertsPtr->y * gScratchMtx[6] + gXformVertsPtr->z * gScratchMtx[10];
            if (gCollTmp4 > obj->model->max.z + extent || gCollTmp4 < obj->model->min.z - extent) {
                continue;
            }
        } else {
            gXformVertsPtr[0].x = obj->model->min.x;
            gXformVertsPtr[0].y = obj->model->min.y;
            gXformVertsPtr[0].z = obj->model->min.z;
            gXformVertsPtr[1].x = obj->model->max.x;
            gXformVertsPtr[1].y = obj->model->min.y;
            gXformVertsPtr[1].z = obj->model->min.z;
            gXformVertsPtr[2].x = obj->model->max.x;
            gXformVertsPtr[2].y = obj->model->min.y;
            gXformVertsPtr[2].z = obj->model->max.z;
            gXformVertsPtr[3].x = obj->model->min.x;
            gXformVertsPtr[3].y = obj->model->min.y;
            gXformVertsPtr[3].z = obj->model->max.z;
            gXformVertsPtr[4].x = obj->model->min.x;
            gXformVertsPtr[4].y = obj->model->max.y;
            gXformVertsPtr[4].z = obj->model->min.z;
            gXformVertsPtr[5].x = obj->model->max.x;
            gXformVertsPtr[5].y = obj->model->max.y;
            gXformVertsPtr[5].z = obj->model->min.z;
            gXformVertsPtr[6].x = obj->model->max.x;
            gXformVertsPtr[6].y = obj->model->max.y;
            gXformVertsPtr[6].z = obj->model->max.z;
            gXformVertsPtr[7].x = obj->model->min.x;
            gXformVertsPtr[7].y = obj->model->max.y;
            gXformVertsPtr[7].z = obj->model->max.z;
            MtxRotateVecs(gXformVertsPtr, gScratchMtx, gSubXformVertsPtr, 8);
            hx = VecArrayMaxAbsY(gSubXformVertsPtr, 8);
            if (pos->y + gCollBounds->min.y > obj->pos.y + hx) {
                continue;
            }
            if (obj->pos.y - hx > pos->y + gCollBounds->max.y) {
                continue;
            }
            hx = VecArrayMaxAbsX(gSubXformVertsPtr, 8);
            extent = VecArrayMaxAbsZ(gSubXformVertsPtr, 8);
            if (!ready) {
                gCollPoints[0].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
                gCollPoints[0].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
                gCollPoints[1].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
                gCollPoints[1].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
                gCollPoints[2].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
                gCollPoints[2].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
                gCollPoints[3].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
                ready = 1;
                gCollPoints[3].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            }
            gCollTmp4 = dx - gCollPoints[0].x;
            gCollTmp5 = dz - gCollPoints[0].z;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            switch ((u32)(gCollObj->angle[1] + 0x20000000) >> 30) {
            case 0:
                gCollTmp4 += hx;
                gCollTmp5 -= extent;
                gCollTmp6 += 2.0f * hx;
                gCollTmp9 -= 2.0f * extent;
                break;
            case 1:
                gCollTmp4 -= hx;
                gCollTmp5 -= extent;
                gCollTmp7 -= 2.0f * extent;
                gCollTmp8 -= 2.0f * hx;
                break;
            case 2:
                gCollTmp4 -= hx;
                gCollTmp5 += extent;
                gCollTmp6 -= 2.0f * hx;
                gCollTmp9 += 2.0f * extent;
                break;
            default:
                gCollTmp4 += hx;
                gCollTmp5 += extent;
                gCollTmp7 += 2.0f * extent;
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
                switch ((u32)(gCollObj->angle[1] + 0x20000000) >> 30) {
                case 0:
                    gCollTmp4 -= hx;
                    gCollTmp5 += extent;
                    gCollTmp6 -= 2.0f * hx;
                    gCollTmp9 += 2.0f * extent;
                    break;
                case 1:
                    gCollTmp4 += hx;
                    gCollTmp5 += extent;
                    gCollTmp7 += 2.0f * extent;
                    gCollTmp8 += 2.0f * hx;
                    break;
                case 2:
                    gCollTmp4 += hx;
                    gCollTmp5 -= extent;
                    gCollTmp6 += 2.0f * hx;
                    gCollTmp9 -= 2.0f * extent;
                    break;
                default:
                    gCollTmp4 -= hx;
                    gCollTmp5 -= extent;
                    gCollTmp7 -= 2.0f * extent;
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
            if ((racer->flags & 0x100000) && gTumbleObjAttachByKind[kind] != 0) {
                racer->wheelObj = ObjCloneAttached(obj);
                if (racer->wheelObj != NULL) {
                    racer->wheelObj->kind = 2;
                    RacerAttachWheelObj(racer, 2);
                    continue;
                }
            }
            SoundPlayAtRacer(gTumbleObjHitSounds[kind], racer, 0xFF);
            result = 0x20;
            if (racer->flags & 2) {
                piece = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, obj);
                if (piece != NULL) {
                    piece->tag = (gCollSection << 16) | 0x8000;
                    piece->pos.x = racer->pos.x + dx * 0.25f;
                    piece->pos.y = racer->pos.y;
                    piece->pos.z = racer->pos.z + dz * 0.25f;
                    task = piece->task;
                    if (task != NULL) {
                        task->vel[0] = racer->vel.x * 0.9f;
                        task->vel[1] = racer->vel.y * 0.9f;
                        task->vel[2] = racer->vel.z * 0.9f;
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
                    task->classMask = 0x2800;
                } else {
                    task = TaskCreateRaw(ObjTumbleTask, 0x2800);
                    RumbleRacerShort(racer);
                }
                if (task != NULL) {
                    obj->task = task;
                    obj->flags |= gObjFlagHasTask;
                    task->obj = obj;
                    motion = task->vel; /* motion[3..5]: spin */
                    gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                    gCollTmp14 = RandSigned() * 0.5f;
                    if (gCollTmp14 < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                    gCollTmp15 = racer->params->bumpWeight * 0.5f;
                    motion[0] = racer->vel.x * gCollTmp15 + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                    motion[1] = racer->speed * 0.1f + 22.0f;
                    motion[2] = racer->vel.z * gCollTmp15 + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                    if (kind == 1 && gPathObjKnocked == 0) {
                        gThrowVelPtr->x = racer->vel.x * 0.5f + gCollTmp5 * 15.644444f;
                        gThrowVelPtr->y = motion[1];
                        gThrowVelPtr->z = racer->vel.z * 0.5f + gCollTmp4 * 15.644444f;
                        gPathObjKnocked = kind;
                    }
                    motion[3] = RandSigned() * 47721860.0f;
                    motion[5] = 0.0f;
                    gCollTmp6 = obj->pos.y - pos->y;
                    motion[4] = 2.0f * ObjKnockSpinRate(motion, dx, gCollTmp6, dz, obj->model->radius);
                    task->sound = gTumbleObjLandSounds[kind];
                    task->volume = 0xFF;
                    obj->pos.x += gFrameTicks * motion[0];
                    obj->pos.y += gFrameTicks * motion[1];
                    obj->pos.z += gFrameTicks * motion[2];
                    RumbleRacerShort(racer);
                }
            } else {
                RacerHitObjStub(obj, racer);
            }
            if (racer->speed > 125.155556f) {
                gCollTmp15 = racer->params->bumpWeight - 1.0f;
                gCollTmp14 = gCollTmp15 * 0.15f + 0.5f;
                gCollVelDelta.x = gCollTmp14 * racer->vel.x;
                gCollVelDelta.z = gCollTmp14 * racer->vel.z;
                gCollTmp14 = (racer->angle[1] - obj->angle[1]) * 8.381903e-08f;
                gCollTmp14 = (gCollTmp14 < 0.0f) ? -gCollTmp14 : gCollTmp14;
                if (!(obj->flags & 0x400000) || (racer->helmetValue == 0 && !(gCollTmp14 < 25.0f))) {
                    gCollTmp14 = 0.03f - gCollTmp15 * 0.015f;
                    racer->vel.y = gCollTmp14 * racer->speed + 24.750002f;
                    kind = racer->speed * 0.009131356f;
                    if (kind > 2) {
                        kind = 2;
                    } else if (kind <= 0) {
                        kind = 1;
                    }
                    RacerStartFlip(racer, -kind, 2);
                }
            } else {
                kind = AngleAtan2Lerp(dx, dz);
                if (racer->helmetValue != 0) {
                    gCollTmp14 = 0.15f;
                } else {
                    gCollTmp14 = 0.0f;
                }
                gCollTmp14 -= (racer->params->bumpWeight - 1.0f) * 0.15f;
                gCollVelDelta.y = -(gCollTmp14 * racer->speed + 31.288889f);
                gCollVelDelta.x = gCollVelDelta.y * AngleSinCosLerp(kind, &gCollVelDelta.z);
                gCollVelDelta.z *= gCollVelDelta.y;
            }
            gCollVelDelta.x -= racer->vel.x;
            gCollVelDelta.z -= racer->vel.z;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.z = gCollVelDelta.z;
            if (!(obj->flags & 0x400000)) {
                gCollTmp14 = racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z;
                if (gCollTmp14 < 978.99457f) {
                    RacerStartRecovery(racer, 30);
                }
            }
        } else if (obj->flags & 0x400000) {
            if (kind == 11 && (obj->flags & gObjFlagActive)) {
                SoundPlay(0x93);
            } else {
                SoundPlayAtRacer(gBreakObjHitSounds[kind], racer, 0xFF);
            }
            debrisList = gObjBreakDebris[kind];
            n = *debrisList++;
            for (i = 0; i < n; i++) {
                tmpl = (s32 *)*debrisList++;
                piece = ObjSpawnDropAt(tmpl, gCollSection, obj);
                if (piece == NULL) {
                    continue;
                }
                if (tmpl == &gFxPuffTemplate) {
                    piece->alpha = 0x60002090;
                }
                piece->pos.y += 96.0f;
                if (racer->flags & 0x100000) {
                    piece->pos.y += 48.0f;
                }
                if (kind == 21) {
                    piece->paletteBase += 0x20;
                }
                if (kind == 30) {
                    piece->paletteBase += 0x20;
                }
                task = piece->task;
                if (task == NULL) {
                    continue;
                }
                task->vel[0] = racer->vel.x;
                task->vel[1] = 7.822222f;
                task->vel[2] = racer->vel.z;
                if (i != 0) {
                    task->vel[0] += 2.0f * RandSignedA() * 7.822222f;
                    task->vel[1] += RandSignedA() * 7.822222f;
                    task->vel[2] += 2.0f * RandSignedA() * 7.822222f;
                }
                piece->pos.x += gFrameTicks * 1.5f * task->vel[0];
                piece->pos.y += gFrameTicks * task->vel[1];
                piece->pos.z += gFrameTicks * 1.5f * task->vel[2];
            }
            for (i = *debrisList++, n = *debrisList++; i != 0; i--) {
                piece = ObjAlloc(*debrisList++);
                if (piece == NULL) {
                    continue;
                }
                piece->pos = obj->pos;
                *(Rot *)piece->angle = *(Rot *)obj->angle; /* one struct copy, as retail */
                piece->slot = obj->slot;
                piece->progress = obj->progress;
                piece->tag = obj->tag;
                piece->paletteTable = gObjSheetPaletteTables[n];
                piece->paletteBase = gObjSheetPaletteBases[n];
                piece->imageBase = gObjSheetImageBases[n];
                if (kind == 21) {
                    piece->paletteBase += 0x20;
                }
                piece->flags |= 0x01001000;
                ObjAdd(piece);
                gSectionObjCounts[gCollSection]++;
                task = TaskCreateRaw(ObjBounce75Task, 0x2800);
                RumbleRacerShort(racer);
                if (task == NULL) {
                    continue;
                }
                piece->task = task;
                piece->flags |= gObjFlagHasTask;
                task->obj = piece;
                motion = task->vel; /* motion[3..5]: spin */
                gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                gCollTmp14 = RandSigned();
                if (gCollTmp14 < 0.0f) {
                    gCollTmp14 = (gCollTmp14 * gCollTmp14 - 1.5f) * 7.822222f;
                } else {
                    gCollTmp14 = (1.5f - gCollTmp14 * gCollTmp14) * 7.822222f;
                }
                motion[0] = racer->vel.x + gCollTmp5 * 15.644444f + gCollTmp14 * gCollTmp4;
                motion[1] = 33.0f;
                if (racer->vel.y > 0.0f) {
                    motion[1] = racer->vel.y + 33.0f;
                }
                motion[2] = racer->vel.z + gCollTmp4 * 15.644444f + gCollTmp14 * gCollTmp5;
                motion[3] = RandSigned() * 59652324.0f;
                motion[4] = RandSigned() * 59652324.0f;
                motion[5] = RandSigned() * 59652324.0f;
                if (i == 1) {
                    task->sound = gBreakDebrisLandSounds[kind];
                    task->volume = 0xFF;
                } else {
                    task->sound = 0;
                    task->volume = 0;
                }
                piece->pos.x += gFrameTicks * motion[0];
                piece->pos.y += gFrameTicks * motion[1];
                piece->pos.z += gFrameTicks * motion[2];
            }
            gCollTmp14 = gBreakObjDragByKind[kind] * (2.25f - racer->params->bumpWeight);
            result = 0x10;
            if (racer->helmetValue != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = racer->vel.x * gCollTmp14;
            gCollVelDelta.y = racer->vel.y * gCollTmp14;
            gCollVelDelta.z = racer->vel.z * gCollTmp14;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.y += gCollVelDelta.y;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.y = gCollVelDelta.y;
            racer->accel.z = gCollVelDelta.z;
            ObjFree(obj);
        } else {
            if (racer->flags & 2) {
                if (obj->flags & 0x800000) {
                    piece = ObjSpawnDropAt(&gHitEffectTemplate, gCollSection, obj);
                    if (piece != NULL) {
                        piece->tag = (gCollSection << 16) | 0x8000;
                        task = piece->task;
                        if (task != NULL) {
                            task->vel[0] = racer->vel.x * 0.9f;
                            task->vel[1] = racer->vel.y * 0.9f;
                            task->vel[2] = racer->vel.z * 0.9f;
                        }
                    }
                }
                SoundPlayScaledForPlayer(gBounceObjHitSounds[kind], 0xFF, 1.0f, RacerPlayerIndex(racer));
            }
            if ((obj->flags & gObjFlagHasTask) && (task = obj->task) != NULL) {
                TaskRestartRaw(task, ObjBounce50Task);
                task->classMask = 0x2800;
            } else {
                task = TaskCreateRaw(ObjBounce50Task, 0x2800);
            }
            if (task != NULL) {
                obj->task = task;
                obj->flags |= gObjFlagHasTask;
                task->obj = obj;
                motion = task->vel; /* motion[3..5]: spin */
                gCollTmp5 = AngleSinCos(racer->heading, &gCollTmp4);
                motion[0] = racer->vel.x + gCollTmp5 * 7.822222f;
                motion[1] = racer->speed * 0.25f + 11.0f;
                if (motion[1] > 66.0f) {
                    motion[1] = 66.0f;
                }
                motion[2] = racer->vel.z + gCollTmp4 * 7.822222f;
                if (obj->flags & 0x800000) {
                    motion[0] *= 0.6f;
                    motion[1] *= 0.6f;
                    motion[2] *= 0.6f;
                    if ((gCollTmp14 = RandSigned()) < 0.0f) {
                        gCollTmp14 -= 0.5f;
                    } else {
                        gCollTmp14 += 0.5f;
                    }
                    gCollTmp14 = gCollTmp14 * 31.288889f;
                } else {
                    gCollTmp14 = RandSigned() * 7.822222f;
                }
                motion[0] += gCollTmp14 * gCollTmp4;
                motion[2] += gCollTmp14 * gCollTmp5;
                motion[3] = RandSigned() * 35791396.0f;
                motion[5] = RandSigned() * 35791396.0f;
                gCollTmp6 = (obj->pos.y - pos->y) * 0.25f;
                motion[4] = ObjKnockSpinRate(motion, dx * 0.25f, gCollTmp6, dz * 0.25f, obj->model->radius);
                task->sound = gBounceObjLandSounds[kind];
                task->volume = 0xFF;
                obj->pos.x += gFrameTicks * motion[0];
                obj->pos.y += gFrameTicks * motion[1];
                obj->pos.z += gFrameTicks * motion[2];
            }
            gCollTmp14 = gBounceObjDragByKind[kind] * (2.25f - racer->params->bumpWeight);
            result = 0x10;
            if (racer->helmetValue != 0) {
                gCollTmp14 *= 0.5f;
            }
            gCollVelDelta.x = racer->vel.x * gCollTmp14;
            gCollVelDelta.y = racer->vel.y * gCollTmp14;
            gCollVelDelta.z = racer->vel.z * gCollTmp14;
            racer->vel.x += gCollVelDelta.x;
            racer->vel.y += gCollVelDelta.y;
            racer->vel.z += gCollVelDelta.z;
            racer->accel.x = gCollVelDelta.x;
            racer->accel.y = gCollVelDelta.y;
            racer->accel.z = gCollVelDelta.z;
        }
    }
    return result;
}
