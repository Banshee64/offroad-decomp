/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"

/* Scheduler task flying its object along its matrix's third column at
   312.9 units per tick (distance in dist): from 9600 it starts banking
   (roll, angle[2], sound 141 once), from 19200 it pitches up (angle[0],
   capped at 60 degrees) and levels the bank; after
   38400 it is freed unless flagged in gObjFlagActive. */
void ObjFlyClimbStep(void)
{
    float f;

    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 38400.0f && !(TASK_CTX(ObjDelayedFlyCtx)->obj->flags & gObjFlagActive)) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjDelayedFlyCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjDelayedFlyCtx)->obj);
        TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, -1);
        return;
    }
    if (TASK_CTX(ObjDelayedFlyCtx)->obj->slot >= 0) {
        TASK_CTX(ObjDelayedFlyCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjDelayedFlyCtx)->obj->slot, TASK_CTX(ObjDelayedFlyCtx)->section);
    }
    f = (float)gFrameTicks * 312.888885f;
    TASK_CTX(ObjDelayedFlyCtx)->dist += f;
    MtxEuler(TASK_CTX(ObjDelayedFlyCtx)->obj->angle, gScratchMtx->m);
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.x += gScratchMtx->m[0][2] * f;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.y += gScratchMtx->m[1][2] * f;
    TASK_CTX(ObjDelayedFlyCtx)->obj->pos.z += gScratchMtx->m[2][2] * f;
    if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 19200.0f) {
        f = (float)gFrameTicks * 11930465.0f;
        f = f + (float)TASK_CTX(ObjDelayedFlyCtx)->obj->angle[0];
        if (f > 715827904.0f) {
            f = 715827904.0f;
        }
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[0] = (s32)f;
        f = (float)gFrameTicks * 71582792.0f;
        f = f + (float)TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2];
        if ((TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] < 0) & (f > 0.0f)) {
            f = 0.0f;
        }
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] = MathAngleFromFloat(&f);
    } else if (TASK_CTX(ObjDelayedFlyCtx)->dist >= 9600.0f) {
        f = (float)gFrameTicks * 71582792.0f;
        TASK_CTX(ObjDelayedFlyCtx)->obj->angle[2] += MathAngleFromFloat(&f);
        if (TASK_CTX(ObjDelayedFlyCtx)->sound == 0) {
            TASK_CTX(ObjDelayedFlyCtx)->sound = SoundPlayInOwnSlot(141);
        }
    }
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}
