/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
extern ObjDelayedFlyCtx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern float *gScratchMtx; /* 3x4 matrix */
extern s32 gFrameTicks;
extern void ObjFree(SceneObject *);
extern s32 ObjFindTagged(s32, s32);
extern void MtxEuler(s32 *, float *);
extern s32 MathAngleFromFloat(float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Scheduler task flying its object along its matrix's third column at
   312.9 units per tick (distance in dist): from 9600 it starts banking
   (roll, angle[2], sound 141 once), from 19200 it pitches up (angle[0],
   capped at 60 degrees) and levels the bank; after
   38400 it is freed unless flagged in gObjFlagActive. */
void ObjFlyClimbStep(void)
{
    float f;

    if (gCurrentTask->dist >= 38400.0f && !(gCurrentTask->obj->flags & gObjFlagActive)) {
        gCurrentTask->obj->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    if (gCurrentTask->obj->slot >= 0) {
        gCurrentTask->obj->slot = ObjFindTagged(gCurrentTask->obj->slot, gCurrentTask->section);
    }
    f = (float)gFrameTicks * 312.888885f;
    gCurrentTask->dist += f;
    MtxEuler(gCurrentTask->obj->angle, gScratchMtx);
    gCurrentTask->obj->pos.x += gScratchMtx[2] * f;
    gCurrentTask->obj->pos.y += gScratchMtx[6] * f;
    gCurrentTask->obj->pos.z += gScratchMtx[10] * f;
    if (gCurrentTask->dist >= 19200.0f) {
        f = (float)gFrameTicks * 11930465.0f;
        f = f + (float)gCurrentTask->obj->angle[0];
        if (f > 715827904.0f) {
            f = 715827904.0f;
        }
        gCurrentTask->obj->angle[0] = (s32)f;
        f = (float)gFrameTicks * 71582792.0f;
        f = f + (float)gCurrentTask->obj->angle[2];
        if ((gCurrentTask->obj->angle[2] < 0) & (f > 0.0f)) {
            f = 0.0f;
        }
        gCurrentTask->obj->angle[2] = MathAngleFromFloat(&f);
    } else if (gCurrentTask->dist >= 9600.0f) {
        f = (float)gFrameTicks * 71582792.0f;
        gCurrentTask->obj->angle[2] += MathAngleFromFloat(&f);
        if (gCurrentTask->sound == 0) {
            gCurrentTask->sound = SoundPlayInOwnSlot(141);
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
