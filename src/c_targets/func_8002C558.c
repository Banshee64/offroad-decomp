/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"


extern ObjEmitterCtx *gCurrentTask; /* current scheduler context (ObjPathEndHideTask filled it like ObjPathEndEmitterTask) */
extern s32 gPathLeaderDone;
extern RacerVec3 gPathLeaderEndPos;
extern u32 gObjFlagHasTask;
extern s32 ObjFindTagged(s32, s32);
extern void ObjListMoveToLinked(SceneObject *);
extern AnimState *AnimFind(SceneObject *);
extern void TaskSetNext(u32 callback, s32 delay);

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

        gCurrentTask->obj->pos = gPathLeaderEndPos;
        gCurrentTask->obj->slot = gCurrentTask->homeSlot;
        gCurrentTask->obj->prevSlot = gCurrentTask->homePrevSlot;
        if (gCurrentTask->obj->slot < 0
            || (gCurrentTask->obj->slot = ObjFindTagged(gCurrentTask->obj->slot, gCurrentTask->section),
                gCurrentTask->obj->slot & mask)) {
            ObjListMoveToLinked(gCurrentTask->obj);
            if (SoundFindSlot(147) == -1) {
                SoundPlayScaled(147, 255, 1.0f);
            }
        }
        node = AnimFind(gCurrentTask->obj);
        if (node != 0) {
            node->timer &= 0x7FFFFFFF;
        }
        if (gCurrentTask->obj->task == (SceneTask *)gCurrentTask) {
            SceneTask *task = gCurrentTask->obj->task;

            gCurrentTask->obj->task = 0;
            task->obj->flags &= ~gObjFlagHasTask;
        }
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
