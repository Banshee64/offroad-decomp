/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern ObjToppleCtx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern float *gScratchMtx; /* 3x4 matrix */
extern RacerVec3 *gXformVertsPtr;
extern s32 gToppleDebris[], gToppleDebris2[];
extern s32 gObjSheetPaletteTables[2], gObjSheetPaletteBases[2], gObjSheetImageBases[2];
extern s32 *gSectionObjCounts;
extern u32 gObjFlagHasTask, gObjFlagActive;
extern void MtxEuler(s32 *, float *);
extern SceneObject *ObjAlloc(s32);
extern void ObjAdd(SceneObject *);
extern SceneTask *TaskCreateRaw(void (*)(void), u32);
extern float AngleSinCos(s32, float *);
extern float RandSigned(void);
extern SceneObject *ObjSpawnDropAtCurrent(s32, s32);
extern void ObjDebrisTask(void), ObjFreeWhenAllPassed(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Falling/bouncing object task: integrates the context's fall speed into a
   binary-angle tilt (angle[0]). On each impact (angle below -60 degrees) it
   computes the impact point from the object's matrix, spawns the debris
   objects listed in gToppleDebris ({model, heading} pairs, 0-terminated)
   with ObjDebrisTask motion tasks, kicks the already-spawned pieces in
   gToppleDebris2, and bounces back with -0.15x speed until the bounce count
   runs out, then hands over to ObjFreeWhenAllPassed. */
void ObjToppleStep(void)
{
    s32 i;
    s32 *debrisList;
    s32 model;
    s32 angle;
    SceneObject *piece;
    SceneTask *pieceTask;
    float *mtx;

    for (i = 0; i < gFrameTicks; i++) {
        if ((gCurrentTask->speed -= 596523.25f) < -71582792.0f) gCurrentTask->speed = -71582792.0f;
        if ((gCurrentTask->angle += gCurrentTask->speed) < -715827904.0f) {
            gCurrentTask->angle = -715827904.0f;
            gCurrentTask->obj->angle[0] = 0xD5555540;
            MtxEuler(gCurrentTask->obj->angle, gScratchMtx);
            mtx = gScratchMtx;
            gXformVertsPtr->x = mtx[0] * 0.0f + mtx[1] * 3840.0f + mtx[2] * 1280.0f + gCurrentTask->obj->pos.x;
            gXformVertsPtr->y = mtx[4] * 0.0f + mtx[5] * 3840.0f + mtx[6] * 1280.0f + gCurrentTask->obj->pos.y;
            gXformVertsPtr->z = mtx[8] * 0.0f + mtx[9] * 3840.0f + mtx[10] * 1280.0f + gCurrentTask->obj->pos.z;
            debrisList = gToppleDebris;
            while ((model = *debrisList++) != 0) {
                angle = gCurrentTask->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjAlloc(model);
                if (piece == 0) {
                    continue;
                }
                piece->pos = *gXformVertsPtr;
                piece->angle[0] = 0;
                piece->angle[1] = 0;
                piece->angle[2] = 0;
                piece->slot = gCurrentTask->obj->slot;
                piece->progress = gCurrentTask->obj->progress;
                piece->tag = gCurrentTask->obj->tag;
                piece->kind = 7;
                piece->paletteTable = gObjSheetPaletteTables[1];
                piece->paletteBase = gObjSheetPaletteBases[1];
                piece->imageBase = gObjSheetImageBases[1];
                piece->flags |= 0x10801000;
                ObjAdd(piece);
                gSectionObjCounts[gCurrentTask->section]++;
                pieceTask = TaskCreateRaw(ObjDebrisTask, 0x2800);
                if (pieceTask == 0) {
                    continue;
                }
                piece->flags |= gObjFlagHasTask;
                piece->task = pieceTask;
                pieceTask->obj = piece;
                pieceTask->vel[0] = AngleSinCos(angle, &pieceTask->vel[2]) * 39.111111f;
                pieceTask->vel[2] *= 39.111111f;
                pieceTask->vel[1] = -31.288889f;
                pieceTask->spin[0] = RandSigned() * 59652324.0f;
                pieceTask->spin[1] = RandSigned() * 59652324.0f;
                pieceTask->spin[2] = RandSigned() * 59652324.0f;
                pieceTask->sound = 417;
                pieceTask->volume = 255;
                piece->pos.x += gFrameTicks * pieceTask->vel[0];
                piece->pos.y += gFrameTicks * pieceTask->vel[1];
                piece->pos.z += gFrameTicks * pieceTask->vel[2];
            }
            debrisList = gToppleDebris2;
            while ((model = *debrisList++) != 0) {
                angle = gCurrentTask->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjSpawnDropAtCurrent(model, gCurrentTask->section);
                if (piece == 0) {
                    continue;
                }
                piece->pos = *gXformVertsPtr;
                piece->paletteBase += 32;
                pieceTask = piece->task;
                if (pieceTask == 0) {
                    continue;
                }
                pieceTask->vel[0] = AngleSinCos(angle, &pieceTask->vel[2]) * 62.577778f;
                pieceTask->vel[2] *= 62.577778f;
                piece->pos.x += gFrameTicks * pieceTask->vel[0];
                piece->pos.z += gFrameTicks * pieceTask->vel[2];
            }
            if (--gCurrentTask->timer > 0) {
                gCurrentTask->speed *= -0.15f;
            } else {
                TaskSetNext((u32)ObjFreeWhenAllPassed, 0);
                return;
            }
        } else {
            gCurrentTask->obj->angle[0] = gCurrentTask->angle;
        }
    }
    if (gCurrentTask->sound == 0 && gCurrentTask->angle < -477218592.0f && (gCurrentTask->obj->flags & gObjFlagActive)) {
        gCurrentTask->sound = SoundPlayScaled(228, 255, 1.0f);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
