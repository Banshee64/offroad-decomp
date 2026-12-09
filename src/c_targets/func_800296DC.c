/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x20];
    s32 unk20;
    u8 unk24[0x30 - 0x24];
    float x;
    float y;
    float z;
} Object;

typedef struct {
    u8 unk0[0x18];
    s32 timer;
    s32 offset;
    s32 vx;
    s32 vy;
    s32 vz;
} Context;

extern s32 gFrameTicks;
extern void TaskWait(s32, s32);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjFreeAndExit(Object *);

/* Scheduler task: waits until RaceAnyPlayerPast(object->unk20 - n * 32)
   succeeds, then each frame moves the object by the context velocity until
   the 40000 countdown (decreasing by elapsed * rate) runs out, and releases
   it. The main loop is a goto loop: as a C loop, GCC's loop-weighted
   reference counts give object and context the opposite s-registers. */
void ObjDrift(Object *object, Context *context, s32 n, float unused_a, float unused_b, float rate)
{
    s32 elapsed;
    float step;
    float next;
    s32 left;

    context->offset = n << 5;
    context->timer = 40000;
    do {
        TaskWait(0, 1);
    } while (RaceAnyPlayerPast(object->unk20 - context->offset) == 0);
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
        next = object->x + step * (float)context->vx;
        object->x = next;
        next = object->y + step * (float)context->vy;
        object->y = next;
        next = object->z + step * (float)context->vz;
        object->z = next;
        goto loop;
    }
    ObjFreeAndExit(object);
}
