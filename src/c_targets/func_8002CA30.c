/* kmc-flags: -g */
#include "offroad_object.h"

extern s32 gPathLeaderDone;
extern void ObjToppleDelay(void);

/* Wait for the path leader to finish; then set up the topple (section from the
   tag, speed 0, start pitch, no sound) and start ObjToppleDelay with 58 ticks. */
void ObjToppleTask(void)
{
    if (gPathLeaderDone != 0) {
        SceneObject *object = TASK_CTX(ObjToppleCtx)->obj;

        object->flags &= ~0x11;
        TASK_CTX(ObjToppleCtx)->section = OBJ_SECTION(TASK_CTX(ObjToppleCtx)->obj);
        TASK_CTX(ObjToppleCtx)->speed = 0;
        TASK_CTX(ObjToppleCtx)->angle = (s32)TASK_CTX(ObjToppleCtx)->obj->angle[0];
        TASK_CTX(ObjToppleCtx)->sound = 0;
        TASK_CTX(ObjToppleCtx)->timer = 58;
        TaskSetNext((u32)ObjToppleDelay, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}
