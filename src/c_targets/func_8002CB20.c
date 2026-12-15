/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 gToppleDebris[], gToppleDebris2[];
extern s32 gObjSheetImageBases[2];
extern float RandSigned(void);
extern void ObjDebrisTask(void), ObjFreeWhenAllPassed(void);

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
        if ((TASK_CTX(ObjToppleCtx)->speed -= 596523.25f) < -71582792.0f) TASK_CTX(ObjToppleCtx)->speed = -71582792.0f;
        if ((TASK_CTX(ObjToppleCtx)->angle += TASK_CTX(ObjToppleCtx)->speed) < -715827904.0f) {
            TASK_CTX(ObjToppleCtx)->angle = -715827904.0f;
            TASK_CTX(ObjToppleCtx)->obj->angle[0] = 0xD5555540;
            MtxEuler(TASK_CTX(ObjToppleCtx)->obj->angle, gScratchMtx->m);
            mtx = gScratchMtx->m[0];
            gXformVertsPtr->x = mtx[0] * 0.0f + mtx[1] * 3840.0f + mtx[2] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.x;
            gXformVertsPtr->y = mtx[4] * 0.0f + mtx[5] * 3840.0f + mtx[6] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.y;
            gXformVertsPtr->z = mtx[8] * 0.0f + mtx[9] * 3840.0f + mtx[10] * 1280.0f + TASK_CTX(ObjToppleCtx)->obj->pos.z;
            debrisList = gToppleDebris;
            while ((model = *debrisList++) != 0) {
                angle = TASK_CTX(ObjToppleCtx)->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjAlloc((u32 *)model); /* model holds the template address */
                if (piece == 0) {
                    continue;
                }
                piece->pos = *gXformVertsPtr;
                piece->angle[0] = 0;
                piece->angle[1] = 0;
                piece->angle[2] = 0;
                piece->slot = TASK_CTX(ObjToppleCtx)->obj->slot;
                piece->progress = TASK_CTX(ObjToppleCtx)->obj->progress;
                piece->tag = TASK_CTX(ObjToppleCtx)->obj->tag;
                piece->kind = 7;
                piece->paletteTable = gObjSheetPaletteTables[1];
                piece->paletteBase = gObjSheetPaletteBases[1];
                piece->imageBase = gObjSheetImageBases[1];
                piece->flags |= 0x10801000;
                ObjAdd(piece);
                gSectionObjCounts[TASK_CTX(ObjToppleCtx)->section]++;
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
                angle = TASK_CTX(ObjToppleCtx)->obj->angle[1] - 0x80000000 + *debrisList++;
                piece = ObjSpawnDropAtCurrent((void *)model, TASK_CTX(ObjToppleCtx)->section); /* gToppleDebris holds template addresses as words */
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
            if (--TASK_CTX(ObjToppleCtx)->timer > 0) {
                TASK_CTX(ObjToppleCtx)->speed *= -0.15f;
            } else {
                TaskSetNext((u32)ObjFreeWhenAllPassed, 0);
                return;
            }
        } else {
            TASK_CTX(ObjToppleCtx)->obj->angle[0] = TASK_CTX(ObjToppleCtx)->angle;
        }
    }
    if (TASK_CTX(ObjToppleCtx)->sound == 0 && TASK_CTX(ObjToppleCtx)->angle < -477218592.0f && (TASK_CTX(ObjToppleCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjToppleCtx)->sound = SoundPlayScaled(228, 255, 1.0f);
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}
