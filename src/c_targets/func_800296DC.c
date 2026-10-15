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

extern s32 D_800969AC;
extern void func_80043FBC(s32, s32);
extern s32 func_800323F4(s32);
extern void func_8002AADC(Object *);

/* Scheduler task: waits until func_800323F4(object->unk20 - n * 32)
   succeeds, then each frame moves the object by the context velocity until
   the 40000 countdown (decreasing by elapsed * rate) runs out, and releases
   it. The main loop is a goto loop: as a C loop, GCC's loop-weighted
   reference counts give object and context the opposite s-registers. */
void func_800296DC(Object *object, Context *context, s32 n, float unused_a, float unused_b, float rate)
{
    s32 elapsed;
    float step;
    float next;
    s32 left;

    context->offset = n << 5;
    context->timer = 40000;
    do {
        func_80043FBC(0, 1);
    } while (func_800323F4(object->unk20 - context->offset) == 0);
loop:
    func_80043FBC(0, 1);
    elapsed = D_800969AC;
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
    func_8002AADC(object);
}
