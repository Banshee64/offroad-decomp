/* kmc-flags: -g */
#include "offroad_object.h"

extern s32 gFrameTicks;
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjFreeAndExit(SceneObject *);

/* Scheduler task: waits until RaceAnyPlayerPast(object->progress - lead * 32)
   succeeds, then each frame moves the object by the context velocity until
   the 40000 countdown (decreasing by elapsed * rate) runs out, and releases
   it. The main loop is a goto loop: as a C loop, GCC's loop-weighted
   reference counts give object and context the opposite s-registers. */
void ObjDrift(SceneObject *object, ObjDriftCtx *context, s32 lead, float unusedVx, float unusedVz, float rate)
{
    s32 elapsed;
    float step;
    float next;
    s32 left;

    context->offset = lead << 5;
    context->timer = 40000;
    do {
        TaskWait(0, 1);
    } while (RaceAnyPlayerPast(object->progress - context->offset) == 0);
loop:
    TaskWait(0, 1);
    elapsed = gFrameTicks;
    step = elapsed;
    step *= rate;
    left = context->timer;
    next = left;
    next -= step;
    if (left >= 0) {
        context->timer = (s32)next;
        step = elapsed;
        next = object->pos.x + step * (float)context->vx;
        object->pos.x = next;
        next = object->pos.y + step * (float)context->vy;
        object->pos.y = next;
        next = object->pos.z + step * (float)context->vz;
        object->pos.z = next;
        goto loop;
    }
    ObjFreeAndExit(object);
}
