/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern s32 gPathLeaderDone;
extern RacerVec3 gPathLeaderEndPos;

/* Wait for the path leader to finish; then put the object at gPathLeaderEndPos with
   its saved slot and prevSlot, move it to the linked list when its slot is not a plain
   index (playing sound 147 unless it is already on), release its anim's hold bit,
   detach the object from this task and end it. */
void ObjPathEndAppearStep(void)
{
    if (gPathLeaderDone != 0) {
        register u32 mask = 0x80000000; /* kept in a register: retail tests with AND, not a sign branch */
        s32 unused[2]; /* unused; reproduces the retail 8-byte frame slot */
        AnimState *node;

        TASK_CTX(ObjEmitterCtx)->obj->pos = gPathLeaderEndPos;
        TASK_CTX(ObjEmitterCtx)->obj->slot = TASK_CTX(ObjEmitterCtx)->homeSlot;
        TASK_CTX(ObjEmitterCtx)->obj->prevSlot = TASK_CTX(ObjEmitterCtx)->homePrevSlot;
        if (TASK_CTX(ObjEmitterCtx)->obj->slot < 0
            || (TASK_CTX(ObjEmitterCtx)->obj->slot = ObjFindTagged(TASK_CTX(ObjEmitterCtx)->obj->slot, TASK_CTX(ObjEmitterCtx)->section),
                TASK_CTX(ObjEmitterCtx)->obj->slot & mask)) {
            ObjListMoveToLinked(TASK_CTX(ObjEmitterCtx)->obj);
            if (SoundFindSlot(147) == -1) {
                SoundPlayScaled(147, 255, 1.0f);
            }
        }
        node = AnimFind(TASK_CTX(ObjEmitterCtx)->obj);
        if (node != 0) {
            node->timer &= 0x7FFFFFFF;
        }
        if (TASK_CTX(ObjEmitterCtx)->obj->task == (SceneTask *)TASK_CTX(ObjEmitterCtx)) {
            SceneTask *task = TASK_CTX(ObjEmitterCtx)->obj->task;

            TASK_CTX(ObjEmitterCtx)->obj->task = 0;
            task->obj->flags &= ~gObjFlagHasTask;
        }
        TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjEmitterCtx)->callback, 1);
}
