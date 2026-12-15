/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

/* Scheduler task moving its object 273.8 units per tick along the third
   column of the matrix MtxEuler builds from the object's angle (into
   gScratchMtx), starting sound 138 unless sound slot 0 already plays 138.
   When the distance so far (dist) reaches 38400 and the object is not
   flagged in gObjFlagActive, it clears the gObjFlagHasTask flag, detaches
   and frees the object and stops the task. */
void ObjFlyStraightStep(void)
{
    float step;

    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 38400.0f && !(TASK_CTX(ObjDelayedFlyCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjDelayedFlyCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjDelayedFlyCtx)->obj);
        TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, -1);
        return;
    }
    if ((s32)TASK_CTX(ObjDelayedFlyCtx)->obj->slot >= 0) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjDelayedFlyCtx)->obj->slot, TASK_CTX(ObjDelayedFlyCtx)->section);
    }
    if (TASK_CTX(ObjDelayedFlyCtx)->sound == 0 && gSoundSlotsPtr[0].id != 138) {
        TASK_CTX(ObjDelayedFlyCtx)->sound = SoundPlayScaled(138, 192, 1.0f);
    }
    step = (float)gFrameTicks * 273.777771f;
    TASK_CTX(ObjDelayedFlyCtx)->dist += step;
    MtxEuler(TASK_CTX(ObjDelayedFlyCtx)->obj->angle, gScratchMtx->m);
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.x += gScratchMtx->m[0][2] * step;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.y += gScratchMtx->m[1][2] * step;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.z += gScratchMtx->m[2][2] * step;
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}
